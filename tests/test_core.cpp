#include "graphlib/core/digraph.hpp"
#include "graphlib/core/distance_matrix.hpp"
#include "graphlib/core/dsu.hpp"
#include "graphlib/core/graph.hpp"
#include "graphlib/core/result_types.hpp"
#include "test_framework.hpp"

#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

using graphlib::Digraph;
using graphlib::DSU;
using graphlib::Graph;

TEST_GROUP("core")

// ---------------------------------------------------------------------------
// Graph
// ---------------------------------------------------------------------------

TEST(Graph_DefaultConstructor_Empty) {
    const Graph g;
    CHECK_EQ(g.vertexCount(), 0);
    CHECK_EQ(g.edgeCount(), 0);
    CHECK(g.edges().empty());
    CHECK(g.isSimple());
}

TEST(Graph_AddVertex_SequentialIds) {
    Graph g(2);
    CHECK_EQ(g.addVertex(), 2);
    CHECK_EQ(g.addVertex(), 3);
    CHECK_EQ(g.vertexCount(), 4);
    CHECK_EQ(g.degree(3), 0);
}

TEST(Graph_AddEdge_SequentialIdsAndWeights) {
    Graph g(3);
    const int e0 = g.addEdge(0, 1);
    const int e1 = g.addEdge(1, 2, 7);
    const int e2 = g.addEdge(1, 2, -3);

    CHECK_EQ(e0, 0);
    CHECK_EQ(e1, 1);
    CHECK_EQ(e2, 2);
    CHECK_EQ(g.edgeCount(), 3);

    CHECK_EQ(g.edge(e0).u, 0);
    CHECK_EQ(g.edge(e0).v, 1);
    CHECK_EQ(g.edge(e0).w, 1LL);
    CHECK_EQ(g.edge(e1).w, 7LL);
    CHECK_EQ(g.edge(e2).w, -3LL);
}

TEST(Graph_Adjacency_ListsIncidentEdgesInOrder) {
    Graph g(3);
    const int e0 = g.addEdge(0, 1);
    const int e1 = g.addEdge(1, 2, 5);
    const int e2 = g.addEdge(0, 2, 9);

    const std::vector<graphlib::EdgeRef>& adj0 = g.adjacent(0);
    CHECK_EQ(static_cast<int>(adj0.size()), 2);
    CHECK_EQ(adj0[0].to, 1);
    CHECK_EQ(adj0[0].edgeId, e0);
    CHECK_EQ(adj0[1].to, 2);
    CHECK_EQ(adj0[1].edgeId, e2);

    const std::vector<graphlib::EdgeRef>& adj1 = g.adjacent(1);
    CHECK_EQ(static_cast<int>(adj1.size()), 2);
    CHECK_EQ(adj1[0].to, 0);
    CHECK_EQ(adj1[0].edgeId, e0);
    CHECK_EQ(adj1[1].to, 2);
    CHECK_EQ(adj1[1].edgeId, e1);
}

TEST(Graph_Degree_CountsParallelEdgesAndSelfLoops) {
    Graph g(3);
    g.addEdge(0, 1);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(0, 0, 4);

    CHECK_EQ(g.degree(0), 4);  // 两条平行边 + 自环计 2 度
    CHECK_EQ(g.degree(1), 3);
    CHECK_EQ(g.degree(2), 1);
    CHECK_EQ(static_cast<int>(g.adjacent(0).size()), 4);
}

TEST(Graph_SelfLoop_AppearsTwiceInAdjacency) {
    Graph g(1);
    const int e = g.addEdge(0, 0, 5);
    const std::vector<graphlib::EdgeRef>& adj = g.adjacent(0);
    CHECK_EQ(static_cast<int>(adj.size()), 2);
    CHECK_EQ(adj[0].to, 0);
    CHECK_EQ(adj[0].edgeId, e);
    CHECK_EQ(adj[1].to, 0);
    CHECK_EQ(adj[1].edgeId, e);
}

TEST(Graph_IsSimple_DistinguishesLoopsAndParallelEdges) {
    Graph simple(3);
    simple.addEdge(0, 1);
    simple.addEdge(1, 2);
    simple.addEdge(0, 2);
    CHECK(simple.isSimple());

    Graph loop(1);
    loop.addEdge(0, 0);
    CHECK(!loop.isSimple());

    Graph parallel(2);
    parallel.addEdge(0, 1);
    parallel.addEdge(1, 0, 5);
    CHECK(!parallel.isSimple());
}

