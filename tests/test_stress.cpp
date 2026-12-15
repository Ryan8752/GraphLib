// 性能/大规模压力测试（opt-in 测试组 `stress`）。
//
// 这些用例故意使用较大规模输入，验证算法在压力下不超时、不崩溃、结果仍满足
// 头文件写明的性质。它们默认不参与全量运行，需要显式指定：
//
//   graphlib_tests --group stress
//
// 常规回归（graphlib_tests 无参数、ctest）会跳过本组，避免拖慢日常测试。

#include "graphlib/coloring/dcec.hpp"
#include "graphlib/coloring/greedy_vertex_coloring.hpp"
#include "graphlib/coloring/mishra_gries.hpp"
#include "graphlib/core/digraph.hpp"
#include "graphlib/core/dsu.hpp"
#include "graphlib/core/graph.hpp"
#include "graphlib/core/result_types.hpp"
#include "graphlib/covering/dominating_set_approx.hpp"
#include "graphlib/covering/independent_set_approx.hpp"
#include "graphlib/covering/vertex_cover_approx.hpp"
#include "graphlib/directed/dinic.hpp"
#include "graphlib/directed/ford_fulkerson.hpp"
#include "graphlib/directed/strong_orientation.hpp"
#include "graphlib/directed/tarjan_scc.hpp"
#include "graphlib/euler/euler_partition.hpp"
#include "graphlib/euler/hierholzer.hpp"
#include "graphlib/matching/blossom.hpp"
#include "graphlib/matching/hopcroft_karp.hpp"
#include "graphlib/matching/hungarian.hpp"
#include "graphlib/matching/minimum_edge_cover.hpp"
#include "graphlib/mst/chinese_postman.hpp"
#include "graphlib/mst/kruskal.hpp"
#include "graphlib/mst/prim.hpp"
#include "graphlib/planarity/dmp.hpp"
#include "graphlib/shortest_path/bellman_ford.hpp"
#include "graphlib/shortest_path/dag_shortest_path.hpp"
#include "graphlib/shortest_path/dijkstra.hpp"
#include "graphlib/shortest_path/floyd_warshall.hpp"
#include "graphlib/shortest_path/johnson.hpp"
#include "graphlib/shortest_path/transitive_closure.hpp"
#include "graphlib/traversal/biconnected_components.hpp"
#include "graphlib/traversal/bipartite.hpp"
#include "graphlib/traversal/bridges.hpp"
#include "graphlib/traversal/bfs.hpp"
#include "graphlib/traversal/cut_vertices.hpp"
#include "graphlib/traversal/dfs.hpp"
#include "test_framework.hpp"

#include <algorithm>
#include <cstddef>
#include <queue>
#include <random>
#include <set>
#include <utility>
#include <vector>

using graphlib::BellmanFord;
using graphlib::BiconnectedComponents;
using graphlib::BiconnectedComponentsResult;
using graphlib::BipartiteChecker;
using graphlib::BlossomMatcher;
using graphlib::BreadthFirstSearch;
using graphlib::Bridges;
using graphlib::ChinesePostman;
using graphlib::ChinesePostmanResult;
using graphlib::CutVertices;
using graphlib::DagShortestPath;
using graphlib::DCEC;
using graphlib::DepthFirstSearch;
using graphlib::Digraph;
using graphlib::Dijkstra;
using graphlib::DinicMaxFlow;
using graphlib::DMPPlanarityTester;
using graphlib::DominatingSetApprox;
using graphlib::DSU;
using graphlib::Edge;
using graphlib::EdgeColoringResult;
using graphlib::EulerPartition;
using graphlib::EulerPartitionResult;
using graphlib::FloydWarshall;
using graphlib::FordFulkerson;
using graphlib::Graph;
using graphlib::GreedyVertexColoring;
using graphlib::HierholzerEulerTrail;
using graphlib::HopcroftKarpMatcher;
using graphlib::HungarianMatcher;
using graphlib::IndependentSetApprox;
using graphlib::JohnsonAPSP;
using graphlib::KruskalMST;
using graphlib::MSTResult;
using graphlib::MatchingResult;
using graphlib::MinimumEdgeCover;
using graphlib::MishraGriesEdgeColoring;
using graphlib::PrimMST;
using graphlib::SCCResult;
using graphlib::ShortestPathResult;
using graphlib::StrongOrientation;
using graphlib::TarjanSCC;
using graphlib::TransitiveClosure;
using graphlib::VertexColoringResult;
using graphlib::VertexCoverApprox;
using graphlib::Weight;

TEST_GROUP("stress")

namespace {

constexpr unsigned kSeed = 20261214u;

// ---------------------------------------------------------------------------
// 构图辅助
// ---------------------------------------------------------------------------

Graph makeGrid(int rows, int cols, Weight weight = 1) {
    Graph g(rows * cols);
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            const int v = r * cols + c;
            if (c + 1 < cols) {
                g.addEdge(v, v + 1, weight);
            }
            if (r + 1 < rows) {
                g.addEdge(v, v + cols, weight);
            }
        }
    }
    return g;
}

Graph makePath(int vertices, Weight weight = 1) {
    Graph g(vertices);
    for (int i = 0; i + 1 < vertices; ++i) {
        g.addEdge(i, i + 1, weight);
    }
    return g;
}

Graph makeStar(int leaves, Weight weight = 1) {
    Graph g(leaves + 1);
    for (int i = 1; i <= leaves; ++i) {
        g.addEdge(0, i, weight);
    }
    return g;
}

