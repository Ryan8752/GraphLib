#include "graphlib/core/graph.hpp"
#include "graphlib/matching/blossom.hpp"
#include "graphlib/matching/hopcroft_karp.hpp"
#include "graphlib/matching/hungarian.hpp"
#include "graphlib/matching/maximal_matching.hpp"
#include "graphlib/matching/minimum_edge_cover.hpp"
#include "test_framework.hpp"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <random>
#include <stdexcept>
#include <vector>

using graphlib::BlossomMatcher;
using graphlib::Edge;
using graphlib::EdgeRef;
using graphlib::Graph;
using graphlib::HopcroftKarpMatcher;
using graphlib::HungarianMatcher;
using graphlib::MatchingResult;
using graphlib::MaximalMatching;
using graphlib::MinimumEdgeCover;

TEST_GROUP("matching")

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

Graph makeCompleteBipartite(int leftCount, int rightCount) {
    Graph g(leftCount + rightCount);
    for (int u = 0; u < leftCount; ++u) {
        for (int v = 0; v < rightCount; ++v) {
            g.addEdge(u, leftCount + v);
        }
    }
    return g;
}

Graph makePetersen() {
    Graph g(10);
    for (int i = 0; i < 5; ++i) {
        g.addEdge(i, (i + 1) % 5);
        g.addEdge(i, i + 5);
    }
    g.addEdge(5, 7);
    g.addEdge(7, 9);
    g.addEdge(9, 6);
    g.addEdge(6, 8);
    g.addEdge(8, 5);
    return g;
}

Graph randomGraph(std::mt19937& rng, int n, int m) {
    Graph g(n);
    if (n <= 0 || m <= 0) {
        return g;
    }
    std::uniform_int_distribution<int> vertex(0, n - 1);
    for (int i = 0; i < m; ++i) {
        g.addEdge(vertex(rng), vertex(rng));
    }
    return g;
}

Graph randomConnectedGraph(std::mt19937& rng, int n, int extraEdges) {
    Graph g(n);
    for (int i = 0; i + 1 < n; ++i) {
        g.addEdge(i, i + 1);
    }
    if (n <= 1) {
        return g;
    }
    std::uniform_int_distribution<int> vertex(0, n - 1);
    for (int i = 0; i < extraEdges; ++i) {
        g.addEdge(vertex(rng), vertex(rng));
    }
    return g;
}

Graph randomBipartite(std::mt19937& rng, int leftCount, int rightCount, int m) {
    Graph g(leftCount + rightCount);
    if (leftCount <= 0 || rightCount <= 0 || m <= 0) {
        return g;
    }
    std::uniform_int_distribution<int> leftDist(0, leftCount - 1);
    std::uniform_int_distribution<int> rightDist(0, rightCount - 1);
    for (int i = 0; i < m; ++i) {
        g.addEdge(leftDist(rng), leftCount + rightDist(rng));
    }
    return g;
}

int maxMatchingBrute(const Graph& g) {
    const int n = g.vertexCount();
    std::vector<int> memo(std::size_t{1} << n, -1);

    std::function<int(int)> dp = [&](int mask) -> int {
        if (mask == 0) {
            return 0;
        }
        int& cached = memo[static_cast<std::size_t>(mask)];
        if (cached != -1) {
            return cached;
        }

        int v = 0;
        while ((mask & (1 << v)) == 0) {
            ++v;
        }

        int best = dp(mask & ~(1 << v));
        for (const EdgeRef& ref : g.adjacent(v)) {
            const int u = ref.to;
            if (u != v && (mask & (1 << u)) != 0) {
                best = std::max(best, 1 + dp(mask & ~(1 << v) & ~(1 << u)));
            }
        }
        cached = best;
        return best;
    };

    return dp((1 << n) - 1);
}