TEST(Graph_VertexInduced_RemapsAndFilters) {
    Graph g(4);
    g.addEdge(0, 2, 5);
    g.addEdge(1, 3, 7);
    g.addEdge(1, 2, 1);
    g.addEdge(0, 1, 2);

    const Graph sub = g.vertexInduced({1, 3});
    CHECK_EQ(sub.vertexCount(), 2);
    CHECK_EQ(sub.edgeCount(), 1);
    CHECK_EQ(sub.edge(0).u, 0);
    CHECK_EQ(sub.edge(0).v, 1);
    CHECK_EQ(sub.edge(0).w, 7LL);
}

TEST(Graph_VertexInduced_UsesFirstOccurrenceOrder) {
    Graph g(3);
    g.addEdge(0, 1, 4);
    g.addEdge(1, 2, 6);

    const Graph sub = g.vertexInduced({2, 0, 1});
    CHECK_EQ(sub.vertexCount(), 3);
    CHECK_EQ(sub.edgeCount(), 2);
    CHECK_EQ(sub.edge(0).u, 1);  // 原 (0,1) -> (1,2)
    CHECK_EQ(sub.edge(0).v, 2);
    CHECK_EQ(sub.edge(1).u, 2);  // 原 (1,2) -> (2,0)
    CHECK_EQ(sub.edge(1).v, 0);
}

TEST(Graph_VertexInduced_IgnoresDuplicatesAndKeepsIsolatedVertices) {
    Graph g(4);
    g.addEdge(0, 1, 2);

    const Graph sub = g.vertexInduced({1, 1, 0});
    CHECK_EQ(sub.vertexCount(), 2);
    CHECK_EQ(sub.edgeCount(), 1);
    CHECK_EQ(sub.edge(0).u, 1);
    CHECK_EQ(sub.edge(0).v, 0);

    const Graph isolated = g.vertexInduced({2, 3});
    CHECK_EQ(isolated.vertexCount(), 2);
    CHECK_EQ(isolated.edgeCount(), 0);
    CHECK_EQ(isolated.degree(0), 0);
    CHECK_EQ(isolated.degree(1), 0);
}

TEST(Graph_EdgeInduced_KeepsOnlyEndpointVertices) {
    Graph g(4);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(2, 3);

    const Graph sub = g.edgeInduced({1, 2});
    CHECK_EQ(sub.vertexCount(), 3);  // 端点 1,2,3 -> 0,1,2
    CHECK_EQ(sub.edgeCount(), 2);
    CHECK_EQ(sub.edge(0).u, 0);
    CHECK_EQ(sub.edge(0).v, 1);
    CHECK_EQ(sub.edge(1).u, 1);
    CHECK_EQ(sub.edge(1).v, 2);
}

TEST(Graph_EdgeInduced_PreservesRequestedOrder) {
    Graph g(3);
    g.addEdge(0, 1, 4);
    g.addEdge(1, 2, 6);

    const Graph sub = g.edgeInduced({1, 0});
    CHECK_EQ(sub.vertexCount(), 3);
    CHECK_EQ(sub.edgeCount(), 2);
    CHECK_EQ(sub.edge(0).u, 1);
    CHECK_EQ(sub.edge(0).v, 2);
    CHECK_EQ(sub.edge(0).w, 6LL);
    CHECK_EQ(sub.edge(1).u, 0);
    CHECK_EQ(sub.edge(1).v, 1);
    CHECK_EQ(sub.edge(1).w, 4LL);
}

TEST(Graph_EdgeInduced_EmptySelection_ReturnsEmptyGraph) {
    Graph g(3);
    g.addEdge(0, 1);
    const Graph sub = g.edgeInduced({});
    CHECK_EQ(sub.vertexCount(), 0);
    CHECK_EQ(sub.edgeCount(), 0);
}

TEST(Graph_EdgeInduced_RejectsDuplicateIds) {
    Graph g(2);
    g.addEdge(0, 1);
    CHECK_THROW((g.edgeInduced({0, 0})), std::invalid_argument);
}