Graph makeCycle(int vertices, Weight weight = 1) {
    Graph g(vertices);
    for (int i = 0; i < vertices; ++i) {
        g.addEdge(i, (i + 1) % vertices, weight);
    }
    return g;
}

Graph makeCompleteBipartite(int left, int right) {
    Graph g(left + right);
    for (int u = 0; u < left; ++u) {
        for (int v = 0; v < right; ++v) {
            g.addEdge(u, left + v);
        }
    }
    return g;
}

Graph makeSubdividedComplete(int n, int subdivisions) {
    int next = n;
    Graph g(n);
    for (int u = 0; u < n; ++u) {
        for (int v = u + 1; v < n; ++v) {
            int current = u;
            for (int i = 0; i < subdivisions; ++i) {
                const int middle = next++;
                g.addVertex();
                g.addEdge(current, middle);
                current = middle;
            }
            g.addEdge(current, v);
        }
    }
    return g;
}

Graph makeSubdividedCompleteBipartite(int left, int right, int subdivisions) {
    int next = left + right;
    Graph g(left + right);
    for (int u = 0; u < left; ++u) {
        for (int v = 0; v < right; ++v) {
            int current = u;
            for (int i = 0; i < subdivisions; ++i) {
                const int middle = next++;
                g.addVertex();
                g.addEdge(current, middle);
                current = middle;
            }
            g.addEdge(current, left + v);
        }
    }
    return g;
}

// ---------------------------------------------------------------------------
// 校验辅助
// ---------------------------------------------------------------------------

/// @brief 校验 MST/MSF：无环、极大、边数与连通性一致。
void checkForest(const Graph& g, const MSTResult& result) {
    DSU dsu(g.vertexCount());
    std::vector<char> used(static_cast<std::size_t>(g.edgeCount()), 0);
    for (int edgeId : result.edgeIds) {
        CHECK(edgeId >= 0 && edgeId < g.edgeCount());
        CHECK_EQ(used[static_cast<std::size_t>(edgeId)], 0);
        used[static_cast<std::size_t>(edgeId)] = 1;
        const Edge& edge = g.edge(edgeId);
        CHECK(edge.u != edge.v);
        CHECK(dsu.unite(edge.u, edge.v));
    }
    for (const Edge& edge : g.edges()) {
        CHECK(dsu.same(edge.u, edge.v));
    }
    CHECK_EQ(result.connected, dsu.componentCount() == 1);
}

/// @brief 校验邮递员路线：闭合、连续、覆盖每条原边、总权与复制记录一致。
void checkPostmanTour(const Graph& g, const ChinesePostmanResult& result) {
    CHECK(result.ok);
    CHECK(!result.route.empty());
    CHECK_EQ(result.route.size(), result.routeEdgeIds.size() + 1);
    CHECK_EQ(result.route.front(), result.route.back());

    const int m = g.edgeCount();
    std::vector<int> traversals(static_cast<std::size_t>(m), 0);
    Weight routeSum = 0;
    for (std::size_t i = 0; i < result.routeEdgeIds.size(); ++i) {
        const int edgeId = result.routeEdgeIds[i];
        CHECK(edgeId >= 0 && edgeId < m);
        const Edge& edge = g.edge(edgeId);
        const int from = result.route[i];
        const int to = result.route[i + 1];
        CHECK((edge.u == from && edge.v == to) || (edge.u == to && edge.v == from));
        ++traversals[static_cast<std::size_t>(edgeId)];
        routeSum += edge.w;
    }
    CHECK_EQ(routeSum, result.totalCost);
    CHECK_EQ(result.routeEdgeIds.size(), static_cast<std::size_t>(m) + result.duplicatedEdgeIds.size());

    std::vector<int> duplicated(static_cast<std::size_t>(m), 0);
    for (int edgeId : result.duplicatedEdgeIds) {
        CHECK(edgeId >= 0 && edgeId < m);
        ++duplicated[static_cast<std::size_t>(edgeId)];
    }
    for (int edgeId = 0; edgeId < m; ++edgeId) {
        CHECK(traversals[static_cast<std::size_t>(edgeId)] >= 1);
        CHECK_EQ(traversals[static_cast<std::size_t>(edgeId)] - 1, duplicated[static_cast<std::size_t>(edgeId)]);
    }
}

void checkEdgeColoring(const Graph& g, const EdgeColoringResult& result) {
    const int m = g.edgeCount();
    const int n = g.vertexCount();
    CHECK_EQ(static_cast<int>(result.color.size()), m);
    if (m == 0) {
        CHECK_EQ(result.colorCount, 0);
        return;
    }
    CHECK(result.colorCount >= 1);

    std::vector<int> endpointColor(static_cast<std::size_t>(n), 0);
    std::vector<char> seenVertex(static_cast<std::size_t>(n), 0);
    for (int edgeId = 0; edgeId < m; ++edgeId) {
        const int color = result.color[static_cast<std::size_t>(edgeId)];
        CHECK(color >= 1 && color <= result.colorCount);
        const Edge& edge = g.edge(edgeId);
        for (int endpoint : {edge.u, edge.v}) {
            const std::size_t index = static_cast<std::size_t>(endpoint);
            if (seenVertex[index] != 0) {
                CHECK(endpointColor[index] != color);
            }
            seenVertex[index] = 1;
            endpointColor[index] = color;
        }
    }
}

