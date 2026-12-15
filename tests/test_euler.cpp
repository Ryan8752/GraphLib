#include "graphlib/core/graph.hpp"
#include "graphlib/euler/euler_partition.hpp"
#include "graphlib/euler/euler_trail.hpp"
#include "graphlib/euler/fleury.hpp"
#include "graphlib/euler/hierholzer.hpp"
#include "test_framework.hpp"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <memory>
#include <random>
#include <utility>
#include <vector>

using graphlib::analyzeEulerTrail;
using graphlib::Edge;
using graphlib::EdgeRef;
using graphlib::EulerPartition;
using graphlib::EulerPartitionResult;
using graphlib::EulerResult;
using graphlib::EulerTrailAnalysis;
using graphlib::EulerTrailSegment;
using graphlib::EulerTrailSolver;
using graphlib::FleuryEulerTrail;
using graphlib::Graph;
using graphlib::HierholzerEulerTrail;

TEST_GROUP("euler")

namespace {

constexpr unsigned kSeed = 20261213u;

Graph makePath(int n) {
    Graph g(n);
    for (int i = 0; i + 1 < n; ++i) {
        g.addEdge(i, i + 1);
    }
    return g;
}

Graph makeCycle(int n) {
    Graph g(n);
    for (int i = 0; i < n; ++i) {
        g.addEdge(i, (i + 1) % n);
    }
    return g;
}

Graph makeStar(int n) {
    Graph g(n);
    for (int i = 1; i < n; ++i) {
        g.addEdge(0, i);
    }
    return g;
}

Graph makeComplete(int n) {
    Graph g(n);
    for (int u = 0; u < n; ++u) {
        for (int v = u + 1; v < n; ++v) {
            g.addEdge(u, v);
        }
    }
    return g;
}

// 两个三角形 0-1-2、3-4-5，用桥 2-3 相连：恰好两个奇度点 2、3。
Graph makeTwoTrianglesWithBridge() {
    Graph g(6);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(2, 0);
    g.addEdge(3, 4);
    g.addEdge(4, 5);
    g.addEdge(5, 3);
    g.addEdge(2, 3);
    return g;
}

// 两个三角形共用顶点 0：全偶度，欧拉回路。
Graph makeFigureEight() {
    Graph g(5);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(2, 0);
    g.addEdge(0, 3);
    g.addEdge(3, 4);
    g.addEdge(4, 0);
    return g;
}

void checkIntVector(const std::vector<int>& actual, const std::vector<int>& expected) {
    CHECK_EQ(actual.size(), expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i) {
        CHECK_EQ(actual[i], expected[i]);
    }
}

// 回溯枚举：是否存在经过每条边恰好一次的迹（只用于 m <= 10 的小图）。
bool bruteHasEulerTrail(const Graph& g) {
    const int m = g.edgeCount();
    if (m == 0) {
        return true;
    }

    std::vector<char> used(static_cast<std::size_t>(m), 0);
    std::function<bool(int, int)> dfs = [&](int u, int walked) {
        if (walked == m) {
            return true;
        }
        for (const EdgeRef& ref : g.adjacent(u)) {
            if (used[static_cast<std::size_t>(ref.edgeId)] != 0) {
                continue;
            }
            used[static_cast<std::size_t>(ref.edgeId)] = 1;
            if (dfs(ref.to, walked + 1)) {
                used[static_cast<std::size_t>(ref.edgeId)] = 0;
                return true;
            }
            used[static_cast<std::size_t>(ref.edgeId)] = 0;
        }
        return false;
    };

    for (int v = 0; v < g.vertexCount(); ++v) {
        if (g.degree(v) == 0) {
            continue;
        }
        if (dfs(v, 0)) {
            return true;
        }
    }
    return false;
}

Graph randomMultigraph(std::mt19937& rng, int n, int m) {
    Graph g(n);
    if (n <= 0 || m <= 0) {
        return g;
    }
    std::uniform_int_distribution<int> vertexDist(0, n - 1);
    for (int i = 0; i < m; ++i) {
        g.addEdge(vertexDist(rng), vertexDist(rng));
    }
    return g;
}

// 随机树，每条树边加两份（全偶度、连通）；skipTreeEdge >= 0 时该树边只加一份，
// 使它的两个端点成为仅有的奇度点（存在欧拉迹）。
Graph makeRandomDoubledTree(std::mt19937& rng, int n, int skipTreeEdge) {
    Graph g(n);
    for (int child = 1; child < n; ++child) {
        std::uniform_int_distribution<int> parentDist(0, child - 1);
        const int parent = parentDist(rng);
        const int treeEdge = child - 1;
        if (treeEdge != skipTreeEdge) {
            g.addEdge(parent, child);
        }
        g.addEdge(parent, child);
    }
    return g;
}

// 校验 EulerResult：边恰好一次、序列长度 m+1、首尾相接（自环两端顶点相同）。
void checkTrailValid(const Graph& g, const EulerResult& result) {
    CHECK(result.exists);
    const int m = g.edgeCount();
    CHECK_EQ(static_cast<int>(result.edgeIds.size()), m);

    if (m == 0) {
        CHECK(result.vertices.size() <= 1);
        if (!result.vertices.empty()) {
            CHECK(result.vertices[0] >= 0 && result.vertices[0] < g.vertexCount());
        }
        return;
    }

    CHECK_EQ(static_cast<int>(result.vertices.size()), m + 1);
    std::vector<int> seen(static_cast<std::size_t>(m), 0);
    for (std::size_t i = 0; i < result.edgeIds.size(); ++i) {
        const int edgeId = result.edgeIds[i];
        CHECK(edgeId >= 0 && edgeId < m);
        if (edgeId < 0 || edgeId >= m) {
            return;
        }
        CHECK_EQ(seen[static_cast<std::size_t>(edgeId)], 0);
        seen[static_cast<std::size_t>(edgeId)] = 1;

        const Edge& e = g.edge(edgeId);
        const int from = result.vertices[i];
        const int to = result.vertices[i + 1];
        CHECK((e.u == from && e.v == to) || (e.v == from && e.u == to));
    }
}

// 校验欧拉划分：边不重不漏、每条 trail 是合法 walk、起点符合算法 9.3、终点极长。
void checkPartitionProperties(const Graph& g, const EulerPartitionResult& result) {
    const int n = g.vertexCount();
    const int m = g.edgeCount();

    std::vector<int> owner(static_cast<std::size_t>(m), -1);
    std::vector<int> degreeLeft(static_cast<std::size_t>(n), 0);
    for (int v = 0; v < n; ++v) {
        degreeLeft[static_cast<std::size_t>(v)] = g.degree(v);
    }

    for (std::size_t t = 0; t < result.trails.size(); ++t) {
        const EulerTrailSegment& trail = result.trails[t];
        CHECK_EQ(trail.vertices.size(), trail.edgeIds.size() + 1);
        CHECK(!trail.edgeIds.empty());

        // 起点规则：剩余图最小奇度点；全偶时最小非孤立点。
        int expectedStart = -1;
        for (int v = 0; v < n; ++v) {
            if (degreeLeft[static_cast<std::size_t>(v)] % 2 != 0) {
                expectedStart = v;
                break;
            }
        }
        if (expectedStart < 0) {
            for (int v = 0; v < n; ++v) {
                if (degreeLeft[static_cast<std::size_t>(v)] > 0) {
                    expectedStart = v;
                    break;
                }
            }
        }
        CHECK_EQ(trail.vertices.front(), expectedStart);

        for (std::size_t i = 0; i < trail.edgeIds.size(); ++i) {
            const int edgeId = trail.edgeIds[i];
            CHECK(edgeId >= 0 && edgeId < m);
            if (edgeId < 0 || edgeId >= m) {
                continue;
            }
            CHECK_EQ(owner[static_cast<std::size_t>(edgeId)], -1);
            owner[static_cast<std::size_t>(edgeId)] = static_cast<int>(t);

            const Edge& e = g.edge(edgeId);
            const int from = trail.vertices[i];
            const int to = trail.vertices[i + 1];
            CHECK((e.u == from && e.v == to) || (e.v == from && e.u == to));

            --degreeLeft[static_cast<std::size_t>(e.u)];
            --degreeLeft[static_cast<std::size_t>(e.v)];
        }

        // 极长性：走完本条 trail 后，终点没有剩余边。
        CHECK_EQ(degreeLeft[static_cast<std::size_t>(trail.vertices.back())], 0);
    }

    for (int edgeId = 0; edgeId < m; ++edgeId) {
        CHECK_EQ(owner[static_cast<std::size_t>(edgeId)] >= 0, true);
    }
    if (m > 0) {
        CHECK(!result.trails.empty());
        CHECK(result.trails.size() <= static_cast<std::size_t>(m));
    }
}

}  // namespace

