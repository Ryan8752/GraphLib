#include "graphlib/core/digraph.hpp"
#include "graphlib/core/graph.hpp"
#include "graphlib/shortest_path/bellman_ford.hpp"
#include "graphlib/shortest_path/dag_shortest_path.hpp"
#include "graphlib/shortest_path/dijkstra.hpp"
#include "graphlib/shortest_path/topological_sort.hpp"
#include "test_framework.hpp"

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <random>
#include <stdexcept>
#include <vector>

using graphlib::Arc;
using graphlib::BellmanFord;
using graphlib::DagShortestPath;
using graphlib::Digraph;
using graphlib::Dijkstra;
using graphlib::Edge;
using graphlib::Graph;
using graphlib::INF;
using graphlib::ShortestPathResult;
using graphlib::TopologicalSort;
using graphlib::TopologicalSortResult;
using graphlib::Weight;

TEST_GROUP("shortest_path")

namespace {

constexpr unsigned kSeed = 20261213u;

Graph makeUndirectedPath(const std::vector<Weight>& weights) {
    Graph g(static_cast<int>(weights.size()) + 1);
    for (std::size_t i = 0; i < weights.size(); ++i) {
        g.addEdge(static_cast<int>(i), static_cast<int>(i) + 1, weights[i]);
    }
    return g;
}

Digraph makeDirectedPath(const std::vector<Weight>& weights) {
    Digraph g(static_cast<int>(weights.size()) + 1);
    for (std::size_t i = 0; i < weights.size(); ++i) {
        g.addArc(static_cast<int>(i), static_cast<int>(i) + 1, weights[i]);
    }
    return g;
}

void checkDistances(const ShortestPathResult& result, const std::vector<Weight>& expected) {
    CHECK_EQ(result.dist.size(), expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i) {
        CHECK_EQ(result.dist[i], expected[i]);
    }
}

void checkUndirectedParents(const Graph& g, int source, const ShortestPathResult& result) {
    CHECK_EQ(result.parentEdge.size(), static_cast<std::size_t>(g.vertexCount()));
    for (int v = 0; v < g.vertexCount(); ++v) {
        if (v == source) {
            CHECK_EQ(result.parentEdge[static_cast<std::size_t>(v)], -1);
            continue;
        }
        if (result.dist[static_cast<std::size_t>(v)] == INF) {
            CHECK_EQ(result.parentEdge[static_cast<std::size_t>(v)], -1);
            continue;
        }
        const int edgeId = result.parentEdge[static_cast<std::size_t>(v)];
        CHECK(edgeId >= 0 && edgeId < g.edgeCount());
        const Edge& edge = g.edge(edgeId);
        CHECK(edge.u == v || edge.v == v);
        const int parent = edge.u == v ? edge.v : edge.u;
        CHECK_EQ(result.dist[static_cast<std::size_t>(parent)] + edge.w,
                 result.dist[static_cast<std::size_t>(v)]);
    }
}

void checkDirectedParents(const Digraph& g, int source, const ShortestPathResult& result) {
    CHECK_EQ(result.parentEdge.size(), static_cast<std::size_t>(g.vertexCount()));
    for (int v = 0; v < g.vertexCount(); ++v) {
        if (v == source) {
            CHECK_EQ(result.parentEdge[static_cast<std::size_t>(v)], -1);
            continue;
        }
        if (result.dist[static_cast<std::size_t>(v)] == INF) {
            CHECK_EQ(result.parentEdge[static_cast<std::size_t>(v)], -1);
            continue;
        }
        const int arcId = result.parentEdge[static_cast<std::size_t>(v)];
        CHECK(arcId >= 0 && arcId < g.arcCount());
        const Arc& arc = g.arc(arcId);
        CHECK_EQ(arc.to, v);
        CHECK_EQ(result.dist[static_cast<std::size_t>(arc.from)] + arc.w,
                 result.dist[static_cast<std::size_t>(v)]);
    }
}

std::vector<std::vector<Weight>> floydDigraph(const Digraph& g) {
    const int n = g.vertexCount();
    std::vector<std::vector<Weight>> dist(static_cast<std::size_t>(n),
                                          std::vector<Weight>(static_cast<std::size_t>(n), INF));
    for (int i = 0; i < n; ++i) {
        dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)] = 0;
    }
    for (const Arc& arc : g.arcs()) {
        Weight& cell = dist[static_cast<std::size_t>(arc.from)][static_cast<std::size_t>(arc.to)];
        if (arc.w < cell) {
            cell = arc.w;
        }
    }
    for (int k = 0; k < n; ++k) {
        for (int i = 0; i < n; ++i) {
            if (dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(k)] == INF) {
                continue;
            }
            for (int j = 0; j < n; ++j) {
                if (dist[static_cast<std::size_t>(k)][static_cast<std::size_t>(j)] == INF) {
                    continue;
                }
                const Weight candidate =
                    dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(k)] +
                    dist[static_cast<std::size_t>(k)][static_cast<std::size_t>(j)];
                if (candidate < dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)]) {
                    dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] = candidate;
                }
            }
        }
    }
    return dist;
}

