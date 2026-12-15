#include "graphlib/mst/chinese_postman.hpp"

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "graphlib/core/dsu.hpp"
#include "graphlib/euler/hierholzer.hpp"
#include "graphlib/shortest_path/dijkstra.hpp"

namespace graphlib {
namespace {

/// @brief 总权值安全加法；溢出抛 std::overflow_error（与 MST 的总权值策略一致）。
Weight checkedAdd(Weight a, Weight b) {
    if (b > 0 && a > std::numeric_limits<Weight>::max() - b) {
        throw std::overflow_error("ChinesePostman: total cost overflow");
    }
    if (b < 0 && a < std::numeric_limits<Weight>::min() - b) {
        throw std::overflow_error("ChinesePostman: total cost underflow");
    }
    return a + b;
}

/// @brief 忽略孤立点后的“含边连通块”个数。
///
/// 与 `analyzeEulerTrail` 的口径一致：只有出现在某条边端点上的顶点才参与连通性计数，
/// 因此若干孤立点不会让图变成“不连通”。
int countEdgeComponents(const Graph& g) {
    const int n = g.vertexCount();
    DSU dsu(n);
    std::vector<char> incident(static_cast<std::size_t>(n), 0);
    for (const Edge& edge : g.edges()) {
        dsu.unite(edge.u, edge.v);
        incident[static_cast<std::size_t>(edge.u)] = 1;
        incident[static_cast<std::size_t>(edge.v)] = 1;
    }

    std::vector<char> rootSeen(static_cast<std::size_t>(n), 0);
    for (int v = 0; v < n; ++v) {
        if (incident[static_cast<std::size_t>(v)] != 0) {
            rootSeen[static_cast<std::size_t>(dsu.find(v))] = 1;
        }
    }

    int count = 0;
    for (int v = 0; v < n; ++v) {
        if (rootSeen[static_cast<std::size_t>(v)] != 0) {
            ++count;
        }
    }
    return count;
}

}  // namespace

ChinesePostman::ChinesePostman(Strategy strategy, int dpThreshold, int blossomMaxVertices)
    : strategy_(strategy), dpThreshold_(dpThreshold), blossomMaxVertices_(blossomMaxVertices) {
    if (dpThreshold < 0 || dpThreshold > 30) {
        throw std::invalid_argument("ChinesePostman: dpThreshold must be in [0, 30]");
    }
    if (blossomMaxVertices < 0 ||
        blossomMaxVertices > BlossomMinWeightPerfectMatching::kHardMaxVertices) {
        throw std::invalid_argument("ChinesePostman: blossomMaxVertices must be in [0, " +
                                    std::to_string(BlossomMinWeightPerfectMatching::kHardMaxVertices) +
                                    "]");
    }
}

ChinesePostmanResult ChinesePostman::solve(const Graph& g) const {
    if (strategy_ == Strategy::Dp) {
        const DpMinWeightPerfectMatching matcher(dpThreshold_);
        return solve(g, matcher);
    }

    if (strategy_ == Strategy::Blossom) {
        const BlossomMinWeightPerfectMatching matcher(blossomMaxVertices_);
        return solve(g, matcher);
    }

    // Auto：按奇度点个数选择匹配器。k 只用于选路，solve(g, matcher) 内部会重新计算。
    int oddCount = 0;
    for (int v = 0; v < g.vertexCount(); ++v) {
        if (g.degree(v) % 2 != 0) {
            ++oddCount;
        }
    }
    if (oddCount <= dpThreshold_) {
        const DpMinWeightPerfectMatching matcher(dpThreshold_);
        return solve(g, matcher);
    }
    const BlossomMinWeightPerfectMatching matcher(blossomMaxVertices_);
    return solve(g, matcher);
}

ChinesePostmanResult ChinesePostman::solve(const Graph& g, const MinWeightPerfectMatching& matcher) const {
    const int n = g.vertexCount();
    const int m = g.edgeCount();

    ChinesePostmanResult result;

    // 1. 负权是前提违反：复制负权边会让总权没有下界，问题本身无定义。
    for (const Edge& edge : g.edges()) {
        if (edge.w < 0) {
            throw std::invalid_argument("ChinesePostman: graph contains a negative edge");
        }
    }

    // 2. 不连通（忽略孤立点）是正常无解，不抛异常。
    if (countEdgeComponents(g) > 1) {
        return result;
    }

    // 3. 原图权值和。
    Weight originalSum = 0;
    for (const Edge& edge : g.edges()) {
        originalSum = checkedAdd(originalSum, edge.w);
    }

    // 4. 无边图：存在长度为 0 的闭路线。
    if (m == 0) {
        result.ok = true;
        result.totalCost = 0;
        if (n > 0) {
            result.route.push_back(0);
        }
        return result;
    }

    // 5. 奇度点集 O（自环贡献 2 度，不影响奇偶性）。
    std::vector<int> odd;
    odd.reserve(static_cast<std::size_t>(n));
    for (int v = 0; v < n; ++v) {
        if (g.degree(v) % 2 != 0) {
            odd.push_back(v);
        }
    }
    const int k = static_cast<int>(odd.size());

    // 6. 全偶度：原图已是欧拉图，直接求欧拉回路。
    if (k == 0) {
        HierholzerEulerTrail hierholzer;
        EulerResult euler = hierholzer.solve(g);
        if (!euler.exists) {
            throw std::logic_error("ChinesePostman: Euler circuit missing on an even-degree graph");
        }
        result.ok = true;
        result.totalCost = originalSum;
        result.route = std::move(euler.vertices);
        result.routeEdgeIds = std::move(euler.edgeIds);
        return result;
    }

    // 7. 对每个奇度点跑一次 Dijkstra：得到 k×k 最短路距离与父边（原图边编号）。
    Dijkstra dijkstra;
    std::vector<std::vector<Weight>> cost(static_cast<std::size_t>(k),
                                          std::vector<Weight>(static_cast<std::size_t>(k), INF));
    std::vector<std::vector<int>> parentEdge(static_cast<std::size_t>(k));
    for (int i = 0; i < k; ++i) {
        const ShortestPathResult sp = dijkstra.solve(g, odd[static_cast<std::size_t>(i)]);
        parentEdge[static_cast<std::size_t>(i)] = sp.parentEdge;
        for (int j = 0; j < k; ++j) {
            cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] =
                sp.dist[static_cast<std::size_t>(odd[static_cast<std::size_t>(j)])];
        }
        cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)] = 0;
    }

    // 8. 最小权完美匹配（匹配器由 solve(g) 的策略或调用方注入决定）。
    const MinWeightPerfectMatchingResult matching = matcher.solve(cost);
    if (!matching.ok) {
        // 连通图上不应发生；注入的匹配器可能主动放弃，按正常“无解”处理。
        return result;
    }

    // 校验配对：对称、完美、不越界、不配自己、代价值有限。
    if (static_cast<int>(matching.match.size()) != k) {
        throw std::logic_error("ChinesePostman: matcher returned a match vector of wrong size");
    }
    for (int i = 0; i < k; ++i) {
        const int j = matching.match[static_cast<std::size_t>(i)];
        if (j < 0 || j >= k || j == i) {
            throw std::logic_error("ChinesePostman: matcher returned an invalid pair");
        }
        if (matching.match[static_cast<std::size_t>(j)] != i) {
            throw std::logic_error("ChinesePostman: matcher returned an asymmetric pair");
        }
        if (cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] >= INF) {
            throw std::logic_error("ChinesePostman: matcher paired unreachable vertices");
        }
    }

    // 9. 对每个匹配对沿最短路复制边，构造全偶度多重图；原边编号 0..m-1 保持不变。
    Graph augmented = g;
    std::vector<int> duplicated;
    for (int i = 0; i < k; ++i) {
        const int j = matching.match[static_cast<std::size_t>(i)];
        if (j < i) {
            continue;  // 每对只复制一次。
        }

        std::vector<int> pathEdges;
        int current = odd[static_cast<std::size_t>(j)];
        const int target = odd[static_cast<std::size_t>(i)];
        int guard = n + 1;
        while (current != target) {
            if (--guard < 0) {
                throw std::logic_error("ChinesePostman: shortest-path parent chain is broken");
            }
            const int edgeId = parentEdge[static_cast<std::size_t>(i)][static_cast<std::size_t>(current)];
            if (edgeId < 0 || edgeId >= m) {
                throw std::logic_error("ChinesePostman: shortest-path parent edge is missing");
            }
            const Edge& edge = g.edge(edgeId);
            if (edge.u != current && edge.v != current) {
                throw std::logic_error("ChinesePostman: shortest-path parent edge is inconsistent");
            }
            if (edge.u == edge.v) {
                throw std::logic_error("ChinesePostman: shortest path used a self-loop");
            }
            pathEdges.push_back(edgeId);
            current = (edge.u == current) ? edge.v : edge.u;
        }

        for (int edgeId : pathEdges) {
            const Edge& edge = g.edge(edgeId);
            augmented.addEdge(edge.u, edge.v, edge.w);
            duplicated.push_back(edgeId);
        }
    }

    // 10. 在加倍后的多重图上求欧拉回路。
    HierholzerEulerTrail hierholzer;
    const EulerResult euler = hierholzer.solve(augmented);
    if (!euler.exists) {
        throw std::logic_error("ChinesePostman: duplicated graph is not Eulerian");
    }

    result.ok = true;
    result.route = euler.vertices;
    result.routeEdgeIds.reserve(euler.edgeIds.size());
    for (int edgeId : euler.edgeIds) {
        if (edgeId < m) {
            result.routeEdgeIds.push_back(edgeId);
        } else {
            const std::size_t copyIndex = static_cast<std::size_t>(edgeId - m);
            if (copyIndex >= duplicated.size()) {
                throw std::logic_error("ChinesePostman: duplicated edge mapping is out of range");
            }
            result.routeEdgeIds.push_back(duplicated[copyIndex]);
        }
    }
    result.duplicatedEdgeIds = std::move(duplicated);

    // 11. 总权值 = 路线每条边的权值之和（恒等于原图权和 + 重复边权和）。
    Weight total = 0;
    for (int edgeId : result.routeEdgeIds) {
        total = checkedAdd(total, g.edge(edgeId).w);
    }
    result.totalCost = total;
    return result;
}

}  // namespace graphlib
