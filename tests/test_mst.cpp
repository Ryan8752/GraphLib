#include "graphlib/core/dsu.hpp"
#include "graphlib/core/graph.hpp"
#include "graphlib/mst/generic_mst.hpp"
#include "graphlib/mst/kruskal.hpp"
#include "graphlib/mst/mst_solver.hpp"
#include "graphlib/mst/prim.hpp"
#include "test_framework.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

using graphlib::DSU;
using graphlib::Edge;
using graphlib::GenericMST;
using graphlib::Graph;
using graphlib::INF;
using graphlib::KruskalMST;
using graphlib::MSTAlgorithm;
using graphlib::MSTResult;
using graphlib::PrimMST;
using graphlib::Weight;

TEST_GROUP("mst")

namespace {

constexpr unsigned kSeed = 20261213u;

/// @brief 检查 MST/MSF 结果的结构与权值；并验证每个图连通块都被生成树覆盖。
void checkMst(const Graph& g, const MSTResult& result, Weight expectedWeight, bool expectedConnected,
              int expectedEdgeCount) {
    CHECK_EQ(result.totalWeight, expectedWeight);
    CHECK_EQ(result.connected, expectedConnected);
    CHECK_EQ(static_cast<int>(result.edgeIds.size()), expectedEdgeCount);

    DSU forest(g.vertexCount());
    std::vector<char> used(static_cast<std::size_t>(g.edgeCount()), 0);
    Weight sum = 0;
    for (int edgeId : result.edgeIds) {
        CHECK(edgeId >= 0);
        CHECK(edgeId < g.edgeCount());
        CHECK_EQ(used[static_cast<std::size_t>(edgeId)], 0);
        used[static_cast<std::size_t>(edgeId)] = 1;

        const Edge& edge = g.edge(edgeId);
        CHECK(edge.u != edge.v);
        CHECK(forest.unite(edge.u, edge.v));
        sum += edge.w;
    }
    CHECK_EQ(sum, result.totalWeight);
    CHECK_EQ(forest.componentCount(), g.vertexCount() - expectedEdgeCount);
    if (g.vertexCount() == 0) {
        CHECK(result.connected);
    } else {
        CHECK_EQ(result.connected, forest.componentCount() == 1);
    }

    // 生成森林必须极大：每条原边的两个端点都已被同一棵树连接。
    for (const Edge& edge : g.edges()) {
        CHECK(forest.same(edge.u, edge.v));
    }
}

void checkAll(const Graph& g, Weight expectedWeight, bool expectedConnected, int expectedEdgeCount) {
    PrimMST prim;
    KruskalMST kruskal;
    GenericMST generic;
    checkMst(g, prim.solve(g), expectedWeight, expectedConnected, expectedEdgeCount);
    checkMst(g, kruskal.solve(g), expectedWeight, expectedConnected, expectedEdgeCount);
    checkMst(g, generic.solve(g), expectedWeight, expectedConnected, expectedEdgeCount);
}

/// @brief 枚举所有边子集，返回最小生成森林的权值；只用于小图 (m <= 16)。
Weight bruteForceMstWeight(const Graph& g) {
    const int n = g.vertexCount();
    const int m = g.edgeCount();
    CHECK(m <= 16);

    Weight best = 0;
    bool found = false;
    const std::uint64_t limit = std::uint64_t{1} << static_cast<unsigned>(m);
    for (std::uint64_t mask = 0; mask < limit; ++mask) {
        DSU dsu(n);
        Weight sum = 0;
        bool acyclic = true;

        for (int edgeId = 0; edgeId < m; ++edgeId) {
            if ((mask & (std::uint64_t{1} << static_cast<unsigned>(edgeId))) == 0) {
                continue;
            }
            const Edge& edge = g.edge(edgeId);
            if (!dsu.unite(edge.u, edge.v)) {
                acyclic = false;
                break;
            }
            sum += edge.w;
        }
        if (!acyclic) {
            continue;
        }

        bool maximal = true;
        for (const Edge& edge : g.edges()) {
            if (!dsu.same(edge.u, edge.v)) {
                maximal = false;
                break;
            }
        }
        if (!maximal) {
            continue;
        }

        if (!found || sum < best) {
            best = sum;
            found = true;
        }
    }

    CHECK(found);
    return best;
}

Graph randomGraph(std::mt19937& rng) {
    std::uniform_int_distribution<int> vertexCount(0, 6);
    std::uniform_int_distribution<int> edgeCount(0, 10);
    std::uniform_int_distribution<int> weight(-5, 12);

    const int n = vertexCount(rng);
    Graph g(n);
    if (n == 0) {
        return g;
    }
    std::uniform_int_distribution<int> vertex(0, n - 1);
    const int m = edgeCount(rng);
    for (int i = 0; i < m; ++i) {
        g.addEdge(vertex(rng), vertex(rng), weight(rng));
    }
    return g;
}

std::vector<int> sortedCopy(std::vector<int> values) {
    std::sort(values.begin(), values.end());
    return values;
}

void checkEdgeIds(const std::vector<int>& actual, const std::vector<int>& expected) {
    CHECK_EQ(actual.size(), expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i) {
        CHECK_EQ(actual[i], expected[i]);
    }
}

}  // namespace