std::vector<std::vector<Weight>> floydUndirected(const Graph& g) {
    const int n = g.vertexCount();
    std::vector<std::vector<Weight>> dist(static_cast<std::size_t>(n),
                                          std::vector<Weight>(static_cast<std::size_t>(n), INF));
    for (int i = 0; i < n; ++i) {
        dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)] = 0;
    }
    for (const Edge& edge : g.edges()) {
        Weight& uv = dist[static_cast<std::size_t>(edge.u)][static_cast<std::size_t>(edge.v)];
        Weight& vu = dist[static_cast<std::size_t>(edge.v)][static_cast<std::size_t>(edge.u)];
        if (edge.w < uv) {
            uv = edge.w;
        }
        if (edge.w < vu) {
            vu = edge.w;
        }
    }
    for (int k = 0; k < n; ++k) {
        for (int i = 0; i < n; ++i) {
            if (dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(k)] == INF) {
                continue;
            }
            for (int j = 0; j < n; ++j) {
                if (dist[static_cast<std::size_t>(k)][static_cast<std::size_t>(j)] == INF) {
                    continue;
                }
                const Weight candidate =
                    dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(k)] +
                    dist[static_cast<std::size_t>(k)][static_cast<std::size_t>(j)];
                if (candidate < dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)]) {
                    dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] = candidate;
                }
            }
        }
    }
    return dist;
}

bool hasNegativeDiagonal(const std::vector<std::vector<Weight>>& dist) {
    for (std::size_t i = 0; i < dist.size(); ++i) {
        if (dist[i][i] < 0) {
            return true;
        }
    }
    return false;
}

void checkFloydDistances(const std::vector<std::vector<Weight>>& expected, int source,
                         const ShortestPathResult& result) {
    CHECK_EQ(result.dist.size(), expected.size());
    for (std::size_t v = 0; v < expected.size(); ++v) {
        CHECK_EQ(result.dist[v], expected[static_cast<std::size_t>(source)][v]);
    }
}

Graph randomUndirectedGraph(std::mt19937& rng, int n, int m) {
    Graph g(n);
    if (n <= 0) {
        return g;
    }
    std::uniform_int_distribution<int> vertex(0, n - 1);
    std::uniform_int_distribution<int> weight(0, 9);
    for (int i = 0; i < m; ++i) {
        g.addEdge(vertex(rng), vertex(rng), weight(rng));
    }
    return g;
}

Digraph randomDirectedGraph(std::mt19937& rng, int n, int extraArcs, int minWeight, int maxWeight) {
    Digraph g(n);
    if (n <= 0) {
        return g;
    }
    std::uniform_int_distribution<int> vertex(0, n - 1);
    std::uniform_int_distribution<int> weight(minWeight, maxWeight);
    for (int i = 0; i + 1 < n; ++i) {
        g.addArc(i, i + 1, weight(rng));
    }
    for (int i = 0; i < extraArcs; ++i) {
        g.addArc(vertex(rng), vertex(rng), weight(rng));
    }
    return g;
}

