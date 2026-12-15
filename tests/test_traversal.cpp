#include "graphlib/core/dsu.hpp"
#include "graphlib/core/graph.hpp"
#include "graphlib/traversal/bfs.hpp"
#include "graphlib/traversal/biconnected_components.hpp"
#include "graphlib/traversal/bipartite.hpp"
#include "graphlib/traversal/bridges.hpp"
#include "graphlib/traversal/cut_vertices.hpp"
#include "graphlib/traversal/dfs.hpp"
#include "test_framework.hpp"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <queue>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

using graphlib::BFSResult;
using graphlib::BiconnectedComponent;
using graphlib::BiconnectedComponents;
using graphlib::BiconnectedComponentsResult;
using graphlib::BipartiteChecker;
using graphlib::BipartiteResult;
using graphlib::BreadthFirstSearch;
using graphlib::Bridges;
using graphlib::BridgesResult;
using graphlib::CutVertices;
using graphlib::CutVerticesResult;
using graphlib::DepthFirstSearch;
using graphlib::DFSResult;
using graphlib::DSU;
using graphlib::Edge;
using graphlib::EdgeRef;
using graphlib::Graph;
using graphlib::INF;
using graphlib::Weight;

TEST_GROUP("traversal")

// ---------------------------------------------------------------------------
// 构造小图
// ---------------------------------------------------------------------------

namespace {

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

Graph makeTwoTrianglesSharedVertex() {
    Graph g(5);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(2, 0);
    g.addEdge(2, 3);
    g.addEdge(3, 4);
    g.addEdge(4, 2);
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

void checkIntVector(const std::vector<int>& actual, const std::vector<int>& expected) {
    CHECK_EQ(actual.size(), expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i) {
        CHECK_EQ(actual[i], expected[i]);
    }
}

void checkCharVector(const std::vector<char>& actual, const std::vector<char>& expected) {
    CHECK_EQ(actual.size(), expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i) {
        CHECK_EQ(actual[i], expected[i]);
    }
}

// ---------------------------------------------------------------------------
// 参考实现与暴力对拍
// ---------------------------------------------------------------------------

DFSResult referenceDfs(const Graph& g, int source) {
    const int n = g.vertexCount();
    DFSResult result;
    result.parent.assign(static_cast<std::size_t>(n), -1);
    result.dfn.assign(static_cast<std::size_t>(n), 0);

    int timer = 0;
    std::function<void(int)> visit = [&](int u) {
        result.dfn[static_cast<std::size_t>(u)] = ++timer;
        result.order.push_back(u);
        for (const EdgeRef& ref : g.adjacent(u)) {
            const int v = ref.to;
            if (result.dfn[static_cast<std::size_t>(v)] == 0) {
                result.parent[static_cast<std::size_t>(v)] = u;
                visit(v);
            }
        }
    };

    visit(source);
    return result;
}

BFSResult referenceBfs(const Graph& g, int source) {
    const int n = g.vertexCount();
    BFSResult result;
    result.parent.assign(static_cast<std::size_t>(n), -1);
    result.parentEdge.assign(static_cast<std::size_t>(n), -1);
    result.dist.assign(static_cast<std::size_t>(n), -1);

    std::queue<int> queue;
    result.dist[static_cast<std::size_t>(source)] = 0;
    result.order.push_back(source);
    queue.push(source);

    while (!queue.empty()) {
        const int u = queue.front();
        queue.pop();
        for (const EdgeRef& ref : g.adjacent(u)) {
            const int v = ref.to;
            if (result.dist[static_cast<std::size_t>(v)] != -1) {
                continue;
            }
            result.dist[static_cast<std::size_t>(v)] = result.dist[static_cast<std::size_t>(u)] + 1;
            result.parent[static_cast<std::size_t>(v)] = u;
            result.parentEdge[static_cast<std::size_t>(v)] = ref.edgeId;
            result.order.push_back(v);
            queue.push(v);
        }
    }

    return result;
}

bool bruteBipartite(const Graph& g) {
    const int n = g.vertexCount();
    const int total = 1 << n;
    for (int mask = 0; mask < total; ++mask) {
        bool ok = true;
        for (const Edge& e : g.edges()) {
            const int cu = (mask >> e.u) & 1;
            const int cv = (mask >> e.v) & 1;
            if (cu == cv) {
                ok = false;
                break;
            }
        }
        if (ok) {
            return true;
        }
    }
    return false;
}

int countComponents(const Graph& g, int removedVertex = -1, int removedEdge = -1) {
    const int n = g.vertexCount();
    DSU dsu(n);
    for (int edgeId = 0; edgeId < g.edgeCount(); ++edgeId) {
        if (edgeId == removedEdge) {
            continue;
        }
        const Edge& e = g.edge(edgeId);
        if (e.u == removedVertex || e.v == removedVertex) {
            continue;
        }
        dsu.unite(e.u, e.v);
    }

    int count = 0;
    for (int v = 0; v < n; ++v) {
        if (v != removedVertex && dsu.find(v) == v) {
            ++count;
        }
    }
    return count;
}

std::vector<int> bruteCutVertices(const Graph& g) {
    const int n = g.vertexCount();
    std::vector<int> result;
    const int base = countComponents(g);
    for (int v = 0; v < n; ++v) {
        if (countComponents(g, v) > base) {
            result.push_back(v);
        }
    }
    return result;
}

std::vector<int> bruteBridges(const Graph& g) {
    std::vector<int> result;
    const int base = countComponents(g);
    for (int edgeId = 0; edgeId < g.edgeCount(); ++edgeId) {
        if (countComponents(g, -1, edgeId) > base) {
            result.push_back(edgeId);
        }
    }
    return result;
}

std::vector<std::vector<Weight>> floydDistances(const Graph& g) {
    const int n = g.vertexCount();
    std::vector<std::vector<Weight>> dist(static_cast<std::size_t>(n),
                                          std::vector<Weight>(static_cast<std::size_t>(n), INF));
    for (int i = 0; i < n; ++i) {
        dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)] = 0;
    }
    for (const Edge& e : g.edges()) {
        dist[static_cast<std::size_t>(e.u)][static_cast<std::size_t>(e.v)] =
            std::min(dist[static_cast<std::size_t>(e.u)][static_cast<std::size_t>(e.v)], static_cast<Weight>(1));
        dist[static_cast<std::size_t>(e.v)][static_cast<std::size_t>(e.u)] =
            std::min(dist[static_cast<std::size_t>(e.v)][static_cast<std::size_t>(e.u)], static_cast<Weight>(1));
    }