void checkVertexColoring(const Graph& g, const VertexColoringResult& result) {
    const int n = g.vertexCount();
    CHECK_EQ(static_cast<int>(result.color.size()), n);
    if (n == 0) {
        CHECK_EQ(result.colorCount, 0);
        return;
    }
    CHECK(result.colorCount >= 1);
    for (int v = 0; v < n; ++v) {
        const int color = result.color[static_cast<std::size_t>(v)];
        CHECK(color >= 1 && color <= result.colorCount);
    }
    for (const Edge& edge : g.edges()) {
        CHECK(edge.u != edge.v);
        CHECK(result.color[static_cast<std::size_t>(edge.u)] !=
              result.color[static_cast<std::size_t>(edge.v)]);
    }
}

bool isVertexCover(const Graph& g, const std::vector<int>& cover) {
    std::vector<char> inCover(static_cast<std::size_t>(g.vertexCount()), 0);
    for (int v : cover) {
        if (v < 0 || v >= g.vertexCount() || inCover[static_cast<std::size_t>(v)] != 0) {
            return false;
        }
        inCover[static_cast<std::size_t>(v)] = 1;
    }
    for (const Edge& edge : g.edges()) {
        if (inCover[static_cast<std::size_t>(edge.u)] == 0 &&
            inCover[static_cast<std::size_t>(edge.v)] == 0) {
            return false;
        }
    }
    return true;
}

bool isIndependentSet(const Graph& g, const std::vector<int>& set) {
    std::vector<char> inSet(static_cast<std::size_t>(g.vertexCount()), 0);
    for (int v : set) {
        if (v < 0 || v >= g.vertexCount() || inSet[static_cast<std::size_t>(v)] != 0) {
            return false;
        }
        inSet[static_cast<std::size_t>(v)] = 1;
    }
    for (const Edge& edge : g.edges()) {
        if ((edge.u == edge.v && inSet[static_cast<std::size_t>(edge.u)] != 0) ||
            (edge.u != edge.v && inSet[static_cast<std::size_t>(edge.u)] != 0 &&
             inSet[static_cast<std::size_t>(edge.v)] != 0)) {
            return false;
        }
    }
    return true;
}

bool isDominatingSet(const Graph& g, const std::vector<int>& set) {
    std::vector<char> dominated(static_cast<std::size_t>(g.vertexCount()), 0);
    for (int v : set) {
        if (v < 0 || v >= g.vertexCount()) {
            return false;
        }
        dominated[static_cast<std::size_t>(v)] = 1;
    }
    for (const Edge& edge : g.edges()) {
        if (dominated[static_cast<std::size_t>(edge.u)] != 0) {
            dominated[static_cast<std::size_t>(edge.v)] = 1;
        }
        if (dominated[static_cast<std::size_t>(edge.v)] != 0) {
            dominated[static_cast<std::size_t>(edge.u)] = 1;
        }
    }
    return std::all_of(dominated.begin(), dominated.end(), [](char value) { return value != 0; });
}

void checkMatching(const Graph& g, const MatchingResult& result) {
    CHECK_EQ(static_cast<int>(result.match.size()), g.vertexCount());
    CHECK_EQ(result.size, static_cast<int>(result.edgeIds.size()));
    std::vector<char> usedEdge(static_cast<std::size_t>(g.edgeCount()), 0);
    std::vector<char> usedVertex(static_cast<std::size_t>(g.vertexCount()), 0);
    int pairs = 0;
    for (int edgeId : result.edgeIds) {
        CHECK(edgeId >= 0 && edgeId < g.edgeCount());
        CHECK_EQ(usedEdge[static_cast<std::size_t>(edgeId)], 0);
        usedEdge[static_cast<std::size_t>(edgeId)] = 1;
        const Edge& edge = g.edge(edgeId);
        CHECK(edge.u != edge.v);
        CHECK_EQ(usedVertex[static_cast<std::size_t>(edge.u)], 0);
        CHECK_EQ(usedVertex[static_cast<std::size_t>(edge.v)], 0);
        usedVertex[static_cast<std::size_t>(edge.u)] = 1;
        usedVertex[static_cast<std::size_t>(edge.v)] = 1;
        CHECK_EQ(result.match[static_cast<std::size_t>(edge.u)], edge.v);
        CHECK_EQ(result.match[static_cast<std::size_t>(edge.v)], edge.u);
        ++pairs;
    }
    CHECK_EQ(pairs, result.size);
    for (int v = 0; v < g.vertexCount(); ++v) {
        const int paired = result.match[static_cast<std::size_t>(v)];
        if (paired < 0) {
            CHECK_EQ(usedVertex[static_cast<std::size_t>(v)], 0);
        } else {
            CHECK(paired >= 0 && paired < g.vertexCount());
            CHECK_EQ(result.match[static_cast<std::size_t>(paired)], v);
            CHECK_EQ(usedVertex[static_cast<std::size_t>(v)], 1);
        }
    }
}

void checkFlow(const Digraph& g, int s, int t, const graphlib::FlowResult& result) {
    const int n = g.vertexCount();
    CHECK_EQ(result.flow.size(), static_cast<std::size_t>(g.arcCount()));
    std::vector<Weight> balance(static_cast<std::size_t>(n), 0);
    for (int arcId = 0; arcId < g.arcCount(); ++arcId) {
        const graphlib::Arc& arc = g.arc(arcId);
        const Weight flow = result.flow[static_cast<std::size_t>(arcId)];
        CHECK(flow >= 0);
        CHECK(flow <= arc.w);
        if (arc.from == arc.to) {
            CHECK_EQ(flow, 0);
        }
        balance[static_cast<std::size_t>(arc.from)] -= flow;
        balance[static_cast<std::size_t>(arc.to)] += flow;
    }
    for (int v = 0; v < n; ++v) {
        if (v == s) {
            CHECK_EQ(balance[static_cast<std::size_t>(v)], -result.value);
        } else if (v == t) {
            CHECK_EQ(balance[static_cast<std::size_t>(v)], result.value);
        } else {
            CHECK_EQ(balance[static_cast<std::size_t>(v)], 0);
        }
    }
}