// ---------------------------------------------------------------------------
// 存在性判定
// ---------------------------------------------------------------------------

TEST(Analyze_EmptyGraph_NoVertices) {
    const Graph g(0);
    const EulerTrailAnalysis analysis = analyzeEulerTrail(g);
    CHECK(analysis.hasEulerTrail);
    CHECK(analysis.isCircuit);
    CHECK(analysis.oddVertices.empty());
    CHECK_EQ(analysis.startVertex, -1);
    CHECK_EQ(analysis.edgeComponentCount, 0);
}

TEST(Analyze_NoEdges_WithVertices) {
    const Graph g(5);
    const EulerTrailAnalysis analysis = analyzeEulerTrail(g);
    CHECK(analysis.hasEulerTrail);
    CHECK(analysis.isCircuit);
    CHECK(analysis.oddVertices.empty());
    CHECK_EQ(analysis.startVertex, 0);
    CHECK_EQ(analysis.edgeComponentCount, 0);
}

TEST(Analyze_Path3_TwoOddVertices) {
    const Graph g = makePath(3);
    const EulerTrailAnalysis analysis = analyzeEulerTrail(g);
    CHECK(analysis.hasEulerTrail);
    CHECK(!analysis.isCircuit);
    checkIntVector(analysis.oddVertices, {0, 2});
    CHECK_EQ(analysis.startVertex, 0);
    CHECK_EQ(analysis.edgeComponentCount, 1);
}