    for (int k = 0; k < n; ++k) {
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < n; ++j) {
                const Weight viaK = dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(k)] +
                                    dist[static_cast<std::size_t>(k)][static_cast<std::size_t>(j)];
                if (dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(k)] < INF &&
                    dist[static_cast<std::size_t>(k)][static_cast<std::size_t>(j)] < INF) {
                    dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] =
                        std::min(dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)], viaK);
                }
            }
        }
    }
    return dist;
}

Graph randomSimpleGraph(std::mt19937& rng, int n, int maxEdges) {
    Graph g(n);
    std::vector<std::pair<int, int>> candidates;
    for (int u = 0; u < n; ++u) {
        for (int v = u + 1; v < n; ++v) {
            candidates.emplace_back(u, v);
        }
    }
    std::shuffle(candidates.begin(), candidates.end(), rng);

    const int limit = std::min<int>(maxEdges, static_cast<int>(candidates.size()));
    std::uniform_int_distribution<int> countDist(0, limit);
    const int m = countDist(rng);
    for (int i = 0; i < m; ++i) {
        const std::pair<int, int>& p = candidates[static_cast<std::size_t>(i)];
        g.addEdge(p.first, p.second);
    }
    return g;
}

Graph randomMultigraph(std::mt19937& rng, int n, int maxEdges) {
    Graph g(n);
    if (n == 0) {
        return g;
    }
    std::uniform_int_distribution<int> countDist(0, maxEdges);
    std::uniform_int_distribution<int> vertexDist(0, n - 1);
    const int m = countDist(rng);
    for (int i = 0; i < m; ++i) {
        g.addEdge(vertexDist(rng), vertexDist(rng));
    }
    return g;
}

bool isEdgeInducedConnectedWithout(const Graph& g, const std::vector<int>& edgeIds, int removedVertex) {
    const int n = g.vertexCount();
    DSU dsu(n);
    std::vector<char> active(static_cast<std::size_t>(n), 0);

    for (int edgeId : edgeIds) {
        const Edge& e = g.edge(edgeId);
        if (e.u == removedVertex || e.v == removedVertex) {
            continue;
        }
        active[static_cast<std::size_t>(e.u)] = 1;
        active[static_cast<std::size_t>(e.v)] = 1;
        dsu.unite(e.u, e.v);
    }

    int first = -1;
    for (int v = 0; v < n; ++v) {
        if (active[static_cast<std::size_t>(v)] == 0) {
            continue;
        }
        if (first == -1) {
            first = v;
        } else if (!dsu.same(first, v)) {
            return false;
        }
    }
    return first != -1;
}

