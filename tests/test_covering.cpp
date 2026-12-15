#include "graphlib/core/graph.hpp"
#include "graphlib/covering/dominating_set_approx.hpp"
#include "graphlib/covering/independent_set_approx.hpp"
#include "graphlib/covering/vertex_cover_approx.hpp"
#include "test_framework.hpp"

#include <algorithm>
#include <cstddef>
#include <random>
#include <vector>

using graphlib::DominatingSetApprox;
using graphlib::Edge;
using graphlib::EdgeRef;
using graphlib::Graph;
using graphlib::IndependentSetApprox;
using graphlib::VertexCoverApprox;

TEST_GROUP("covering")

namespace {

constexpr unsigned kSeed = 20261213u;

void checkSortedUnique(const std::vector<int>& values, int n) {
    for (std::size_t i = 0; i < values.size(); ++i) {
        CHECK(values[i] >= 0);
        CHECK(values[i] < n);
        if (i > 0) {
            CHECK(values[i - 1] < values[i]);
        }
    }
}

void checkVertexCover(const Graph& g, const std::vector<int>& cover) {
    checkSortedUnique(cover, g.vertexCount());
    std::vector<char> selected(static_cast<std::size_t>(g.vertexCount()), 0);
    for (int v : cover) {
        selected[static_cast<std::size_t>(v)] = 1;
    }
    for (const Edge& edge : g.edges()) {
        CHECK(selected[static_cast<std::size_t>(edge.u)] != 0 ||
              selected[static_cast<std::size_t>(edge.v)] != 0);
    }
}

void checkIndependentSet(const Graph& g, const std::vector<int>& independent) {
    checkSortedUnique(independent, g.vertexCount());
    std::vector<char> selected(static_cast<std::size_t>(g.vertexCount()), 0);
    for (int v : independent) {
        selected[static_cast<std::size_t>(v)] = 1;
    }
    for (const Edge& edge : g.edges()) {
        CHECK(!(selected[static_cast<std::size_t>(edge.u)] != 0 &&
                selected[static_cast<std::size_t>(edge.v)] != 0));
    }
}

void checkDominatingSet(const Graph& g, const std::vector<int>& dominating) {
    checkSortedUnique(dominating, g.vertexCount());
    std::vector<char> selected(static_cast<std::size_t>(g.vertexCount()), 0);
    for (int v : dominating) {
        selected[static_cast<std::size_t>(v)] = 1;
    }
    for (int v = 0; v < g.vertexCount(); ++v) {
        bool dominated = selected[static_cast<std::size_t>(v)] != 0;
        if (!dominated) {
            for (const EdgeRef& ref : g.adjacent(v)) {
                if (selected[static_cast<std::size_t>(ref.to)] != 0) {
                    dominated = true;
                    break;
                }
            }
        }
        CHECK(dominated);
    }
}

int popcount(int mask) {
    int count = 0;
    while (mask != 0) {
        mask &= mask - 1;
        ++count;
    }
    return count;
}

/// @brief 小图暴力最小点覆盖（按顶点集枚举，支持自环/重边）。
int bruteMinVertexCover(const Graph& g) {
    const int n = g.vertexCount();
    int best = n + 1;
    for (int mask = 0; mask < (1 << n); ++mask) {
        bool covers = true;
        for (const Edge& edge : g.edges()) {
            if (((mask >> edge.u) & 1) == 0 && ((mask >> edge.v) & 1) == 0) {
                covers = false;
                break;
            }
        }
        if (covers) {
            best = std::min(best, popcount(mask));
        }
    }
    return best;
}

/// @brief 小图暴力最大点独立集（自环顶点不能选）。
int bruteMaxIndependentSet(const Graph& g) {
    const int n = g.vertexCount();
    int best = 0;
    for (int mask = 0; mask < (1 << n); ++mask) {
        bool independent = true;
        for (const Edge& edge : g.edges()) {
            if (((mask >> edge.u) & 1) != 0 && ((mask >> edge.v) & 1) != 0) {
                independent = false;
                break;
            }
        }
        if (independent) {
            best = std::max(best, popcount(mask));
        }
    }
    return best;
}

/// @brief 构造底层简单图的邻接表（忽略自环、合并重边）。
std::vector<std::vector<int>> simpleAdjacency(const Graph& g) {
    std::vector<std::vector<int>> adj(static_cast<std::size_t>(g.vertexCount()));
    for (const Edge& edge : g.edges()) {
        if (edge.u == edge.v) {
            continue;
        }
        adj[static_cast<std::size_t>(edge.u)].push_back(edge.v);
        adj[static_cast<std::size_t>(edge.v)].push_back(edge.u);
    }
    for (std::vector<int>& neighbors : adj) {
        std::sort(neighbors.begin(), neighbors.end());
        neighbors.erase(std::unique(neighbors.begin(), neighbors.end()), neighbors.end());
    }
    return adj;
}

int maxSimpleDegree(const Graph& g) {
    int result = 0;
    for (const std::vector<int>& neighbors : simpleAdjacency(g)) {
        result = std::max(result, static_cast<int>(neighbors.size()));
    }
    return result;
}

/// @brief 朴素的“每轮重新计算度”版本，用于校验增量度数维护。
std::vector<int> naiveGreedySet(const Graph& g, bool chooseMinimumDegree) {
    const std::vector<std::vector<int>> adj = simpleAdjacency(g);
    std::vector<char> active(static_cast<std::size_t>(g.vertexCount()), 1);
    std::vector<int> result;

    while (true) {
        int pick = -1;
        int pickDegree = 0;
        for (int v = 0; v < g.vertexCount(); ++v) {
            if (active[static_cast<std::size_t>(v)] == 0) {
                continue;
            }
            int degree = 0;
            for (int neighbor : adj[static_cast<std::size_t>(v)]) {
                if (active[static_cast<std::size_t>(neighbor)] != 0) {
                    ++degree;
                }
            }
            if (pick < 0 || (chooseMinimumDegree ? degree < pickDegree : degree > pickDegree)) {
                pick = v;
                pickDegree = degree;
            }
        }
        if (pick < 0) {
            break;
        }

        result.push_back(pick);
        active[static_cast<std::size_t>(pick)] = 0;
        for (int neighbor : adj[static_cast<std::size_t>(pick)]) {
            active[static_cast<std::size_t>(neighbor)] = 0;
        }
    }

    std::sort(result.begin(), result.end());
    return result;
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

Graph makeComplete(int n) {
    Graph g(n);
    for (int u = 0; u < n; ++u) {
        for (int v = u + 1; v < n; ++v) {
            g.addEdge(u, v);
        }
    }
    return g;
}

Graph makeCompleteBipartite(int leftCount, int rightCount) {
    Graph g(leftCount + rightCount);
    for (int u = 0; u < leftCount; ++u) {
        for (int v = 0; v < rightCount; ++v) {
            g.addEdge(u, leftCount + v);
        }
    }
    return g;
}

Graph randomSimpleGraph(std::mt19937& rng, int n, double probability) {
    Graph g(n);
    std::bernoulli_distribution coin(probability);
    for (int u = 0; u < n; ++u) {
        for (int v = u + 1; v < n; ++v) {
            if (coin(rng)) {
                g.addEdge(u, v);
            }
        }
    }
    return g;
}

Graph randomMultigraph(std::mt19937& rng, int n, int m) {
    Graph g(n);
    if (n == 0) {
        return g;
    }
    std::uniform_int_distribution<int> vertex(0, n - 1);
    for (int i = 0; i < m; ++i) {
        g.addEdge(vertex(rng), vertex(rng));
    }
    return g;
}

}  // namespace

// ---------- 点覆盖 ----------

TEST(VertexCover_EmptyGraph_EmptySet) {
    const Graph g(0);
    const std::vector<int> cover = VertexCoverApprox{}.solve(g);
    CHECK(cover.empty());
    checkVertexCover(g, cover);
}

TEST(VertexCover_IsolatedVertices_EmptySet) {
    const Graph g(4);
    const std::vector<int> cover = VertexCoverApprox{}.solve(g);
    CHECK(cover.empty());
    checkVertexCover(g, cover);
}

TEST(VertexCover_Path_IsValid2Approx) {
    for (int n = 1; n <= 9; ++n) {
        const Graph g = makePath(n);
        const std::vector<int> cover = VertexCoverApprox{}.solve(g);
        checkVertexCover(g, cover);
        CHECK(cover.size() <= static_cast<std::size_t>(2 * bruteMinVertexCover(g)));
    }
}

TEST(VertexCover_Star_IsValid2Approx) {
    for (int leaves = 1; leaves <= 7; ++leaves) {
        const Graph g = makeStar(leaves);
        const std::vector<int> cover = VertexCoverApprox{}.solve(g);
        checkVertexCover(g, cover);
        CHECK(cover.size() <= static_cast<std::size_t>(2 * bruteMinVertexCover(g)));
    }
}

TEST(VertexCover_CompleteGraph_IsValid2Approx) {
    for (int n = 1; n <= 7; ++n) {
        const Graph g = makeComplete(n);
        const std::vector<int> cover = VertexCoverApprox{}.solve(g);
        checkVertexCover(g, cover);
        CHECK(cover.size() <= static_cast<std::size_t>(2 * bruteMinVertexCover(g)));
    }
}

TEST(VertexCover_CompleteBipartite_IsValid2Approx) {
    for (int left = 1; left <= 5; ++left) {
        for (int right = 1; right <= 5; ++right) {
            const Graph g = makeCompleteBipartite(left, right);
            const std::vector<int> cover = VertexCoverApprox{}.solve(g);
            checkVertexCover(g, cover);
            CHECK(cover.size() <= static_cast<std::size_t>(2 * bruteMinVertexCover(g)));
        }
    }
}

TEST(VertexCover_SelfLoopEndpoints_AreForced) {
    Graph g(4);
    g.addEdge(0, 0);
    g.addEdge(0, 1);
    g.addEdge(2, 3);
    const std::vector<int> cover = VertexCoverApprox{}.solve(g);
    CHECK_EQ(cover.size(), std::size_t{4});
    CHECK_EQ(cover[0], 0);
    CHECK_EQ(cover[1], 1);
    CHECK_EQ(cover[2], 2);
    CHECK_EQ(cover[3], 3);
    checkVertexCover(g, cover);
}

TEST(VertexCover_ParallelEdges_AreCovered) {
    Graph g(3);
    g.addEdge(0, 1);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    const std::vector<int> cover = VertexCoverApprox{}.solve(g);
    CHECK_EQ(cover.size(), std::size_t{2});
    CHECK_EQ(cover[0], 0);
    CHECK_EQ(cover[1], 1);
    checkVertexCover(g, cover);
}

TEST(VertexCover_WeightIsIgnored) {
    Graph weighted(3);
    weighted.addEdge(0, 1, -100);
    weighted.addEdge(1, 2, 1000000);
    Graph plain(3);
    plain.addEdge(0, 1);
    plain.addEdge(1, 2);
    const std::vector<int> weightedCover = VertexCoverApprox{}.solve(weighted);
    const std::vector<int> plainCover = VertexCoverApprox{}.solve(plain);
    CHECK(weightedCover == plainCover);
}

TEST(VertexCover_RandomMultigraphs_ValidAnd2Approx) {
    std::mt19937 rng(kSeed);
    std::uniform_int_distribution<int> vertexCountDist(0, 8);
    std::uniform_int_distribution<int> edgeCountDist(0, 14);

    for (int iteration = 0; iteration < 250; ++iteration) {
        const int n = vertexCountDist(rng);
        const Graph g = randomMultigraph(rng, n, edgeCountDist(rng));
        const std::vector<int> cover = VertexCoverApprox{}.solve(g);
        checkVertexCover(g, cover);
        CHECK(cover.size() <= static_cast<std::size_t>(2 * bruteMinVertexCover(g)));
    }
}

// ---------- 点独立集 ----------

TEST(IndependentSet_EmptyGraph_EmptySet) {
    const Graph g(0);
    const std::vector<int> independent = IndependentSetApprox{}.solve(g);
    CHECK(independent.empty());
    checkIndependentSet(g, independent);
}

TEST(IndependentSet_IsolatedVertices_AllSelected) {
    const Graph g(5);
    const std::vector<int> independent = IndependentSetApprox{}.solve(g);
    CHECK_EQ(independent.size(), std::size_t{5});
    for (int v = 0; v < 5; ++v) {
        CHECK_EQ(independent[static_cast<std::size_t>(v)], v);
    }
    checkIndependentSet(g, independent);
}

TEST(IndependentSet_Path_HasMaximumSize) {
    for (int n = 1; n <= 10; ++n) {
        const Graph g = makePath(n);
        const std::vector<int> independent = IndependentSetApprox{}.solve(g);
        checkIndependentSet(g, independent);
        CHECK_EQ(independent.size(), static_cast<std::size_t>((n + 1) / 2));
        CHECK_EQ(static_cast<int>(independent.size()), bruteMaxIndependentSet(g));
    }
}

TEST(IndependentSet_Cycle_HasMaximumSize) {
    for (int n = 3; n <= 10; ++n) {
        const Graph g = makeCycle(n);
        const std::vector<int> independent = IndependentSetApprox{}.solve(g);
        checkIndependentSet(g, independent);
        CHECK_EQ(independent.size(), static_cast<std::size_t>(n / 2));
        CHECK_EQ(static_cast<int>(independent.size()), bruteMaxIndependentSet(g));
    }
}

TEST(IndependentSet_Star_SelectsAllLeaves) {
    for (int leaves = 2; leaves <= 7; ++leaves) {
        const Graph g = makeStar(leaves);
        const std::vector<int> independent = IndependentSetApprox{}.solve(g);
        CHECK_EQ(independent.size(), static_cast<std::size_t>(leaves));
        CHECK(std::find(independent.begin(), independent.end(), 0) == independent.end());
        checkIndependentSet(g, independent);
    }
}

TEST(IndependentSet_CompleteGraph_OneVertex) {
    for (int n = 1; n <= 7; ++n) {
        const Graph g = makeComplete(n);
        const std::vector<int> independent = IndependentSetApprox{}.solve(g);
        CHECK_EQ(independent.size(), std::size_t{1});
        checkIndependentSet(g, independent);
    }
}

TEST(IndependentSet_CompleteBipartite_SelectsLargerSide) {
    for (int left = 1; left <= 5; ++left) {
        for (int right = 1; right <= 5; ++right) {
            const Graph g = makeCompleteBipartite(left, right);
            const std::vector<int> independent = IndependentSetApprox{}.solve(g);
            CHECK_EQ(independent.size(), static_cast<std::size_t>(std::max(left, right)));
            checkIndependentSet(g, independent);
        }
    }
}

TEST(IndependentSet_SelfLoopVertex_IsExcluded) {
    Graph g(3);
    g.addEdge(0, 0);
    g.addEdge(0, 1);
    const std::vector<int> independent = IndependentSetApprox{}.solve(g);
    CHECK_EQ(independent.size(), std::size_t{2});
    CHECK_EQ(independent[0], 1);
    CHECK_EQ(independent[1], 2);
    checkIndependentSet(g, independent);
}

TEST(IndependentSet_SelfLoopOnly_ExcludesLoopVertex) {
    Graph g(2);
    g.addEdge(0, 0);
    const std::vector<int> independent = IndependentSetApprox{}.solve(g);
    CHECK_EQ(independent.size(), std::size_t{1});
    CHECK_EQ(independent[0], 1);
    checkIndependentSet(g, independent);
}

TEST(IndependentSet_ParallelEdges_DoNotChangeNeighborhood) {
    Graph g(4);
    g.addEdge(0, 1);
    g.addEdge(0, 1);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(2, 3);
    const std::vector<int> independent = IndependentSetApprox{}.solve(g);
    CHECK_EQ(independent.size(), std::size_t{2});
    CHECK_EQ(independent[0], 0);
    CHECK_EQ(independent[1], 2);
    checkIndependentSet(g, independent);
}

TEST(IndependentSet_RandomGraphs_ValidAndRatioBound) {
    std::mt19937 rng(kSeed + 1);
    std::uniform_int_distribution<int> vertexCountDist(0, 9);
    std::uniform_real_distribution<double> probability(0.05, 0.75);

    for (int iteration = 0; iteration < 250; ++iteration) {
        const int n = vertexCountDist(rng);
        const Graph g = randomSimpleGraph(rng, n, probability(rng));
        const std::vector<int> independent = IndependentSetApprox{}.solve(g);
        checkIndependentSet(g, independent);
        const int optimum = bruteMaxIndependentSet(g);
        const int delta = maxSimpleDegree(g);
        CHECK(static_cast<int>(independent.size()) * (delta + 1) >= optimum);
    }
}

// ---------- 点支配集 ----------

TEST(DominatingSet_EmptyGraph_EmptySet) {
    const Graph g(0);
    const std::vector<int> dominating = DominatingSetApprox{}.solve(g);
    CHECK(dominating.empty());
    checkDominatingSet(g, dominating);
}

TEST(DominatingSet_IsolatedVertices_AllSelected) {
    const Graph g(5);
    const std::vector<int> dominating = DominatingSetApprox{}.solve(g);
    CHECK_EQ(dominating.size(), std::size_t{5});
    checkDominatingSet(g, dominating);
}

TEST(DominatingSet_Path_IsValid) {
    for (int n = 1; n <= 10; ++n) {
        const Graph g = makePath(n);
        const std::vector<int> dominating = DominatingSetApprox{}.solve(g);
        checkDominatingSet(g, dominating);
    }
}

TEST(DominatingSet_Star_SelectsCenter) {
    for (int leaves = 1; leaves <= 7; ++leaves) {
        const Graph g = makeStar(leaves);
        const std::vector<int> dominating = DominatingSetApprox{}.solve(g);
        CHECK_EQ(dominating.size(), std::size_t{1});
        CHECK_EQ(dominating[0], 0);
        checkDominatingSet(g, dominating);
    }
}

TEST(DominatingSet_Cycle_IsValid) {
    for (int n = 3; n <= 10; ++n) {
        const Graph g = makeCycle(n);
        const std::vector<int> dominating = DominatingSetApprox{}.solve(g);
        checkDominatingSet(g, dominating);
    }
}

TEST(DominatingSet_CompleteGraph_OneVertex) {
    for (int n = 1; n <= 7; ++n) {
        const Graph g = makeComplete(n);
        const std::vector<int> dominating = DominatingSetApprox{}.solve(g);
        CHECK_EQ(dominating.size(), std::size_t{1});
        checkDominatingSet(g, dominating);
    }
}

TEST(DominatingSet_CompleteBipartite_IsValid) {
    for (int left = 1; left <= 5; ++left) {
        for (int right = 1; right <= 5; ++right) {
            const Graph g = makeCompleteBipartite(left, right);
            const std::vector<int> dominating = DominatingSetApprox{}.solve(g);
            checkDominatingSet(g, dominating);
        }
    }
}

TEST(DominatingSet_SelfLoops_DoNotReplaceDomination) {
    Graph g(3);
    g.addEdge(0, 0);
    g.addEdge(1, 1);
    g.addEdge(1, 2);
    const std::vector<int> dominating = DominatingSetApprox{}.solve(g);
    CHECK_EQ(dominating.size(), std::size_t{2});
    CHECK_EQ(dominating[0], 0);
    CHECK_EQ(dominating[1], 1);
    checkDominatingSet(g, dominating);
}

TEST(DominatingSet_SelfLoopOnly_VertexSelected) {
    Graph g(2);
    g.addEdge(0, 0);
    const std::vector<int> dominating = DominatingSetApprox{}.solve(g);
    CHECK_EQ(dominating.size(), std::size_t{2});
    checkDominatingSet(g, dominating);
}

TEST(DominatingSet_ParallelEdges_DoNotChangeDegrees) {
    Graph g(4);
    g.addEdge(0, 1);
    g.addEdge(0, 1);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(2, 3);
    const std::vector<int> dominating = DominatingSetApprox{}.solve(g);
    checkDominatingSet(g, dominating);
}

TEST(DominatingSet_RandomGraphs_AreValid) {
    std::mt19937 rng(kSeed + 2);
    std::uniform_int_distribution<int> vertexCountDist(0, 9);
    std::uniform_real_distribution<double> probability(0.05, 0.75);

    for (int iteration = 0; iteration < 250; ++iteration) {
        const int n = vertexCountDist(rng);
        const Graph g = randomSimpleGraph(rng, n, probability(rng));
        const std::vector<int> dominating = DominatingSetApprox{}.solve(g);
        checkDominatingSet(g, dominating);
    }
}

TEST(IndependentSet_MatchesNaiveRecompute) {
    std::mt19937 rng(kSeed + 3);
    std::uniform_int_distribution<int> vertexCountDist(0, 10);
    std::uniform_real_distribution<double> probability(0.05, 0.75);

    for (int iteration = 0; iteration < 150; ++iteration) {
        const int n = vertexCountDist(rng);
        const Graph g = randomSimpleGraph(rng, n, probability(rng));
        const std::vector<int> actual = IndependentSetApprox{}.solve(g);
        const std::vector<int> expected = naiveGreedySet(g, true);
        CHECK(actual == expected);
    }
}

TEST(DominatingSet_MatchesNaiveRecompute) {
    std::mt19937 rng(kSeed + 4);
    std::uniform_int_distribution<int> vertexCountDist(0, 10);
    std::uniform_real_distribution<double> probability(0.05, 0.75);

    for (int iteration = 0; iteration < 150; ++iteration) {
        const int n = vertexCountDist(rng);
        const Graph g = randomSimpleGraph(rng, n, probability(rng));
        const std::vector<int> actual = DominatingSetApprox{}.solve(g);
        const std::vector<int> expected = naiveGreedySet(g, false);
        CHECK(actual == expected);
    }
}

TEST(Covering_LargePath_TerminatesAndStaysValid) {
    const Graph g = makePath(1000);
    const std::vector<int> cover = VertexCoverApprox{}.solve(g);
    const std::vector<int> independent = IndependentSetApprox{}.solve(g);
    const std::vector<int> dominating = DominatingSetApprox{}.solve(g);
    checkVertexCover(g, cover);
    checkIndependentSet(g, independent);
    checkDominatingSet(g, dominating);
}
