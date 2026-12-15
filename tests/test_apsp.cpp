#include "graphlib/core/digraph.hpp"
#include "graphlib/core/distance_matrix.hpp"
#include "graphlib/core/graph.hpp"
#include "graphlib/core/result_types.hpp"
#include "graphlib/shortest_path/all_pairs_solver.hpp"
#include "graphlib/shortest_path/dijkstra.hpp"
#include "graphlib/shortest_path/extend_shortest_paths.hpp"
#include "graphlib/shortest_path/faster_apsp.hpp"
#include "graphlib/shortest_path/floyd_warshall.hpp"
#include "graphlib/shortest_path/johnson.hpp"
#include "graphlib/shortest_path/slow_apsp.hpp"
#include "graphlib/shortest_path/transitive_closure.hpp"
#include "test_framework.hpp"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <queue>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

using graphlib::APSPResult;
using graphlib::Arc;
using graphlib::BooleanMatrix;
using graphlib::Dijkstra;
using graphlib::Digraph;
using graphlib::DistanceMatrix;
using graphlib::Edge;
using graphlib::ExtendShortestPaths;
using graphlib::FasterAPSP;
using graphlib::FloydWarshall;
using graphlib::Graph;
using graphlib::INF;
using graphlib::JohnsonAPSP;
using graphlib::SlowAPSP;
using graphlib::TransitiveClosure;
using graphlib::TransitiveClosureResult;
using graphlib::Weight;

TEST_GROUP("apsp")

namespace {

constexpr unsigned kSeed = 20261213u;
using Matrix = DistanceMatrix;

void checkMatrix(const Matrix& actual, const Matrix& expected) {
    CHECK_EQ(actual.size(), expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i) {
        CHECK_EQ(actual[i].size(), expected[i].size());
        for (std::size_t j = 0; j < expected[i].size(); ++j) {
            CHECK_EQ(actual[i][j], expected[i][j]);
        }
    }
}

void checkBooleanMatrix(const BooleanMatrix& actual, const BooleanMatrix& expected) {
    CHECK_EQ(actual.size(), expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i) {
        CHECK_EQ(actual[i].size(), expected[i].size());
        for (std::size_t j = 0; j < expected[i].size(); ++j) {
            CHECK_EQ(actual[i][j], expected[i][j]);
        }
    }
}

void checkAPSP(const APSPResult& result, const Matrix& expected, bool expectedNegativeCycle = false) {
    CHECK_EQ(result.hasNegativeCycle, expectedNegativeCycle);
    if (!expectedNegativeCycle) {
        checkMatrix(result.dist, expected);
    }
}

bool hasNegativeDiagonal(const Matrix& matrix) {
    for (std::size_t i = 0; i < matrix.size(); ++i) {
        if (matrix[i][i] < 0) {
            return true;
        }
    }
    return false;
}

Matrix floydReferenceGraph(const Graph& g) {
    const int n = g.vertexCount();
    Matrix dist(static_cast<std::size_t>(n), std::vector<Weight>(static_cast<std::size_t>(n), INF));
    for (int i = 0; i < n; ++i) {
        dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)] = 0;
    }
    for (const Edge& edge : g.edges()) {
        const std::size_t u = static_cast<std::size_t>(edge.u);
        const std::size_t v = static_cast<std::size_t>(edge.v);
        dist[u][v] = std::min(dist[u][v], edge.w);
        dist[v][u] = std::min(dist[v][u], edge.w);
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
                const Weight candidate = dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(k)] +
                                         dist[static_cast<std::size_t>(k)][static_cast<std::size_t>(j)];
                if (candidate < dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)]) {
                    dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] = candidate;
                }
            }
        }
    }
    return dist;
}

Matrix floydReferenceDigraph(const Digraph& g) {
    const int n = g.vertexCount();
    Matrix dist(static_cast<std::size_t>(n), std::vector<Weight>(static_cast<std::size_t>(n), INF));
    for (int i = 0; i < n; ++i) {
        dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)] = 0;
    }
    for (const Arc& arc : g.arcs()) {
        const std::size_t u = static_cast<std::size_t>(arc.from);
        const std::size_t v = static_cast<std::size_t>(arc.to);
        dist[u][v] = std::min(dist[u][v], arc.w);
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
                const Weight candidate = dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(k)] +
                                         dist[static_cast<std::size_t>(k)][static_cast<std::size_t>(j)];
                if (candidate < dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)]) {
                    dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] = candidate;
                }
            }
        }
    }
    return dist;
}

