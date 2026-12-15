#include "graphlib/planarity/dmp.hpp"

#include <cstdint>
#include <random>
#include <utility>
#include <vector>

#include "graphlib/core/graph.hpp"
#include "test_framework.hpp"

using graphlib::DMPPlanarityTester;
using graphlib::Graph;

namespace {

Graph makeComplete(int n) {
    Graph g(n);
    for (int u = 0; u < n; ++u) {
        for (int v = u + 1; v < n; ++v) {
            g.addEdge(u, v);
        }
    }
    return g;
}

Graph makeCompleteBipartite(int left, int right) {
    Graph g(left + right);
    for (int u = 0; u < left; ++u) {
        for (int v = 0; v < right; ++v) {
            g.addEdge(u, left + v);
        }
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

Graph makeWheel(int rim) {
    Graph g(rim + 1);
    for (int i = 0; i < rim; ++i) {
        g.addEdge(i, (i + 1) % rim);
        g.addEdge(i, rim);
    }
    return g;
}

Graph makePath(int n) {
    Graph g(n);
    for (int i = 0; i + 1 < n; ++i) {
        g.addEdge(i, i + 1);
    }
    return g;
}

/// 把完全图的每条边替换成一条长度为 2 的路径。
Graph makeSubdividedComplete(int n) {
    const int originalEdges = n * (n - 1) / 2;
    Graph g(n + originalEdges);
    int next = n;
    for (int u = 0; u < n; ++u) {
        for (int v = u + 1; v < n; ++v) {
            const int middle = next++;
            g.addEdge(u, middle);
            g.addEdge(middle, v);
        }
    }
    return g;
}

bool isPlanar(const Graph& g) {
    return DMPPlanarityTester().solve(g).isPlanar;
}

}  // namespace

TEST_GROUP("planarity");

TEST(DMP_EmptySingleAndTwoVertexGraphsArePlanar) {
    CHECK(isPlanar(Graph(0)));
    CHECK(isPlanar(Graph(1)));
    CHECK(isPlanar(Graph(2)));

    Graph edge(2);
    edge.addEdge(0, 1);
    CHECK(isPlanar(edge));
}

TEST(DMP_TreesAndBridgesArePlanar) {
    CHECK(isPlanar(makePath(100)));

    Graph star(100);
    for (int v = 1; v < 100; ++v) {
        star.addEdge(0, v);
    }
    CHECK(isPlanar(star));

    // 两个三角形由一条桥连接：每个块都可平面，整体当然可平面。
    Graph barbell(6);
    barbell.addEdge(0, 1);
    barbell.addEdge(1, 2);
    barbell.addEdge(2, 0);
    barbell.addEdge(3, 4);
    barbell.addEdge(4, 5);
    barbell.addEdge(5, 3);
    barbell.addEdge(2, 3);
    CHECK(isPlanar(barbell));
}

TEST(DMP_CyclesAndWheelsArePlanar) {
    CHECK(isPlanar(makeCycle(3)));
    CHECK(isPlanar(makeCycle(5)));
    CHECK(isPlanar(makeCycle(6)));
    CHECK(isPlanar(makeWheel(5)));
    CHECK(isPlanar(makeWheel(20)));
}

TEST(DMP_CompleteGraphs) {
    CHECK(isPlanar(makeComplete(1)));
    CHECK(isPlanar(makeComplete(2)));
    CHECK(isPlanar(makeComplete(3)));
    CHECK(isPlanar(makeComplete(4)));
    CHECK(!isPlanar(makeComplete(5)));
    CHECK(!isPlanar(makeComplete(6)));
}

TEST(DMP_BipartiteGraphsAndBound) {
    CHECK(isPlanar(makeCompleteBipartite(2, 3)));
    CHECK(isPlanar(makeCompleteBipartite(3, 2)));
    CHECK(!isPlanar(makeCompleteBipartite(3, 3)));
    CHECK(!isPlanar(makeCompleteBipartite(4, 4)));

    // K3,3 去掉一条边可平面。
    Graph k33MinusOne(6);
    for (int u = 0; u < 3; ++u) {
        for (int v = 0; v < 3; ++v) {
            if (u == 0 && v == 0) {
                continue;
            }
            k33MinusOne.addEdge(u, 3 + v);
        }
    }
    CHECK(isPlanar(k33MinusOne));
}

TEST(DMP_K5MinusEdgeAndSubdivisions) {
    Graph k5MinusOne(5);
    for (int u = 0; u < 5; ++u) {
        for (int v = u + 1; v < 5; ++v) {
            if (u == 0 && v == 1) {
                continue;
            }
            k5MinusOne.addEdge(u, v);
        }
    }
    CHECK(isPlanar(k5MinusOne));

    CHECK(!isPlanar(makeSubdividedComplete(5)));
    CHECK(!isPlanar(makeSubdividedComplete(6)));
}

TEST(DMP_SharedCutVertexAndDisconnectedComponents) {
    Graph twoK4(7);
    for (int u = 0; u < 4; ++u) {
        for (int v = u + 1; v < 4; ++v) {
            twoK4.addEdge(u, v);
        }
    }
    for (int u = 3; u < 7; ++u) {
        for (int v = u + 1; v < 7; ++v) {
            twoK4.addEdge(u, v);
        }
    }
    CHECK(isPlanar(twoK4));

    Graph twoBlocks(6);
    for (int u = 0; u < 3; ++u) {
        twoBlocks.addEdge(u, (u + 1) % 3);
    }
    for (int u = 3; u < 6; ++u) {
        twoBlocks.addEdge(u, (u + 1) % 3 + 3);
    }
    twoBlocks.addEdge(2, 3);
    CHECK(isPlanar(twoBlocks));

    Graph disjoint(9);
    for (int u = 0; u < 4; ++u) {
        for (int v = u + 1; v < 4; ++v) {
            disjoint.addEdge(u, v);
        }
    }
    for (int u = 4; u < 8; ++u) {
        for (int v = u + 1; v < 8; ++v) {
            disjoint.addEdge(u, v);
        }
    }
    CHECK(isPlanar(disjoint));
    disjoint.addEdge(8, 0);  // 孤立点变成叶子，仍可平面。
    CHECK(isPlanar(disjoint));
}

TEST(DMP_AllSimpleGraphsOnFiveVertices) {
    // 5 个顶点的简单图只有 K5 本身非平面；其余 1023 个都是 K5 的真子图。
    for (std::uint32_t mask = 0; mask < (1u << 10); ++mask) {
        Graph g(5);
        int bit = 0;
        for (int u = 0; u < 5; ++u) {
            for (int v = u + 1; v < 5; ++v, ++bit) {
                if ((mask >> bit) & 1u) {
                    g.addEdge(u, v);
                }
            }
        }
        const bool expected = (mask != ((1u << 10) - 1u));
        CHECK_EQ(isPlanar(g), expected);
    }
}

TEST(DMP_K5DisconnectedFromPlanarPartIsNonPlanar) {
    Graph g(10);
    for (int u = 0; u < 5; ++u) {
        for (int v = u + 1; v < 5; ++v) {
            g.addEdge(u, v);
        }
    }
    g.addEdge(5, 6);
    g.addEdge(7, 8);
    g.addEdge(8, 9);
    CHECK(!isPlanar(g));
}

TEST(DMP_RandomPlanarSubgraphsStayPlanar) {
    std::mt19937 rng(20261213u);
    for (int trial = 0; trial < 20; ++trial) {
        const int rows = 8;
        const int cols = 8;
        Graph g(rows * cols);
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                const int v = r * cols + c;
                if (c + 1 < cols && (rng() % 100) < 65) {
                    g.addEdge(v, v + 1);
                }
                if (r + 1 < rows && (rng() % 100) < 65) {
                    g.addEdge(v, v + cols);
                }
            }
        }
        CHECK(isPlanar(g));
    }
}