void checkMatching(const Graph& g, const MatchingResult& result) {
    const int n = g.vertexCount();
    const int m = g.edgeCount();

    CHECK_EQ(result.match.size(), static_cast<std::size_t>(n));
    CHECK_EQ(result.size, static_cast<int>(result.edgeIds.size()));

    std::vector<char> pairHasEdge(static_cast<std::size_t>(n), 0);
    std::vector<char> seenEdge(static_cast<std::size_t>(m), 0);
    int matchedVertices = 0;

    for (int v = 0; v < n; ++v) {
        const int u = result.match[static_cast<std::size_t>(v)];
        if (u == -1) {
            continue;
        }
        CHECK(u >= 0 && u < n);
        CHECK(u != v);
        CHECK_EQ(result.match[static_cast<std::size_t>(u)], v);
        ++matchedVertices;
    }

    for (int edgeId : result.edgeIds) {
        CHECK(edgeId >= 0 && edgeId < m);
        if (edgeId < 0 || edgeId >= m) {
            continue;
        }
        CHECK_EQ(seenEdge[static_cast<std::size_t>(edgeId)], 0);
        seenEdge[static_cast<std::size_t>(edgeId)] = 1;

        const Edge& edge = g.edge(edgeId);
        CHECK(edge.u != edge.v);
        CHECK_EQ(result.match[static_cast<std::size_t>(edge.u)], edge.v);
        CHECK_EQ(result.match[static_cast<std::size_t>(edge.v)], edge.u);
        pairHasEdge[static_cast<std::size_t>(std::min(edge.u, edge.v))] = 1;
    }

    CHECK_EQ(matchedVertices, 2 * result.size);
    for (int v = 0; v < n; ++v) {
        const int u = result.match[static_cast<std::size_t>(v)];
        if (u > v) {
            CHECK(pairHasEdge[static_cast<std::size_t>(v)] != 0);
        }
    }
}

void checkMaximal(const Graph& g, const MatchingResult& result) {
    checkMatching(g, result);
    for (int edgeId = 0; edgeId < g.edgeCount(); ++edgeId) {
        const Edge& edge = g.edge(edgeId);
        if (edge.u == edge.v) {
            continue;
        }
        if (result.match[static_cast<std::size_t>(edge.u)] == -1 &&
            result.match[static_cast<std::size_t>(edge.v)] == -1) {
            CHECK(false);
        }
    }
}

void checkCover(const Graph& g, const std::vector<int>& cover, int expectedSize) {
    const int n = g.vertexCount();
    CHECK_EQ(static_cast<int>(cover.size()), expectedSize);

    std::vector<char> covered(static_cast<std::size_t>(n), 0);
    std::vector<char> seen(static_cast<std::size_t>(g.edgeCount()), 0);
    for (std::size_t i = 0; i < cover.size(); ++i) {
        const int edgeId = cover[i];
        CHECK(edgeId >= 0 && edgeId < g.edgeCount());
        if (edgeId < 0 || edgeId >= g.edgeCount()) {
            continue;
        }
        CHECK_EQ(seen[static_cast<std::size_t>(edgeId)], 0);
        seen[static_cast<std::size_t>(edgeId)] = 1;
        if (i > 0) {
            CHECK(cover[i - 1] < edgeId);
        }

        const Edge& edge = g.edge(edgeId);
        covered[static_cast<std::size_t>(edge.u)] = 1;
        covered[static_cast<std::size_t>(edge.v)] = 1;
    }

    for (int v = 0; v < n; ++v) {
        CHECK(covered[static_cast<std::size_t>(v)] != 0);
    }
}

}  // namespace

// ---------------------------------------------------------------------------
// 二分图：匈牙利 / Hopcroft-Karp
// ---------------------------------------------------------------------------

TEST(Hungarian_EmptyGraph) {
    const Graph g(0);
    const MatchingResult result = HungarianMatcher{}.solve(g);
    CHECK_EQ(result.size, 0);
    CHECK(result.match.empty());
    CHECK(result.edgeIds.empty());
}

TEST(Hungarian_IsolatedVertices) {
    const Graph g(4);
    const MatchingResult result = HungarianMatcher{}.solve(g);
    CHECK_EQ(result.size, 0);
    CHECK_EQ(result.match.size(), static_cast<std::size_t>(4));
    for (int v = 0; v < 4; ++v) {
        CHECK_EQ(result.match[static_cast<std::size_t>(v)], -1);
    }
    checkMatching(g, result);
}

TEST(Hungarian_SingleEdge) {
    Graph g(2);
    g.addEdge(0, 1);
    const MatchingResult result = HungarianMatcher{}.solve(g);
    CHECK_EQ(result.size, 1);
    CHECK_EQ(result.match[0], 1);
    CHECK_EQ(result.match[1], 0);
    checkMatching(g, result);
}