/// @brief 检查 SCC 划分合法，且缩点图无环。
void checkSccPartition(const Digraph& g, const SCCResult& result) {
    const int n = g.vertexCount();
    CHECK_EQ(static_cast<int>(result.component.size()), n);
    CHECK_EQ(static_cast<int>(result.components.size()), result.componentCount);

    std::vector<int> seen(static_cast<std::size_t>(n), 0);
    for (int c = 0; c < result.componentCount; ++c) {
        CHECK(!result.components[static_cast<std::size_t>(c)].empty());
        for (int v : result.components[static_cast<std::size_t>(c)]) {
            CHECK(v >= 0 && v < n);
            CHECK_EQ(result.component[static_cast<std::size_t>(v)], c);
            ++seen[static_cast<std::size_t>(v)];
        }
    }
    for (int v = 0; v < n; ++v) {
        CHECK_EQ(seen[static_cast<std::size_t>(v)], 1);
    }

    std::vector<std::vector<int>> condensed(static_cast<std::size_t>(result.componentCount));
    std::vector<int> indegree(static_cast<std::size_t>(result.componentCount), 0);
    for (const graphlib::Arc& arc : g.arcs()) {
        const int from = result.component[static_cast<std::size_t>(arc.from)];
        const int to = result.component[static_cast<std::size_t>(arc.to)];
        if (from == to) {
            continue;
        }
        condensed[static_cast<std::size_t>(from)].push_back(to);
        ++indegree[static_cast<std::size_t>(to)];
    }

    std::queue<int> ready;
    for (int c = 0; c < result.componentCount; ++c) {
        if (indegree[static_cast<std::size_t>(c)] == 0) {
            ready.push(c);
        }
    }
    int processed = 0;
    while (!ready.empty()) {
        const int c = ready.front();
        ready.pop();
        ++processed;
        for (int next : condensed[static_cast<std::size_t>(c)]) {
            if (--indegree[static_cast<std::size_t>(next)] == 0) {
                ready.push(next);
            }
        }
    }
    CHECK_EQ(processed, result.componentCount);
}

}  // namespace

// ---------------------------------------------------------------------------
// 遍历 / 连通性
// ---------------------------------------------------------------------------

TEST(Stress_Traversal_Grid150_AllTraversalsAgree) {
    const int rows = 150;
    const int cols = 150;
    const Graph g = makeGrid(rows, cols);

    const BreadthFirstSearch bfs;
    const graphlib::BFSResult bfsResult = bfs.solve(g, 0);
    CHECK_EQ(static_cast<int>(bfsResult.order.size()), g.vertexCount());
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            CHECK_EQ(bfsResult.dist[static_cast<std::size_t>(r * cols + c)], r + c);
        }
    }

    const DepthFirstSearch dfs;
    const graphlib::DFSResult dfsResult = dfs.solve(g, 0);
    CHECK_EQ(static_cast<int>(dfsResult.order.size()), g.vertexCount());
    for (int v = 0; v < g.vertexCount(); ++v) {
        CHECK(dfsResult.dfn[static_cast<std::size_t>(v)] >= 1);
    }

    CHECK(BipartiteChecker{}.solve(g).isBipartite);

    const graphlib::CutVerticesResult cuts = CutVertices{}.solve(g);
    CHECK(cuts.cutVertices.empty());

    const graphlib::BridgesResult bridges = Bridges{}.solve(g);
    CHECK(bridges.edgeIds.empty());

    const BiconnectedComponentsResult blocks = BiconnectedComponents{}.solve(g);
    CHECK_EQ(static_cast<int>(blocks.components.size()), 1);
    CHECK_EQ(static_cast<int>(blocks.components[0].edgeIds.size()), g.edgeCount());
    CHECK_EQ(static_cast<int>(blocks.components[0].vertices.size()), g.vertexCount());
}

// ---------------------------------------------------------------------------
// 有向：SCC 与强连通定向
// ---------------------------------------------------------------------------