TEST(Graph_Copy_IsIndependent) {
    Graph g(2);
    g.addEdge(0, 1, 3);

    Graph copy = g;
    copy.addVertex();
    copy.addEdge(1, 2, 4);

    CHECK_EQ(g.vertexCount(), 2);
    CHECK_EQ(g.edgeCount(), 1);
    CHECK_EQ(g.degree(1), 1);
    CHECK_EQ(g.edge(0).w, 3LL);

    CHECK_EQ(copy.vertexCount(), 3);
    CHECK_EQ(copy.edgeCount(), 2);
    CHECK_EQ(copy.degree(1), 2);
    CHECK_EQ(copy.edge(1).w, 4LL);
}

TEST(Graph_Move_PreservesState) {
    Graph g(2);
    g.addEdge(0, 1, 9);

    const Graph moved = std::move(g);
    CHECK_EQ(moved.vertexCount(), 2);
    CHECK_EQ(moved.edgeCount(), 1);
    CHECK_EQ(moved.edge(0).w, 9LL);
    CHECK_EQ(static_cast<int>(moved.adjacent(1).size()), 1);
}

TEST(Graph_InvalidIndices_Throw) {
    Graph g(2);
    CHECK_THROW(g.degree(2), std::out_of_range);
    CHECK_THROW(g.degree(-1), std::out_of_range);
    CHECK_THROW(g.adjacent(2), std::out_of_range);
    CHECK_THROW(g.edge(0), std::out_of_range);
    CHECK_THROW(g.addEdge(0, 2), std::out_of_range);
    CHECK_THROW(g.addEdge(-1, 0), std::out_of_range);
    CHECK_THROW(graphlib::Graph(-1), std::invalid_argument);
    CHECK_THROW((g.vertexInduced({0, 2})), std::out_of_range);
    CHECK_THROW(g.edgeInduced({0}), std::out_of_range);
}

// ---------------------------------------------------------------------------
// Digraph
// ---------------------------------------------------------------------------

TEST(Digraph_AddArc_SequentialIdsAndWeights) {
    Digraph d(3);
    const int a0 = d.addArc(0, 1);
    const int a1 = d.addArc(1, 2, 5);

    CHECK_EQ(a0, 0);
    CHECK_EQ(a1, 1);
    CHECK_EQ(d.arcCount(), 2);
    CHECK_EQ(d.arc(a0).from, 0);
    CHECK_EQ(d.arc(a0).to, 1);
    CHECK_EQ(d.arc(a0).w, 1LL);
    CHECK_EQ(d.arc(a1).w, 5LL);
}

TEST(Digraph_DegreesAndArcLists) {
    Digraph d(2);
    const int a0 = d.addArc(0, 1, 3);
    const int a1 = d.addArc(0, 1, 4);
    const int a2 = d.addArc(1, 1, 5);
    const int a3 = d.addArc(1, 0, 6);

    CHECK_EQ(d.outDegree(0), 2);
    CHECK_EQ(d.inDegree(0), 1);
    CHECK_EQ(d.outDegree(1), 2);
    CHECK_EQ(d.inDegree(1), 3);

    const std::vector<graphlib::ArcRef>& out0 = d.outArcs(0);
    CHECK_EQ(static_cast<int>(out0.size()), 2);
    CHECK_EQ(out0[0].to, 1);
    CHECK_EQ(out0[0].arcId, a0);
    CHECK_EQ(out0[1].arcId, a1);

    const std::vector<graphlib::InArcRef>& in1 = d.inArcs(1);
    CHECK_EQ(static_cast<int>(in1.size()), 3);
    CHECK_EQ(in1[0].from, 0);
    CHECK_EQ(in1[0].arcId, a0);
    CHECK_EQ(in1[1].arcId, a1);
    CHECK_EQ(in1[2].from, 1);  // 自环
    CHECK_EQ(in1[2].arcId, a2);

    const std::vector<graphlib::InArcRef>& in0 = d.inArcs(0);
    CHECK_EQ(static_cast<int>(in0.size()), 1);
    CHECK_EQ(in0[0].from, 1);
    CHECK_EQ(in0[0].arcId, a3);
}

