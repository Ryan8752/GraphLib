#include "graphlib/coloring/dcec.hpp"
#include "graphlib/coloring/mdmatching.hpp"
#include "graphlib/core/graph.hpp"
#include "test_framework.hpp"

#include <algorithm>
#include <cstddef>
#include <random>
#include <stdexcept>
#include <vector>

using graphlib::DCEC;
using graphlib::Edge;
using graphlib::EdgeColoringResult;
using graphlib::Graph;
using graphlib::MDMatching;
using graphlib::MatchingResult;

TEST_GROUP("edge_coloring")

namespace {

constexpr unsigned kSeed = 20261214u;

int maxDegree(const Graph& g) {
    int delta = 0;
    for (int v = 0; v < g.vertexCount(); ++v) {
        delta = std::max(delta, g.degree(v));
    }
    return delta;
}

void checkMatching(const Graph& g, const MatchingResult& matching) {
    CHECK_EQ(matching.size, static_cast<int>(matching.edgeIds.size()));
    CHECK_EQ(matching.match.size(), static_cast<std::size_t>(g.vertexCount()));

    std::vector<char> usedVertex(static_cast<std::size_t>(g.vertexCount()), 0);
    for (int edgeId : matching.edgeIds) {
        CHECK(edgeId >= 0 && edgeId < g.edgeCount());
        const Edge& edge = g.edge(edgeId);
        CHECK(usedVertex[static_cast<std::size_t>(edge.u)] == 0);
        CHECK(usedVertex[static_cast<std::size_t>(edge.v)] == 0);
        usedVertex[static_cast<std::size_t>(edge.u)] = 1;
        usedVertex[static_cast<std::size_t>(edge.v)] = 1;
        CHECK_EQ(matching.match[static_cast<std::size_t>(edge.u)], edge.v);
        CHECK_EQ(matching.match[static_cast<std::size_t>(edge.v)], edge.u);
    }
}

void checkDegreeReduction(const Graph& g, const MatchingResult& matching) {
    checkMatching(g, matching);
    const int delta = maxDegree(g);
    if (delta == 0) {
        CHECK(matching.edgeIds.empty());
        return;
    }

    for (int v = 0; v < g.vertexCount(); ++v) {
        const bool matched = matching.match[static_cast<std::size_t>(v)] != -1;
        CHECK(g.degree(v) - (matched ? 1 : 0) <= delta - 1);
    }
}

void checkEdgeColoring(const Graph& g, const EdgeColoringResult& result) {
    const int m = g.edgeCount();
    CHECK_EQ(result.color.size(), static_cast<std::size_t>(m));
    if (m == 0) {
        CHECK_EQ(result.colorCount, 0);
        return;
    }

    CHECK(result.colorCount >= 1);
    CHECK(result.colorCount <= maxDegree(g));
    CHECK_EQ(result.colorCount, maxDegree(g));

    std::vector<std::vector<char>> usedColor(
        static_cast<std::size_t>(g.vertexCount()),
        std::vector<char>(static_cast<std::size_t>(result.colorCount + 1), 0));
    for (int edgeId = 0; edgeId < m; ++edgeId) {
        const int color = result.color[static_cast<std::size_t>(edgeId)];
        CHECK(color >= 1 && color <= result.colorCount);
        const Edge& edge = g.edge(edgeId);
        CHECK(usedColor[static_cast<std::size_t>(edge.u)][static_cast<std::size_t>(color)] == 0);
        CHECK(usedColor[static_cast<std::size_t>(edge.v)][static_cast<std::size_t>(color)] == 0);
        usedColor[static_cast<std::size_t>(edge.u)][static_cast<std::size_t>(color)] = 1;
        usedColor[static_cast<std::size_t>(edge.v)][static_cast<std::size_t>(color)] = 1;
    }
}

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

Graph makeStar(int leaves) {
    Graph g(leaves + 1);
    for (int i = 1; i <= leaves; ++i) {
        g.addEdge(0, i);
    }
    return g;
}

Graph makeKmn(int left, int right) {
    Graph g(left + right);
    for (int u = 0; u < left; ++u) {
        for (int v = 0; v < right; ++v) {
            g.addEdge(u, left + v);
        }
    }
    return g;
}

Graph randomBipartite(std::mt19937& rng, int left, int right, double probability) {
    Graph g(left + right);
    std::bernoulli_distribution coin(probability);
    for (int u = 0; u < left; ++u) {
        for (int v = 0; v < right; ++v) {
            if (coin(rng)) {
                g.addEdge(u, left + v);
            }
        }
    }
    return g;
}

/// @brief 回溯枚举 k 色边染色，用于小图验证色数。
bool canColorEdges(const Graph& g, int colorCount, int edgeIndex, std::vector<int>& color,
                   std::vector<std::vector<char>>& used) {
    if (edgeIndex == g.edgeCount()) {
        return true;
    }
    const Edge& edge = g.edge(edgeIndex);
    for (int c = 1; c <= colorCount; ++c) {
        if (used[static_cast<std::size_t>(edge.u)][static_cast<std::size_t>(c)] != 0 ||
            used[static_cast<std::size_t>(edge.v)][static_cast<std::size_t>(c)] != 0) {
            continue;
        }
        color[static_cast<std::size_t>(edgeIndex)] = c;
        used[static_cast<std::size_t>(edge.u)][static_cast<std::size_t>(c)] = 1;
        used[static_cast<std::size_t>(edge.v)][static_cast<std::size_t>(c)] = 1;
        if (canColorEdges(g, colorCount, edgeIndex + 1, color, used)) {
            return true;
        }
        used[static_cast<std::size_t>(edge.u)][static_cast<std::size_t>(c)] = 0;
        used[static_cast<std::size_t>(edge.v)][static_cast<std::size_t>(c)] = 0;
    }
    return false;
}

int bruteEdgeChromaticNumber(const Graph& g) {
    if (g.edgeCount() == 0) {
        return 0;
    }
    const int delta = maxDegree(g);
    for (int colorCount = 1; colorCount <= delta; ++colorCount) {
        std::vector<int> color(static_cast<std::size_t>(g.edgeCount()), 0);
        std::vector<std::vector<char>> used(
            static_cast<std::size_t>(g.vertexCount()),
            std::vector<char>(static_cast<std::size_t>(colorCount + 1), 0));
        if (canColorEdges(g, colorCount, 0, color, used)) {
            return colorCount;
        }
    }
    return delta;  // König 定理：二分图边色数为 Δ。
}

}  // namespace