TEST(MST_EmptyGraph_ReturnsEmptyConnectedResult) {
    const Graph g(0);
    checkAll(g, 0, true, 0);
}

TEST(MST_SingleVertex_IgnoresNegativeSelfLoop) {
    Graph g(1);
    g.addEdge(0, 0, -7);
    checkAll(g, 0, true, 0);
}

TEST(MST_Path_UsesAllEdges) {
    Graph g(4);
    g.addEdge(0, 1, 4);
    g.addEdge(1, 2, -2);
    g.addEdge(2, 3, 3);
    g.addEdge(0, 3, 9);
    checkAll(g, 5, true, 3);
}

TEST(MST_Star_SelectsLeaves) {
    Graph g(4);
    g.addEdge(0, 1, 5);
    g.addEdge(0, 2, -1);
    g.addEdge(0, 3, 2);
    checkAll(g, 6, true, 3);
}

TEST(MST_Cycle_DropsHeaviestEdge) {
    Graph g(4);
    g.addEdge(0, 1, 1);
    g.addEdge(1, 2, 2);
    g.addEdge(2, 3, 3);
    g.addEdge(3, 0, 10);
    checkAll(g, 6, true, 3);
}

TEST(MST_ParallelEdges_UsesCheapestAndIgnoresSelfLoop) {
    Graph g(2);
    const int expensive = g.addEdge(0, 1, 5);
    const int cheap = g.addEdge(0, 1, 1);
    g.addEdge(0, 0, -100);
    const int equalCheap = g.addEdge(0, 1, 1);
    CHECK(expensive != cheap);
    CHECK(cheap != equalCheap);

    PrimMST prim;
    KruskalMST kruskal;
    GenericMST generic;
    const MSTResult primResult = prim.solve(g);
    const MSTResult kruskalResult = kruskal.solve(g);
    const MSTResult genericResult = generic.solve(g);
    checkMst(g, primResult, 1, true, 1);
    checkMst(g, kruskalResult, 1, true, 1);
    checkMst(g, genericResult, 1, true, 1);
    CHECK_EQ(primResult.edgeIds[0], cheap);
    CHECK_EQ(kruskalResult.edgeIds[0], cheap);
    CHECK_EQ(genericResult.edgeIds[0], cheap);
}

TEST(MST_Disconnected_ReturnsMinimumSpanningForest) {
    Graph g(6);
    g.addEdge(0, 1, 4);
    g.addEdge(1, 2, 1);
    g.addEdge(3, 4, 2);
    // 顶点 5 是孤立点。
    checkAll(g, 7, false, 3);
}

TEST(MST_Disconnected_NoEdges) {
    const Graph g(3);
    checkAll(g, 0, false, 0);
}

TEST(MST_NegativeWeights_Allowed) {
    Graph g(3);
    g.addEdge(0, 1, -2);
    g.addEdge(1, 2, -3);
    g.addEdge(0, 2, 1);
    checkAll(g, -5, true, 2);
}

TEST(MST_ZeroWeights_Allowed) {
    Graph g(4);
    g.addEdge(0, 1, 0);
    g.addEdge(1, 2, 0);
    g.addEdge(2, 3, 0);
    g.addEdge(0, 3, 1);
    checkAll(g, 0, true, 3);
}

TEST(MST_SelfLoopsOnly_DoNotConnectComponents) {
    Graph g(3);
    g.addEdge(0, 0, -1);
    g.addEdge(1, 1, -2);
    g.addEdge(2, 2, -3);
    checkAll(g, 0, false, 0);
}

TEST(MST_GenericMST_DefaultCutProperty_KnownGraph) {
    Graph g(4);
    g.addEdge(0, 1, 10);  // 0
    g.addEdge(0, 2, 1);   // 1
    g.addEdge(1, 2, 2);   // 2
    g.addEdge(2, 3, 3);   // 3
    g.addEdge(1, 3, 20);  // 4

    GenericMST generic;
    const MSTResult result = generic.solve(g);
    checkMst(g, result, 6, true, 3);
    // 从 {0} 的割出发取轻边 0-2，再从 {0,2} 的割取 1-2，最后取 2-3。
    checkEdgeIds(sortedCopy(result.edgeIds), std::vector<int>{1, 2, 3});
}

TEST(MST_GenericMST_DisconnectedForest) {
    Graph g(5);
    g.addEdge(0, 1, 1);
    g.addEdge(1, 2, 2);
    g.addEdge(3, 4, -4);
    GenericMST generic;
    checkMst(g, generic.solve(g), -1, false, 3);
}