TEST(Stress_Directed_Scc20000AndOrientation5000) {
    std::mt19937 rng(kSeed);

    // 10 个簇，每簇一个随机环保证强连通，再加簇内随机弧与少量簇间弧。
    const int clusters = 10;
    const int clusterSize = 2000;
    const int n = clusters * clusterSize;
    Digraph g(n);
    for (int c = 0; c < clusters; ++c) {
        const int base = c * clusterSize;
        for (int i = 0; i < clusterSize; ++i) {
            g.addArc(base + i, base + (i + 1) % clusterSize, 1);
        }
        for (int i = 0; i < 2000; ++i) {
            g.addArc(base + static_cast<int>(rng() % clusterSize),
                     base + static_cast<int>(rng() % clusterSize), 1);
        }
    }
    for (int i = 0; i < 1000; ++i) {
        g.addArc(static_cast<int>(rng() % n), static_cast<int>(rng() % n), 1);
    }

    const SCCResult scc = TarjanSCC{}.solve(g);
    checkSccPartition(g, scc);
    // 每个簇本身强连通，簇间弧只会把分量合并，因此分量数在 1..clusters 之间。
    CHECK(scc.componentCount >= 1);
    CHECK(scc.componentCount <= clusters);

    // 随机抽取源点，验证“可达 <=> 同一分量”。
    const TarjanSCC tarjan;
    (void)tarjan;
    for (int trial = 0; trial < 10; ++trial) {
        const int source = static_cast<int>(rng() % n);
        std::vector<char> reachable(static_cast<std::size_t>(n), 0);
        std::queue<int> queue;
        reachable[static_cast<std::size_t>(source)] = 1;
        queue.push(source);
        while (!queue.empty()) {
            const int u = queue.front();
            queue.pop();
            for (const graphlib::ArcRef& arc : g.outArcs(u)) {
                if (reachable[static_cast<std::size_t>(arc.to)] == 0) {
                    reachable[static_cast<std::size_t>(arc.to)] = 1;
                    queue.push(arc.to);
                }
            }
        }
        for (int v = 0; v < n; ++v) {
            const bool sameComponent = scc.component[static_cast<std::size_t>(v)] ==
                                        scc.component[static_cast<std::size_t>(source)];
            CHECK_EQ(reachable[static_cast<std::size_t>(v)] != 0, sameComponent);
        }
    }

    // 大环 + 随机弦：无桥连通图，定向后必须强连通。
    const int cycleSize = 5000;
    Graph bridgeless = makeCycle(cycleSize);
    for (int i = 0; i < 2000; ++i) {
        const int u = static_cast<int>(rng() % cycleSize);
        const int v = static_cast<int>(rng() % cycleSize);
        if (u != v) {
            bridgeless.addEdge(u, v);
        }
    }
    const Digraph oriented = StrongOrientation{}.solve(bridgeless);
    CHECK_EQ(oriented.vertexCount(), bridgeless.vertexCount());
    CHECK_EQ(oriented.arcCount(), bridgeless.edgeCount());
    CHECK_EQ(TarjanSCC{}.solve(oriented).componentCount, 1);
}

// ---------------------------------------------------------------------------
// 最小生成树
// ---------------------------------------------------------------------------

TEST(Stress_MST_RandomSparse50000) {
    std::mt19937 rng(kSeed);
    const int n = 50000;
    Graph g(n);
    for (int i = 0; i + 1 < n; ++i) {
        g.addEdge(i, i + 1, static_cast<Weight>(rng() % 1000000));
    }
    for (int i = 0; i < 50000; ++i) {
        const int u = static_cast<int>(rng() % n);
        const int v = static_cast<int>(rng() % n);
        g.addEdge(u, v, static_cast<Weight>(rng() % 1000000));
    }

    const MSTResult prim = PrimMST{}.solve(g);
    const MSTResult kruskal = KruskalMST{}.solve(g);
    CHECK_EQ(prim.totalWeight, kruskal.totalWeight);
    CHECK(prim.connected);
    CHECK_EQ(static_cast<int>(prim.edgeIds.size()), n - 1);
    checkForest(g, prim);
    checkForest(g, kruskal);
}

// ---------------------------------------------------------------------------
// 最短路
// ---------------------------------------------------------------------------

TEST(Stress_ShortestPath_GridDagAndBellmanFord) {
    std::mt19937 rng(kSeed);

    // 200x200 单位权网格：Dijkstra = BFS = 曼哈顿距离。
    const int rows = 200;
    const int cols = 200;
    const Graph grid = makeGrid(rows, cols);
    const ShortestPathResult dijkstra = Dijkstra{}.solve(grid, 0);
    const graphlib::BFSResult bfs = BreadthFirstSearch{}.solve(grid, 0);
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            const std::size_t index = static_cast<std::size_t>(r * cols + c);
            CHECK_EQ(dijkstra.dist[index], r + c);
            CHECK_EQ(bfs.dist[index], r + c);
        }
    }

    // 分层 DAG：DAG-SP 与 Dijkstra 一致。
    const int layers = 100;
    const int width = 100;
    Digraph dag(layers * width);
    for (int layer = 0; layer + 1 < layers; ++layer) {
        for (int i = 0; i < width; ++i) {
            const int u = layer * width + i;
            for (int k = 0; k < 3; ++k) {
                const int v = (layer + 1) * width + static_cast<int>(rng() % width);
                dag.addArc(u, v, static_cast<Weight>(rng() % 1000));
            }
        }
    }
    const ShortestPathResult dagResult = DagShortestPath{}.solve(dag, 0);
    const ShortestPathResult dagDijkstra = Dijkstra{}.solve(dag, 0);
    CHECK_EQ(dagResult.dist.size(), dagDijkstra.dist.size());
    for (std::size_t i = 0; i < dagResult.dist.size(); ++i) {
        CHECK_EQ(dagResult.dist[i], dagDijkstra.dist[i]);
    }

    // Bellman–Ford 在中等规模非负图上与 Dijkstra 一致。
    const int bfVertices = 2000;
    Graph bfGraph(bfVertices);
    for (int i = 0; i + 1 < bfVertices; ++i) {
        bfGraph.addEdge(i, i + 1, static_cast<Weight>(rng() % 1000));
    }
    for (int i = 0; i < 4000; ++i) {
        bfGraph.addEdge(static_cast<int>(rng() % bfVertices),
                        static_cast<int>(rng() % bfVertices),
                        static_cast<Weight>(rng() % 1000));
    }
    const ShortestPathResult bf = BellmanFord{}.solve(bfGraph, 0);
    const ShortestPathResult bfDijkstra = Dijkstra{}.solve(bfGraph, 0);
    CHECK_EQ(bf.hasNegativeCycle, false);
    for (std::size_t i = 0; i < bf.dist.size(); ++i) {
        CHECK_EQ(bf.dist[i], bfDijkstra.dist[i]);
    }
}