// ---------- MDMatching ----------

TEST(MDMatching_EmptyGraph_EmptyMatching) {
    const Graph g(0);
    const MatchingResult result = MDMatching{}.solve(g);
    CHECK_EQ(result.size, 0);
    checkDegreeReduction(g, result);
}

TEST(MDMatching_EdgelessGraph_EmptyMatching) {
    const Graph g(5);
    const MatchingResult result = MDMatching{}.solve(g);
    CHECK_EQ(result.size, 0);
    checkDegreeReduction(g, result);
}

TEST(MDMatching_SingleEdge_CoversIt) {
    Graph g(2);
    g.addEdge(0, 1);
    const MatchingResult result = MDMatching{}.solve(g);
    CHECK_EQ(result.size, 1);
    CHECK_EQ(result.edgeIds[0], 0);
    checkDegreeReduction(g, result);
}

TEST(MDMatching_Star_ReducesCenterDegree) {
    for (int leaves = 1; leaves <= 6; ++leaves) {
        const Graph g = makeStar(leaves);
        const MatchingResult result = MDMatching{}.solve(g);
        checkDegreeReduction(g, result);
        if (leaves > 1) {
            CHECK(result.match[0] != -1);
        }
    }
}

TEST(MDMatching_PathAndCycle_ReduceDegree) {
    for (int n = 2; n <= 9; ++n) {
        const Graph path = makePath(n);
        checkDegreeReduction(path, MDMatching{}.solve(path));
    }
    for (int n = 4; n <= 10; n += 2) {
        const Graph cycle = makeCycle(n);
        checkDegreeReduction(cycle, MDMatching{}.solve(cycle));
    }
}