Digraph randomDag(std::mt19937& rng, int n, int m, int minWeight, int maxWeight) {
    Digraph g(n);
    if (n <= 1) {
        return g;
    }
    std::vector<int> order(static_cast<std::size_t>(n));
    std::iota(order.begin(), order.end(), 0);
    std::shuffle(order.begin(), order.end(), rng);
    std::uniform_int_distribution<int> position(0, n - 1);
    std::uniform_int_distribution<int> weight(minWeight, maxWeight);
    for (int i = 0; i < m; ++i) {
        int a = position(rng);
        int b = position(rng);
        if (a == b) {
            continue;
        }
        if (a > b) {
            std::swap(a, b);
        }
        g.addArc(order[static_cast<std::size_t>(a)], order[static_cast<std::size_t>(b)], weight(rng));
    }
    return g;
}

}  // namespace

// ---------------------------------------------------------------------------
// 拓扑排序
// ---------------------------------------------------------------------------

TEST(TopologicalSort_EmptyGraph_Ok) {
    const TopologicalSortResult result = TopologicalSort{}.solve(Digraph(0));
    CHECK(result.ok);
    CHECK(result.order.empty());
}

TEST(TopologicalSort_SingleVertex_Ok) {
    const TopologicalSortResult result = TopologicalSort{}.solve(Digraph(1));
    CHECK(result.ok);
    CHECK_EQ(result.order.size(), std::size_t{1});
    CHECK_EQ(result.order[0], 0);
}

TEST(TopologicalSort_Dag_ValidOrder) {
    Digraph g(4);
    g.addArc(0, 1);
    g.addArc(0, 2);
    g.addArc(1, 3);
    g.addArc(2, 3);
    const TopologicalSortResult result = TopologicalSort{}.solve(g);
    CHECK(result.ok);
    CHECK_EQ(result.order.size(), std::size_t{4});
    std::vector<int> position(4, -1);
    for (int i = 0; i < 4; ++i) {
        position[static_cast<std::size_t>(result.order[static_cast<std::size_t>(i)])] = i;
    }
    for (const Arc& arc : g.arcs()) {
        CHECK(position[static_cast<std::size_t>(arc.from)] <
              position[static_cast<std::size_t>(arc.to)]);
    }
}

TEST(TopologicalSort_Cycle_ReturnsFalse) {
    Digraph g(3);
    g.addArc(0, 1);
    g.addArc(1, 2);
    g.addArc(2, 0);
    const TopologicalSortResult result = TopologicalSort{}.solve(g);
    CHECK(!result.ok);
    CHECK(result.order.size() < std::size_t{3});
}

TEST(TopologicalSort_SelfLoop_ReturnsFalse) {
    Digraph g(2);
    g.addArc(0, 0);
    g.addArc(0, 1);
    const TopologicalSortResult result = TopologicalSort{}.solve(g);
    CHECK(!result.ok);
    CHECK(result.order.empty());
}

TEST(TopologicalSort_ParallelArcs_Ok) {
    Digraph g(2);
    g.addArc(0, 1);
    g.addArc(0, 1);
    const TopologicalSortResult result = TopologicalSort{}.solve(g);
    CHECK(result.ok);
    CHECK_EQ(result.order.size(), std::size_t{2});
    CHECK_EQ(result.order[0], 0);
}

TEST(TopologicalSort_DisconnectedDag_Ok) {
    Digraph g(4);
    g.addArc(0, 2);
    g.addArc(1, 3);
    const TopologicalSortResult result = TopologicalSort{}.solve(g);
    CHECK(result.ok);
    CHECK_EQ(result.order.size(), std::size_t{4});
}

TEST(TopologicalSort_RandomDags_AreValid) {
    std::mt19937 rng(kSeed);
    std::uniform_int_distribution<int> nDist(0, 8);
    std::uniform_int_distribution<int> mDist(0, 20);
    for (int trial = 0; trial < 100; ++trial) {
        const int n = nDist(rng);
        const Digraph g = randomDag(rng, n, mDist(rng), -5, 5);
        const TopologicalSortResult result = TopologicalSort{}.solve(g);
        CHECK(result.ok);
        CHECK_EQ(result.order.size(), static_cast<std::size_t>(n));
        std::vector<int> position(static_cast<std::size_t>(n), -1);
        for (int i = 0; i < n; ++i) {
            position[static_cast<std::size_t>(result.order[static_cast<std::size_t>(i)])] = i;
        }
        for (const Arc& arc : g.arcs()) {
            CHECK(position[static_cast<std::size_t>(arc.from)] <
                  position[static_cast<std::size_t>(arc.to)]);
        }
    }
}