TEST(Digraph_IsSimple_AllowsOppositeArcs) {
    Digraph d(2);
    d.addArc(0, 1);
    d.addArc(1, 0);
    CHECK(d.isSimple());

    d.addArc(0, 1);
    CHECK(!d.isSimple());

    Digraph loop(1);
    loop.addArc(0, 0);
    CHECK(!loop.isSimple());
}

TEST(Digraph_VertexInduced_RemapsArcs) {
    Digraph d(3);
    d.addArc(0, 1, 2);
    d.addArc(1, 2, 3);
    d.addArc(2, 0, 4);

    const Digraph sub = d.vertexInduced({2, 0});
    CHECK_EQ(sub.vertexCount(), 2);  // 2 -> 0, 0 -> 1
    CHECK_EQ(sub.arcCount(), 1);
    CHECK_EQ(sub.arc(0).from, 0);
    CHECK_EQ(sub.arc(0).to, 1);
    CHECK_EQ(sub.arc(0).w, 4LL);
}

TEST(Digraph_ArcInduced_PreservesOrderAndEndpoints) {
    Digraph d(3);
    d.addArc(0, 1, 2);
    d.addArc(1, 2, 3);
    d.addArc(2, 0, 4);

    const Digraph sub = d.arcInduced({2, 0});
    CHECK_EQ(sub.vertexCount(), 3);
    CHECK_EQ(sub.arcCount(), 2);
    CHECK_EQ(sub.arc(0).from, 2);
    CHECK_EQ(sub.arc(0).to, 0);
    CHECK_EQ(sub.arc(1).from, 0);
    CHECK_EQ(sub.arc(1).to, 1);

    const Digraph single = d.arcInduced({0});
    CHECK_EQ(single.vertexCount(), 2);
    CHECK_EQ(single.arcCount(), 1);
    CHECK_EQ(single.arc(0).from, 0);
    CHECK_EQ(single.arc(0).to, 1);
}

TEST(Digraph_ArcInduced_RejectsDuplicateIds) {
    Digraph d(2);
    d.addArc(0, 1);
    CHECK_THROW((d.arcInduced({0, 0})), std::invalid_argument);
}

TEST(Digraph_Copy_IsIndependent) {
    Digraph d(2);
    d.addArc(0, 1, 5);

    Digraph copy = d;
    copy.addVertex();
    copy.addArc(1, 2, 6);

    CHECK_EQ(d.vertexCount(), 2);
    CHECK_EQ(d.arcCount(), 1);
    CHECK_EQ(d.outDegree(0), 1);
    CHECK_EQ(d.outDegree(1), 0);
    CHECK_EQ(copy.vertexCount(), 3);
    CHECK_EQ(copy.arcCount(), 2);
    CHECK_EQ(copy.outDegree(1), 1);
    CHECK_EQ(copy.outDegree(2), 0);
}

TEST(Digraph_InvalidIndices_Throw) {
    Digraph d(2);
    CHECK_THROW(d.outDegree(2), std::out_of_range);
    CHECK_THROW(d.inDegree(-1), std::out_of_range);
    CHECK_THROW(d.outArcs(2), std::out_of_range);
    CHECK_THROW(d.inArcs(2), std::out_of_range);
    CHECK_THROW(d.arc(0), std::out_of_range);
    CHECK_THROW(d.addArc(0, 2), std::out_of_range);
    CHECK_THROW(graphlib::Digraph(-1), std::invalid_argument);
    CHECK_THROW((d.vertexInduced({0, 2})), std::out_of_range);
    CHECK_THROW(d.arcInduced({0}), std::out_of_range);
}

// ---------------------------------------------------------------------------
// DSU
// ---------------------------------------------------------------------------

TEST(DSU_UniteAndQuery) {
    DSU d(5);
    CHECK_EQ(d.componentCount(), 5);
    CHECK_EQ(d.size(), 5);

    CHECK(d.unite(0, 1));
    CHECK(!d.unite(1, 0));
    CHECK(d.same(0, 1));
    CHECK(!d.same(0, 2));

    CHECK(d.unite(3, 4));
    CHECK_EQ(d.componentCount(), 3);
    CHECK_EQ(d.componentSize(0), 2);
    CHECK_EQ(d.componentSize(3), 2);
    CHECK_EQ(d.componentSize(2), 1);
}