TEST(MDMatching_CompleteBipartite_OddDelta) {
    for (int left = 1; left <= 5; ++left) {
        for (int right = 1; right <= 5; ++right) {
            const Graph g = makeKmn(left, right);
            checkDegreeReduction(g, MDMatching{}.solve(g));
        }
    }
}

TEST(MDMatching_ExplicitPartition_MatchesAuto) {
    const Graph g = makeKmn(3, 4);
    const std::vector<int> left = {0, 1, 2};
    const std::vector<int> right = {3, 4, 5, 6};
    const MatchingResult autoResult = MDMatching{}.solve(g);
    const MatchingResult explicitResult = MDMatching{}.solve(g, left, right);
    const MatchingResult reversedResult = MDMatching{}.solve(g, right, left);
    CHECK_EQ(autoResult.size, explicitResult.size);
    CHECK_EQ(autoResult.size, reversedResult.size);
    checkDegreeReduction(g, explicitResult);
    checkDegreeReduction(g, reversedResult);
}

TEST(MDMatching_RandomBipartiteGraphs_ReduceDegree) {
    std::mt19937 rng(kSeed);
    std::uniform_int_distribution<int> leftDist(0, 6);
    std::uniform_int_distribution<int> rightDist(0, 6);
    std::uniform_real_distribution<double> probability(0.05, 0.9);

    for (int iteration = 0; iteration < 250; ++iteration) {
        const int left = leftDist(rng);
        const int right = rightDist(rng);
        const Graph g = randomBipartite(rng, left, right, probability(rng));
        checkDegreeReduction(g, MDMatching{}.solve(g));
    }
}

TEST(MDMatching_ParallelEdges_AreSupported) {
    Graph g(4);
    g.addEdge(0, 2);
    g.addEdge(0, 2);
    g.addEdge(1, 2);
    g.addEdge(1, 3);
    checkDegreeReduction(g, MDMatching{}.solve(g));
}

TEST(MDMatching_NonBipartite_Throws) {
    const Graph g = makeCycle(5);
    CHECK_THROW(MDMatching{}.solve(g), std::invalid_argument);
}

TEST(MDMatching_ExhaustiveSmallBipartite) {
    for (int left = 0; left <= 3; ++left) {
        for (int right = 0; right <= 4; ++right) {
            const int possible = left * right;
            for (int mask = 0; mask < (1 << possible); ++mask) {
                Graph g(left + right);
                for (int u = 0; u < left; ++u) {
                    for (int v = 0; v < right; ++v) {
                        if (((mask >> (u * right + v)) & 1) != 0) {
                            g.addEdge(u, left + v);
                        }
                    }
                }
                checkDegreeReduction(g, MDMatching{}.solve(g));
            }
        }
    }
}

// ---------- DCEC ----------

TEST(DCEC_EmptyGraph_EmptyColoring) {
    const Graph g(0);
    const EdgeColoringResult result = DCEC{}.solve(g);
    CHECK_EQ(result.colorCount, 0);
    CHECK(result.color.empty());
}

TEST(DCEC_EdgelessGraph_EmptyColoring) {
    const Graph g(6);
    const EdgeColoringResult result = DCEC{}.solve(g);
    CHECK_EQ(result.colorCount, 0);
    checkEdgeColoring(g, result);
}

TEST(DCEC_SingleEdge_OneColor) {
    Graph g(2);
    g.addEdge(0, 1);
    const EdgeColoringResult result = DCEC{}.solve(g);
    CHECK_EQ(result.colorCount, 1);
    checkEdgeColoring(g, result);
}