// ---------------------------------------------------------------------------
// 全源最短路
// ---------------------------------------------------------------------------

TEST(Stress_APSP_Medium300) {
    std::mt19937 rng(kSeed);
    const int n = 300;
    Graph g(n);
    for (int i = 0; i < 2000; ++i) {
        g.addEdge(static_cast<int>(rng() % n), static_cast<int>(rng() % n),
                  static_cast<Weight>(rng() % 1000));
    }

    const graphlib::APSPResult floyd = FloydWarshall{}.solve(g);
    const graphlib::APSPResult johnson = JohnsonAPSP{}.solve(g);
    CHECK_EQ(floyd.hasNegativeCycle, false);
    CHECK_EQ(johnson.hasNegativeCycle, false);

    const Dijkstra dijkstra;
    for (int source = 0; source < n; ++source) {
        const ShortestPathResult single = dijkstra.solve(g, source);
        for (int target = 0; target < n; ++target) {
            CHECK_EQ(floyd.dist[static_cast<std::size_t>(source)][static_cast<std::size_t>(target)],
                     single.dist[static_cast<std::size_t>(target)]);
            CHECK_EQ(johnson.dist[static_cast<std::size_t>(source)][static_cast<std::size_t>(target)],
                     single.dist[static_cast<std::size_t>(target)]);
        }
    }

    // 有向随机图：传递闭包与逐源 BFS 对拍。
    const int dn = 300;
    Digraph directed(dn);
    for (int i = 0; i < 1500; ++i) {
        directed.addArc(static_cast<int>(rng() % dn), static_cast<int>(rng() % dn), 1);
    }
    const graphlib::TransitiveClosureResult closure = TransitiveClosure{}.solve(directed);
    for (int source = 0; source < dn; ++source) {
        std::vector<char> reachable(static_cast<std::size_t>(dn), 0);
        std::queue<int> queue;
        reachable[static_cast<std::size_t>(source)] = 1;
        queue.push(source);
        while (!queue.empty()) {
            const int u = queue.front();
            queue.pop();
            for (const graphlib::ArcRef& arc : directed.outArcs(u)) {
                if (reachable[static_cast<std::size_t>(arc.to)] == 0) {
                    reachable[static_cast<std::size_t>(arc.to)] = 1;
                    queue.push(arc.to);
                }
            }
        }
        for (int target = 0; target < dn; ++target) {
            CHECK_EQ(closure.reachable[static_cast<std::size_t>(source)][static_cast<std::size_t>(target)] != 0,
                     reachable[static_cast<std::size_t>(target)] != 0);
        }
    }
}

// ---------------------------------------------------------------------------
// 最大流
// ---------------------------------------------------------------------------

TEST(Stress_MaxFlow_LayeredAndDenseUnit) {
    std::mt19937 rng(kSeed);

    // 分层网络：s -> 6 层 x 30 点 -> t。
    const int layers = 6;
    const int width = 30;
    const int total = layers * width + 2;
    const int sink = total - 1;
    Digraph layered(total);
    const auto node = [width](int layer, int index) { return 1 + layer * width + index; };
    for (int i = 0; i < width; ++i) {
        layered.addArc(0, node(0, i), 2 + static_cast<Weight>(rng() % 3));
    }
    for (int layer = 0; layer + 1 < layers; ++layer) {
        for (int i = 0; i < width; ++i) {
            for (int k = 0; k < 2; ++k) {
                layered.addArc(node(layer, i), node(layer + 1, static_cast<int>(rng() % width)),
                               1 + static_cast<Weight>(rng() % 4));
            }
        }
    }
    for (int i = 0; i < width; ++i) {
        layered.addArc(node(layers - 1, i), sink, 2 + static_cast<Weight>(rng() % 3));
    }

    const graphlib::FlowResult ff = FordFulkerson{}.solve(layered, 0, sink);
    const graphlib::FlowResult dinic = DinicMaxFlow{}.solve(layered, 0, sink);
    CHECK_EQ(ff.value, dinic.value);
    checkFlow(layered, 0, sink, ff);
    checkFlow(layered, 0, sink, dinic);

    // 200 点、4000 单位容量弧：FF 与 Dinic 结果一致。
    const int dn = 200;
    Digraph dense(dn);
    for (int i = 0; i < 4000; ++i) {
        const int u = static_cast<int>(rng() % dn);
        int v = static_cast<int>(rng() % dn);
        if (u == v) {
            v = (v + 1) % dn;
        }
        dense.addArc(u, v, 1);
    }
    const graphlib::FlowResult denseFf = FordFulkerson{}.solve(dense, 0, dn - 1);
    const graphlib::FlowResult denseDinic = DinicMaxFlow{}.solve(dense, 0, dn - 1);
    CHECK_EQ(denseFf.value, denseDinic.value);
    checkFlow(dense, 0, dn - 1, denseFf);
    checkFlow(dense, 0, dn - 1, denseDinic);
}

// ---------------------------------------------------------------------------
// 中国邮递员
// ---------------------------------------------------------------------------

TEST(Stress_ChinesePostman_DoubledPath20000) {
    std::mt19937 rng(kSeed);
    const int n = 20000;
    Weight expected = 0;
    Graph weighted(n);
    for (int i = 0; i + 1 < n; ++i) {
        const Weight weight = 1 + static_cast<Weight>(rng() % 1000);
        weighted.addEdge(i, i + 1, weight);
        expected += weight;
        weighted.addEdge(i, i + 1, weight);
        expected += weight;
    }

    const ChinesePostmanResult result = ChinesePostman{}.solve(weighted);
    checkPostmanTour(weighted, result);
    CHECK_EQ(result.totalCost, expected);
    CHECK(result.duplicatedEdgeIds.empty());
    CHECK_EQ(result.routeEdgeIds.size(), static_cast<std::size_t>(2 * (n - 1)));
}