void checkBiconnectedProperties(const Graph& g, const BiconnectedComponentsResult& result) {
    const int n = g.vertexCount();
    const int m = g.edgeCount();
    std::vector<int> owner(static_cast<std::size_t>(m), -1);
    int edgeEntries = 0;

    for (std::size_t ci = 0; ci < result.components.size(); ++ci) {
        const BiconnectedComponent& c = result.components[ci];
        CHECK(!c.vertices.empty());
        CHECK(std::is_sorted(c.edgeIds.begin(), c.edgeIds.end()));
        CHECK(std::is_sorted(c.vertices.begin(), c.vertices.end()));
        CHECK(std::adjacent_find(c.edgeIds.begin(), c.edgeIds.end()) == c.edgeIds.end());
        CHECK(std::adjacent_find(c.vertices.begin(), c.vertices.end()) == c.vertices.end());

        for (int edgeId : c.edgeIds) {
            CHECK(edgeId >= 0 && edgeId < m);
            CHECK_EQ(owner[static_cast<std::size_t>(edgeId)], -1);
            owner[static_cast<std::size_t>(edgeId)] = static_cast<int>(ci);
            ++edgeEntries;

            const Edge& e = g.edge(edgeId);
            CHECK(std::binary_search(c.vertices.begin(), c.vertices.end(), e.u));
            CHECK(std::binary_search(c.vertices.begin(), c.vertices.end(), e.v));
        }

        if (c.edgeIds.empty()) {
            CHECK_EQ(static_cast<int>(c.vertices.size()), 1);
            CHECK_EQ(g.degree(c.vertices.front()), 0);
        } else {
            std::vector<int> endpoints;
            endpoints.reserve(c.edgeIds.size() * 2);
            for (int edgeId : c.edgeIds) {
                const Edge& e = g.edge(edgeId);
                endpoints.push_back(e.u);
                endpoints.push_back(e.v);
            }
            std::sort(endpoints.begin(), endpoints.end());
            endpoints.erase(std::unique(endpoints.begin(), endpoints.end()), endpoints.end());
            CHECK(c.vertices == endpoints);

            DSU dsu(n);
            for (int edgeId : c.edgeIds) {
                const Edge& e = g.edge(edgeId);
                dsu.unite(e.u, e.v);
            }
            for (int v : c.vertices) {
                CHECK(dsu.same(c.vertices.front(), v));
            }

            if (c.vertices.size() >= 3) {
                for (int removedVertex : c.vertices) {
                    CHECK(isEdgeInducedConnectedWithout(g, c.edgeIds, removedVertex));
                }
            }
        }
    }

    CHECK_EQ(edgeEntries, m);
    for (int edgeId = 0; edgeId < m; ++edgeId) {
        CHECK(owner[static_cast<std::size_t>(edgeId)] != -1);
    }

    for (int v = 0; v < n; ++v) {
        if (g.degree(v) != 0) {
            continue;
        }
        int count = 0;
        for (const BiconnectedComponent& c : result.components) {
            if (c.edgeIds.empty() && c.vertices.size() == 1 && c.vertices.front() == v) {
                ++count;
            }
        }
        CHECK_EQ(count, 1);
    }

    for (int edgeId = 0; edgeId < m; ++edgeId) {
        const Edge& e = g.edge(edgeId);
        if (e.u != e.v) {
            continue;
        }
        int count = 0;
        for (const BiconnectedComponent& c : result.components) {
            if (c.edgeIds.size() == 1 && c.edgeIds.front() == edgeId) {
                ++count;
                CHECK_EQ(static_cast<int>(c.vertices.size()), 1);
                CHECK_EQ(c.vertices.front(), e.u);
            }
        }
        CHECK_EQ(count, 1);
    }

    for (std::size_t i = 1; i < result.components.size(); ++i) {
        const BiconnectedComponent& a = result.components[i - 1];
        const BiconnectedComponent& b = result.components[i];
        if (a.edgeIds.empty()) {
            CHECK(b.edgeIds.empty());
            CHECK(a.vertices.front() < b.vertices.front());
        } else if (!b.edgeIds.empty()) {
            CHECK(a.edgeIds.front() < b.edgeIds.front());
        }
    }
}

void checkBlockCountFormula(const Graph& g, const BiconnectedComponentsResult& result,
                            const std::vector<int>& cutVertices) {
    if (g.vertexCount() == 0 || !g.isSimple() || countComponents(g) != 1) {
        return;
    }

    int blocks = static_cast<int>(result.components.size());
    int sum = 0;
    for (int v : cutVertices) {
        int containing = 0;
        for (const BiconnectedComponent& c : result.components) {
            if (std::find(c.vertices.begin(), c.vertices.end(), v) != c.vertices.end()) {
                ++containing;
            }
        }
        sum += containing - 1;
    }
    CHECK_EQ(blocks, 1 + sum);
}

}  // namespace