TEST(Hungarian_K2_2) {
    const Graph g = makeCompleteBipartite(2, 2);
    const MatchingResult result = HungarianMatcher{}.solve(g);
    CHECK_EQ(result.size, 2);
    checkMatching(g, result);
}

TEST(Hungarian_K3_3) {
    const Graph g = makeCompleteBipartite(3, 3);
    const MatchingResult result = HungarianMatcher{}.solve(g);
    CHECK_EQ(result.size, 3);
    checkMatching(g, result);
}

TEST(Hungarian_DisconnectedComponents) {
    Graph g(8);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(2, 3);
    g.addEdge(4, 5);
    g.addEdge(5, 6);
    g.addEdge(6, 7);
    const MatchingResult result = HungarianMatcher{}.solve(g);
    CHECK_EQ(result.size, 4);
    checkMatching(g, result);
}

TEST(Hungarian_ParallelEdges) {
    Graph g(4);
    g.addEdge(0, 1);
    g.addEdge(0, 1);
    g.addEdge(2, 3);
    g.addEdge(2, 3);
    const MatchingResult result = HungarianMatcher{}.solve(g);
    CHECK_EQ(result.size, 2);
    checkMatching(g, result);
}

TEST(Hungarian_ExplicitPartition) {
    Graph g(4);
    g.addEdge(0, 2);
    g.addEdge(0, 3);
    g.addEdge(1, 2);
    const std::vector<int> left{1, 0};
    const std::vector<int> right{3, 2};
    const MatchingResult result = HungarianMatcher{}.solve(g, left, right);
    CHECK_EQ(result.size, 2);
    checkMatching(g, result);
}

TEST(Hungarian_NonBipartite_Throws) {
    const Graph g = makeCycle(3);
    CHECK_THROW(HungarianMatcher{}.solve(g), std::invalid_argument);
}

TEST(Hungarian_InvalidExplicitPartition_Throws) {
    Graph g(3);
    g.addEdge(0, 1);
    CHECK_THROW(HungarianMatcher{}.solve(g, std::vector<int>{0}, std::vector<int>{0}),
                std::invalid_argument);
    CHECK_THROW(HungarianMatcher{}.solve(g, std::vector<int>{0, 1}, std::vector<int>{2}),
                std::invalid_argument);
}

TEST(HopcroftKarp_EmptyGraph) {
    const Graph g(0);
    const MatchingResult result = HopcroftKarpMatcher{}.solve(g);
    CHECK_EQ(result.size, 0);
    CHECK(result.match.empty());
    CHECK(result.edgeIds.empty());
}

TEST(HopcroftKarp_ParallelEdges) {
    Graph g(4);
    g.addEdge(0, 2);
    g.addEdge(0, 2);
    g.addEdge(1, 3);
    const MatchingResult result = HopcroftKarpMatcher{}.solve(g);
    CHECK_EQ(result.size, 2);
    checkMatching(g, result);
}

TEST(HopcroftKarp_ExplicitPartition) {
    const Graph g = makeCompleteBipartite(2, 3);
    const MatchingResult result = HopcroftKarpMatcher{}.solve(g, std::vector<int>{0, 1},
                                                             std::vector<int>{2, 3, 4});
    CHECK_EQ(result.size, 2);
    checkMatching(g, result);
}

TEST(HopcroftKarp_MatchesHungarian_Random) {
    std::mt19937 rng(kSeed);
    std::uniform_int_distribution<int> leftDist(0, 5);
    std::uniform_int_distribution<int> rightDist(0, 5);
    std::uniform_int_distribution<int> edgeDist(0, 18);

    for (int iteration = 0; iteration < 250; ++iteration) {
        const int leftCount = leftDist(rng);
        const int rightCount = rightDist(rng);
        const Graph g = randomBipartite(rng, leftCount, rightCount, edgeDist(rng));
        const MatchingResult hungarian = HungarianMatcher{}.solve(g);
        const MatchingResult hopcroftKarp = HopcroftKarpMatcher{}.solve(g);
        CHECK_EQ(hungarian.size, maxMatchingBrute(g));
        CHECK_EQ(hopcroftKarp.size, hungarian.size);
        checkMatching(g, hungarian);
        checkMatching(g, hopcroftKarp);
    }
}