Matrix allPairsDijkstraGraph(const Graph& g) {
    Matrix result;
    const int n = g.vertexCount();
    Dijkstra solver;
    for (int source = 0; source < n; ++source) {
        result.push_back(solver.solve(g, source).dist);
    }
    return result;
}

Matrix allPairsDijkstraDigraph(const Digraph& g) {
    Matrix result;
    const int n = g.vertexCount();
    Dijkstra solver;
    for (int source = 0; source < n; ++source) {
        result.push_back(solver.solve(g, source).dist);
    }
    return result;
}

BooleanMatrix bfsReachabilityGraph(const Graph& g) {
    const int n = g.vertexCount();
    BooleanMatrix result(static_cast<std::size_t>(n), std::vector<char>(static_cast<std::size_t>(n), 0));
    for (int source = 0; source < n; ++source) {
        std::vector<char> seen(static_cast<std::size_t>(n), 0);
        std::queue<int> queue;
        seen[static_cast<std::size_t>(source)] = 1;
        queue.push(source);
        while (!queue.empty()) {
            const int u = queue.front();
            queue.pop();
            result[static_cast<std::size_t>(source)][static_cast<std::size_t>(u)] = 1;
            for (const graphlib::EdgeRef& edge : g.adjacent(u)) {
                if (seen[static_cast<std::size_t>(edge.to)] == 0) {
                    seen[static_cast<std::size_t>(edge.to)] = 1;
                    queue.push(edge.to);
                }
            }
        }
    }
    return result;
}

BooleanMatrix bfsReachabilityDigraph(const Digraph& g) {
    const int n = g.vertexCount();
    BooleanMatrix result(static_cast<std::size_t>(n), std::vector<char>(static_cast<std::size_t>(n), 0));
    for (int source = 0; source < n; ++source) {
        std::vector<char> seen(static_cast<std::size_t>(n), 0);
        std::queue<int> queue;
        seen[static_cast<std::size_t>(source)] = 1;
        queue.push(source);
        while (!queue.empty()) {
            const int u = queue.front();
            queue.pop();
            result[static_cast<std::size_t>(source)][static_cast<std::size_t>(u)] = 1;
            for (const graphlib::ArcRef& arc : g.outArcs(u)) {
                if (seen[static_cast<std::size_t>(arc.to)] == 0) {
                    seen[static_cast<std::size_t>(arc.to)] = 1;
                    queue.push(arc.to);
                }
            }
        }
    }
    return result;
}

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

Graph randomGraph(std::mt19937& rng, int n, int m, int minWeight, int maxWeight) {
    Graph g(n);
    if (n <= 0) {
        return g;
    }
    std::uniform_int_distribution<int> vertex(0, n - 1);
    std::uniform_int_distribution<int> weight(minWeight, maxWeight);
    for (int i = 0; i < m; ++i) {
        g.addEdge(vertex(rng), vertex(rng), weight(rng));
    }
    return g;
}

Digraph randomDigraph(std::mt19937& rng, int n, int m, int minWeight, int maxWeight) {
    Digraph g(n);
    if (n <= 0) {
        return g;
    }
    std::uniform_int_distribution<int> vertex(0, n - 1);
    std::uniform_int_distribution<int> weight(minWeight, maxWeight);
    for (int i = 0; i < m; ++i) {
        g.addArc(vertex(rng), vertex(rng), weight(rng));
    }
    return g;
}

Digraph randomDag(std::mt19937& rng, int n, int extraArcs, int minWeight, int maxWeight) {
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
        int u = vertex(rng);
        int v = vertex(rng);
        if (u == v) {
            continue;
        }
        if (u > v) {
            std::swap(u, v);
        }
        g.addArc(u, v, weight(rng));
    }
    return g;
}

}  // namespace

TEST(Extend_EmptyMatrices_ReturnsEmpty) {
    const Matrix result = ExtendShortestPaths::extend(Matrix{}, Matrix{});
    CHECK(result.empty());
}