TEST(DMP_RandomSubdivisionsOfKuratowskiGraphsStayNonPlanar) {
    std::mt19937 rng(20261213u);
    const auto buildSubdivided = [&rng](int baseVertices, const std::vector<std::pair<int, int>>& baseEdges) {
        Graph g(baseVertices);
        for (const auto& edge : baseEdges) {
            int u = edge.first;
            int v = edge.second;
            const int extra = static_cast<int>(rng() % 3);  // 0、1 或 2 个细分点。
            for (int i = 0; i < extra; ++i) {
                const int middle = g.addVertex();
                g.addEdge(u, middle);
                u = middle;
            }
            g.addEdge(u, v);
        }
        return g;
    };

    std::vector<std::pair<int, int>> k5Edges;
    for (int u = 0; u < 5; ++u) {
        for (int v = u + 1; v < 5; ++v) {
            k5Edges.emplace_back(u, v);
        }
    }
    std::vector<std::pair<int, int>> k33Edges;
    for (int u = 0; u < 3; ++u) {
        for (int v = 0; v < 3; ++v) {
            k33Edges.emplace_back(u, 3 + v);
        }
    }
    for (int trial = 0; trial < 20; ++trial) {
        CHECK(!isPlanar(buildSubdivided(5, k5Edges)));
        CHECK(!isPlanar(buildSubdivided(6, k33Edges)));
    }
}

TEST(DMP_NonSimpleGraphsThrow) {
    Graph loop(2);
    loop.addEdge(0, 0);
    CHECK_THROW(DMPPlanarityTester().solve(loop), std::invalid_argument);

    Graph parallel(2);
    parallel.addEdge(0, 1);
    parallel.addEdge(0, 1);
    CHECK_THROW(DMPPlanarityTester().solve(parallel), std::invalid_argument);
}
