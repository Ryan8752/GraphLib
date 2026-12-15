#include "graphlib/core/digraph.hpp"
#include "graphlib/core/dsu.hpp"
#include "graphlib/core/graph.hpp"
#include "graphlib/directed/strong_orientation.hpp"
#include "graphlib/directed/tarjan_scc.hpp"
#include "graphlib/traversal/bridges.hpp"
#include "test_framework.hpp"

#include <cstddef>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

using graphlib::Arc;
using graphlib::ArcRef;
using graphlib::Bridges;
using graphlib::BridgesResult;
using graphlib::Digraph;
using graphlib::DSU;
using graphlib::Edge;
using graphlib::Graph;
using graphlib::InArcRef;
using graphlib::SCCResult;
using graphlib::StrongOrientation;
using graphlib::TarjanSCC;
using graphlib::Weight;

TEST_GROUP("directed")

namespace {

constexpr unsigned kSeed = 20261213u;

Graph makeCycle(int n) {
    Graph g(n);
    for (int i = 0; i < n; ++i) {
        g.addEdge(i, (i + 1) % n);
    }
    return g;
}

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

Graph makeComplete(int n) {
    Graph g(n);
    for (int u = 0; u < n; ++u) {
        for (int v = u + 1; v < n; ++v) {
            g.addEdge(u, v);
        }
    }
    return g;
}

Digraph randomDigraph(std::mt19937& rng, int n, int m) {
    Digraph g(n);
    if (n <= 0 || m <= 0) {
        return g;
    }
    std::uniform_int_distribution<int> vertexDist(0, n - 1);
    for (int i = 0; i < m; ++i) {
        g.addArc(vertexDist(rng), vertexDist(rng));
    }
    return g;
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

// 随机树 + 每条树边两份（保证无桥、连通）+ 若干随机额外边。
Graph makeRandomBridgelessGraph(std::mt19937& rng, int n) {
    Graph g(n);
    for (int child = 1; child < n; ++child) {
        std::uniform_int_distribution<int> parentDist(0, child - 1);
        const int parent = parentDist(rng);
        g.addEdge(parent, child);
        g.addEdge(parent, child);
    }
    std::uniform_int_distribution<int> extraDist(0, n + 2);
    const int extra = extraDist(rng);
    if (n > 0) {
        std::uniform_int_distribution<int> vertexDist(0, n - 1);
        for (int i = 0; i < extra; ++i) {
            g.addEdge(vertexDist(rng), vertexDist(rng));
        }
    }
    return g;
}

bool isConnected(const Graph& g) {
    const int n = g.vertexCount();
    if (n == 0) {
        return true;
    }
    DSU dsu(n);
    for (const Edge& e : g.edges()) {
        dsu.unite(e.u, e.v);
    }
    for (int v = 1; v < n; ++v) {
        if (!dsu.same(0, v)) {
            return false;
        }
    }
    return true;
}

std::vector<std::vector<char>> computeReachability(const Digraph& g) {
    const int n = g.vertexCount();
    std::vector<std::vector<char>> reach(static_cast<std::size_t>(n),
                                         std::vector<char>(static_cast<std::size_t>(n), 0));
    for (int s = 0; s < n; ++s) {
        std::vector<int> stack;
        stack.push_back(s);
        reach[static_cast<std::size_t>(s)][static_cast<std::size_t>(s)] = 1;
        while (!stack.empty()) {
            const int u = stack.back();
            stack.pop_back();
            for (const ArcRef& ref : g.outArcs(u)) {
                if (reach[static_cast<std::size_t>(s)][static_cast<std::size_t>(ref.to)] == 0) {
                    reach[static_cast<std::size_t>(s)][static_cast<std::size_t>(ref.to)] = 1;
                    stack.push_back(ref.to);
                }
            }
        }
    }
    return reach;
}

void checkIntVector(const std::vector<int>& actual, const std::vector<int>& expected) {
    CHECK_EQ(actual.size(), expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i) {
        CHECK_EQ(actual[i], expected[i]);
    }
}

// 校验 SCC 结果：编号有效、分量内/分量间有序、与“互相可达”等价关系一致。
void checkScc(const Digraph& g, const SCCResult& result) {
    const int n = g.vertexCount();
    CHECK_EQ(result.componentCount, static_cast<int>(result.components.size()));
    CHECK_EQ(static_cast<int>(result.component.size()), n);

    std::vector<int> seen(static_cast<std::size_t>(n), 0);
    int previousMin = -1;
    for (int componentId = 0; componentId < result.componentCount; ++componentId) {
        const std::vector<int>& component = result.components[static_cast<std::size_t>(componentId)];
        CHECK(!component.empty());
        if (component.empty()) {
            continue;
        }
        CHECK(component.front() > previousMin);
        previousMin = component.front();

        int previousVertex = -1;
        for (int v : component) {
            CHECK(v >= 0 && v < n);
            if (v < 0 || v >= n) {
                continue;
            }
            CHECK_EQ(result.component[static_cast<std::size_t>(v)], componentId);
            CHECK_EQ(seen[static_cast<std::size_t>(v)], 0);
            seen[static_cast<std::size_t>(v)] = 1;
            CHECK(v > previousVertex);
            previousVertex = v;
        }
    }
    for (int v = 0; v < n; ++v) {
        CHECK_EQ(seen[static_cast<std::size_t>(v)], 1);
    }

    const std::vector<std::vector<char>> reach = computeReachability(g);
    for (int u = 0; u < n; ++u) {
        for (int v = 0; v < n; ++v) {
            const bool same = result.component[static_cast<std::size_t>(u)] ==
                              result.component[static_cast<std::size_t>(v)];
            const bool mutual = reach[static_cast<std::size_t>(u)][static_cast<std::size_t>(v)] != 0 &&
                                reach[static_cast<std::size_t>(v)][static_cast<std::size_t>(u)] != 0;
            CHECK_EQ(same, mutual);
        }
    }
}

bool isStronglyConnected(const Digraph& g) {
    const int n = g.vertexCount();
    if (n <= 1) {
        return true;
    }
    std::vector<char> forward(static_cast<std::size_t>(n), 0);
    std::vector<int> stack;
    stack.push_back(0);
    forward[0] = 1;
    while (!stack.empty()) {
        const int u = stack.back();
        stack.pop_back();
        for (const ArcRef& ref : g.outArcs(u)) {
            if (forward[static_cast<std::size_t>(ref.to)] == 0) {
                forward[static_cast<std::size_t>(ref.to)] = 1;
                stack.push_back(ref.to);
            }
        }
    }

    std::vector<char> backward(static_cast<std::size_t>(n), 0);
    stack.push_back(0);
    backward[0] = 1;
    while (!stack.empty()) {
        const int u = stack.back();
        stack.pop_back();
        for (const InArcRef& ref : g.inArcs(u)) {
            if (backward[static_cast<std::size_t>(ref.from)] == 0) {
                backward[static_cast<std::size_t>(ref.from)] = 1;
                stack.push_back(ref.from);
            }
        }
    }

    for (int v = 0; v < n; ++v) {
        if (forward[static_cast<std::size_t>(v)] == 0 || backward[static_cast<std::size_t>(v)] == 0) {
            return false;
        }
    }
    return true;
}

// 校验定向结果：弧一一对应原边（方向可翻转）、权重和一致、整图强连通。
void checkOrientation(const Graph& g, const Digraph& d) {
    CHECK_EQ(d.vertexCount(), g.vertexCount());
    CHECK_EQ(d.arcCount(), g.edgeCount());

    std::vector<std::pair<int, int>> arcs;
    Weight arcWeightSum = 0;
    for (const Arc& arc : d.arcs()) {
        arcs.emplace_back(arc.from, arc.to);
        arcWeightSum += arc.w;
    }
    Weight edgeWeightSum = 0;
    for (const Edge& edge : g.edges()) {
        edgeWeightSum += edge.w;
    }
    CHECK_EQ(arcWeightSum, edgeWeightSum);

    for (const Edge& edge : g.edges()) {
        bool found = false;
        for (std::size_t i = 0; i < arcs.size(); ++i) {
            const bool sameDirection = arcs[i].first == edge.u && arcs[i].second == edge.v;
            const bool reverseDirection = arcs[i].first == edge.v && arcs[i].second == edge.u;
            if (sameDirection || reverseDirection) {
                arcs.erase(arcs.begin() + static_cast<std::ptrdiff_t>(i));
                found = true;
                break;
            }
        }
        CHECK(found);
    }
    CHECK(arcs.empty());
    CHECK(isStronglyConnected(d));
}

}  // namespace

// ---------------------------------------------------------------------------
// Tarjan SCC
// ---------------------------------------------------------------------------

TEST(TarjanSCC_EmptyDigraph) {
    const Digraph g(0);
    const SCCResult result = TarjanSCC{}.solve(g);
    CHECK_EQ(result.componentCount, 0);
    CHECK(result.component.empty());
    CHECK(result.components.empty());
}

TEST(TarjanSCC_SingleVertex) {
    const Digraph g(1);
    const SCCResult result = TarjanSCC{}.solve(g);
    CHECK_EQ(result.componentCount, 1);
    CHECK_EQ(result.component[0], 0);
    CHECK_EQ(static_cast<int>(result.components.size()), 1);
    checkIntVector(result.components[0], {0});
    checkScc(g, result);
}

TEST(TarjanSCC_SingleVertexSelfLoop) {
    Digraph g(1);
    g.addArc(0, 0);
    const SCCResult result = TarjanSCC{}.solve(g);
    CHECK_EQ(result.componentCount, 1);
    checkIntVector(result.components[0], {0});
    checkScc(g, result);
}

TEST(TarjanSCC_PathDag_ThreeComponents) {
    Digraph g(3);
    g.addArc(0, 1);
    g.addArc(1, 2);

    const SCCResult result = TarjanSCC{}.solve(g);
    CHECK_EQ(result.componentCount, 3);
    checkIntVector(result.components[0], {0});
    checkIntVector(result.components[1], {1});
    checkIntVector(result.components[2], {2});
    checkScc(g, result);
}

TEST(TarjanSCC_Cycle_OneComponent) {
    Digraph g(3);
    g.addArc(0, 1);
    g.addArc(1, 2);
    g.addArc(2, 0);

    const SCCResult result = TarjanSCC{}.solve(g);
    CHECK_EQ(result.componentCount, 1);
    checkIntVector(result.components[0], {0, 1, 2});
    checkScc(g, result);
}

TEST(TarjanSCC_TwoCycles_OneWayArc) {
    Digraph g(6);
    g.addArc(0, 1);
    g.addArc(1, 2);
    g.addArc(2, 0);
    g.addArc(3, 4);
    g.addArc(4, 5);
    g.addArc(5, 3);
    g.addArc(2, 3);

    const SCCResult result = TarjanSCC{}.solve(g);
    CHECK_EQ(result.componentCount, 2);
    checkIntVector(result.components[0], {0, 1, 2});
    checkIntVector(result.components[1], {3, 4, 5});
    CHECK_EQ(result.component[0], 0);
    CHECK_EQ(result.component[5], 1);
    checkScc(g, result);
}

TEST(TarjanSCC_ParallelArcs) {
    Digraph g(3);
    g.addArc(0, 1);
    g.addArc(0, 1);
    g.addArc(1, 2);
    g.addArc(2, 1);

    const SCCResult result = TarjanSCC{}.solve(g);
    CHECK_EQ(result.componentCount, 2);
    checkIntVector(result.components[0], {0});
    checkIntVector(result.components[1], {1, 2});
    checkScc(g, result);
}

TEST(TarjanSCC_Disconnected) {
    Digraph g(4);
    g.addArc(0, 1);
    g.addArc(1, 0);
    g.addArc(2, 3);
    g.addArc(3, 2);

    const SCCResult result = TarjanSCC{}.solve(g);
    CHECK_EQ(result.componentCount, 2);
    checkIntVector(result.components[0], {0, 1});
    checkIntVector(result.components[1], {2, 3});
    checkScc(g, result);
}

TEST(TarjanSCC_SelfLoopDoesNotMerge) {
    Digraph g(2);
    g.addArc(0, 0);
    g.addArc(0, 1);

    const SCCResult result = TarjanSCC{}.solve(g);
    CHECK_EQ(result.componentCount, 2);
    checkIntVector(result.components[0], {0});
    checkIntVector(result.components[1], {1});
    checkScc(g, result);
}

TEST(TarjanSCC_MatchesBruteForce_Random) {
    std::mt19937 rng(kSeed);
    std::uniform_int_distribution<int> nDist(0, 7);
    std::uniform_int_distribution<int> mDist(0, 14);

    for (int iteration = 0; iteration < 250; ++iteration) {
        const Digraph g = randomDigraph(rng, nDist(rng), mDist(rng));
        checkScc(g, TarjanSCC{}.solve(g));
    }
}

// ---------------------------------------------------------------------------
// 强连通定向
// ---------------------------------------------------------------------------

TEST(StrongOrientation_Triangle_ExactDirections) {
    Graph g(3);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(2, 0);

    const Digraph d = StrongOrientation{}.solve(g);
    CHECK_EQ(d.arcCount(), 3);
    CHECK_EQ(d.arc(0).from, 0);
    CHECK_EQ(d.arc(0).to, 1);
    CHECK_EQ(d.arc(1).from, 1);
    CHECK_EQ(d.arc(1).to, 2);
    CHECK_EQ(d.arc(2).from, 2);
    CHECK_EQ(d.arc(2).to, 0);
    checkOrientation(g, d);
}

TEST(StrongOrientation_Cycle4_Strong) {
    const Graph g = makeCycle(4);
    const Digraph d = StrongOrientation{}.solve(g);
    checkOrientation(g, d);
}

TEST(StrongOrientation_K4_Strong) {
    const Graph g = makeComplete(4);
    const Digraph d = StrongOrientation{}.solve(g);
    CHECK_EQ(d.arcCount(), 6);
    checkOrientation(g, d);
}

TEST(StrongOrientation_FigureEight_Strong) {
    const Graph g = makeFigureEight();
    const Digraph d = StrongOrientation{}.solve(g);
    checkOrientation(g, d);
}

TEST(StrongOrientation_ParallelEdges_OppositeDirections) {
    Graph g(2);
    g.addEdge(0, 1);
    g.addEdge(0, 1);

    const Digraph d = StrongOrientation{}.solve(g);
    CHECK_EQ(d.arcCount(), 2);
    CHECK_EQ(d.arc(0).from, 0);
    CHECK_EQ(d.arc(0).to, 1);
    CHECK_EQ(d.arc(1).from, 1);
    CHECK_EQ(d.arc(1).to, 0);
    checkOrientation(g, d);
}

TEST(StrongOrientation_SelfLoopPreserved) {
    Graph g(3);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(2, 0);
    g.addEdge(0, 0, 7);

    const Digraph d = StrongOrientation{}.solve(g);
    CHECK_EQ(d.arcCount(), 4);
    CHECK_EQ(d.arc(3).from, 0);
    CHECK_EQ(d.arc(3).to, 0);
    CHECK_EQ(d.arc(3).w, static_cast<Weight>(7));
    checkOrientation(g, d);
}

TEST(StrongOrientation_Path_Throws) {
    Graph g(3);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    CHECK_THROW(StrongOrientation{}.solve(g), std::invalid_argument);
}

TEST(StrongOrientation_Star_Throws) {
    Graph g(4);
    g.addEdge(0, 1);
    g.addEdge(0, 2);
    g.addEdge(0, 3);
    CHECK_THROW(StrongOrientation{}.solve(g), std::invalid_argument);
}

TEST(StrongOrientation_TwoTrianglesWithBridge_Throws) {
    const Graph g = makeTwoTrianglesWithBridge();
    CHECK_THROW(StrongOrientation{}.solve(g), std::invalid_argument);
}

TEST(StrongOrientation_DisconnectedTriangles_Throws) {
    Graph g(6);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(2, 0);
    g.addEdge(3, 4);
    g.addEdge(4, 5);
    g.addEdge(5, 3);
    CHECK_THROW(StrongOrientation{}.solve(g), std::invalid_argument);
}

TEST(StrongOrientation_IsolatedVertex_Throws) {
    Graph g(4);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(2, 0);
    CHECK_THROW(StrongOrientation{}.solve(g), std::invalid_argument);
}

TEST(StrongOrientation_EmptyGraph_Ok) {
    const Digraph d = StrongOrientation{}.solve(Graph(0));
    CHECK_EQ(d.vertexCount(), 0);
    CHECK_EQ(d.arcCount(), 0);
}

TEST(StrongOrientation_SingleVertex_Ok) {
    const Digraph d = StrongOrientation{}.solve(Graph(1));
    CHECK_EQ(d.vertexCount(), 1);
    CHECK_EQ(d.arcCount(), 0);
    CHECK(isStronglyConnected(d));
}

TEST(StrongOrientation_SingleVertexSelfLoops_Ok) {
    Graph g(1);
    g.addEdge(0, 0);
    g.addEdge(0, 0);

    const Digraph d = StrongOrientation{}.solve(g);
    CHECK_EQ(d.vertexCount(), 1);
    CHECK_EQ(d.arcCount(), 2);
    CHECK_EQ(d.arc(0).from, 0);
    CHECK_EQ(d.arc(0).to, 0);
    checkOrientation(g, d);
}

TEST(StrongOrientation_RandomBridgeless_Strong) {
    std::mt19937 rng(kSeed + 1u);
    std::uniform_int_distribution<int> nDist(2, 7);

    for (int iteration = 0; iteration < 120; ++iteration) {
        const int n = nDist(rng);
        const Graph g = makeRandomBridgelessGraph(rng, n);
        CHECK(isConnected(g));
        CHECK(Bridges{}.solve(g).edgeIds.empty());
        const Digraph d = StrongOrientation{}.solve(g);
        checkOrientation(g, d);
    }
}

TEST(StrongOrientation_RandomMultigraph_ValidOrThrows) {
    std::mt19937 rng(kSeed + 2u);
    std::uniform_int_distribution<int> nDist(0, 6);
    std::uniform_int_distribution<int> mDist(0, 10);

    for (int iteration = 0; iteration < 150; ++iteration) {
        const int n = nDist(rng);
        const int m = n == 0 ? 0 : mDist(rng);
        const Graph g = randomMultigraph(rng, n, m);

        bool orientable = isConnected(g);
        if (orientable) {
            orientable = Bridges{}.solve(g).edgeIds.empty();
        }

        if (orientable) {
            const Digraph d = StrongOrientation{}.solve(g);
            checkOrientation(g, d);
        } else {
            CHECK_THROW(StrongOrientation{}.solve(g), std::invalid_argument);
        }
    }
}