// ---------------------------------------------------------------------------
// Dijkstra
// ---------------------------------------------------------------------------

TEST(Dijkstra_SingleVertex_DistanceZero) {
    Graph g(1);
    const ShortestPathResult result = Dijkstra{}.solve(g, 0);
    checkDistances(result, {0});
    CHECK_EQ(result.parentEdge[0], -1);
    CHECK(!result.hasNegativeCycle);
}

TEST(Dijkstra_UndirectedPath_CorrectDistances) {
    const Graph g = makeUndirectedPath({2, 3, 1});
    const ShortestPathResult result = Dijkstra{}.solve(g, 0);
    checkDistances(result, {0, 2, 5, 6});
    CHECK_EQ(result.parentEdge[1], 0);
    CHECK_EQ(result.parentEdge[2], 1);
    CHECK_EQ(result.parentEdge[3], 2);
    checkUndirectedParents(g, 0, result);
}

TEST(Dijkstra_Star_CorrectDistances) {
    Graph g(5);
    g.addEdge(0, 1, 5);
    g.addEdge(0, 2, 1);
    g.addEdge(0, 3, 3);
    g.addEdge(0, 4, 2);
    const ShortestPathResult result = Dijkstra{}.solve(g, 0);
    checkDistances(result, {0, 5, 1, 3, 2});
    checkUndirectedParents(g, 0, result);
}

TEST(Dijkstra_DisconnectedGraph_UnreachableIsInf) {
    Graph g(4);
    g.addEdge(0, 1, 4);
    g.addEdge(2, 3, 5);
    const ShortestPathResult result = Dijkstra{}.solve(g, 0);
    checkDistances(result, {0, 4, INF, INF});
    CHECK_EQ(result.parentEdge[2], -1);
    CHECK_EQ(result.parentEdge[3], -1);
}

TEST(Dijkstra_ZeroWeightEdges_Allowed) {
    Graph g(4);
    g.addEdge(0, 1, 0);
    g.addEdge(1, 2, 0);
    g.addEdge(0, 2, 5);
    g.addEdge(2, 3, 0);
    const ShortestPathResult result = Dijkstra{}.solve(g, 0);
    checkDistances(result, {0, 0, 0, 0});
    checkUndirectedParents(g, 0, result);
}

TEST(Dijkstra_ParallelEdges_ChoosesCheapest) {
    Graph g(2);
    g.addEdge(0, 1, 7);
    g.addEdge(0, 1, 2);
    const ShortestPathResult result = Dijkstra{}.solve(g, 0);
    checkDistances(result, {0, 2});
    CHECK_EQ(result.parentEdge[1], 1);
}

TEST(Dijkstra_SelfLoop_DoesNotImprove) {
    Graph g(2);
    g.addEdge(0, 0, 1);
    g.addEdge(0, 1, 3);
    const ShortestPathResult result = Dijkstra{}.solve(g, 0);
    checkDistances(result, {0, 3});
    CHECK_EQ(result.parentEdge[1], 1);
}

TEST(Dijkstra_NegativeEdge_Throws) {
    Graph g(2);
    g.addEdge(0, 1, -1);
    CHECK_THROW(Dijkstra{}.solve(g, 0), std::invalid_argument);
}

TEST(Dijkstra_UnreachableNegativeEdge_StillThrows) {
    Graph g(3);
    g.addEdge(0, 1, 1);
    g.addEdge(1, 2, -1);
    CHECK_THROW(Dijkstra{}.solve(g, 0), std::invalid_argument);
}

TEST(Dijkstra_DirectedGraph_CorrectDistances) {
    Digraph g(4);
    g.addArc(0, 1, 4);
    g.addArc(0, 2, 1);
    g.addArc(2, 1, 2);
    g.addArc(1, 3, 1);
    g.addArc(3, 0, 100);
    const ShortestPathResult result = Dijkstra{}.solve(g, 0);
    checkDistances(result, {0, 3, 1, 4});
    CHECK_EQ(result.parentEdge[1], 2);
    CHECK_EQ(result.parentEdge[2], 1);
    CHECK_EQ(result.parentEdge[3], 3);
    checkDirectedParents(g, 0, result);
}