TEST(Extend_TwoByTwo_MinPlus) {
    const Matrix left = {{0, 3}, {INF, 0}};
    const Matrix right = {{0, 2}, {4, 0}};
    const Matrix expected = {{0, 2}, {4, 0}};
    checkMatrix(ExtendShortestPaths::extend(left, right), expected);
}

TEST(Extend_Identity_ReturnsSameMatrix) {
    const Matrix left = {{0, 5, INF}, {INF, 0, -2}, {3, INF, 0}};
    const Matrix identity = {{0, INF, INF}, {INF, 0, INF}, {INF, INF, 0}};
    checkMatrix(ExtendShortestPaths::extend(left, identity), left);
}

TEST(Extend_INF_DoesNotOverflow) {
    const Matrix left = {{0, INF}, {INF, 0}};
    const Matrix right = {{0, -5}, {INF, 0}};
    const Matrix expected = {{0, -5}, {INF, 0}};
    checkMatrix(ExtendShortestPaths::extend(left, right), expected);
}

TEST(Extend_OverflowCandidate_Throws) {
    const Matrix left = {{0, INF - 10}, {INF, 0}};
    const Matrix right = {{0, INF}, {100, INF}};
    CHECK_THROW(ExtendShortestPaths::extend(left, right), std::overflow_error);
}

TEST(Extend_NonSquare_Throws) {
    CHECK_THROW(ExtendShortestPaths::extend(Matrix{{0, 1}, {2}}, Matrix{{0, INF}, {INF, 0}}),
                std::invalid_argument);
}

TEST(Extend_DimensionMismatch_Throws) {
    CHECK_THROW(ExtendShortestPaths::extend(Matrix{{0}}, Matrix{{0, INF}, {INF, 0}}),
                std::invalid_argument);
}

TEST(Extend_NegativeValues_Works) {
    const Matrix left = {{0, -2}, {INF, 0}};
    const Matrix right = {{0, 5}, {3, 0}};
    const Matrix expected = {{0, -2}, {3, 0}};
    checkMatrix(ExtendShortestPaths::extend(left, right), expected);
}

TEST(Extend_FunctionObject_MatchesStatic) {
    const Matrix left = {{0, 2}, {INF, 0}};
    const Matrix right = {{0, 1}, {3, 0}};
    checkMatrix(ExtendShortestPaths{}(left, right), ExtendShortestPaths::extend(left, right));
    checkMatrix(ExtendShortestPaths{}.solve(left, right), ExtendShortestPaths::extend(left, right));
}

TEST(Slow_EmptyGraph_EmptyMatrix) {
    const APSPResult result = SlowAPSP{}.solve(Graph(0));
    CHECK(result.dist.empty());
    CHECK(!result.hasNegativeCycle);
}

TEST(Slow_SingleVertex_Zero) {
    const APSPResult result = SlowAPSP{}.solve(Graph(1));
    const Matrix expected = {{0}};
    checkAPSP(result, expected);
}

TEST(Slow_PathGraph_Distances) {
    const Graph g = makeUndirectedPath({2, 3});
    const Matrix expected = {{0, 2, 5}, {2, 0, 3}, {5, 3, 0}};
    checkAPSP(SlowAPSP{}.solve(g), expected);
}

TEST(Slow_DisconnectedGraph_INF) {
    Graph g(4);
    g.addEdge(0, 1, 4);
    g.addEdge(2, 3, 7);
    const Matrix expected = {{0, 4, INF, INF},
                             {4, 0, INF, INF},
                             {INF, INF, 0, 7},
                             {INF, INF, 7, 0}};
    checkAPSP(SlowAPSP{}.solve(g), expected);
}

TEST(Slow_ParallelEdges_UsesMinimum) {
    Graph g(2);
    g.addEdge(0, 1, 9);
    g.addEdge(0, 1, 2);
    const Matrix expected = {{0, 2}, {2, 0}};
    checkAPSP(SlowAPSP{}.solve(g), expected);
}

TEST(Slow_PositiveSelfLoop_Ignored) {
    Graph g(2);
    g.addEdge(0, 0, 7);
    g.addEdge(0, 1, 1);
    const Matrix expected = {{0, 1}, {1, 0}};
    checkAPSP(SlowAPSP{}.solve(g), expected);
}

