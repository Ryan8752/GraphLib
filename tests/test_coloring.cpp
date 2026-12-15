#include "graphlib/coloring/greedy_vertex_coloring.hpp"
#include "graphlib/coloring/mishra_gries.hpp"
#include "graphlib/core/graph.hpp"
#include "test_framework.hpp"

#include <algorithm>
#include <cstddef>
#include <random>
#include <stdexcept>
#include <vector>

using graphlib::Edge;
using graphlib::EdgeColoringResult;
using graphlib::Graph;
using graphlib::GreedyVertexColoring;
using graphlib::MishraGriesEdgeColoring;
using graphlib::VertexColoringResult;

TEST_GROUP("coloring")

namespace {

constexpr unsigned kSeed = 20261215u;

int maxDegree(const Graph& g) {
    int delta = 0;
    for (int v = 0; v < g.vertexCount(); ++v) {
        delta = std::max(delta, g.degree(v));
    }
    return delta;
}

void checkEdgeColoring(const Graph& g, const EdgeColoringResult& result) {
    const int m = g.edgeCount();
    CHECK_EQ(result.color.size(), static_cast<std::size_t>(m));
    if (m == 0) {
        CHECK_EQ(result.colorCount, 0);
        return;
    }

    CHECK(result.colorCount >= 1);
    CHECK(result.colorCount <= maxDegree(g) + 1);
    CHECK_EQ(result.colorCount, *std::max_element(result.color.begin(), result.color.end()));

    std::vector<std::vector<char>> used(
        static_cast<std::size_t>(g.vertexCount()),
        std::vector<char>(static_cast<std::size_t>(result.colorCount + 1), 0));
    for (int edgeId = 0; edgeId < m; ++edgeId) {
        const int c = result.color[static_cast<std::size_t>(edgeId)];
        CHECK(c >= 1 && c <= result.colorCount);
        const Edge& edge = g.edge(edgeId);
        CHECK(used[static_cast<std::size_t>(edge.u)][static_cast<std::size_t>(c)] == 0);
        CHECK(used[static_cast<std::size_t>(edge.v)][static_cast<std::size_t>(c)] == 0);
        used[static_cast<std::size_t>(edge.u)][static_cast<std::size_t>(c)] = 1;
        used[static_cast<std::size_t>(edge.v)][static_cast<std::size_t>(c)] = 1;
    }
}

void checkVertexColoring(const Graph& g, const VertexColoringResult& result) {
    const int n = g.vertexCount();
    CHECK_EQ(result.color.size(), static_cast<std::size_t>(n));
    if (n == 0) {
        CHECK_EQ(result.colorCount, 0);
        return;
    }

    CHECK(result.colorCount >= 1);
    CHECK(result.colorCount <= maxDegree(g) + 1);
    CHECK_EQ(result.colorCount, *std::max_element(result.color.begin(), result.color.end()));
    for (int v = 0; v < n; ++v) {
        const int c = result.color[static_cast<std::size_t>(v)];
        CHECK(c >= 1 && c <= result.colorCount);
    }
    for (int edgeId = 0; edgeId < g.edgeCount(); ++edgeId) {
        const Edge& edge = g.edge(edgeId);
        CHECK(result.color[static_cast<std::size_t>(edge.u)] !=
              result.color[static_cast<std::size_t>(edge.v)]);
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

Graph makeComplete(int n) {
    Graph g(n);
    for (int u = 0; u < n; ++u) {
        for (int v = u + 1; v < n; ++v) {
            g.addEdge(u, v);
        }
    }
    return g;
}

Graph makePetersen() {
    Graph g(10);
    for (int i = 0; i < 5; ++i) {
        g.addEdge(i, (i + 1) % 5);
        g.addEdge(5 + i, 5 + (i + 2) % 5);
        g.addEdge(i, 5 + i);
    }
    return g;
}

Graph randomSimple(std::mt19937& rng, int n, double probability) {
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

/// @brief 小图暴力边色数（最多使用 Δ+1 色）。
int bruteEdgeChromaticIndex(const Graph& g) {
    if (g.edgeCount() == 0) {
        return 0;
    }
    const int delta = maxDegree(g);
    for (int k = 1; k <= delta; ++k) {
        std::vector<int> color(static_cast<std::size_t>(g.edgeCount()), 0);
        std::vector<std::vector<char>> used(
            static_cast<std::size_t>(g.vertexCount()),
            std::vector<char>(static_cast<std::size_t>(k + 1), 0));
        if (canColorEdges(g, k, 0, color, used)) {
            return k;
        }
    }
    return delta + 1;
}

template <typename Fn>
void forEachSimpleGraph(int n, Fn&& fn) {
    std::vector<std::pair<int, int>> pairs;
    for (int u = 0; u < n; ++u) {
        for (int v = u + 1; v < n; ++v) {
            pairs.emplace_back(u, v);
        }
    }
    const unsigned long long total = 1ULL << pairs.size();
    for (unsigned long long mask = 0; mask < total; ++mask) {
        Graph g(n);
        for (std::size_t i = 0; i < pairs.size(); ++i) {
            if ((mask >> i) & 1ULL) {
                g.addEdge(pairs[i].first, pairs[i].second);
            }
        }
        fn(g);
    }
}

}  // namespace

// ---------- Mishra–Gries 边染色 ----------

TEST(MishraGries_EmptyAndEdgelessGraphs) {
    const Graph empty(0);
    const EdgeColoringResult emptyResult = MishraGriesEdgeColoring{}.solve(empty);
    CHECK_EQ(emptyResult.colorCount, 0);
    checkEdgeColoring(empty, emptyResult);

    const Graph edgeless(8);
    const EdgeColoringResult edgelessResult = MishraGriesEdgeColoring{}.solve(edgeless);
    CHECK_EQ(edgelessResult.colorCount, 0);
    checkEdgeColoring(edgeless, edgelessResult);
}

TEST(MishraGries_SingleEdgeAndMatching) {
    Graph single(2);
    single.addEdge(0, 1);
    const EdgeColoringResult singleResult = MishraGriesEdgeColoring{}.solve(single);
    CHECK_EQ(singleResult.colorCount, 1);
    checkEdgeColoring(single, singleResult);

    Graph matching(6);
    matching.addEdge(0, 1);
    matching.addEdge(2, 3);
    matching.addEdge(4, 5);
    const EdgeColoringResult matchingResult = MishraGriesEdgeColoring{}.solve(matching);
    CHECK_EQ(matchingResult.colorCount, 1);
    checkEdgeColoring(matching, matchingResult);
}

TEST(MishraGries_PathStarAndCycles) {
    const Graph path = makePath(12);
    checkEdgeColoring(path, MishraGriesEdgeColoring{}.solve(path));

    const Graph star = makeStar(9);
    checkEdgeColoring(star, MishraGriesEdgeColoring{}.solve(star));

    const Graph c5 = makeCycle(5);
    const EdgeColoringResult c5Result = MishraGriesEdgeColoring{}.solve(c5);
    CHECK_EQ(c5Result.colorCount, 3);
    checkEdgeColoring(c5, c5Result);

    const Graph c6 = makeCycle(6);
    checkEdgeColoring(c6, MishraGriesEdgeColoring{}.solve(c6));
}

TEST(MishraGries_KnownHardGraphs) {
    const Graph k4 = makeComplete(4);
    const EdgeColoringResult k4Result = MishraGriesEdgeColoring{}.solve(k4);
    CHECK(k4Result.colorCount >= bruteEdgeChromaticIndex(k4));
    checkEdgeColoring(k4, k4Result);

    const Graph k5 = makeComplete(5);
    const EdgeColoringResult k5Result = MishraGriesEdgeColoring{}.solve(k5);
    CHECK(k5Result.colorCount >= bruteEdgeChromaticIndex(k5));
    checkEdgeColoring(k5, k5Result);

    const Graph petersen = makePetersen();
    const EdgeColoringResult petersenResult = MishraGriesEdgeColoring{}.solve(petersen);
    CHECK(petersenResult.colorCount >= bruteEdgeChromaticIndex(petersen));
    checkEdgeColoring(petersen, petersenResult);
}

TEST(MishraGries_RandomSimpleGraphs) {
    std::mt19937 rng(kSeed);
    for (int trial = 0; trial < 250; ++trial) {
        const int n = 2 + static_cast<int>(rng() % 17);
        const double probability = 0.1 + 0.8 * static_cast<double>(rng() % 100) / 100.0;
        const Graph g = randomSimple(rng, n, probability);
        const EdgeColoringResult result = MishraGriesEdgeColoring{}.solve(g);
        checkEdgeColoring(g, result);
        if (g.edgeCount() <= 10) {
            CHECK(result.colorCount >= bruteEdgeChromaticIndex(g));
        }
    }
}

TEST(MishraGries_ExhaustiveSmallSimpleGraphs) {
    for (int n = 1; n <= 5; ++n) {
        forEachSimpleGraph(n, [](const Graph& g) {
            if (g.edgeCount() == 0) {
                return;
            }
            const EdgeColoringResult result = MishraGriesEdgeColoring{}.solve(g);
            checkEdgeColoring(g, result);
            CHECK(result.colorCount >= bruteEdgeChromaticIndex(g));
        });
    }
}

TEST(MishraGries_RejectsNonSimpleGraphs) {
    Graph selfLoop(2);
    selfLoop.addEdge(0, 0);
    CHECK_THROW(MishraGriesEdgeColoring{}.solve(selfLoop), std::invalid_argument);

    Graph parallel(2);
    parallel.addEdge(0, 1);
    parallel.addEdge(0, 1);
    CHECK_THROW(MishraGriesEdgeColoring{}.solve(parallel), std::invalid_argument);
}

// ---------- 贪心点染色 ----------

TEST(GreedyVertex_EmptyAndEdgelessGraphs) {
    const Graph empty(0);
    const VertexColoringResult emptyResult = GreedyVertexColoring{}.solve(empty);
    CHECK_EQ(emptyResult.colorCount, 0);
    checkVertexColoring(empty, emptyResult);

    const Graph edgeless(6);
    const VertexColoringResult edgelessResult = GreedyVertexColoring{}.solve(edgeless);
    CHECK_EQ(edgelessResult.colorCount, 1);
    checkVertexColoring(edgeless, edgelessResult);
}

TEST(GreedyVertex_PathStarAndCycles) {
    const Graph path = makePath(10);
    checkVertexColoring(path, GreedyVertexColoring{}.solve(path));

    const Graph star = makeStar(8);
    const VertexColoringResult starResult = GreedyVertexColoring{}.solve(star);
    CHECK_EQ(starResult.colorCount, 2);
    checkVertexColoring(star, starResult);

    const Graph c5 = makeCycle(5);
    const VertexColoringResult c5Result = GreedyVertexColoring{}.solve(c5);
    CHECK_EQ(c5Result.colorCount, 3);
    checkVertexColoring(c5, c5Result);

    const Graph c6 = makeCycle(6);
    checkVertexColoring(c6, GreedyVertexColoring{}.solve(c6));
}

TEST(GreedyVertex_Path5_ExactLabelsMatchPseudocode) {
    const Graph path = makePath(5);
    const VertexColoringResult result = GreedyVertexColoring{}.solve(path);
    CHECK(result.color == std::vector<int>({2, 1, 2, 1, 2}));
    CHECK_EQ(result.colorCount, 2);
    checkVertexColoring(path, result);
}

TEST(GreedyVertex_KnownGraphs) {
    const Graph k4 = makeComplete(4);
    const VertexColoringResult k4Result = GreedyVertexColoring{}.solve(k4);
    CHECK_EQ(k4Result.colorCount, 4);
    checkVertexColoring(k4, k4Result);

    const Graph k5 = makeComplete(5);
    CHECK_EQ(GreedyVertexColoring{}.solve(k5).colorCount, 5);

    const Graph petersen = makePetersen();
    const VertexColoringResult petersenResult = GreedyVertexColoring{}.solve(petersen);
    CHECK(petersenResult.colorCount >= 3);
    checkVertexColoring(petersen, petersenResult);
}

TEST(GreedyVertex_RandomSimpleGraphs) {
    std::mt19937 rng(kSeed + 1);
    for (int trial = 0; trial < 250; ++trial) {
        const int n = 1 + static_cast<int>(rng() % 29);
        const double probability = 0.05 + 0.9 * static_cast<double>(rng() % 100) / 100.0;
        const Graph g = randomSimple(rng, n, probability);
        checkVertexColoring(g, GreedyVertexColoring{}.solve(g));
    }
}

TEST(GreedyVertex_ExhaustiveSmallSimpleGraphs) {
    for (int n = 1; n <= 5; ++n) {
        forEachSimpleGraph(n, [](const Graph& g) {
            checkVertexColoring(g, GreedyVertexColoring{}.solve(g));
        });
    }
}

TEST(GreedyVertex_SelfLoopThrowsAndParallelEdgesAllowed) {
    Graph selfLoop(2);
    selfLoop.addEdge(0, 0);
    selfLoop.addEdge(0, 1);
    CHECK_THROW(GreedyVertexColoring{}.solve(selfLoop), std::invalid_argument);

    Graph parallel(2);
    parallel.addEdge(0, 1);
    parallel.addEdge(0, 1);
    const VertexColoringResult result = GreedyVertexColoring{}.solve(parallel);
    CHECK_EQ(result.colorCount, 2);
    checkVertexColoring(parallel, result);
}