TEST(DSU_LongChain_CompressesPath) {
    const int n = 100000;
    DSU d(n);
    for (int i = 1; i < n; ++i) {
        d.unite(i - 1, i);
    }
    CHECK_EQ(d.componentCount(), 1);
    CHECK(d.same(0, n - 1));
    CHECK_EQ(d.componentSize(n - 1), n);
}

TEST(DSU_InvalidIndices_Throw) {
    DSU d(3);
    CHECK_THROW(d.find(-1), std::out_of_range);
    CHECK_THROW(d.find(3), std::out_of_range);
    CHECK_THROW(d.unite(0, 3), std::out_of_range);
    CHECK_THROW(d.same(0, -1), std::out_of_range);
    CHECK_THROW(d.componentSize(3), std::out_of_range);
    CHECK_THROW(graphlib::DSU(-1), std::invalid_argument);
}

// ---------------------------------------------------------------------------
// DistanceMatrix
// ---------------------------------------------------------------------------

TEST(DistanceMatrix_MakeAndFormat) {
    const graphlib::DistanceMatrix dm = graphlib::makeDistanceMatrix(3);
    CHECK_EQ(static_cast<int>(dm.size()), 3);
    CHECK_EQ(static_cast<int>(dm[0].size()), 3);
    CHECK_EQ(dm[1][2], graphlib::INF);

    CHECK_EQ(graphlib::formatDistance(graphlib::INF), std::string("INF"));
    CHECK_EQ(graphlib::formatDistance(graphlib::INF - 1), std::to_string(graphlib::INF - 1));
    CHECK_EQ(graphlib::formatDistance(-7), std::string("-7"));
    CHECK(graphlib::isFiniteDistance(0));
    CHECK(!graphlib::isFiniteDistance(graphlib::INF));

    CHECK_THROW(graphlib::makeDistanceMatrix(-1), std::invalid_argument);
}

TEST(DistanceMatrix_PrintUsesInfToken) {
    graphlib::DistanceMatrix dm = graphlib::makeDistanceMatrix(2);
    dm[0][0] = 0;
    dm[0][1] = 5;
    dm[1][0] = 5;
    dm[1][1] = 0;

    std::ostringstream out;
    graphlib::printDistanceMatrix(out, dm);
    CHECK_EQ(out.str(), std::string("0 5\n5 0\n"));

    const graphlib::DistanceMatrix unreachable = graphlib::makeDistanceMatrix(1);
    std::ostringstream out2;
    graphlib::printDistanceMatrix(out2, unreachable);
    CHECK_EQ(out2.str(), std::string("INF\n"));
}

// ---------------------------------------------------------------------------
// Result types
// ---------------------------------------------------------------------------

TEST(ResultTypes_DefaultsAreSane) {
    const graphlib::MatchingResult matching;
    CHECK_EQ(matching.size, 0);
    CHECK(matching.match.empty());
    CHECK(matching.edgeIds.empty());

    const graphlib::MSTResult mst;
    CHECK_EQ(mst.totalWeight, 0LL);
    CHECK(mst.connected);
    CHECK(mst.edgeIds.empty());

    const graphlib::EulerResult euler;
    CHECK(!euler.exists);
    CHECK(euler.vertices.empty());
    CHECK(euler.edgeIds.empty());

    const graphlib::FlowResult flow;
    CHECK_EQ(flow.value, 0LL);

    const graphlib::ShortestPathResult shortestPath;
    CHECK(!shortestPath.hasNegativeCycle);

    const graphlib::APSPResult allPairs;
    CHECK(!allPairs.hasNegativeCycle);

    const graphlib::SCCResult scc;
    CHECK_EQ(scc.componentCount, 0);

    const graphlib::EdgeColoringResult edgeColoring;
    CHECK_EQ(edgeColoring.colorCount, 0);

    const graphlib::VertexColoringResult vertexColoring;
    CHECK_EQ(vertexColoring.colorCount, 0);

    const graphlib::DFSResult dfs;
    CHECK(dfs.order.empty());
    CHECK(dfs.parent.empty());
    CHECK(dfs.dfn.empty());
}