TEST(Slow_RandomNonNegativeGraph_MatchesFloyd) {
    std::mt19937 rng(kSeed);
    for (int trial = 0; trial < 40; ++trial) {
        const int n = 1 + static_cast<int>(rng() % 6);
        const int m = static_cast<int>(rng() % 12);
        const Graph g = randomGraph(rng, n, m, 0, 9);
        checkMatrix(SlowAPSP{}.solve(g).dist, floydReferenceGraph(g));
    }
}

TEST(Slow_RandomDag_MatchesFloyd) {
    std::mt19937 rng(kSeed + 1);
    for (int trial = 0; trial < 40; ++trial) {
        const int n = 1 + static_cast<int>(rng() % 6);
        const int m = static_cast<int>(rng() % 10);
        const Digraph g = randomDag(rng, n, m, -5, 5);
        checkMatrix(SlowAPSP{}.solve(g).dist, floydReferenceDigraph(g));
    }
}

TEST(Slow_AllPairsPolymorphism) {
    const Graph g = makeUndirectedPath({4, 1});
    std::unique_ptr<graphlib::AllPairsSolver> solver = std::make_unique<SlowAPSP>();
    checkMatrix(solver->solve(g).dist, floydReferenceGraph(g));
}

TEST(Faster_EmptyGraph_EmptyMatrix) {
    const APSPResult result = FasterAPSP{}.solve(Graph(0));
    CHECK(result.dist.empty());
}

TEST(Faster_SingleVertex_Zero) {
    checkMatrix(FasterAPSP{}.solve(Graph(1)).dist, Matrix{{0}});
}

TEST(Faster_PathGraph_Distances) {
    const Graph g = makeUndirectedPath({2, 3});
    const Matrix expected = {{0, 2, 5}, {2, 0, 3}, {5, 3, 0}};
    checkMatrix(FasterAPSP{}.solve(g).dist, expected);
}

TEST(Faster_DisconnectedGraph_INF) {
    Graph g(3);
    g.addEdge(0, 1, 8);
    const Matrix expected = {{0, 8, INF}, {8, 0, INF}, {INF, INF, 0}};
    checkMatrix(FasterAPSP{}.solve(g).dist, expected);
}

TEST(Faster_RandomNonNegativeGraph_MatchesFloyd) {
    std::mt19937 rng(kSeed + 2);
    for (int trial = 0; trial < 50; ++trial) {
        const int n = 1 + static_cast<int>(rng() % 7);
        const int m = static_cast<int>(rng() % 15);
        const Graph g = randomGraph(rng, n, m, 0, 9);
        checkMatrix(FasterAPSP{}.solve(g).dist, floydReferenceGraph(g));
    }
}

TEST(Faster_RandomDag_MatchesFloyd) {
    std::mt19937 rng(kSeed + 3);
    for (int trial = 0; trial < 50; ++trial) {
        const int n = 1 + static_cast<int>(rng() % 7);
        const int m = static_cast<int>(rng() % 12);
        const Digraph g = randomDag(rng, n, m, -5, 5);
        checkMatrix(FasterAPSP{}.solve(g).dist, floydReferenceDigraph(g));
    }
}

TEST(Faster_AllPairsPolymorphism) {
    const Digraph g = makeDirectedPath({3, -2});
    std::unique_ptr<graphlib::DirectedAllPairsSolver> solver = std::make_unique<FasterAPSP>();
    checkMatrix(solver->solve(g).dist, floydReferenceDigraph(g));
}

TEST(Floyd_EmptyGraph_EmptyMatrix) {
    const APSPResult result = FloydWarshall{}.solve(Graph(0));
    CHECK(result.dist.empty());
    CHECK(!result.hasNegativeCycle);
}

TEST(Floyd_SingleVertex_Zero) {
    checkMatrix(FloydWarshall{}.solve(Graph(1)).dist, Matrix{{0}});
}

TEST(Floyd_UndirectedPath_Distances) {
    const Graph g = makeUndirectedPath({2, 3, 1});
    const Matrix expected = {{0, 2, 5, 6}, {2, 0, 3, 4}, {5, 3, 0, 1}, {6, 4, 1, 0}};
    checkAPSP(FloydWarshall{}.solve(g), expected);
}

TEST(Floyd_DirectedPath_Distances) {
    const Digraph g = makeDirectedPath({2, 3});
    const Matrix expected = {{0, 2, 5}, {INF, 0, 3}, {INF, INF, 0}};
    checkAPSP(FloydWarshall{}.solve(g), expected);
}