TEST(Stress_ChinesePostman_Path5001_TwoOdd) {
    std::mt19937 rng(kSeed);
    const int n = 5001;
    Graph g(n);
    Weight sum = 0;
    for (int i = 0; i + 1 < n; ++i) {
        const Weight weight = 1 + static_cast<Weight>(rng() % 1000);
        g.addEdge(i, i + 1, weight);
        sum += weight;
    }

    const ChinesePostmanResult result = ChinesePostman{}.solve(g);
    checkPostmanTour(g, result);
    CHECK_EQ(result.totalCost, 2 * sum);
    CHECK_EQ(result.duplicatedEdgeIds.size(), static_cast<std::size_t>(n - 1));
}

TEST(Stress_ChinesePostman_Star200_Blossom) {
    std::mt19937 rng(kSeed);
    const int leaves = 200;
    Graph g(leaves + 1);
    Weight sum = 0;
    for (int i = 1; i <= leaves; ++i) {
        const Weight weight = 1 + static_cast<Weight>(rng() % 1000);
        g.addEdge(0, i, weight);
        sum += weight;
    }

    // 200 个奇度叶子，Auto 策略会走到加权带花树（k > 20）。
    const ChinesePostmanResult result = ChinesePostman{}.solve(g);
    checkPostmanTour(g, result);
    CHECK_EQ(result.totalCost, 2 * sum);
    CHECK_EQ(result.duplicatedEdgeIds.size(), static_cast<std::size_t>(leaves));
}

// ---------------------------------------------------------------------------
// 平面性判定
// ---------------------------------------------------------------------------

TEST(Stress_Planarity_LargeGridsAndSubdivisions) {
    std::mt19937 rng(kSeed);

    CHECK(DMPPlanarityTester{}.solve(makeGrid(60, 60)).isPlanar);

    // 50x50 网格的随机子图仍是平面图。
    const int rows = 50;
    const int cols = 50;
    Graph subgraph(rows * cols);
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            const int v = r * cols + c;
            if (c + 1 < cols && rng() % 100 < 70) {
                subgraph.addEdge(v, v + 1);
            }
            if (r + 1 < rows && rng() % 100 < 70) {
                subgraph.addEdge(v, v + cols);
            }
        }
    }
    CHECK(DMPPlanarityTester{}.solve(subgraph).isPlanar);

    CHECK(!DMPPlanarityTester{}.solve(makeSubdividedComplete(5, 40)).isPlanar);
    CHECK(!DMPPlanarityTester{}.solve(makeSubdividedCompleteBipartite(3, 3, 40)).isPlanar);
}

// ---------------------------------------------------------------------------
// 边染色 / 点染色
// ---------------------------------------------------------------------------

TEST(Stress_EdgeColoring_LargeBipartite) {
    const int side = 80;
    const Graph complete = makeCompleteBipartite(side, side);
    const EdgeColoringResult completeResult = DCEC{}.solve(complete);
    checkEdgeColoring(complete, completeResult);
    CHECK_EQ(completeResult.colorCount, side);

    const Graph grid = makeGrid(80, 80);
    const EdgeColoringResult gridResult = DCEC{}.solve(grid);
    checkEdgeColoring(grid, gridResult);
    CHECK_EQ(gridResult.colorCount, 4);
}

TEST(Stress_EdgeColoring_MishraGriesRandomSimple) {
    std::mt19937 rng(kSeed);
    const int n = 1000;
    Graph g(n);
    std::set<std::pair<int, int>> seen;
    for (int i = 0; i < 4000; ++i) {
        int u = static_cast<int>(rng() % n);
        int v = static_cast<int>(rng() % n);
        if (u == v) {
            continue;
        }
        if (u > v) {
            std::swap(u, v);
        }
        if (!seen.insert({u, v}).second) {
            continue;
        }
        g.addEdge(u, v);
    }

    int delta = 0;
    for (int v = 0; v < n; ++v) {
        delta = std::max(delta, g.degree(v));
    }
    const EdgeColoringResult result = MishraGriesEdgeColoring{}.solve(g);
    checkEdgeColoring(g, result);
    CHECK(result.colorCount <= delta + 1);
}

TEST(Stress_VertexColoring_Greedy2000) {
    std::mt19937 rng(kSeed);
    const int n = 2000;
    Graph g(n);
    for (int i = 0; i < 8000; ++i) {
        const int u = static_cast<int>(rng() % n);
        const int v = static_cast<int>(rng() % n);
        if (u != v) {
            g.addEdge(u, v);
        }
    }
    int delta = 0;
    for (int v = 0; v < n; ++v) {
        delta = std::max(delta, g.degree(v));
    }
    const VertexColoringResult result = GreedyVertexColoring{}.solve(g);
    checkVertexColoring(g, result);
    CHECK(result.colorCount <= delta + 1);
}

// ---------------------------------------------------------------------------
// 覆盖近似
// ---------------------------------------------------------------------------