// ---------------------------------------------------------------------------
// 一般图：带花树
// ---------------------------------------------------------------------------

TEST(Blossom_EmptyGraph) {
    const Graph g(0);
    const MatchingResult result = BlossomMatcher{}.solve(g);
    CHECK_EQ(result.size, 0);
    CHECK(result.match.empty());
    CHECK(result.edgeIds.empty());
}

TEST(Blossom_SingleEdge) {
    Graph g(2);
    g.addEdge(0, 1);
    const MatchingResult result = BlossomMatcher{}.solve(g);
    CHECK_EQ(result.size, 1);
    checkMatching(g, result);
}

TEST(Blossom_C5) {
    const Graph g = makeCycle(5);
    const MatchingResult result = BlossomMatcher{}.solve(g);
    CHECK_EQ(result.size, 2);
    checkMatching(g, result);
}

TEST(Blossom_TriangleWithTail) {
    Graph g(4);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(2, 0);
    g.addEdge(2, 3);
    const MatchingResult result = BlossomMatcher{}.solve(g);
    CHECK_EQ(result.size, 2);
    checkMatching(g, result);
}

TEST(Blossom_Petersen) {
    const Graph g = makePetersen();
    const MatchingResult result = BlossomMatcher{}.solve(g);
    CHECK_EQ(result.size, 5);
    checkMatching(g, result);
}

TEST(Blossom_ParallelEdgesAndSelfLoops) {
    Graph g(4);
    g.addEdge(0, 0);
    g.addEdge(0, 1);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(2, 2);
    g.addEdge(2, 3);
    const MatchingResult result = BlossomMatcher{}.solve(g);
    CHECK_EQ(result.size, 2);
    checkMatching(g, result);
}

TEST(Blossom_AllSimpleGraphs_FiveVertices) {
    constexpr int n = 5;
    constexpr int edgeSlots = n * (n - 1) / 2;
    for (int mask = 0; mask < (1 << edgeSlots); ++mask) {
        Graph g(n);
        int bit = 0;
        for (int u = 0; u < n; ++u) {
            for (int v = u + 1; v < n; ++v, ++bit) {
                if ((mask & (1 << bit)) != 0) {
                    g.addEdge(u, v);
                }
            }
        }

        const MatchingResult result = BlossomMatcher{}.solve(g);
        CHECK_EQ(result.size, maxMatchingBrute(g));
        checkMatching(g, result);
    }
}

TEST(Blossom_MatchesBruteForce_Random) {
    std::mt19937 rng(kSeed);
    std::uniform_int_distribution<int> nDist(0, 9);
    std::uniform_int_distribution<int> mDist(0, 18);

    for (int iteration = 0; iteration < 250; ++iteration) {
        const Graph g = randomGraph(rng, nDist(rng), mDist(rng));
        const MatchingResult result = BlossomMatcher{}.solve(g);
        CHECK_EQ(result.size, maxMatchingBrute(g));
        checkMatching(g, result);
    }
}

TEST(Blossom_BipartiteCrossCheck) {
    std::mt19937 rng(kSeed + 1u);
    std::uniform_int_distribution<int> leftDist(0, 5);
    std::uniform_int_distribution<int> rightDist(0, 5);
    std::uniform_int_distribution<int> edgeDist(0, 16);

    for (int iteration = 0; iteration < 150; ++iteration) {
        const Graph g = randomBipartite(rng, leftDist(rng), rightDist(rng), edgeDist(rng));
        const MatchingResult blossom = BlossomMatcher{}.solve(g);
        const MatchingResult hungarian = HungarianMatcher{}.solve(g);
        CHECK_EQ(blossom.size, hungarian.size);
        checkMatching(g, blossom);
    }
}

// ---------------------------------------------------------------------------
// 极大匹配
// ---------------------------------------------------------------------------

TEST(MaximalMatching_EmptyGraph) {
    const Graph g(0);
    const MatchingResult result = MaximalMatching{}.solve(g);
    CHECK_EQ(result.size, 0);
    CHECK(result.match.empty());
    CHECK(result.edgeIds.empty());
}

TEST(MaximalMatching_Path) {
    const Graph g = makePath(4);
    const MatchingResult result = MaximalMatching{}.solve(g);
    CHECK_EQ(result.size, 2);
    checkMaximal(g, result);
}