TEST(Floyd_DirectedNegativeDag_Distances) {
    Digraph g(4);
    g.addArc(0, 1, 2);
    g.addArc(0, 2, 3);
    g.addArc(1, 2, -4);
    g.addArc(1, 3, 5);
    g.addArc(2, 3, 1);
    checkAPSP(FloydWarshall{}.solve(g), floydReferenceDigraph(g));
}

TEST(Floyd_DirectedNegativeCycle_Flagged) {
    Digraph g(3);
    g.addArc(0, 1, 1);
    g.addArc(1, 2, -3);
    g.addArc(2, 0, 1);
    const APSPResult result = FloydWarshall{}.solve(g);
    CHECK(result.hasNegativeCycle);
    CHECK(result.dist[0][0] < 0);
}

TEST(Floyd_UndirectedNegativeEdge_Flagged) {
    Graph g(2);
    g.addEdge(0, 1, -2);
    CHECK(FloydWarshall{}.solve(g).hasNegativeCycle);
}

TEST(Floyd_NegativeSelfLoop_Flagged) {
    Graph g(1);
    g.addEdge(0, 0, -1);
    CHECK(FloydWarshall{}.solve(g).hasNegativeCycle);
}

TEST(Floyd_ParallelEdges_UsesMinimum) {
    Digraph g(2);
    g.addArc(0, 1, 8);
    g.addArc(0, 1, -2);
    const Matrix expected = {{0, -2}, {INF, 0}};
    checkAPSP(FloydWarshall{}.solve(g), expected);
}

TEST(Floyd_DisconnectedGraph_INF) {
    Graph g(4);
    g.addEdge(0, 2, 2);
    g.addEdge(1, 3, 3);
    const Matrix expected = {{0, INF, 2, INF},
                             {INF, 0, INF, 3},
                             {2, INF, 0, INF},
                             {INF, 3, INF, 0}};
    checkAPSP(FloydWarshall{}.solve(g), expected);
}

TEST(Floyd_RandomNonNegativeGraph_MatchesDijkstra) {
    std::mt19937 rng(kSeed + 4);
    for (int trial = 0; trial < 60; ++trial) {
        const int n = 1 + static_cast<int>(rng() % 7);
        const int m = static_cast<int>(rng() % 15);
        const Graph g = randomGraph(rng, n, m, 0, 9);
        checkMatrix(FloydWarshall{}.solve(g).dist, allPairsDijkstraGraph(g));
    }
}

TEST(Floyd_RandomNonNegativeDigraph_MatchesDijkstra) {
    std::mt19937 rng(kSeed + 5);
    for (int trial = 0; trial < 60; ++trial) {
        const int n = 1 + static_cast<int>(rng() % 7);
        const int m = static_cast<int>(rng() % 15);
        const Digraph g = randomDigraph(rng, n, m, 0, 9);
        checkMatrix(FloydWarshall{}.solve(g).dist, allPairsDijkstraDigraph(g));
    }
}

TEST(Floyd_RandomNegativeDigraph_MatchesReference) {
    std::mt19937 rng(kSeed + 6);
    for (int trial = 0; trial < 80; ++trial) {
        const int n = 1 + static_cast<int>(rng() % 6);
        const int m = static_cast<int>(rng() % 12);
        const Digraph g = randomDigraph(rng, n, m, -4, 5);
        const Matrix expected = floydReferenceDigraph(g);
        const bool negative = hasNegativeDiagonal(expected);
        checkAPSP(FloydWarshall{}.solve(g), expected, negative);
    }
}

TEST(TransitiveClosure_EmptyGraph_EmptyMatrix) {
    const TransitiveClosureResult result = TransitiveClosure{}.solve(Graph(0));
    CHECK(result.reachable.empty());
}

TEST(TransitiveClosure_SingleVertex_Diagonal) {
    checkBooleanMatrix(TransitiveClosure{}.solve(Graph(1)).reachable, BooleanMatrix{{1}});
}

TEST(TransitiveClosure_DirectedPath) {
    const Digraph g = makeDirectedPath({1, 1});
    const BooleanMatrix expected = {{1, 1, 1}, {0, 1, 1}, {0, 0, 1}};
    checkBooleanMatrix(TransitiveClosure{}.solve(g).reachable, expected);
}