// ---------------------------------------------------------------------------
// DFS
// ---------------------------------------------------------------------------

TEST(DFS_Path_OrderParentDfn) {
    const Graph g = makePath(5);
    const DFSResult result = DepthFirstSearch{}.solve(g, 0);

    checkIntVector(result.order, {0, 1, 2, 3, 4});
    checkIntVector(result.parent, {-1, 0, 1, 2, 3});
    checkIntVector(result.dfn, {1, 2, 3, 4, 5});
}

TEST(DFS_Disconnected_OnlySourceComponent) {
    Graph g(5);
    g.addEdge(0, 1);
    g.addEdge(2, 3);

    const DFSResult result = DepthFirstSearch{}.solve(g, 0);
    checkIntVector(result.order, {0, 1});
    checkIntVector(result.parent, {-1, 0, -1, -1, -1});
    checkIntVector(result.dfn, {1, 2, 0, 0, 0});
}

TEST(DFS_SingleVertex) {
    const Graph g(1);
    const DFSResult result = DepthFirstSearch{}.solve(g, 0);
    checkIntVector(result.order, {0});
    checkIntVector(result.parent, {-1});
    checkIntVector(result.dfn, {1});
}

TEST(DFS_SelfLoopAndParallelEdges) {
    Graph g(3);
    g.addEdge(0, 0);
    g.addEdge(0, 1);
    g.addEdge(0, 1);
    g.addEdge(1, 2);

    const DFSResult result = DepthFirstSearch{}.solve(g, 0);
    checkIntVector(result.order, {0, 1, 2});
    checkIntVector(result.parent, {-1, 0, 1});
    checkIntVector(result.dfn, {1, 2, 3});
}

TEST(DFS_OutOfRange_Throws) {
    const Graph g = makePath(3);
    CHECK_THROW((DepthFirstSearch{}.solve(g, -1)), std::out_of_range);
    CHECK_THROW((DepthFirstSearch{}.solve(g, 3)), std::out_of_range);

    const Graph empty;
    CHECK_THROW((DepthFirstSearch{}.solve(empty, 0)), std::out_of_range);
}

TEST(DFS_MatchesRecursiveReference_Random) {
    std::mt19937 rng(20261213u);
    std::uniform_int_distribution<int> nDist(1, 8);

    for (int iteration = 0; iteration < 200; ++iteration) {
        const Graph g = randomMultigraph(rng, nDist(rng), 12);
        for (int source = 0; source < g.vertexCount(); ++source) {
            const DFSResult actual = DepthFirstSearch{}.solve(g, source);
            const DFSResult expected = referenceDfs(g, source);
            checkIntVector(actual.order, expected.order);
            checkIntVector(actual.parent, expected.parent);
            checkIntVector(actual.dfn, expected.dfn);
        }
    }
}

// ---------------------------------------------------------------------------
// BFS
// ---------------------------------------------------------------------------

TEST(BFS_Path_Distances) {
    const Graph g = makePath(5);
    const BFSResult result = BreadthFirstSearch{}.solve(g, 0);

    checkIntVector(result.order, {0, 1, 2, 3, 4});
    checkIntVector(result.parent, {-1, 0, 1, 2, 3});
    checkIntVector(result.parentEdge, {-1, 0, 1, 2, 3});
    checkIntVector(result.dist, {0, 1, 2, 3, 4});
}

TEST(BFS_Cycle_LevelOrder) {
    const Graph g = makeCycle(4);
    const BFSResult result = BreadthFirstSearch{}.solve(g, 0);

    checkIntVector(result.order, {0, 1, 3, 2});
    checkIntVector(result.parent, {-1, 0, 1, 0});
    checkIntVector(result.parentEdge, {-1, 0, 1, 3});
    checkIntVector(result.dist, {0, 1, 2, 1});
}

TEST(BFS_Disconnected_Unreachable) {
    Graph g(5);
    g.addEdge(0, 1);
    g.addEdge(2, 3);

    const BFSResult result = BreadthFirstSearch{}.solve(g, 0);
    checkIntVector(result.order, {0, 1});
    checkIntVector(result.parent, {-1, 0, -1, -1, -1});
    checkIntVector(result.parentEdge, {-1, 0, -1, -1, -1});
    checkIntVector(result.dist, {0, 1, -1, -1, -1});
}

TEST(BFS_SingleVertex) {
    const Graph g(1);
    const BFSResult result = BreadthFirstSearch{}.solve(g, 0);
    checkIntVector(result.order, {0});
    checkIntVector(result.parent, {-1});
    checkIntVector(result.parentEdge, {-1});
    checkIntVector(result.dist, {0});
}