TEST(Analyze_Cycle4_EulerCircuit) {
    const Graph g = makeCycle(4);
    const EulerTrailAnalysis analysis = analyzeEulerTrail(g);
    CHECK(analysis.hasEulerTrail);
    CHECK(analysis.isCircuit);
    CHECK(analysis.oddVertices.empty());
    CHECK_EQ(analysis.startVertex, 0);
    CHECK_EQ(analysis.edgeComponentCount, 1);
}

TEST(Analyze_Star4_FourOddVertices_NoTrail) {
    const Graph g = makeStar(4);
    const EulerTrailAnalysis analysis = analyzeEulerTrail(g);
    CHECK(!analysis.hasEulerTrail);
    CHECK(!analysis.isCircuit);
    checkIntVector(analysis.oddVertices, {0, 1, 2, 3});
    CHECK_EQ(analysis.startVertex, -1);
    CHECK_EQ(analysis.edgeComponentCount, 1);
}

TEST(Analyze_DisconnectedEdges_NoTrail) {
    Graph g(4);
    g.addEdge(0, 1);
    g.addEdge(2, 3);

    const EulerTrailAnalysis analysis = analyzeEulerTrail(g);
    CHECK(!analysis.hasEulerTrail);
    checkIntVector(analysis.oddVertices, {0, 1, 2, 3});
    CHECK_EQ(analysis.edgeComponentCount, 2);
    CHECK_EQ(analysis.startVertex, -1);
}

TEST(Analyze_IsolatedVertexIgnored) {
    Graph g(5);
    g.addEdge(1, 2);
    g.addEdge(2, 3);

    const EulerTrailAnalysis analysis = analyzeEulerTrail(g);
    CHECK(analysis.hasEulerTrail);
    checkIntVector(analysis.oddVertices, {1, 3});
    CHECK_EQ(analysis.startVertex, 1);
    CHECK_EQ(analysis.edgeComponentCount, 1);
}