TEST(TransitiveClosure_DirectedCycle) {
    Digraph g(3);
    g.addArc(0, 1);
    g.addArc(1, 2);
    g.addArc(2, 0);
    const BooleanMatrix expected(3, std::vector<char>(3, 1));
    checkBooleanMatrix(TransitiveClosure{}.solve(g).reachable, expected);
}

TEST(TransitiveClosure_UndirectedConnected) {
    const Graph g = makeUndirectedPath({1, 1});
    const BooleanMatrix expected(3, std::vector<char>(3, 1));
    checkBooleanMatrix(TransitiveClosure{}.solve(g).reachable, expected);
}

TEST(TransitiveClosure_Disconnected) {
    Graph g(4);
    g.addEdge(0, 1);
    const BooleanMatrix expected = {{1, 1, 0, 0},
                                    {1, 1, 0, 0},
                                    {0, 0, 1, 0},
                                    {0, 0, 0, 1}};
    checkBooleanMatrix(TransitiveClosure{}.solve(g).reachable, expected);
}

TEST(TransitiveClosure_SelfLoopAndParallel) {
    Digraph g(3);
    g.addArc(0, 0);
    g.addArc(0, 1);
    g.addArc(0, 1);
    g.addArc(1, 2);
    const BooleanMatrix expected = {{1, 1, 1}, {0, 1, 1}, {0, 0, 1}};
    checkBooleanMatrix(TransitiveClosure{}.solve(g).reachable, expected);
}

TEST(TransitiveClosure_RandomDigraph_MatchesBfs) {
    std::mt19937 rng(kSeed + 7);
    for (int trial = 0; trial < 80; ++trial) {
        const int n = 1 + static_cast<int>(rng() % 7);
        const int m = static_cast<int>(rng() % 15);
        const Digraph g = randomDigraph(rng, n, m, 0, 5);
        checkBooleanMatrix(TransitiveClosure{}.solve(g).reachable, bfsReachabilityDigraph(g));
    }
}

TEST(TransitiveClosure_RandomGraph_MatchesBfs) {
    std::mt19937 rng(kSeed + 8);
    for (int trial = 0; trial < 80; ++trial) {
        const int n = 1 + static_cast<int>(rng() % 7);
        const int m = static_cast<int>(rng() % 15);
        const Graph g = randomGraph(rng, n, m, 0, 5);
        checkBooleanMatrix(TransitiveClosure{}.solve(g).reachable, bfsReachabilityGraph(g));
    }
}

TEST(Johnson_EmptyGraph_EmptyMatrix) {
    const APSPResult result = JohnsonAPSP{}.solve(Graph(0));
    CHECK(result.dist.empty());
    CHECK(!result.hasNegativeCycle);
}

TEST(Johnson_SingleVertex_Zero) {
    checkMatrix(JohnsonAPSP{}.solve(Graph(1)).dist, Matrix{{0}});
}

TEST(Johnson_UndirectedNonNegative_MatchesDijkstra) {
    const Graph g = makeUndirectedPath({2, 3});
    checkMatrix(JohnsonAPSP{}.solve(g).dist, allPairsDijkstraGraph(g));
}

TEST(Johnson_DirectedNonNegative_MatchesDijkstra) {
    const Digraph g = makeDirectedPath({2, 3});
    checkMatrix(JohnsonAPSP{}.solve(g).dist, allPairsDijkstraDigraph(g));
}

TEST(Johnson_DirectedNegativeDag_MatchesFloyd) {
    Digraph g(4);
    g.addArc(0, 1, 2);
    g.addArc(0, 2, 3);
    g.addArc(1, 2, -4);
    g.addArc(1, 3, 5);
    g.addArc(2, 3, 1);
    checkMatrix(JohnsonAPSP{}.solve(g).dist, floydReferenceDigraph(g));
}

TEST(Johnson_DirectedNegativeCycle_Flagged) {
    Digraph g(3);
    g.addArc(0, 1, 1);
    g.addArc(1, 2, -3);
    g.addArc(2, 0, 1);
    const APSPResult result = JohnsonAPSP{}.solve(g);
    CHECK(result.hasNegativeCycle);
    CHECK_EQ(result.dist.size(), static_cast<std::size_t>(3));
}

