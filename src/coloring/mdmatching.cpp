#include "graphlib/coloring/mdmatching.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include "../matching/matching_common.hpp"
#include "edge_subgraph.hpp"
#include "graphlib/matching/hopcroft_karp.hpp"

namespace graphlib {
namespace {

/// @brief 在删除指定顶点后的子图上求最大匹配，返回原图边编号。
std::vector<int> maximumMatchingEdges(const Graph& g, const std::vector<int>& left,
                                      const std::vector<int>& right,
                                      const std::vector<char>& removed) {
    if (g.edgeCount() == 0) {
        return {};
    }

    std::vector<char> keep(static_cast<std::size_t>(g.edgeCount()), 1);
    for (int edgeId = 0; edgeId < g.edgeCount(); ++edgeId) {
        const Edge& edge = g.edge(edgeId);
        if (removed[static_cast<std::size_t>(edge.u)] != 0 ||
            removed[static_cast<std::size_t>(edge.v)] != 0) {
            keep[static_cast<std::size_t>(edgeId)] = 0;
        }
    }

    detail::EdgeSubgraph subgraph = detail::makeEdgeSubgraph(g, keep);
    if (subgraph.graph.edgeCount() == 0) {
        return {};
    }

    const MatchingResult matching =
        HopcroftKarpMatcher{}.solve(subgraph.graph, left, right);
    std::vector<int> result;
    result.reserve(matching.edgeIds.size());
    for (int subEdgeId : matching.edgeIds) {
        result.push_back(subgraph.originalEdgeIds[static_cast<std::size_t>(subEdgeId)]);
    }
    return result;
}

/// @brief 从 M' 的一个连通分支中取交错边，返回加入 M 的原图边编号。
///
/// 分支是极长路或偶圈；对路尝试奇/偶两种交错选择，取能覆盖更多 Δ 度点的方案。
std::vector<int> chooseAlternatingEdges(const Graph& g, int delta,
                                        const std::vector<int>& componentEdges,
                                        const std::vector<int>& componentVertices,
                                        const std::vector<std::vector<int>>& incident) {
    std::vector<int> endpoints;
    for (int v : componentVertices) {
        if (incident[static_cast<std::size_t>(v)].size() == 1) {
            endpoints.push_back(v);
        }
    }
    std::sort(endpoints.begin(), endpoints.end());

    int start = -1;
    if (!endpoints.empty()) {
        // 路：优先从 Δ 度端点出发，否则从最小编号端点出发。
        for (int v : endpoints) {
            if (g.degree(v) == delta) {
                start = v;
                break;
            }
        }
        if (start < 0) {
            start = endpoints.front();
        }
    } else {
        // 圈：从任意 Δ 度点出发，否则从最小编号点出发。
        for (int v : componentVertices) {
            if (g.degree(v) == delta) {
                start = v;
                break;
            }
        }
        if (start < 0) {
            start = *std::min_element(componentVertices.begin(), componentVertices.end());
        }
    }

    std::vector<char> usedEdge(static_cast<std::size_t>(g.edgeCount()), 0);
    std::vector<int> order;
    order.reserve(componentEdges.size());
    int current = start;
    while (order.size() < componentEdges.size()) {
        int nextEdge = -1;
        for (int edgeId : incident[static_cast<std::size_t>(current)]) {
            if (usedEdge[static_cast<std::size_t>(edgeId)] == 0) {
                nextEdge = edgeId;
                break;
            }
        }
        if (nextEdge < 0) {
            break;
        }
        usedEdge[static_cast<std::size_t>(nextEdge)] = 1;
        order.push_back(nextEdge);
        const Edge& edge = g.edge(nextEdge);
        current = (edge.u == current) ? edge.v : edge.u;
    }

    // 正常情况下 order 覆盖整个分支；若输入退化，保底只处理已遍历部分。
    const auto coveredCount = [&](std::size_t parity) {
        std::vector<char> covered(static_cast<std::size_t>(g.vertexCount()), 0);
        for (std::size_t i = parity; i < order.size(); i += 2) {
            const Edge& edge = g.edge(order[i]);
            covered[static_cast<std::size_t>(edge.u)] = 1;
            covered[static_cast<std::size_t>(edge.v)] = 1;
        }
        int count = 0;
        for (int v = 0; v < g.vertexCount(); ++v) {
            if (g.degree(v) == delta && covered[static_cast<std::size_t>(v)] != 0) {
                ++count;
            }
        }
        return count;
    };

    const std::size_t parity =
        coveredCount(0) >= coveredCount(1) ? 0 : 1;
    std::vector<int> chosen;
    for (std::size_t i = parity; i < order.size(); i += 2) {
        chosen.push_back(order[i]);
    }
    return chosen;
}

/// @brief 由选中的原图边构造 `MatchingResult`，并检查是否确为匹配。
MatchingResult buildMatchingResult(const Graph& g, std::vector<int> edgeIds) {
    std::sort(edgeIds.begin(), edgeIds.end());
    edgeIds.erase(std::unique(edgeIds.begin(), edgeIds.end()), edgeIds.end());

    MatchingResult result;
    result.match.assign(static_cast<std::size_t>(g.vertexCount()), -1);
    for (int edgeId : edgeIds) {
        const Edge& edge = g.edge(edgeId);
        if (result.match[static_cast<std::size_t>(edge.u)] != -1 ||
            result.match[static_cast<std::size_t>(edge.v)] != -1) {
            throw std::logic_error("MDMatching: selected edges do not form a matching");
        }
        result.match[static_cast<std::size_t>(edge.u)] = edge.v;
        result.match[static_cast<std::size_t>(edge.v)] = edge.u;
        result.edgeIds.push_back(edgeId);
    }
    result.size = static_cast<int>(result.edgeIds.size());
    return result;
}

}  // namespace

MatchingResult MDMatching::solve(const Graph& g) const {
    const detail::Bipartition partition = detail::makeAutoBipartition(g);
    return solve(g, partition.left, partition.right);
}

MatchingResult MDMatching::solve(const Graph& g, const std::vector<int>& left,
                                 const std::vector<int>& right) const {
    const detail::Bipartition partition =
        detail::makeExplicitBipartition(g, left, right);

    const int n = g.vertexCount();
    const int m = g.edgeCount();

    int delta = 0;
    for (int v = 0; v < n; ++v) {
        delta = std::max(delta, g.degree(v));
    }

    if (delta <= 1) {
        if (delta == 0) {
            return buildMatchingResult(g, {});
        }
        // 最大度为 1 时所有边两两不共享端点，全部取用即可降为 0。
        std::vector<int> allEdges;
        allEdges.reserve(static_cast<std::size_t>(m));
        for (int edgeId = 0; edgeId < m; ++edgeId) {
            allEdges.push_back(edgeId);
        }
        return buildMatchingResult(g, allEdges);
    }

    // X'、Y'：度数未达到 Δ 的顶点。
    std::vector<char> inXLow(static_cast<std::size_t>(n), 0);
    std::vector<char> inYLow(static_cast<std::size_t>(n), 0);
    std::vector<int> xLow;
    std::vector<int> yLow;
    for (int v : partition.left) {
        if (g.degree(v) < delta) {
            inXLow[static_cast<std::size_t>(v)] = 1;
            xLow.push_back(v);
        }
    }
    for (int v : partition.right) {
        if (g.degree(v) < delta) {
            inYLow[static_cast<std::size_t>(v)] = 1;
            yLow.push_back(v);
        }
    }

    std::vector<int> m1;
    std::vector<int> m2;
    if (xLow.size() != partition.left.size()) {
        m1 = maximumMatchingEdges(g, partition.left, partition.right, inXLow);
    }
    if (yLow.size() != partition.right.size()) {
        m2 = maximumMatchingEdges(g, partition.left, partition.right, inYLow);
    }

    std::vector<char> inM1(static_cast<std::size_t>(m), 0);
    std::vector<char> inM2(static_cast<std::size_t>(m), 0);
    for (int edgeId : m1) {
        inM1[static_cast<std::size_t>(edgeId)] = 1;
    }
    for (int edgeId : m2) {
        inM2[static_cast<std::size_t>(edgeId)] = 1;
    }

    std::vector<int> selected;
    std::vector<int> symmetricDifference;
    for (int edgeId = 0; edgeId < m; ++edgeId) {
        const bool first = inM1[static_cast<std::size_t>(edgeId)] != 0;
        const bool second = inM2[static_cast<std::size_t>(edgeId)] != 0;
        if (first && second) {
            selected.push_back(edgeId);
        } else if (first != second) {
            symmetricDifference.push_back(edgeId);
        }
    }

    // G[M'] 的连通分支只含路/偶圈；按分支取交错边加入 M。
    std::vector<std::vector<int>> incident(static_cast<std::size_t>(n));
    for (int edgeId : symmetricDifference) {
        const Edge& edge = g.edge(edgeId);
        incident[static_cast<std::size_t>(edge.u)].push_back(edgeId);
        incident[static_cast<std::size_t>(edge.v)].push_back(edgeId);
    }

    std::vector<char> visited(static_cast<std::size_t>(m), 0);
    for (int seed : symmetricDifference) {
        if (visited[static_cast<std::size_t>(seed)] != 0) {
            continue;
        }

        std::vector<int> componentEdges;
        std::vector<int> componentVertices;
        std::vector<int> stack;
        std::vector<char> seenVertex(static_cast<std::size_t>(n), 0);

        const Edge& seedEdge = g.edge(seed);
        stack.push_back(seedEdge.u);
        seenVertex[static_cast<std::size_t>(seedEdge.u)] = 1;

        while (!stack.empty()) {
            const int v = stack.back();
            stack.pop_back();
            componentVertices.push_back(v);
            for (int edgeId : incident[static_cast<std::size_t>(v)]) {
                if (visited[static_cast<std::size_t>(edgeId)] != 0) {
                    continue;
                }
                visited[static_cast<std::size_t>(edgeId)] = 1;
                componentEdges.push_back(edgeId);
                const Edge& edge = g.edge(edgeId);
                const int other = (edge.u == v) ? edge.v : edge.u;
                if (seenVertex[static_cast<std::size_t>(other)] == 0) {
                    seenVertex[static_cast<std::size_t>(other)] = 1;
                    stack.push_back(other);
                }
            }
        }

        std::vector<int> chosen = chooseAlternatingEdges(
            g, delta, componentEdges, componentVertices, incident);
        selected.insert(selected.end(), chosen.begin(), chosen.end());
    }

    return buildMatchingResult(g, selected);
}

}  // namespace graphlib