TEST(MST_TieBreaking_IsDeterministicByEdgeId) {
    Graph g(3);
    const int edge01 = g.addEdge(0, 1, 1);
    const int edge12 = g.addEdge(1, 2, 1);
    const int edge02 = g.addEdge(0, 2, 1);
    (void)edge02;

    PrimMST prim;
    KruskalMST kruskal;
    GenericMST generic;
    const MSTResult primResult = prim.solve(g);
    const MSTResult kruskalResult = kruskal.solve(g);
    const MSTResult genericResult = generic.solve(g);
    checkMst(g, primResult, 2, true, 2);
    checkMst(g, kruskalResult, 2, true, 2);
    checkMst(g, genericResult, 2, true, 2);
    checkEdgeIds(sortedCopy(primResult.edgeIds), std::vector<int>{edge01, edge12});
    checkEdgeIds(sortedCopy(kruskalResult.edgeIds), std::vector<int>{edge01, edge12});
    checkEdgeIds(sortedCopy(genericResult.edgeIds), std::vector<int>{edge01, edge12});
}

TEST(MST_EdgeCount_ConnectedIsNMinusOne) {
    Graph g(7);
    g.addEdge(0, 1, 1);
    g.addEdge(1, 2, 2);
    g.addEdge(2, 3, 3);
    g.addEdge(3, 4, 4);
    g.addEdge(4, 5, 5);
    g.addEdge(5, 6, 6);
    g.addEdge(0, 6, 100);
    PrimMST prim;
    KruskalMST kruskal;
    GenericMST generic;
    const MSTResult results[] = {prim.solve(g), kruskal.solve(g), generic.solve(g)};
    for (const MSTResult& result : results) {
        CHECK(result.connected);
        CHECK_EQ(static_cast<int>(result.edgeIds.size()), g.vertexCount() - 1);
    }
}

TEST(MST_Polymorphism_AllImplementationsReturnSameWeight) {
    Graph g(5);
    g.addEdge(0, 1, 2);
    g.addEdge(0, 2, 5);
    g.addEdge(1, 2, 1);
    g.addEdge(3, 4, -2);
    g.addEdge(2, 3, 4);

    PrimMST prim;
    KruskalMST kruskal;
    GenericMST generic;
    const MSTAlgorithm* solvers[] = {&prim, &kruskal, &generic};
    for (const MSTAlgorithm* solver : solvers) {
        const MSTResult result = solver->solve(g);
        CHECK_EQ(result.totalWeight, 5);
        CHECK(result.connected);
        CHECK_EQ(static_cast<int>(result.edgeIds.size()), 4);
    }
}

TEST(MST_OrderIndependence_SameWeightDifferentEdgeOrder) {
    Graph first(4);
    first.addEdge(0, 1, 1);
    first.addEdge(1, 2, 2);
    first.addEdge(2, 3, 3);
    first.addEdge(0, 3, 10);

    Graph second(4);
    second.addEdge(2, 3, 3);
    second.addEdge(0, 3, 10);
    second.addEdge(1, 2, 2);
    second.addEdge(0, 1, 1);

    checkAll(first, 6, true, 3);
    checkAll(second, 6, true, 3);
}

TEST(MST_BruteForce_RandomSmallGraphs) {
    std::mt19937 rng(kSeed);
    for (int iteration = 0; iteration < 120; ++iteration) {
        const Graph g = randomGraph(rng);
        const Weight expectedWeight = bruteForceMstWeight(g);

        DSU components(g.vertexCount());
        for (const Edge& edge : g.edges()) {
            components.unite(edge.u, edge.v);
        }
        const bool expectedConnected = g.vertexCount() == 0 || components.componentCount() == 1;
        const int expectedEdges = g.vertexCount() - components.componentCount();

        checkAll(g, expectedWeight, expectedConnected, expectedEdges);
    }
}

// ---------------------------------------------------------------------------
// 极值权值：总权可表示时正常返回，溢出/下溢时抛 overflow_error。
// ---------------------------------------------------------------------------

TEST(MST_LargeWeights_TotalRepresentable) {
    const Weight huge = INF;
    Graph g(3);
    g.addEdge(0, 1, huge);
    g.addEdge(1, 2, huge);
    checkAll(g, 2 * huge, true, 2);
}

TEST(MST_ExtremeWeights_OverflowThrows) {
    const Weight huge = std::numeric_limits<Weight>::max() / 2;
    Graph g(4);
    g.addEdge(0, 1, huge);
    g.addEdge(1, 2, huge);
    g.addEdge(2, 3, huge);

    CHECK_THROW(PrimMST{}.solve(g), std::overflow_error);
    CHECK_THROW(KruskalMST{}.solve(g), std::overflow_error);
    CHECK_THROW(GenericMST{}.solve(g), std::overflow_error);
}

TEST(MST_ExtremeNegativeWeights_UnderflowThrows) {
    const Weight hugeNegative = std::numeric_limits<Weight>::min();
    Graph g(4);
    g.addEdge(0, 1, hugeNegative);
    g.addEdge(1, 2, hugeNegative);
    g.addEdge(2, 3, hugeNegative);

    CHECK_THROW(PrimMST{}.solve(g), std::overflow_error);
    CHECK_THROW(KruskalMST{}.solve(g), std::overflow_error);
    CHECK_THROW(GenericMST{}.solve(g), std::overflow_error);
}