TEST(Analyze_TwoOddVerticesButDisconnected_NoTrail) {
    // 路径 0-1 贡献两个奇度点；顶点 2 上的自环是另一个含边连通块。
    Graph g(3);
    g.addEdge(0, 1);
    g.addEdge(2, 2);

    const EulerTrailAnalysis analysis = analyzeEulerTrail(g);
    CHECK(!analysis.hasEulerTrail);
    checkIntVector(analysis.oddVertices, {0, 1});
    CHECK_EQ(analysis.edgeComponentCount, 2);
    CHECK_EQ(analysis.startVertex, -1);
}

TEST(Analyze_SelfLoops_EvenDegree) {
    Graph g(2);
    g.addEdge(0, 0);
    g.addEdge(0, 0);

    const EulerTrailAnalysis analysis = analyzeEulerTrail(g);
    CHECK(analysis.hasEulerTrail);
    CHECK(analysis.isCircuit);
    CHECK(analysis.oddVertices.empty());
    CHECK_EQ(analysis.startVertex, 0);
    CHECK_EQ(analysis.edgeComponentCount, 1);
}

TEST(Analyze_MatchesBruteForce_Random) {
    std::mt19937 rng(kSeed);
    std::uniform_int_distribution<int> nDist(0, 7);
    std::uniform_int_distribution<int> mDist(0, 9);

    for (int iteration = 0; iteration < 250; ++iteration) {
        const Graph g = randomMultigraph(rng, nDist(rng), mDist(rng));
        const EulerTrailAnalysis analysis = analyzeEulerTrail(g);

        CHECK_EQ(analysis.hasEulerTrail, bruteHasEulerTrail(g));
        CHECK_EQ(analysis.isCircuit, analysis.hasEulerTrail && analysis.oddVertices.empty());

        std::vector<int> expectedOdd;
        for (int v = 0; v < g.vertexCount(); ++v) {
            if (g.degree(v) % 2 != 0) {
                expectedOdd.push_back(v);
            }
        }
        checkIntVector(analysis.oddVertices, expectedOdd);

        if (analysis.hasEulerTrail) {
            if (g.vertexCount() == 0) {
                CHECK_EQ(analysis.startVertex, -1);
            } else {
                CHECK(analysis.startVertex >= 0);
                CHECK(analysis.startVertex < g.vertexCount());
                if (g.edgeCount() > 0) {
                    CHECK(g.degree(analysis.startVertex) > 0);
                }
            }
        } else {
            CHECK_EQ(analysis.startVertex, -1);
        }
    }
}

// ---------------------------------------------------------------------------
// Hierholzer
// ---------------------------------------------------------------------------

TEST(Hierholzer_Path3_ValidTrail) {
    const Graph g = makePath(3);
    const EulerResult result = HierholzerEulerTrail{}.solve(g);
    checkTrailValid(g, result);
    CHECK_EQ(result.vertices.front(), 0);
    CHECK_EQ(result.vertices.back(), 2);
}

TEST(Hierholzer_Cycle4_ClosedCircuit) {
    const Graph g = makeCycle(4);
    const EulerResult result = HierholzerEulerTrail{}.solve(g);
    checkTrailValid(g, result);
    CHECK_EQ(result.vertices.front(), 0);
    CHECK_EQ(result.vertices.back(), result.vertices.front());
    CHECK_EQ(static_cast<int>(result.edgeIds.size()), 4);
}

TEST(Hierholzer_K5_Circuit) {
    const Graph g = makeComplete(5);  // 每个点度 4（偶），欧拉回路
    const EulerResult result = HierholzerEulerTrail{}.solve(g);
    checkTrailValid(g, result);
    CHECK_EQ(static_cast<int>(result.edgeIds.size()), 10);
    CHECK_EQ(result.vertices.front(), result.vertices.back());
}

TEST(Hierholzer_Star4_NoSolution) {
    const Graph g = makeStar(4);
    const EulerResult result = HierholzerEulerTrail{}.solve(g);
    CHECK(!result.exists);
    CHECK(result.vertices.empty());
    CHECK(result.edgeIds.empty());
}

TEST(Hierholzer_DisconnectedWithEdges_NoSolution) {
    Graph g(4);
    g.addEdge(0, 1);
    g.addEdge(2, 3);

    const EulerResult result = HierholzerEulerTrail{}.solve(g);
    CHECK(!result.exists);
    CHECK(result.vertices.empty());
    CHECK(result.edgeIds.empty());
}