TEST(BFS_SelfLoopAndParallelEdges) {
    Graph g(3);
    g.addEdge(0, 0);
    g.addEdge(0, 1);
    g.addEdge(0, 1);
    g.addEdge(1, 2);

    const BFSResult result = BreadthFirstSearch{}.solve(g, 0);
    checkIntVector(result.order, {0, 1, 2});
    checkIntVector(result.parent, {-1, 0, 1});
    checkIntVector(result.parentEdge, {-1, 1, 3});
    checkIntVector(result.dist, {0, 1, 2});
}

TEST(BFS_OutOfRange_Throws) {
    const Graph g = makePath(3);
    CHECK_THROW((BreadthFirstSearch{}.solve(g, -1)), std::out_of_range);
    CHECK_THROW((BreadthFirstSearch{}.solve(g, 3)), std::out_of_range);

    const Graph empty;
    CHECK_THROW((BreadthFirstSearch{}.solve(empty, 0)), std::out_of_range);
}

TEST(BFS_MatchesReference_Random) {
    std::mt19937 rng(20261213u);
    std::uniform_int_distribution<int> nDist(1, 8);

    for (int iteration = 0; iteration < 200; ++iteration) {
        const Graph g = randomMultigraph(rng, nDist(rng), 12);
        for (int source = 0; source < g.vertexCount(); ++source) {
            const BFSResult actual = BreadthFirstSearch{}.solve(g, source);
            const BFSResult expected = referenceBfs(g, source);
            checkIntVector(actual.order, expected.order);
            checkIntVector(actual.parent, expected.parent);
            checkIntVector(actual.parentEdge, expected.parentEdge);
            checkIntVector(actual.dist, expected.dist);
        }
    }
}

TEST(BFS_Distances_MatchFloyd_Random) {
    std::mt19937 rng(20261213u);
    std::uniform_int_distribution<int> nDist(1, 8);

    for (int iteration = 0; iteration < 100; ++iteration) {
        const Graph g = randomMultigraph(rng, nDist(rng), 12);
        const std::vector<std::vector<Weight>> allPairs = floydDistances(g);

        for (int source = 0; source < g.vertexCount(); ++source) {
            const BFSResult result = BreadthFirstSearch{}.solve(g, source);
            for (int v = 0; v < g.vertexCount(); ++v) {
                const Weight d = allPairs[static_cast<std::size_t>(source)][static_cast<std::size_t>(v)];
                const int expected = d >= INF ? -1 : static_cast<int>(d);
                CHECK_EQ(result.dist[static_cast<std::size_t>(v)], expected);
            }
        }
    }
}

// ---------------------------------------------------------------------------
// 二分图判定
// ---------------------------------------------------------------------------

TEST(Bipartite_Path_True) {
    const Graph g = makePath(4);
    const BipartiteResult result = BipartiteChecker{}.solve(g);
    CHECK(result.isBipartite);
    checkIntVector(result.color, {0, 1, 0, 1});
}

TEST(Bipartite_OddCycle_False) {
    const Graph g = makeCycle(3);
    const BipartiteResult result = BipartiteChecker{}.solve(g);
    CHECK(!result.isBipartite);
}

TEST(Bipartite_EvenCycle_True) {
    const Graph g = makeCycle(4);
    const BipartiteResult result = BipartiteChecker{}.solve(g);
    CHECK(result.isBipartite);
    checkIntVector(result.color, {0, 1, 0, 1});
}

TEST(Bipartite_Star_True) {
    const Graph g = makeStar(5);
    const BipartiteResult result = BipartiteChecker{}.solve(g);
    CHECK(result.isBipartite);
    checkIntVector(result.color, {0, 1, 1, 1, 1});
}

TEST(Bipartite_Disconnected_True) {
    Graph g(5);
    g.addEdge(0, 1);
    g.addEdge(2, 3);

    const BipartiteResult result = BipartiteChecker{}.solve(g);
    CHECK(result.isBipartite);
    checkIntVector(result.color, {0, 1, 0, 1, 0});
}

TEST(Bipartite_SelfLoop_False) {
    Graph g(1);
    g.addEdge(0, 0);

    const BipartiteResult result = BipartiteChecker{}.solve(g);
    CHECK(!result.isBipartite);
}

TEST(Bipartite_ParallelEdges_NoEffect) {
    Graph g(2);
    g.addEdge(0, 1);
    g.addEdge(0, 1);

    const BipartiteResult result = BipartiteChecker{}.solve(g);
    CHECK(result.isBipartite);
    checkIntVector(result.color, {0, 1});
}