TEST(Stress_Covering_LargePathStarAndRandom) {
    // n = 50000 路径：点覆盖 O(n+m)。
    const int pathVertices = 50000;
    const Graph path = makePath(pathVertices);
    const std::vector<int> cover = VertexCoverApprox{}.solve(path);
    CHECK(isVertexCover(path, cover));
    CHECK(static_cast<int>(cover.size()) <= 2 * (pathVertices / 2));

    // 独立集 / 支配集是 O(n^2 + m)，用 n = 3000 规模。
    const Graph mediumPath = makePath(3000);
    CHECK(isIndependentSet(mediumPath, IndependentSetApprox{}.solve(mediumPath)));
    CHECK(isDominatingSet(mediumPath, DominatingSetApprox{}.solve(mediumPath)));

    const Graph star = makeStar(5000);
    const std::vector<int> starCover = VertexCoverApprox{}.solve(star);
    CHECK(isVertexCover(star, starCover));
    // 2-近似取极大匹配两端点：星图第一条边给出中心 + 一个叶子。
    CHECK(starCover.size() <= 2);
    CHECK(isIndependentSet(star, IndependentSetApprox{}.solve(star)));
    CHECK(isDominatingSet(star, DominatingSetApprox{}.solve(star)));

    std::mt19937 rng(kSeed);
    const int n = 3000;
    Graph random(n);
    for (int i = 0; i < 10000; ++i) {
        const int u = static_cast<int>(rng() % n);
        const int v = static_cast<int>(rng() % n);
        if (u != v) {
            random.addEdge(u, v);
        }
    }
    CHECK(isVertexCover(random, VertexCoverApprox{}.solve(random)));
    CHECK(isIndependentSet(random, IndependentSetApprox{}.solve(random)));
    CHECK(isDominatingSet(random, DominatingSetApprox{}.solve(random)));
}

// ---------------------------------------------------------------------------
// 匹配
// ---------------------------------------------------------------------------

TEST(Stress_Matching_BlossomHopcroftKarpAndEdgeCover) {
    std::mt19937 rng(kSeed);

    // 一般图：n = 300，m = 1200，最小度 >= 2（环 + 随机边）。
    const int n = 300;
    Graph general = makeCycle(n);
    for (int i = 0; i < 900; ++i) {
        const int u = static_cast<int>(rng() % n);
        const int v = static_cast<int>(rng() % n);
        if (u != v) {
            general.addEdge(u, v);
        }
    }
    const BlossomMatcher blossom;
    const MatchingResult generalMatching = blossom.solve(general);
    checkMatching(general, generalMatching);

    const std::vector<int> cover = MinimumEdgeCover{}.solve(general);
    CHECK_EQ(static_cast<int>(cover.size()), n - generalMatching.size);
    std::vector<char> covered(static_cast<std::size_t>(n), 0);
    for (int edgeId : cover) {
        const Edge& edge = general.edge(edgeId);
        covered[static_cast<std::size_t>(edge.u)] = 1;
        covered[static_cast<std::size_t>(edge.v)] = 1;
    }
    CHECK(std::all_of(covered.begin(), covered.end(), [](char value) { return value != 0; }));

    // 二分图：200 + 200 点、3000 条边，匈牙利与 HK 大小一致。
    const int side = 200;
    Graph bipartite(2 * side);
    for (int i = 0; i < 3000; ++i) {
        bipartite.addEdge(static_cast<int>(rng() % side), side + static_cast<int>(rng() % side));
    }
    const MatchingResult hungarian = HungarianMatcher{}.solve(bipartite);
    const MatchingResult hopcroftKarp = HopcroftKarpMatcher{}.solve(bipartite);
    checkMatching(bipartite, hungarian);
    checkMatching(bipartite, hopcroftKarp);
    CHECK_EQ(hungarian.size, hopcroftKarp.size);
}

// ---------------------------------------------------------------------------
// 欧拉
// ---------------------------------------------------------------------------

TEST(Stress_Euler_HierholzerAndPartition20000) {
    const int n = 20000;
    Graph doubled(n);
    for (int i = 0; i + 1 < n; ++i) {
        doubled.addEdge(i, i + 1, 1);
        doubled.addEdge(i, i + 1, 1);
    }

    const graphlib::EulerResult circuit = HierholzerEulerTrail{}.solve(doubled);
    CHECK(circuit.exists);
    CHECK_EQ(circuit.edgeIds.size(), static_cast<std::size_t>(doubled.edgeCount()));
    std::vector<char> used(static_cast<std::size_t>(doubled.edgeCount()), 0);
    for (int edgeId : circuit.edgeIds) {
        CHECK_EQ(used[static_cast<std::size_t>(edgeId)], 0);
        used[static_cast<std::size_t>(edgeId)] = 1;
    }

    const EulerPartitionResult partition = EulerPartition{}.solve(doubled);
    std::vector<int> occurrences(static_cast<std::size_t>(doubled.edgeCount()), 0);
    for (const graphlib::EulerTrailSegment& trail : partition.trails) {
        CHECK_EQ(trail.vertices.size(), trail.edgeIds.size() + 1);
        for (std::size_t i = 0; i < trail.edgeIds.size(); ++i) {
            const int edgeId = trail.edgeIds[i];
            CHECK(edgeId >= 0 && edgeId < doubled.edgeCount());
            const Edge& edge = doubled.edge(edgeId);
            const int from = trail.vertices[i];
            const int to = trail.vertices[i + 1];
            CHECK((edge.u == from && edge.v == to) || (edge.u == to && edge.v == from));
            ++occurrences[static_cast<std::size_t>(edgeId)];
        }
    }
    for (int edgeId = 0; edgeId < doubled.edgeCount(); ++edgeId) {
        CHECK_EQ(occurrences[static_cast<std::size_t>(edgeId)], 1);
    }
}