TEST(Hierholzer_ParallelEdges_Trail) {
    Graph g(2);
    g.addEdge(0, 1);
    g.addEdge(0, 1);
    g.addEdge(0, 1);

    const EulerResult result = HierholzerEulerTrail{}.solve(g);
    checkTrailValid(g, result);
    CHECK_EQ(static_cast<int>(result.edgeIds.size()), 3);
}

TEST(Hierholzer_SelfLoop_And_Edge) {
    Graph g(2);
    g.addEdge(0, 0);
    g.addEdge(0, 1);

    const EulerResult result = HierholzerEulerTrail{}.solve(g);
    checkTrailValid(g, result);
    CHECK_EQ(static_cast<int>(result.edgeIds.size()), 2);
}

TEST(Hierholzer_SingleVertex_TwoSelfLoops) {
    Graph g(1);
    g.addEdge(0, 0);
    g.addEdge(0, 0);

    const EulerResult result = HierholzerEulerTrail{}.solve(g);
    checkTrailValid(g, result);
    CHECK_EQ(static_cast<int>(result.edgeIds.size()), 2);
    checkIntVector(result.vertices, {0, 0, 0});
}

TEST(Hierholzer_TwoTrianglesWithBridge_Trail) {
    const Graph g = makeTwoTrianglesWithBridge();
    const EulerResult result = HierholzerEulerTrail{}.solve(g);
    checkTrailValid(g, result);
    CHECK_EQ(result.vertices.front(), 2);
    CHECK_EQ(result.vertices.back(), 3);
}

TEST(Hierholzer_FigureEight_Circuit) {
    const Graph g = makeFigureEight();
    const EulerResult result = HierholzerEulerTrail{}.solve(g);
    checkTrailValid(g, result);
    CHECK_EQ(result.vertices.front(), result.vertices.back());
}

TEST(Hierholzer_IsolatedVertexIgnored) {
    Graph g(6);
    g.addEdge(0, 1);
    g.addEdge(1, 2);

    const EulerResult result = HierholzerEulerTrail{}.solve(g);
    checkTrailValid(g, result);
    CHECK_EQ(result.vertices.front(), 0);
    CHECK_EQ(result.vertices.back(), 2);
}

TEST(Hierholzer_NoEdges_WithVertices) {
    const Graph g(4);
    const EulerResult result = HierholzerEulerTrail{}.solve(g);
    CHECK(result.exists);
    CHECK(result.edgeIds.empty());
    checkIntVector(result.vertices, {0});
}

TEST(Hierholzer_NoVertices_NoEdges) {
    const Graph g(0);
    const EulerResult result = HierholzerEulerTrail{}.solve(g);
    CHECK(result.exists);
    CHECK(result.edgeIds.empty());
    CHECK(result.vertices.empty());
}

TEST(Hierholzer_RandomMultigraph_MatchesExistence) {
    std::mt19937 rng(kSeed);
    std::uniform_int_distribution<int> nDist(1, 7);
    std::uniform_int_distribution<int> mDist(1, 9);

    for (int iteration = 0; iteration < 150; ++iteration) {
        const Graph g = randomMultigraph(rng, nDist(rng), mDist(rng));
        const bool expected = bruteHasEulerTrail(g);
        const EulerResult result = HierholzerEulerTrail{}.solve(g);
        CHECK_EQ(result.exists, expected);
        if (expected) {
            checkTrailValid(g, result);
        } else {
            CHECK(result.vertices.empty());
            CHECK(result.edgeIds.empty());
        }
    }
}

TEST(Hierholzer_DoubledTree_Circuits) {
    std::mt19937 rng(kSeed + 1u);
    std::uniform_int_distribution<int> nDist(2, 8);

    for (int iteration = 0; iteration < 80; ++iteration) {
        const int n = nDist(rng);
        const Graph g = makeRandomDoubledTree(rng, n, -1);
        const EulerResult result = HierholzerEulerTrail{}.solve(g);
        checkTrailValid(g, result);
        CHECK_EQ(result.vertices.front(), result.vertices.back());
        CHECK_EQ(static_cast<int>(result.edgeIds.size()), 2 * (n - 1));
    }
}