TEST(Johnson_UndirectedNegativeEdge_Flagged) {
    Graph g(2);
    g.addEdge(0, 1, -2);
    CHECK(JohnsonAPSP{}.solve(g).hasNegativeCycle);
}

TEST(Johnson_DisconnectedGraph_INF) {
    Graph g(4);
    g.addEdge(0, 1, 3);
    const Matrix expected = {{0, 3, INF, INF},
                             {3, 0, INF, INF},
                             {INF, INF, 0, INF},
                             {INF, INF, INF, 0}};
    checkAPSP(JohnsonAPSP{}.solve(g), expected);
}

TEST(Johnson_ParallelEdges_UsesMinimum) {
    Digraph g(2);
    g.addArc(0, 1, 9);
    g.addArc(0, 1, 2);
    const Matrix expected = {{0, 2}, {INF, 0}};
    checkAPSP(JohnsonAPSP{}.solve(g), expected);
}

TEST(Johnson_RandomNonNegativeGraph_MatchesDijkstra) {
    std::mt19937 rng(kSeed + 9);
    for (int trial = 0; trial < 60; ++trial) {
        const int n = 1 + static_cast<int>(rng() % 7);
        const int m = static_cast<int>(rng() % 15);
        const Graph g = randomGraph(rng, n, m, 0, 9);
        checkMatrix(JohnsonAPSP{}.solve(g).dist, allPairsDijkstraGraph(g));
    }
}

TEST(Johnson_RandomNegativeDag_MatchesFloyd) {
    std::mt19937 rng(kSeed + 10);
    for (int trial = 0; trial < 80; ++trial) {
        const int n = 1 + static_cast<int>(rng() % 7);
        const int m = static_cast<int>(rng() % 12);
        const Digraph g = randomDag(rng, n, m, -5, 5);
        checkMatrix(JohnsonAPSP{}.solve(g).dist, floydReferenceDigraph(g));
    }
}

TEST(Johnson_RandomDigraph_MatchesReference) {
    std::mt19937 rng(kSeed + 11);
    for (int trial = 0; trial < 80; ++trial) {
        const int n = 1 + static_cast<int>(rng() % 6);
        const int m = static_cast<int>(rng() % 12);
        const Digraph g = randomDigraph(rng, n, m, -4, 5);
        const Matrix expected = floydReferenceDigraph(g);
        const bool negative = hasNegativeDiagonal(expected);
        checkAPSP(JohnsonAPSP{}.solve(g), expected, negative);
    }
}

TEST(Johnson_AllPairsPolymorphism) {
    const Graph g = makeUndirectedPath({1, 2});
    std::unique_ptr<graphlib::AllPairsSolver> solver = std::make_unique<JohnsonAPSP>();
    checkMatrix(solver->solve(g).dist, allPairsDijkstraGraph(g));
}

TEST(APSP_NonNegativeGraph_AllAlgorithmsAgree) {
    std::mt19937 rng(kSeed + 12);
    for (int trial = 0; trial < 30; ++trial) {
        const int n = 1 + static_cast<int>(rng() % 6);
        const int m = static_cast<int>(rng() % 12);
        const Graph g = randomGraph(rng, n, m, 0, 9);
        const Matrix expected = floydReferenceGraph(g);
        checkMatrix(SlowAPSP{}.solve(g).dist, expected);
        checkMatrix(FasterAPSP{}.solve(g).dist, expected);
        checkMatrix(FloydWarshall{}.solve(g).dist, expected);
        checkMatrix(JohnsonAPSP{}.solve(g).dist, expected);
    }
}

TEST(APSP_NegativeDag_FloydAndJohnsonAgree) {
    std::mt19937 rng(kSeed + 13);
    for (int trial = 0; trial < 30; ++trial) {
        const int n = 1 + static_cast<int>(rng() % 7);
        const int m = static_cast<int>(rng() % 12);
        const Digraph g = randomDag(rng, n, m, -5, 5);
        const Matrix expected = floydReferenceDigraph(g);
        checkMatrix(FloydWarshall{}.solve(g).dist, expected);
        checkMatrix(JohnsonAPSP{}.solve(g).dist, expected);
    }
}