TEST(MaximalMatching_Star) {
    Graph g(5);
    for (int v = 1; v < 5; ++v) {
        g.addEdge(0, v);
    }
    const MatchingResult result = MaximalMatching{}.solve(g);
    CHECK_EQ(result.size, 1);
    checkMaximal(g, result);
}

TEST(MaximalMatching_NotMaximum) {
    Graph g(4);
    g.addEdge(1, 2);
    g.addEdge(0, 1);
    g.addEdge(2, 3);
    const MatchingResult result = MaximalMatching{}.solve(g);
    CHECK_EQ(result.size, 1);
    CHECK_EQ(maxMatchingBrute(g), 2);
    checkMaximal(g, result);
}

TEST(MaximalMatching_SkipsSelfLoopsAndParallelEdges) {
    Graph g(3);
    g.addEdge(0, 0);
    g.addEdge(0, 1);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    const MatchingResult result = MaximalMatching{}.solve(g);
    CHECK_EQ(result.size, 1);
    checkMaximal(g, result);
}

TEST(MaximalMatching_Random_IsMaximal) {
    std::mt19937 rng(kSeed + 2u);
    std::uniform_int_distribution<int> nDist(0, 9);
    std::uniform_int_distribution<int> mDist(0, 18);

    for (int iteration = 0; iteration < 200; ++iteration) {
        const Graph g = randomGraph(rng, nDist(rng), mDist(rng));
        const MatchingResult result = MaximalMatching{}.solve(g);
        CHECK(result.size <= maxMatchingBrute(g));
        checkMaximal(g, result);
    }
}

// ---------------------------------------------------------------------------
// 最小边覆盖
// ---------------------------------------------------------------------------

TEST(MinimumEdgeCover_EmptyGraph) {
    const Graph g(0);
    const std::vector<int> cover = MinimumEdgeCover{}.solve(g);
    CHECK(cover.empty());
    checkCover(g, cover, 0);
}

TEST(MinimumEdgeCover_Path) {
    const Graph g = makePath(4);
    const std::vector<int> cover = MinimumEdgeCover{}.solve(g);
    const int optimum = g.vertexCount() - maxMatchingBrute(g);
    checkCover(g, cover, optimum);
}

TEST(MinimumEdgeCover_Star) {
    Graph g(5);
    for (int v = 1; v < 5; ++v) {
        g.addEdge(0, v);
    }
    const std::vector<int> cover = MinimumEdgeCover{}.solve(g);
    checkCover(g, cover, 4);
}

TEST(MinimumEdgeCover_Disconnected) {
    Graph g(6);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(2, 0);
    g.addEdge(3, 4);
    g.addEdge(4, 5);
    g.addEdge(5, 3);
    const std::vector<int> cover = MinimumEdgeCover{}.solve(g);
    const int optimum = g.vertexCount() - maxMatchingBrute(g);
    checkCover(g, cover, optimum);
}

TEST(MinimumEdgeCover_SelfLoopsOnly) {
    Graph g(3);
    g.addEdge(0, 0);
    g.addEdge(1, 1);
    g.addEdge(2, 2);
    const std::vector<int> cover = MinimumEdgeCover{}.solve(g);
    checkCover(g, cover, 3);
}

TEST(MinimumEdgeCover_SelfLoopPlusEdge) {
    Graph g(2);
    g.addEdge(0, 0);
    g.addEdge(0, 1);
    const std::vector<int> cover = MinimumEdgeCover{}.solve(g);
    checkCover(g, cover, 1);
}

TEST(MinimumEdgeCover_IsolatedVertex_Throws) {
    Graph g(3);
    g.addEdge(0, 1);
    CHECK_THROW(MinimumEdgeCover{}.solve(g), std::invalid_argument);
}

TEST(MinimumEdgeCover_Random_Optimal) {
    std::mt19937 rng(kSeed + 3u);
    std::uniform_int_distribution<int> nDist(2, 9);
    std::uniform_int_distribution<int> extraDist(0, 12);

    for (int iteration = 0; iteration < 200; ++iteration) {
        const Graph g = randomConnectedGraph(rng, nDist(rng), extraDist(rng));
        const std::vector<int> cover = MinimumEdgeCover{}.solve(g);
        const int optimum = g.vertexCount() - maxMatchingBrute(g);
        checkCover(g, cover, optimum);
    }
}