TEST(Hierholzer_DoubledTreeMinusOne_Trails) {
    std::mt19937 rng(kSeed + 2u);
    std::uniform_int_distribution<int> nDist(2, 8);

    for (int iteration = 0; iteration < 80; ++iteration) {
        const int n = nDist(rng);
        std::uniform_int_distribution<int> skipDist(0, n - 2);
        const Graph g = makeRandomDoubledTree(rng, n, skipDist(rng));
        const EulerResult result = HierholzerEulerTrail{}.solve(g);
        checkTrailValid(g, result);
        CHECK(result.vertices.front() != result.vertices.back());
        CHECK_EQ(static_cast<int>(result.edgeIds.size()), 2 * (n - 1) - 1);
    }
}

// ---------------------------------------------------------------------------
// Fleury
// ---------------------------------------------------------------------------

TEST(Fleury_Path3_ValidTrail) {
    const Graph g = makePath(3);
    const EulerResult result = FleuryEulerTrail{}.solve(g);
    checkTrailValid(g, result);
    CHECK_EQ(result.vertices.front(), 0);
    CHECK_EQ(result.vertices.back(), 2);
}

TEST(Fleury_Cycle4_ClosedCircuit) {
    const Graph g = makeCycle(4);
    const EulerResult result = FleuryEulerTrail{}.solve(g);
    checkTrailValid(g, result);
    CHECK_EQ(result.vertices.front(), result.vertices.back());
}

TEST(Fleury_Star4_NoSolution) {
    const Graph g = makeStar(4);
    const EulerResult result = FleuryEulerTrail{}.solve(g);
    CHECK(!result.exists);
    CHECK(result.vertices.empty());
    CHECK(result.edgeIds.empty());
}

TEST(Fleury_ParallelEdges_Trail) {
    Graph g(2);
    g.addEdge(0, 1);
    g.addEdge(0, 1);
    g.addEdge(0, 1);

    const EulerResult result = FleuryEulerTrail{}.solve(g);
    checkTrailValid(g, result);
    CHECK_EQ(static_cast<int>(result.edgeIds.size()), 3);
}

TEST(Fleury_SelfLoop_And_Edge) {
    Graph g(2);
    g.addEdge(0, 0);
    g.addEdge(0, 1);

    const EulerResult result = FleuryEulerTrail{}.solve(g);
    checkTrailValid(g, result);
    CHECK_EQ(static_cast<int>(result.edgeIds.size()), 2);
}

TEST(Fleury_SingleVertex_TwoSelfLoops) {
    Graph g(1);
    g.addEdge(0, 0);
    g.addEdge(0, 0);

    const EulerResult result = FleuryEulerTrail{}.solve(g);
    checkTrailValid(g, result);
    checkIntVector(result.vertices, {0, 0, 0});
}

TEST(Fleury_TwoTrianglesWithBridge_Trail) {
    const Graph g = makeTwoTrianglesWithBridge();
    const EulerResult result = FleuryEulerTrail{}.solve(g);
    checkTrailValid(g, result);
    CHECK_EQ(result.vertices.front(), 2);
    CHECK_EQ(result.vertices.back(), 3);
}

TEST(Fleury_FigureEight_Circuit) {
    const Graph g = makeFigureEight();
    const EulerResult result = FleuryEulerTrail{}.solve(g);
    checkTrailValid(g, result);
    CHECK_EQ(result.vertices.front(), result.vertices.back());
}

TEST(Fleury_DisconnectedWithEdges_NoSolution) {
    Graph g(5);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(3, 4);

    const EulerResult result = FleuryEulerTrail{}.solve(g);
    CHECK(!result.exists);
    CHECK(result.vertices.empty());
    CHECK(result.edgeIds.empty());
}

TEST(Fleury_NoEdges_WithVertices) {
    const Graph g(3);
    const EulerResult result = FleuryEulerTrail{}.solve(g);
    CHECK(result.exists);
    CHECK(result.edgeIds.empty());
    checkIntVector(result.vertices, {0});
}