TEST(Dijkstra_DirectedNegativeArc_Throws) {
    Digraph g(2);
    g.addArc(0, 1, -2);
    CHECK_THROW(Dijkstra{}.solve(g, 0), std::invalid_argument);
}

TEST(Dijkstra_InvalidSource_Throws) {
    Graph g(2);
    CHECK_THROW(Dijkstra{}.solve(g, -1), std::out_of_range);
    CHECK_THROW(Dijkstra{}.solve(g, 2), std::out_of_range);
    Digraph dg(2);
    CHECK_THROW(Dijkstra{}.solve(dg, 2), std::out_of_range);
}

TEST(Dijkstra_RandomUndirected_MatchesFloyd) {
    std::mt19937 rng(kSeed);
    std::uniform_int_distribution<int> nDist(0, 8);
    std::uniform_int_distribution<int> mDist(0, 18);
    for (int trial = 0; trial < 200; ++trial) {
        const int n = nDist(rng);
        const Graph g = randomUndirectedGraph(rng, n, mDist(rng));
        if (n == 0) {
            CHECK_THROW(Dijkstra{}.solve(g, 0), std::out_of_range);
            continue;
        }
        const int source = 0;
        const ShortestPathResult result = Dijkstra{}.solve(g, source);
        const std::vector<std::vector<Weight>> expected = floydUndirected(g);
        checkFloydDistances(expected, source, result);
        checkUndirectedParents(g, source, result);
    }
}

TEST(Dijkstra_RandomDirected_MatchesFloyd) {
    std::mt19937 rng(kSeed + 1);
    std::uniform_int_distribution<int> nDist(1, 8);
    std::uniform_int_distribution<int> mDist(0, 18);
    for (int trial = 0; trial < 200; ++trial) {
        const int n = nDist(rng);
        const Digraph g = randomDirectedGraph(rng, n, mDist(rng), 0, 9);
        const ShortestPathResult result = Dijkstra{}.solve(g, 0);
        const std::vector<std::vector<Weight>> expected = floydDigraph(g);
        checkFloydDistances(expected, 0, result);
        checkDirectedParents(g, 0, result);
    }
}

// ---------------------------------------------------------------------------
// Bellman–Ford
// ---------------------------------------------------------------------------

TEST(BellmanFord_EmptyGraph_SourceThrows) {
    CHECK_THROW(BellmanFord{}.solve(Graph(0), 0), std::out_of_range);
}

TEST(BellmanFord_SingleVertex_NoEdges) {
    const ShortestPathResult result = BellmanFord{}.solve(Graph(1), 0);
    checkDistances(result, {0});
    CHECK_EQ(result.parentEdge[0], -1);
    CHECK(!result.hasNegativeCycle);
}

TEST(BellmanFord_NoEdges_Unreachable) {
    const ShortestPathResult result = BellmanFord{}.solve(Graph(3), 0);
    checkDistances(result, {0, INF, INF});
    CHECK_EQ(result.parentEdge[1], -1);
    CHECK_EQ(result.parentEdge[2], -1);
    CHECK(!result.hasNegativeCycle);
}

TEST(BellmanFord_DirectedNegativeDag_CorrectDistances) {
    Digraph g(4);
    g.addArc(0, 1, 4);
    g.addArc(0, 2, 5);
    g.addArc(1, 2, -3);
    g.addArc(2, 3, 2);
    const ShortestPathResult result = BellmanFord{}.solve(g, 0);
    checkDistances(result, {0, 4, 1, 3});
    CHECK(!result.hasNegativeCycle);
    checkDirectedParents(g, 0, result);
}

TEST(BellmanFord_DirectedNegativeCycle_Detected) {
    Digraph g(3);
    g.addArc(0, 1, 0);
    g.addArc(1, 2, -1);
    g.addArc(2, 1, -1);
    const ShortestPathResult result = BellmanFord{}.solve(g, 0);
    CHECK(result.hasNegativeCycle);
}