TEST(Bipartite_MatchesBruteForce_Random) {
    std::mt19937 rng(20261213u);
    std::uniform_int_distribution<int> nDist(0, 8);

    for (int iteration = 0; iteration < 200; ++iteration) {
        const Graph g = randomMultigraph(rng, nDist(rng), 12);
        const bool expected = bruteBipartite(g);
        const BipartiteResult result = BipartiteChecker{}.solve(g);
        CHECK_EQ(result.isBipartite, expected);

        if (result.isBipartite) {
            for (int v = 0; v < g.vertexCount(); ++v) {
                CHECK(result.color[static_cast<std::size_t>(v)] == 0 ||
                      result.color[static_cast<std::size_t>(v)] == 1);
            }
            for (const Edge& e : g.edges()) {
                CHECK(result.color[static_cast<std::size_t>(e.u)] !=
                      result.color[static_cast<std::size_t>(e.v)]);
            }
        }
    }
}

// ---------------------------------------------------------------------------
// 割点
// ---------------------------------------------------------------------------

TEST(CutVertices_Path_Middle) {
    const Graph g = makePath(3);
    const CutVerticesResult result = CutVertices{}.solve(g);
    checkCharVector(result.isCutVertex, {0, 1, 0});
    checkIntVector(result.cutVertices, {1});
}

TEST(CutVertices_Cycle_None) {
    const Graph g = makeCycle(4);
    const CutVerticesResult result = CutVertices{}.solve(g);
    checkCharVector(result.isCutVertex, {0, 0, 0, 0});
    CHECK(result.cutVertices.empty());
}

TEST(CutVertices_Star_Center) {
    const Graph g = makeStar(4);
    const CutVerticesResult result = CutVertices{}.solve(g);
    checkCharVector(result.isCutVertex, {1, 0, 0, 0});
    checkIntVector(result.cutVertices, {0});
}

TEST(CutVertices_TwoTrianglesSharedVertex) {
    const Graph g = makeTwoTrianglesSharedVertex();
    const CutVerticesResult result = CutVertices{}.solve(g);
    checkCharVector(result.isCutVertex, {0, 0, 1, 0, 0});
    checkIntVector(result.cutVertices, {2});
}

TEST(CutVertices_TwoTrianglesWithBridge) {
    const Graph g = makeTwoTrianglesWithBridge();
    const CutVerticesResult result = CutVertices{}.solve(g);
    checkCharVector(result.isCutVertex, {0, 0, 1, 1, 0, 0});
    checkIntVector(result.cutVertices, {2, 3});
}

TEST(CutVertices_Disconnected) {
    Graph g(5);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(3, 4);

    const CutVerticesResult result = CutVertices{}.solve(g);
    checkCharVector(result.isCutVertex, {0, 1, 0, 0, 0});
    checkIntVector(result.cutVertices, {1});
}

TEST(CutVertices_SelfLoopAndParallelEdges) {
    Graph g(3);
    g.addEdge(0, 0);
    g.addEdge(0, 1);
    g.addEdge(0, 1);
    g.addEdge(1, 2);

    const CutVerticesResult result = CutVertices{}.solve(g);
    checkCharVector(result.isCutVertex, {0, 1, 0});
    checkIntVector(result.cutVertices, {1});
}

TEST(CutVertices_MatchesBruteForce_Random) {
    std::mt19937 rng(20261213u);
    std::uniform_int_distribution<int> nDist(0, 8);

    for (int iteration = 0; iteration < 200; ++iteration) {
        const Graph g = randomMultigraph(rng, nDist(rng), 12);
        const CutVerticesResult result = CutVertices{}.solve(g);
        const std::vector<int> expected = bruteCutVertices(g);
        checkIntVector(result.cutVertices, expected);

        for (int v = 0; v < g.vertexCount(); ++v) {
            const bool expectedFlag =
                std::find(expected.begin(), expected.end(), v) != expected.end();
            CHECK_EQ(result.isCutVertex[static_cast<std::size_t>(v)] != 0, expectedFlag);
        }
    }
}

// ---------------------------------------------------------------------------
// 桥
// ---------------------------------------------------------------------------

TEST(Bridges_Path_All) {
    const Graph g = makePath(3);
    const BridgesResult result = Bridges{}.solve(g);
    checkIntVector(result.edgeIds, {0, 1});
    checkCharVector(result.isBridge, {1, 1});
}

TEST(Bridges_Cycle_None) {
    const Graph g = makeCycle(4);
    const BridgesResult result = Bridges{}.solve(g);
    CHECK(result.edgeIds.empty());
    checkCharVector(result.isBridge, {0, 0, 0, 0});
}

TEST(Bridges_TwoTrianglesWithBridge) {
    const Graph g = makeTwoTrianglesWithBridge();
    const BridgesResult result = Bridges{}.solve(g);
    checkIntVector(result.edgeIds, {6});
    checkCharVector(result.isBridge, {0, 0, 0, 0, 0, 0, 1});
}