TEST(APSP_SlowFasterFloyd_AgreeOnSmallGraphs) {
    std::mt19937 rng(kSeed + 14);
    for (int trial = 0; trial < 30; ++trial) {
        const int n = 1 + static_cast<int>(rng() % 5);
        const int m = static_cast<int>(rng() % 10);
        const Graph g = randomGraph(rng, n, m, 0, 9);
        const Matrix expected = floydReferenceGraph(g);
        checkMatrix(SlowAPSP{}.solve(g).dist, expected);
        checkMatrix(FasterAPSP{}.solve(g).dist, expected);
        checkMatrix(FloydWarshall{}.solve(g).dist, expected);
    }
}

// ---------------------------------------------------------------------------
// 极值权值：和接近 INF 但仍可表示。
// ---------------------------------------------------------------------------

TEST(Floyd_ExtremePositiveWeights_NearInf) {
    const Weight huge = INF / 8;
    Graph g(4);
    g.addEdge(0, 1, huge);
    g.addEdge(1, 2, huge);
    g.addEdge(2, 3, huge);

    const APSPResult result = FloydWarshall{}.solve(g);
    CHECK(!result.hasNegativeCycle);
    CHECK_EQ(result.dist[0][3], 3 * huge);
    CHECK_EQ(result.dist[3][0], 3 * huge);
    CHECK_EQ(result.dist[0][0], 0);
    CHECK_EQ(result.dist[1][3], 2 * huge);
}

TEST(Floyd_ExtremeNegativeWeights_NoNegativeCycle) {
    const Weight huge = INF / 8;
    Digraph g(4);
    g.addArc(0, 1, -huge);
    g.addArc(1, 2, -huge);
    g.addArc(2, 3, -huge);

    const APSPResult result = FloydWarshall{}.solve(g);
    CHECK(!result.hasNegativeCycle);
    CHECK_EQ(result.dist[0][3], -3 * huge);
    CHECK_EQ(result.dist[0][0], 0);
}

TEST(Johnson_ExtremeWeights_MatchesFloyd) {
    const Weight huge = INF / 8;

    Graph undirected(4);
    undirected.addEdge(0, 1, huge);
    undirected.addEdge(1, 2, huge);
    undirected.addEdge(2, 3, huge);
    checkMatrix(JohnsonAPSP{}.solve(undirected).dist, FloydWarshall{}.solve(undirected).dist);

    Digraph directed(4);
    directed.addArc(0, 1, -huge);
    directed.addArc(1, 2, -huge);
    directed.addArc(2, 3, -huge);
    checkMatrix(JohnsonAPSP{}.solve(directed).dist, FloydWarshall{}.solve(directed).dist);
}

// ---------------------------------------------------------------------------
// 距离上界：有限松弛和越出 (-INF, INF) 时统一抛 std::overflow_error。
// ---------------------------------------------------------------------------

TEST(SlowAPSP_DistanceOverflow_Throws) {
    const Weight huge = INF / 2 + 1;
    Graph g(3);
    g.addEdge(0, 1, huge);
    g.addEdge(1, 2, huge);
    CHECK_THROW(SlowAPSP{}.solve(g), std::overflow_error);
}

TEST(FasterAPSP_DistanceOverflow_Throws) {
    const Weight huge = INF / 2 + 1;
    Graph g(3);
    g.addEdge(0, 1, huge);
    g.addEdge(1, 2, huge);
    CHECK_THROW(FasterAPSP{}.solve(g), std::overflow_error);
}

TEST(Floyd_DistanceOverflow_Throws) {
    const Weight huge = INF / 2 + 1;
    Graph g(3);
    g.addEdge(0, 1, huge);
    g.addEdge(1, 2, huge);
    CHECK_THROW(FloydWarshall{}.solve(g), std::overflow_error);

    Graph hugeEdge(2);
    hugeEdge.addEdge(0, 1, INF);
    CHECK_THROW(FloydWarshall{}.solve(hugeEdge), std::overflow_error);
}

TEST(Johnson_DistanceOverflow_Throws) {
    const Weight huge = INF / 2 + 1;
    Graph undirected(3);
    undirected.addEdge(0, 1, huge);
    undirected.addEdge(1, 2, huge);
    CHECK_THROW(JohnsonAPSP{}.solve(undirected), std::overflow_error);

    Digraph directed(3);
    directed.addArc(0, 1, huge);
    directed.addArc(1, 2, huge);
    CHECK_THROW(JohnsonAPSP{}.solve(directed), std::overflow_error);
}