TEST(BellmanFord_UnreachableNegativeCycle_NotDetected) {
    Digraph g(4);
    g.addArc(0, 1, 2);
    g.addArc(2, 3, -1);
    g.addArc(3, 2, -1);
    const ShortestPathResult result = BellmanFord{}.solve(g, 0);
    checkDistances(result, {0, 2, INF, INF});
    CHECK(!result.hasNegativeCycle);
}

TEST(BellmanFord_NegativeSelfLoop_Detected) {
    Digraph g(1);
    g.addArc(0, 0, -5);
    const ShortestPathResult result = BellmanFord{}.solve(g, 0);
    CHECK(result.hasNegativeCycle);
}

TEST(BellmanFord_ZeroWeightCycle_NotNegative) {
    Digraph g(2);
    g.addArc(0, 1, 0);
    g.addArc(1, 0, 0);
    const ShortestPathResult result = BellmanFord{}.solve(g, 0);
    checkDistances(result, {0, 0});
    CHECK(!result.hasNegativeCycle);
}

TEST(BellmanFord_ParallelArcs_ChoosesCheapest) {
    Digraph g(2);
    g.addArc(0, 1, 7);
    g.addArc(0, 1, 2);
    const ShortestPathResult result = BellmanFord{}.solve(g, 0);
    checkDistances(result, {0, 2});
    CHECK_EQ(result.parentEdge[1], 1);
    checkDirectedParents(g, 0, result);
}

TEST(BellmanFord_UndirectedNegativeEdge_IsNegativeCycle) {
    Graph g(2);
    g.addEdge(0, 1, -1);
    const ShortestPathResult result = BellmanFord{}.solve(g, 0);
    CHECK(result.hasNegativeCycle);
}

TEST(BellmanFord_InvalidSource_Throws) {
    CHECK_THROW(BellmanFord{}.solve(Graph(2), 2), std::out_of_range);
    CHECK_THROW(BellmanFord{}.solve(Digraph(2), -1), std::out_of_range);
}

TEST(BellmanFord_RandomDirected_MatchesFloyd) {
    std::mt19937 rng(kSeed + 2);
    std::uniform_int_distribution<int> nDist(1, 7);
    std::uniform_int_distribution<int> mDist(0, 16);
    for (int trial = 0; trial < 200; ++trial) {
        const int n = nDist(rng);
        const Digraph g = randomDirectedGraph(rng, n, mDist(rng), -5, 5);
        const ShortestPathResult result = BellmanFord{}.solve(g, 0);
        const std::vector<std::vector<Weight>> expected = floydDigraph(g);
        if (hasNegativeDiagonal(expected)) {
            CHECK(result.hasNegativeCycle);
        } else {
            CHECK(!result.hasNegativeCycle);
            checkFloydDistances(expected, 0, result);
            checkDirectedParents(g, 0, result);
        }
    }
}

TEST(BellmanFord_RandomUndirected_MatchesFloyd) {
    std::mt19937 rng(kSeed + 3);
    std::uniform_int_distribution<int> nDist(1, 7);
    std::uniform_int_distribution<int> mDist(0, 16);
    for (int trial = 0; trial < 150; ++trial) {
        const int n = nDist(rng);
        const Graph g = randomUndirectedGraph(rng, n, mDist(rng));
        const ShortestPathResult result = BellmanFord{}.solve(g, 0);
        const std::vector<std::vector<Weight>> expected = floydUndirected(g);
        if (hasNegativeDiagonal(expected)) {
            CHECK(result.hasNegativeCycle);
        } else {
            CHECK(!result.hasNegativeCycle);
            checkFloydDistances(expected, 0, result);
            checkUndirectedParents(g, 0, result);
        }
    }
}

// ---------------------------------------------------------------------------
// DAG-SP
// ---------------------------------------------------------------------------

TEST(DagShortestPath_EmptyGraph_SourceThrows) {
    CHECK_THROW(DagShortestPath{}.solve(Digraph(0), 0), std::out_of_range);
}

TEST(DagShortestPath_SingleVertex_DistanceZero) {
    const ShortestPathResult result = DagShortestPath{}.solve(Digraph(1), 0);
    checkDistances(result, {0});
    CHECK_EQ(result.parentEdge[0], -1);
}