TEST(Fleury_RandomMultigraph_MatchesExistence) {
    std::mt19937 rng(kSeed + 3u);
    std::uniform_int_distribution<int> nDist(1, 7);
    std::uniform_int_distribution<int> mDist(1, 9);

    for (int iteration = 0; iteration < 120; ++iteration) {
        const Graph g = randomMultigraph(rng, nDist(rng), mDist(rng));
        const bool expected = bruteHasEulerTrail(g);
        const EulerResult result = FleuryEulerTrail{}.solve(g);
        CHECK_EQ(result.exists, expected);
        if (expected) {
            checkTrailValid(g, result);
        }
    }
}

TEST(Fleury_DoubledTreeMinusOne_Trails) {
    std::mt19937 rng(kSeed + 4u);
    std::uniform_int_distribution<int> nDist(2, 7);

    for (int iteration = 0; iteration < 60; ++iteration) {
        const int n = nDist(rng);
        std::uniform_int_distribution<int> skipDist(0, n - 2);
        const Graph g = makeRandomDoubledTree(rng, n, skipDist(rng));
        const EulerResult result = FleuryEulerTrail{}.solve(g);
        checkTrailValid(g, result);
        CHECK(result.vertices.front() != result.vertices.back());
    }
}

TEST(EulerTrailSolver_PolymorphicImplementationsBothValid) {
    const Graph g = makeTwoTrianglesWithBridge();
    std::vector<std::unique_ptr<EulerTrailSolver>> solvers;
    solvers.push_back(std::make_unique<FleuryEulerTrail>());
    solvers.push_back(std::make_unique<HierholzerEulerTrail>());

    for (const std::unique_ptr<EulerTrailSolver>& solver : solvers) {
        const EulerResult result = solver->solve(g);
        checkTrailValid(g, result);
    }
}

// ---------------------------------------------------------------------------
// EulerPartition
// ---------------------------------------------------------------------------

TEST(EulerPartition_EmptyGraph_NoTrails) {
    const Graph g(3);
    const EulerPartitionResult result = EulerPartition{}.solve(g);
    CHECK(result.trails.empty());
}

TEST(EulerPartition_Cycle4_SingleClosedTrail) {
    const Graph g = makeCycle(4);
    const EulerPartitionResult result = EulerPartition{}.solve(g);
    CHECK_EQ(static_cast<int>(result.trails.size()), 1);
    CHECK_EQ(static_cast<int>(result.trails[0].edgeIds.size()), 4);
    CHECK_EQ(result.trails[0].vertices.front(), result.trails[0].vertices.back());
    checkPartitionProperties(g, result);
}

TEST(EulerPartition_Path4_SingleTrail) {
    const Graph g = makePath(4);
    const EulerPartitionResult result = EulerPartition{}.solve(g);
    CHECK_EQ(static_cast<int>(result.trails.size()), 1);
    CHECK_EQ(static_cast<int>(result.trails[0].edgeIds.size()), 3);
    CHECK_EQ(result.trails[0].vertices.front(), 0);
    CHECK_EQ(result.trails[0].vertices.back(), 3);
    checkPartitionProperties(g, result);
}

TEST(EulerPartition_Star4_TwoTrails) {
    const Graph g = makeStar(4);
    const EulerPartitionResult result = EulerPartition{}.solve(g);

    CHECK_EQ(static_cast<int>(result.trails.size()), 2);
    checkIntVector(result.trails[0].vertices, {0, 1});
    checkIntVector(result.trails[0].edgeIds, {0});
    checkIntVector(result.trails[1].vertices, {2, 0, 3});
    checkIntVector(result.trails[1].edgeIds, {1, 2});
    checkPartitionProperties(g, result);
}

TEST(EulerPartition_TwoTrianglesWithBridge_SingleTrail) {
    const Graph g = makeTwoTrianglesWithBridge();
    const EulerPartitionResult result = EulerPartition{}.solve(g);

    CHECK_EQ(static_cast<int>(result.trails.size()), 1);
    CHECK_EQ(static_cast<int>(result.trails[0].edgeIds.size()), 7);
    CHECK_EQ(result.trails[0].vertices.front(), 2);
    CHECK_EQ(result.trails[0].vertices.back(), 3);
    checkPartitionProperties(g, result);
}