TEST(Bridges_ParallelEdges_NotBridge) {
    Graph g(2);
    g.addEdge(0, 1);
    g.addEdge(0, 1);

    const BridgesResult result = Bridges{}.solve(g);
    CHECK(result.edgeIds.empty());
    checkCharVector(result.isBridge, {0, 0});
}

TEST(Bridges_SelfLoop_NotBridge) {
    Graph g(2);
    g.addEdge(0, 0);
    g.addEdge(0, 1);

    const BridgesResult result = Bridges{}.solve(g);
    checkIntVector(result.edgeIds, {1});
    checkCharVector(result.isBridge, {0, 1});
}

TEST(Bridges_Disconnected) {
    Graph g(5);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(3, 4);

    const BridgesResult result = Bridges{}.solve(g);
    checkIntVector(result.edgeIds, {0, 1, 2});
    checkCharVector(result.isBridge, {1, 1, 1});
}

TEST(Bridges_MatchesBruteForce_Random) {
    std::mt19937 rng(20261213u);
    std::uniform_int_distribution<int> nDist(0, 8);

    for (int iteration = 0; iteration < 200; ++iteration) {
        const Graph g = randomMultigraph(rng, nDist(rng), 12);
        const BridgesResult result = Bridges{}.solve(g);
        const std::vector<int> expected = bruteBridges(g);
        checkIntVector(result.edgeIds, expected);

        for (int edgeId = 0; edgeId < g.edgeCount(); ++edgeId) {
            const bool expectedFlag =
                std::find(expected.begin(), expected.end(), edgeId) != expected.end();
            CHECK_EQ(result.isBridge[static_cast<std::size_t>(edgeId)] != 0, expectedFlag);
        }
    }
}

// ---------------------------------------------------------------------------
// 点双连通分量
// ---------------------------------------------------------------------------

TEST(Biconnected_Path_EdgesAsBlocks) {
    const Graph g = makePath(3);
    const BiconnectedComponentsResult result = BiconnectedComponents{}.solve(g);

    CHECK_EQ(static_cast<int>(result.components.size()), 2);
    checkIntVector(result.components[0].edgeIds, {0});
    checkIntVector(result.components[0].vertices, {0, 1});
    checkIntVector(result.components[1].edgeIds, {1});
    checkIntVector(result.components[1].vertices, {1, 2});
    checkBiconnectedProperties(g, result);
}

TEST(Biconnected_Cycle_OneBlock) {
    const Graph g = makeCycle(4);
    const BiconnectedComponentsResult result = BiconnectedComponents{}.solve(g);

    CHECK_EQ(static_cast<int>(result.components.size()), 1);
    checkIntVector(result.components[0].edgeIds, {0, 1, 2, 3});
    checkIntVector(result.components[0].vertices, {0, 1, 2, 3});
    checkBiconnectedProperties(g, result);
}

TEST(Biconnected_Star_EachEdgeBlock) {
    const Graph g = makeStar(4);
    const BiconnectedComponentsResult result = BiconnectedComponents{}.solve(g);

    CHECK_EQ(static_cast<int>(result.components.size()), 3);
    checkIntVector(result.components[0].edgeIds, {0});
    checkIntVector(result.components[0].vertices, {0, 1});
    checkIntVector(result.components[1].edgeIds, {1});
    checkIntVector(result.components[1].vertices, {0, 2});
    checkIntVector(result.components[2].edgeIds, {2});
    checkIntVector(result.components[2].vertices, {0, 3});
    checkBiconnectedProperties(g, result);
}

TEST(Biconnected_TwoTrianglesSharedVertex_TwoBlocks) {
    const Graph g = makeTwoTrianglesSharedVertex();
    const BiconnectedComponentsResult result = BiconnectedComponents{}.solve(g);

    CHECK_EQ(static_cast<int>(result.components.size()), 2);
    checkIntVector(result.components[0].edgeIds, {0, 1, 2});
    checkIntVector(result.components[0].vertices, {0, 1, 2});
    checkIntVector(result.components[1].edgeIds, {3, 4, 5});
    checkIntVector(result.components[1].vertices, {2, 3, 4});
    checkBiconnectedProperties(g, result);
}

TEST(Biconnected_TwoTrianglesWithBridge_ThreeBlocks) {
    const Graph g = makeTwoTrianglesWithBridge();
    const BiconnectedComponentsResult result = BiconnectedComponents{}.solve(g);

    CHECK_EQ(static_cast<int>(result.components.size()), 3);
    checkIntVector(result.components[0].edgeIds, {0, 1, 2});
    checkIntVector(result.components[0].vertices, {0, 1, 2});
    checkIntVector(result.components[1].edgeIds, {3, 4, 5});
    checkIntVector(result.components[1].vertices, {3, 4, 5});
    checkIntVector(result.components[2].edgeIds, {6});
    checkIntVector(result.components[2].vertices, {2, 3});
    checkBiconnectedProperties(g, result);
}