TEST(DCEC_PathAndStar_UseDeltaColors) {
    for (int n = 1; n <= 9; ++n) {
        const Graph g = makePath(n);
        checkEdgeColoring(g, DCEC{}.solve(g));
    }
    for (int leaves = 1; leaves <= 8; ++leaves) {
        const Graph g = makeStar(leaves);
        checkEdgeColoring(g, DCEC{}.solve(g));
    }
}

TEST(DCEC_CycleAndCompleteBipartite_UseDeltaColors) {
    for (int n = 4; n <= 12; n += 2) {
        const Graph g = makeCycle(n);
        checkEdgeColoring(g, DCEC{}.solve(g));
    }
    for (int left = 1; left <= 5; ++left) {
        for (int right = 1; right <= 5; ++right) {
            const Graph g = makeKmn(left, right);
            checkEdgeColoring(g, DCEC{}.solve(g));
        }
    }
}

TEST(DCEC_DisconnectedGraph_IsColored) {
    Graph g(9);
    for (int i = 0; i < 4; ++i) {
        g.addEdge(i, i + 1);
    }
    // 0-1-2-3-4 和 5-6-7-8 两个连通块。
    for (int i = 5; i < 8; ++i) {
        g.addEdge(i, i + 1);
    }
    checkEdgeColoring(g, DCEC{}.solve(g));
}

TEST(DCEC_ParallelEdges_AreSupported) {
    Graph g(4);
    g.addEdge(0, 2);
    g.addEdge(0, 2);
    g.addEdge(0, 3);
    g.addEdge(1, 2);
    g.addEdge(1, 3);
    checkEdgeColoring(g, DCEC{}.solve(g));
}

TEST(DCEC_RandomBipartiteGraphs_UseDeltaColors) {
    std::mt19937 rng(kSeed + 1);
    std::uniform_int_distribution<int> leftDist(0, 7);
    std::uniform_int_distribution<int> rightDist(0, 7);
    std::uniform_real_distribution<double> probability(0.05, 0.9);

    for (int iteration = 0; iteration < 200; ++iteration) {
        const int left = leftDist(rng);
        const int right = rightDist(rng);
        const Graph g = randomBipartite(rng, left, right, probability(rng));
        checkEdgeColoring(g, DCEC{}.solve(g));
    }
}

TEST(DCEC_SmallGraphs_MatchBruteChromaticIndex) {
    const std::vector<Graph> graphs = {
        makePath(5), makeCycle(6), makeStar(5), makeKmn(2, 2), makeKmn(2, 3),
        makeKmn(3, 3), makeKmn(3, 4)};
    for (const Graph& g : graphs) {
        const EdgeColoringResult result = DCEC{}.solve(g);
        checkEdgeColoring(g, result);
        CHECK_EQ(result.colorCount, bruteEdgeChromaticNumber(g));
    }
}

TEST(DCEC_NonBipartite_Throws) {
    CHECK_THROW(DCEC{}.solve(makeCycle(5)), std::invalid_argument);

    Graph loop(1);
    loop.addEdge(0, 0);
    CHECK_THROW(DCEC{}.solve(loop), std::invalid_argument);
}

TEST(DCEC_ExhaustiveSmallBipartite) {
    for (int left = 0; left <= 3; ++left) {
        for (int right = 0; right <= 4; ++right) {
            const int possible = left * right;
            for (int mask = 0; mask < (1 << possible); ++mask) {
                Graph g(left + right);
                for (int u = 0; u < left; ++u) {
                    for (int v = 0; v < right; ++v) {
                        if (((mask >> (u * right + v)) & 1) != 0) {
                            g.addEdge(u, left + v);
                        }
                    }
                }
                checkEdgeColoring(g, DCEC{}.solve(g));
            }
        }
    }
}