TEST(EulerPartition_Disconnected_CoversAllComponents) {
    Graph g(7);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(2, 0);
    g.addEdge(3, 4);
    g.addEdge(4, 5);
    g.addEdge(5, 3);
    // 6 是孤立点

    const EulerPartitionResult result = EulerPartition{}.solve(g);
    CHECK_EQ(static_cast<int>(result.trails.size()), 2);
    CHECK_EQ(static_cast<int>(result.trails[0].edgeIds.size()), 3);
    CHECK_EQ(static_cast<int>(result.trails[1].edgeIds.size()), 3);
    checkPartitionProperties(g, result);
}

TEST(EulerPartition_SelfLoops_SingleTrail) {
    Graph g(1);
    g.addEdge(0, 0);
    g.addEdge(0, 0);

    const EulerPartitionResult result = EulerPartition{}.solve(g);
    CHECK_EQ(static_cast<int>(result.trails.size()), 1);
    CHECK_EQ(static_cast<int>(result.trails[0].edgeIds.size()), 2);
    checkIntVector(result.trails[0].vertices, {0, 0, 0});
    checkPartitionProperties(g, result);
}

TEST(EulerPartition_DoubledPath_ThreeClosedTrails) {
    // 每条树边加两份、且父边两份都排在子边之前时，贪心会“进一个点立刻沿平行边返回”，
    // 产生多条极长闭迹；这正说明欧拉划分不要求单条 trail 覆盖整个连通块。
    Graph g(4);
    g.addEdge(0, 1);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(1, 2);
    g.addEdge(2, 3);
    g.addEdge(2, 3);

    const EulerPartitionResult result = EulerPartition{}.solve(g);
    CHECK_EQ(static_cast<int>(result.trails.size()), 3);
    checkIntVector(result.trails[0].vertices, {0, 1, 0});
    checkIntVector(result.trails[0].edgeIds, {0, 1});
    checkIntVector(result.trails[1].vertices, {1, 2, 1});
    checkIntVector(result.trails[1].edgeIds, {2, 3});
    checkIntVector(result.trails[2].vertices, {2, 3, 2});
    checkIntVector(result.trails[2].edgeIds, {4, 5});
    checkPartitionProperties(g, result);
}

TEST(EulerPartition_Properties_Random) {
    std::mt19937 rng(kSeed + 5u);
    std::uniform_int_distribution<int> nDist(0, 7);
    std::uniform_int_distribution<int> mDist(0, 10);

    for (int iteration = 0; iteration < 200; ++iteration) {
        const Graph g = randomMultigraph(rng, nDist(rng), mDist(rng));
        checkPartitionProperties(g, EulerPartition{}.solve(g));
    }
}

TEST(EulerPartition_Properties_DoubledTrees) {
    std::mt19937 rng(kSeed + 6u);
    std::uniform_int_distribution<int> nDist(2, 8);

    for (int iteration = 0; iteration < 80; ++iteration) {
        const int n = nDist(rng);
        const Graph g = makeRandomDoubledTree(rng, n, -1);
        const EulerPartitionResult result = EulerPartition{}.solve(g);
        checkPartitionProperties(g, result);
        // 全偶度图：每条极长迹都是闭迹；但一条闭迹不必覆盖所有边，
        // 因此 trail 数可能大于 1（这正是 DCEC 需要的欧拉划分）。
        CHECK(!result.trails.empty());
        for (const EulerTrailSegment& trail : result.trails) {
            CHECK_EQ(trail.vertices.front(), trail.vertices.back());
        }
    }
}

TEST(EulerPartition_Deterministic) {
    Graph g(5);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(0, 2);
    g.addEdge(2, 3);
    g.addEdge(3, 4);
    g.addEdge(4, 0);

    const EulerPartitionResult first = EulerPartition{}.solve(g);
    const EulerPartitionResult second = EulerPartition{}.solve(g);

    CHECK_EQ(first.trails.size(), second.trails.size());
    for (std::size_t i = 0; i < first.trails.size(); ++i) {
        checkIntVector(first.trails[i].edgeIds, second.trails[i].edgeIds);
        checkIntVector(first.trails[i].vertices, second.trails[i].vertices);
    }
    checkPartitionProperties(g, first);
}