TEST(DagShortestPath_NegativeDag_CorrectDistances) {
    Digraph g(4);
    g.addArc(0, 1, -2);
    g.addArc(0, 2, 4);
    g.addArc(1, 2, -1);
    g.addArc(2, 3, 2);
    const ShortestPathResult result = DagShortestPath{}.solve(g, 0);
    checkDistances(result, {0, -2, -3, -1});
    CHECK(!result.hasNegativeCycle);
    checkDirectedParents(g, 0, result);
}

TEST(DagShortestPath_DisconnectedDag_UnreachableIsInf) {
    Digraph g(4);
    g.addArc(0, 1, -5);
    g.addArc(2, 3, 2);
    const ShortestPathResult result = DagShortestPath{}.solve(g, 0);
    checkDistances(result, {0, -5, INF, INF});
}

TEST(DagShortestPath_Cycle_Throws) {
    Digraph g(3);
    g.addArc(0, 1, 1);
    g.addArc(1, 2, 1);
    g.addArc(2, 0, 1);
    CHECK_THROW(DagShortestPath{}.solve(g, 0), std::invalid_argument);
}

TEST(DagShortestPath_SelfLoop_Throws) {
    Digraph g(2);
    g.addArc(0, 0, 1);
    g.addArc(0, 1, 1);
    CHECK_THROW(DagShortestPath{}.solve(g, 0), std::invalid_argument);
}

TEST(DagShortestPath_ParallelArcs_ChoosesCheapest) {
    Digraph g(2);
    g.addArc(0, 1, 5);
    g.addArc(0, 1, -2);
    const ShortestPathResult result = DagShortestPath{}.solve(g, 0);
    checkDistances(result, {0, -2});
    CHECK_EQ(result.parentEdge[1], 1);
    checkDirectedParents(g, 0, result);
}

TEST(DagShortestPath_InvalidSource_Throws) {
    CHECK_THROW(DagShortestPath{}.solve(Digraph(2), 2), std::out_of_range);
}

TEST(DagShortestPath_RandomDag_MatchesBellmanFord) {
    std::mt19937 rng(kSeed + 4);
    std::uniform_int_distribution<int> nDist(1, 8);
    std::uniform_int_distribution<int> mDist(0, 18);
    for (int trial = 0; trial < 200; ++trial) {
        const int n = nDist(rng);
        const Digraph g = randomDag(rng, n, mDist(rng), -5, 5);
        const ShortestPathResult dag = DagShortestPath{}.solve(g, 0);
        const ShortestPathResult bf = BellmanFord{}.solve(g, 0);
        CHECK(!dag.hasNegativeCycle);
        CHECK(!bf.hasNegativeCycle);
        checkDistances(dag, bf.dist);
        checkDirectedParents(g, 0, dag);
    }
}

TEST(DagShortestPath_NonnegativeDag_MatchesDijkstra) {
    std::mt19937 rng(kSeed + 5);
    std::uniform_int_distribution<int> nDist(1, 8);
    std::uniform_int_distribution<int> mDist(0, 18);
    for (int trial = 0; trial < 120; ++trial) {
        const int n = nDist(rng);
        const Digraph g = randomDag(rng, n, mDist(rng), 0, 9);
        const ShortestPathResult dag = DagShortestPath{}.solve(g, 0);
        const ShortestPathResult dijkstra = Dijkstra{}.solve(g, 0);
        checkDistances(dag, dijkstra.dist);
    }
}

// ---------------------------------------------------------------------------
// 交叉验证
// ---------------------------------------------------------------------------

TEST(Dijkstra_EqualsBellmanFord_OnNonnegativeUndirected) {
    std::mt19937 rng(kSeed + 6);
    std::uniform_int_distribution<int> nDist(1, 8);
    std::uniform_int_distribution<int> mDist(0, 18);
    for (int trial = 0; trial < 120; ++trial) {
        const int n = nDist(rng);
        const Graph g = randomUndirectedGraph(rng, n, mDist(rng));
        const ShortestPathResult dijkstra = Dijkstra{}.solve(g, 0);
        const ShortestPathResult bf = BellmanFord{}.solve(g, 0);
        CHECK(!bf.hasNegativeCycle);
        checkDistances(dijkstra, bf.dist);
    }
}