TEST(Biconnected_IsolatedVertices) {
    const Graph g(3);
    const BiconnectedComponentsResult result = BiconnectedComponents{}.solve(g);

    CHECK_EQ(static_cast<int>(result.components.size()), 3);
    for (int v = 0; v < 3; ++v) {
        CHECK(result.components[static_cast<std::size_t>(v)].edgeIds.empty());
        checkIntVector(result.components[static_cast<std::size_t>(v)].vertices, {v});
    }
    checkBiconnectedProperties(g, result);
}

TEST(Biconnected_SelfLoops) {
    Graph g(2);
    g.addEdge(0, 0);
    g.addEdge(0, 0);
    g.addEdge(1, 1);

    const BiconnectedComponentsResult result = BiconnectedComponents{}.solve(g);
    CHECK_EQ(static_cast<int>(result.components.size()), 3);
    for (int edgeId = 0; edgeId < 3; ++edgeId) {
        checkIntVector(result.components[static_cast<std::size_t>(edgeId)].edgeIds, {edgeId});
        checkIntVector(result.components[static_cast<std::size_t>(edgeId)].vertices,
                       {edgeId == 2 ? 1 : 0});
    }
    checkBiconnectedProperties(g, result);
}

TEST(Biconnected_ParallelEdges_OneBlock) {
    Graph g(2);
    g.addEdge(0, 1);
    g.addEdge(0, 1);

    const BiconnectedComponentsResult result = BiconnectedComponents{}.solve(g);
    CHECK_EQ(static_cast<int>(result.components.size()), 1);
    checkIntVector(result.components[0].edgeIds, {0, 1});
    checkIntVector(result.components[0].vertices, {0, 1});
    checkBiconnectedProperties(g, result);
}

TEST(Biconnected_EmptyGraph) {
    const Graph g(0);
    const BiconnectedComponentsResult result = BiconnectedComponents{}.solve(g);
    CHECK(result.components.empty());
    checkBiconnectedProperties(g, result);
}

TEST(Biconnected_MixedComponents_Sorted) {
    Graph g(5);
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(2, 0);
    g.addEdge(3, 3);

    const BiconnectedComponentsResult result = BiconnectedComponents{}.solve(g);
    CHECK_EQ(static_cast<int>(result.components.size()), 3);
    checkIntVector(result.components[0].edgeIds, {0, 1, 2});
    checkIntVector(result.components[0].vertices, {0, 1, 2});
    checkIntVector(result.components[1].edgeIds, {3});
    checkIntVector(result.components[1].vertices, {3});
    CHECK(result.components[2].edgeIds.empty());
    checkIntVector(result.components[2].vertices, {4});
    checkBiconnectedProperties(g, result);
}

TEST(Biconnected_Properties_RandomSimple) {
    std::mt19937 rng(20261213u);
    std::uniform_int_distribution<int> nDist(0, 8);

    for (int iteration = 0; iteration < 200; ++iteration) {
        const Graph g = randomSimpleGraph(rng, nDist(rng), 12);
        const BiconnectedComponentsResult result = BiconnectedComponents{}.solve(g);
        checkBiconnectedProperties(g, result);
        checkBlockCountFormula(g, result, bruteCutVertices(g));
    }
}

TEST(Biconnected_Properties_RandomMultigraph) {
    std::mt19937 rng(20261213u);
    std::uniform_int_distribution<int> nDist(0, 8);

    for (int iteration = 0; iteration < 200; ++iteration) {
        const Graph g = randomMultigraph(rng, nDist(rng), 12);
        const BiconnectedComponentsResult result = BiconnectedComponents{}.solve(g);
        checkBiconnectedProperties(g, result);
    }
}

TEST(Biconnected_BlockCountFormula_RandomSimpleConnected) {
    std::mt19937 rng(20261213u);
    std::uniform_int_distribution<int> nDist(1, 8);

    int connectedCases = 0;
    for (int iteration = 0; iteration < 200; ++iteration) {
        const Graph g = randomSimpleGraph(rng, nDist(rng), 12);
        if (countComponents(g) != 1) {
            continue;
        }
        ++connectedCases;
        const BiconnectedComponentsResult result = BiconnectedComponents{}.solve(g);
        checkBlockCountFormula(g, result, bruteCutVertices(g));
    }
    CHECK(connectedCases > 0);
}