TEST(Dijkstra_EqualsBellmanFord_OnNonnegativeDirected) {
    std::mt19937 rng(kSeed + 7);
    std::uniform_int_distribution<int> nDist(1, 8);
    std::uniform_int_distribution<int> mDist(0, 18);
    for (int trial = 0; trial < 120; ++trial) {
        const int n = nDist(rng);
        const Digraph g = randomDirectedGraph(rng, n, mDist(rng), 0, 9);
        const ShortestPathResult dijkstra = Dijkstra{}.solve(g, 0);
        const ShortestPathResult bf = BellmanFord{}.solve(g, 0);
        CHECK(!bf.hasNegativeCycle);
        checkDistances(dijkstra, bf.dist);
    }
}

// ---------------------------------------------------------------------------
// 极值权值：路径和接近 INF 但仍可表示，不能被安全加法误判为不可达。
// ---------------------------------------------------------------------------

TEST(Dijkstra_ExtremeWeights_NearInfSums) {
    const Weight huge = INF / 8;
    const Graph g = makeUndirectedPath({huge, huge});
    const ShortestPathResult result = Dijkstra{}.solve(g, 0);
    checkDistances(result, {0, huge, 2 * huge});
    checkUndirectedParents(g, 0, result);
}

TEST(Dijkstra_DirectedExtremeWeights_NearInfSums) {
    const Weight huge = INF / 8;
    const Digraph g = makeDirectedPath({huge, huge, huge});
    const ShortestPathResult result = Dijkstra{}.solve(g, 0);
    checkDistances(result, {0, huge, 2 * huge, 3 * huge});
    checkDirectedParents(g, 0, result);
}

TEST(BellmanFord_ExtremeWeights_MixedSigns) {
    const Weight huge = INF / 8;
    const Digraph g = makeDirectedPath({huge, -huge, huge});
    const ShortestPathResult result = BellmanFord{}.solve(g, 0);
    CHECK(!result.hasNegativeCycle);
    checkDistances(result, {0, huge, 0, huge});
}

TEST(BellmanFord_NegativeExtremeWeights_NoNegativeCycle) {
    const Weight huge = INF / 8;
    const Digraph g = makeDirectedPath({-huge, -huge, -huge});
    const ShortestPathResult result = BellmanFord{}.solve(g, 0);
    CHECK(!result.hasNegativeCycle);
    checkDistances(result, {0, -huge, -2 * huge, -3 * huge});
}

TEST(DagShortestPath_ExtremeWeights_MixedSigns) {
    const Weight huge = INF / 8;
    const Digraph g = makeDirectedPath({huge, -huge, huge});
    const ShortestPathResult result = DagShortestPath{}.solve(g, 0);
    checkDistances(result, {0, huge, 0, huge});
}

// ---------------------------------------------------------------------------
// 距离上界：有限松弛和越出 (-INF, INF) 时统一抛 std::overflow_error。
// ---------------------------------------------------------------------------

TEST(Dijkstra_DistanceOverflow_Throws) {
    const Weight huge = INF / 2 + 1;
    const Graph g = makeUndirectedPath({huge, huge});
    CHECK_THROW(Dijkstra{}.solve(g, 0), std::overflow_error);

    const Digraph directed = makeDirectedPath({huge, huge});
    CHECK_THROW(Dijkstra{}.solve(directed, 0), std::overflow_error);
}

TEST(BellmanFord_DistanceOverflow_Throws) {
    const Weight huge = INF / 2 + 1;
    const Graph g = makeUndirectedPath({huge, huge});
    CHECK_THROW(BellmanFord{}.solve(g, 0), std::overflow_error);

    const Digraph directed = makeDirectedPath({huge, huge});
    CHECK_THROW(BellmanFord{}.solve(directed, 0), std::overflow_error);
}

TEST(DagShortestPath_DistanceOverflow_Throws) {
    const Weight huge = INF / 2 + 1;
    const Digraph directed = makeDirectedPath({huge, huge});
    CHECK_THROW(DagShortestPath{}.solve(directed, 0), std::overflow_error);
}
