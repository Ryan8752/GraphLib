#include "graphlib/core/graph.hpp"
#include "graphlib/core/types.hpp"
#include "graphlib/matching/min_weight_perfect.hpp"
#include "graphlib/mst/chinese_postman.hpp"
#include "test_framework.hpp"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>

using graphlib::ChinesePostman;
using graphlib::ChinesePostmanResult;
using graphlib::BlossomMinWeightPerfectMatching;
using graphlib::DpMinWeightPerfectMatching;
using graphlib::Edge;
using graphlib::EdgeRef;
using graphlib::Graph;
using graphlib::INF;
using graphlib::MinWeightPerfectMatching;
using graphlib::MinWeightPerfectMatchingResult;
using graphlib::Weight;

TEST_GROUP("chinese_postman")

namespace {

constexpr unsigned kSeed = 20261213u;

using Matrix = std::vector<std::vector<Weight>>;

std::vector<int> sortedCopy(std::vector<int> values) {
    std::sort(values.begin(), values.end());
    return values;
}

void checkIntVectorsEqual(const std::vector<int>& actual, const std::vector<int>& expected) {
    CHECK_EQ(actual.size(), expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i) {
        CHECK_EQ(actual[i], expected[i]);
    }
}

/// @brief 验证一条邮递员路线的全部性质：
/// 闭合、顶点连续、每条原边至少一次、复制边多重集一致、总权 = 路线边权和 = expectedCost。
void checkRoute(const Graph& g, const ChinesePostmanResult& result, Weight expectedCost) {
    CHECK(result.ok);
    CHECK_EQ(result.totalCost, expectedCost);

    const int m = g.edgeCount();
    const int n = g.vertexCount();

    if (n == 0) {
        CHECK(result.route.empty());
        CHECK(result.routeEdgeIds.empty());
        CHECK(result.duplicatedEdgeIds.empty());
        CHECK_EQ(result.totalCost, 0);
        return;
    }

    CHECK_EQ(result.route.size(), result.routeEdgeIds.size() + 1);

    if (m == 0) {
        CHECK(result.routeEdgeIds.empty());
        CHECK(result.duplicatedEdgeIds.empty());
        CHECK_EQ(result.route.size(), std::size_t{1});
        CHECK_EQ(result.route[0], 0);
        CHECK_EQ(result.totalCost, 0);
        return;
    }

    CHECK(!result.routeEdgeIds.empty());
    CHECK_EQ(result.route.front(), result.route.back());

    std::vector<int> passCount(static_cast<std::size_t>(m), 0);
    for (std::size_t i = 0; i < result.routeEdgeIds.size(); ++i) {
        const int edgeId = result.routeEdgeIds[i];
        CHECK(edgeId >= 0);
        CHECK(edgeId < m);
        const Edge& edge = g.edge(edgeId);
        const int from = result.route[i];
        const int to = result.route[i + 1];
        CHECK((edge.u == from && edge.v == to) || (edge.u == to && edge.v == from));
        ++passCount[static_cast<std::size_t>(edgeId)];
    }

    for (int edgeId = 0; edgeId < m; ++edgeId) {
        CHECK(passCount[static_cast<std::size_t>(edgeId)] >= 1);
    }

    std::vector<int> duplicateCount(static_cast<std::size_t>(m), 0);
    for (int edgeId : result.duplicatedEdgeIds) {
        CHECK(edgeId >= 0);
        CHECK(edgeId < m);
        ++duplicateCount[static_cast<std::size_t>(edgeId)];
    }
    for (int edgeId = 0; edgeId < m; ++edgeId) {
        CHECK_EQ(passCount[static_cast<std::size_t>(edgeId)],
                 1 + duplicateCount[static_cast<std::size_t>(edgeId)]);
    }
    CHECK_EQ(result.routeEdgeIds.size(), result.duplicatedEdgeIds.size() + static_cast<std::size_t>(m));

    Weight sum = 0;
    for (int edgeId : result.routeEdgeIds) {
        sum += g.edge(edgeId).w;
    }
    CHECK_EQ(sum, result.totalCost);
}

/// @brief 独立参考实现：Floyd–Warshall 全源最短路。
Matrix floydAllPairs(const Graph& g) {
    const int n = g.vertexCount();
    Matrix dist(static_cast<std::size_t>(n), std::vector<Weight>(static_cast<std::size_t>(n), INF));
    for (int i = 0; i < n; ++i) {
        dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)] = 0;
    }
    for (const Edge& edge : g.edges()) {
        Weight& forward = dist[static_cast<std::size_t>(edge.u)][static_cast<std::size_t>(edge.v)];
        Weight& backward = dist[static_cast<std::size_t>(edge.v)][static_cast<std::size_t>(edge.u)];
        if (edge.w < forward) {
            forward = edge.w;
        }
        if (edge.w < backward) {
            backward = edge.w;
        }
    }
    for (int mid = 0; mid < n; ++mid) {
        for (int i = 0; i < n; ++i) {
            if (dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(mid)] >= INF) {
                continue;
            }
            for (int j = 0; j < n; ++j) {
                if (dist[static_cast<std::size_t>(mid)][static_cast<std::size_t>(j)] >= INF) {
                    continue;
                }
                const Weight candidate =
                    dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(mid)] +
                    dist[static_cast<std::size_t>(mid)][static_cast<std::size_t>(j)];
                if (candidate < dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)]) {
                    dist[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] = candidate;
                }
            }
        }
    }
    return dist;
}

/// @brief 暴力枚举完美匹配的递归子过程；remaining 为还未配对的点数。
Weight perfectMatchingRec(const Matrix& cost, std::vector<char>& used, int remaining) {
    if (remaining == 0) {
        return 0;
    }
    const int k = static_cast<int>(cost.size());
    int i = 0;
    while (used[static_cast<std::size_t>(i)] != 0) {
        ++i;
    }
    used[static_cast<std::size_t>(i)] = 1;

    Weight best = INF;
    for (int j = i + 1; j < k; ++j) {
        if (used[static_cast<std::size_t>(j)] != 0) {
            continue;
        }
        const Weight pairCost = cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
        if (pairCost >= INF) {
            continue;
        }
        used[static_cast<std::size_t>(j)] = 1;
        const Weight sub = perfectMatchingRec(cost, used, remaining - 2);
        used[static_cast<std::size_t>(j)] = 0;
        if (sub < INF) {
            const Weight candidate = pairCost + sub;
            if (candidate < best) {
                best = candidate;
            }
        }
    }

    used[static_cast<std::size_t>(i)] = 0;
    return best;
}

/// @brief 暴力求最小权完美匹配总代价；无解返回 INF。仅用于 k <= 8。
Weight bruteForcePerfectMatchingCost(const Matrix& cost) {
    const int k = static_cast<int>(cost.size());
    if (k % 2 != 0) {
        return INF;
    }
    std::vector<char> used(static_cast<std::size_t>(k), 0);
    return perfectMatchingRec(cost, used, k);
}

/// @brief 中国邮递员的组合公式：原图权和 + 奇度点集上的最小权完美匹配（最短路距离）。
Weight matchingFormulaCost(const Graph& g) {
    Weight sum = 0;
    for (const Edge& edge : g.edges()) {
        sum += edge.w;
    }

    std::vector<int> odd;
    for (int v = 0; v < g.vertexCount(); ++v) {
        if (g.degree(v) % 2 != 0) {
            odd.push_back(v);
        }
    }
    if (odd.empty()) {
        return sum;
    }

    const Matrix dist = floydAllPairs(g);
    const int k = static_cast<int>(odd.size());
    Matrix cost(static_cast<std::size_t>(k), std::vector<Weight>(static_cast<std::size_t>(k), INF));
    for (int i = 0; i < k; ++i) {
        for (int j = 0; j < k; ++j) {
            cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] =
                dist[static_cast<std::size_t>(odd[static_cast<std::size_t>(i)])]
                    [static_cast<std::size_t>(odd[static_cast<std::size_t>(j)])];
        }
    }
    return sum + bruteForcePerfectMatchingCost(cost);
}

/// @brief 暴力参考：在图上求一条覆盖所有边、回到起点的最小闭 walk 权值（m <= 10）。
///
/// 状态 dp[mask][v]：从起点出发、已走过 mask 中至少一次、当前在 v 的最小代价。
/// 每个 mask 先用 mask 内已覆盖的边做闭包（允许重复走旧边），再扩展一条新边。
Weight bruteForceClosedWalkCost(const Graph& g) {
    const int n = g.vertexCount();
    const int m = g.edgeCount();
    if (m == 0) {
        return 0;
    }

    int start = -1;
    for (int v = 0; v < n; ++v) {
        if (g.degree(v) > 0) {
            start = v;
            break;
        }
    }
    CHECK(start >= 0);

    const std::size_t stateCount = std::size_t{1} << static_cast<unsigned>(m);
    std::vector<std::vector<Weight>> dp(stateCount, std::vector<Weight>(static_cast<std::size_t>(n), INF));
    dp[0][static_cast<std::size_t>(start)] = 0;

    for (std::size_t mask = 0; mask < stateCount; ++mask) {
        // 闭包：只使用已经走过的边反复移动（边权非负，最多 n 轮即收敛）。
        for (int round = 0; round < n; ++round) {
            bool changed = false;
            for (int v = 0; v < n; ++v) {
                const Weight base = dp[mask][static_cast<std::size_t>(v)];
                if (base >= INF) {
                    continue;
                }
                for (const EdgeRef& ref : g.adjacent(v)) {
                    if ((mask & (std::size_t{1} << static_cast<unsigned>(ref.edgeId))) == 0) {
                        continue;
                    }
                    const Weight candidate = base + g.edge(ref.edgeId).w;
                    Weight& target = dp[mask][static_cast<std::size_t>(ref.to)];
                    if (candidate < target) {
                        target = candidate;
                        changed = true;
                    }
                }
            }
            if (!changed) {
                break;
            }
        }

        // 扩展：走一条还没走过的边。
        for (int v = 0; v < n; ++v) {
            const Weight base = dp[mask][static_cast<std::size_t>(v)];
            if (base >= INF) {
                continue;
            }
            for (const EdgeRef& ref : g.adjacent(v)) {
                const std::size_t bit = std::size_t{1} << static_cast<unsigned>(ref.edgeId);
                if ((mask & bit) != 0) {
                    continue;
                }
                const std::size_t next = mask | bit;
                const Weight candidate = base + g.edge(ref.edgeId).w;
                Weight& target = dp[next][static_cast<std::size_t>(ref.to)];
                if (candidate < target) {
                    target = candidate;
                }
            }
        }
    }

    return dp[stateCount - 1][static_cast<std::size_t>(start)];
}

/// @brief 随机生成一个“含边连通”的非负权图：随机树 + 0..3 条附加边（可能自环/重边）。
Graph randomConnectedGraph(std::mt19937& rng) {
    std::uniform_int_distribution<int> vertexCountDist(2, 6);
    std::uniform_int_distribution<int> weightDist(0, 9);
    const int n = vertexCountDist(rng);

    Graph g(n);
    for (int v = 1; v < n; ++v) {
        std::uniform_int_distribution<int> parentDist(0, v - 1);
        g.addEdge(v, parentDist(rng), weightDist(rng));
    }

    std::uniform_int_distribution<int> extraDist(0, 3);
    std::uniform_int_distribution<int> vertexDist(0, n - 1);
    const int extra = extraDist(rng);
    for (int i = 0; i < extra; ++i) {
        g.addEdge(vertexDist(rng), vertexDist(rng), weightDist(rng));
    }
    return g;
}

Matrix randomSymmetricCost(std::mt19937& rng, int k, int maxWeight) {
    std::uniform_int_distribution<int> weightDist(0, maxWeight);
    Matrix cost(static_cast<std::size_t>(k), std::vector<Weight>(static_cast<std::size_t>(k), 0));
    for (int i = 0; i < k; ++i) {
        for (int j = i + 1; j < k; ++j) {
            const Weight value = weightDist(rng);
            cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] = value;
            cost[static_cast<std::size_t>(j)][static_cast<std::size_t>(i)] = value;
        }
    }
    return cost;
}

/// @brief 永远放弃的匹配器：用于测试策略注入与“匹配失败”分支。
class AlwaysFailMatcher : public MinWeightPerfectMatching {
public:
    MinWeightPerfectMatchingResult solve(const Matrix& cost) const override {
        MinWeightPerfectMatchingResult result;
        result.match.assign(cost.size(), -1);
        return result;
    }
};

/// @brief 返回非法配对（自己配自己）的匹配器：用于测试内部校验。
class SelfPairMatcher : public MinWeightPerfectMatching {
public:
    MinWeightPerfectMatchingResult solve(const Matrix& cost) const override {
        MinWeightPerfectMatchingResult result;
        result.ok = true;
        result.match.resize(cost.size());
        for (std::size_t i = 0; i < result.match.size(); ++i) {
            result.match[i] = static_cast<int>(i);
        }
        return result;
    }
};

/// @brief 校验匹配结果：完美、对称、每对代价有限、总权等于匹配边权和。
void checkMatchingResult(const Matrix& cost, const MinWeightPerfectMatchingResult& result) {
    if (!result.ok) {
        return;
    }
    const int k = static_cast<int>(cost.size());
    CHECK_EQ(result.match.size(), cost.size());
    Weight sum = 0;
    for (int i = 0; i < k; ++i) {
        const int j = result.match[static_cast<std::size_t>(i)];
        CHECK(j >= 0);
        CHECK(j < k);
        CHECK(j != i);
        CHECK_EQ(result.match[static_cast<std::size_t>(j)], i);
        if (j > i) {
            CHECK(cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] < INF);
            sum += cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
        }
    }
    CHECK_EQ(sum, result.totalCost);
}

/// @brief 随机稀疏代价矩阵：以 forbidPercent% 的概率把一对点设为不可配对（INF）。
Matrix randomSparseCost(std::mt19937& rng, int k, int maxWeight, int forbidPercent) {
    std::uniform_int_distribution<int> weightDist(0, maxWeight);
    std::uniform_int_distribution<int> chanceDist(0, 99);
    Matrix cost(static_cast<std::size_t>(k), std::vector<Weight>(static_cast<std::size_t>(k), INF));
    for (int i = 0; i < k; ++i) {
        cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)] = 0;
    }
    for (int i = 0; i < k; ++i) {
        for (int j = i + 1; j < k; ++j) {
            if (chanceDist(rng) < forbidPercent) {
                continue;
            }
            const Weight value = weightDist(rng);
            cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] = value;
            cost[static_cast<std::size_t>(j)][static_cast<std::size_t>(i)] = value;
        }
    }
    return cost;
}

}  // namespace

// ---------------------------------------------------------------------------
// DpMinWeightPerfectMatching 单元测试
// ---------------------------------------------------------------------------

TEST(DpMinWeight_EmptyMatrix_ReturnsOkWithEmptyMatch) {
    DpMinWeightPerfectMatching matching;
    const MinWeightPerfectMatchingResult result = matching.solve(Matrix{});
    CHECK(result.ok);
    CHECK(result.match.empty());
    CHECK_EQ(result.totalCost, 0);
}

TEST(DpMinWeight_TwoVertices_ReturnsPair) {
    DpMinWeightPerfectMatching matching;
    const Matrix cost = {{0, 7}, {7, 0}};
    const MinWeightPerfectMatchingResult result = matching.solve(cost);
    CHECK(result.ok);
    CHECK_EQ(static_cast<int>(result.match.size()), 2);
    CHECK_EQ(result.match[0], 1);
    CHECK_EQ(result.match[1], 0);
    CHECK_EQ(result.totalCost, 7);
}

TEST(DpMinWeight_FourVertices_KnownOptimum) {
    // 0-1 + 2-3 = 3 最优；0-2 + 1-3 = 20；0-3 + 1-2 = 8。
    const Matrix cost = {
        {0, 1, 10, 4},
        {1, 0, 4, 10},
        {10, 4, 0, 2},
        {4, 10, 2, 0},
    };
    DpMinWeightPerfectMatching matching;
    const MinWeightPerfectMatchingResult result = matching.solve(cost);
    CHECK(result.ok);
    CHECK_EQ(result.totalCost, 3);
    CHECK_EQ(result.match[0], 1);
    CHECK_EQ(result.match[1], 0);
    CHECK_EQ(result.match[2], 3);
    CHECK_EQ(result.match[3], 2);
}

TEST(DpMinWeight_SixVertices_MatchesBruteForce) {
    std::mt19937 rng(kSeed);
    DpMinWeightPerfectMatching matching;
    for (int iteration = 0; iteration < 40; ++iteration) {
        const Matrix cost = randomSymmetricCost(rng, 6, 20);
        const Weight expected = bruteForcePerfectMatchingCost(cost);
        const MinWeightPerfectMatchingResult result = matching.solve(cost);
        CHECK(result.ok);
        CHECK_EQ(result.totalCost, expected);

        Weight sum = 0;
        for (int i = 0; i < 6; ++i) {
            const int j = result.match[static_cast<std::size_t>(i)];
            CHECK(j >= 0);
            CHECK(j < 6);
            CHECK(j != i);
            CHECK_EQ(result.match[static_cast<std::size_t>(j)], i);
            if (i < j) {
                sum += cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
            }
        }
        CHECK_EQ(sum, result.totalCost);
    }
}

TEST(DpMinWeight_OddSize_ReturnsNotOk) {
    DpMinWeightPerfectMatching matching;
    const Matrix cost = {
        {0, 1, 2},
        {1, 0, 3},
        {2, 3, 0},
    };
    const MinWeightPerfectMatchingResult result = matching.solve(cost);
    CHECK(!result.ok);
    CHECK_EQ(static_cast<int>(result.match.size()), 3);
    for (int value : result.match) {
        CHECK_EQ(value, -1);
    }
    CHECK_EQ(result.totalCost, 0);
}

TEST(DpMinWeight_NonSquare_Throws) {
    DpMinWeightPerfectMatching matching;
    const Matrix cost = {{0, 1, 2}, {1, 0, 3}};
    CHECK_THROW(matching.solve(cost), std::invalid_argument);
}

TEST(DpMinWeight_NegativeEntry_Throws) {
    DpMinWeightPerfectMatching matching;
    const Matrix cost = {{0, -1}, {-1, 0}};
    CHECK_THROW(matching.solve(cost), std::invalid_argument);
}

TEST(DpMinWeight_ExceedsDefaultThreshold_Throws) {
    DpMinWeightPerfectMatching matching;
    CHECK_EQ(matching.maxVertices(), DpMinWeightPerfectMatching::kDefaultMaxVertices);
    const Matrix cost(21, std::vector<Weight>(21, 0));
    CHECK_THROW(matching.solve(cost), std::invalid_argument);
}

TEST(DpMinWeight_CustomThreshold_LimitsSize) {
    DpMinWeightPerfectMatching matching(4);
    CHECK_EQ(matching.maxVertices(), 4);

    std::mt19937 rng(kSeed);
    const Matrix four = randomSymmetricCost(rng, 4, 9);
    CHECK(matching.solve(four).ok);

    const Matrix six = randomSymmetricCost(rng, 6, 9);
    CHECK_THROW(matching.solve(six), std::invalid_argument);

    CHECK_THROW(DpMinWeightPerfectMatching(-1), std::invalid_argument);
    CHECK_THROW(DpMinWeightPerfectMatching(31), std::invalid_argument);
}

TEST(DpMinWeight_UnreachableInf_ReturnsNotOk) {
    // 顶点 0 与其他所有点都不允许配对 → 无完美匹配。
    const Matrix cost = {
        {0, INF, INF, INF},
        {INF, 0, 1, 1},
        {INF, 1, 0, 1},
        {INF, 1, 1, 0},
    };
    DpMinWeightPerfectMatching matching;
    const MinWeightPerfectMatchingResult result = matching.solve(cost);
    CHECK(!result.ok);
    CHECK_EQ(result.totalCost, 0);
    for (int value : result.match) {
        CHECK_EQ(value, -1);
    }
}

TEST(DpMinWeight_InfButFeasible_FindsAlternativePairing) {
    // (0,1) 与 (2,3) 不可用，但 (0,2)+(1,3) = 6 可行。
    const Matrix cost = {
        {0, INF, 3, 5},
        {INF, 0, 5, 3},
        {3, 5, 0, INF},
        {5, 3, INF, 0},
    };
    DpMinWeightPerfectMatching matching;
    const MinWeightPerfectMatchingResult result = matching.solve(cost);
    CHECK(result.ok);
    CHECK_EQ(result.totalCost, 6);
    CHECK_EQ(result.match[0], 2);
    CHECK_EQ(result.match[1], 3);
    CHECK_EQ(result.match[2], 0);
    CHECK_EQ(result.match[3], 1);
}

TEST(DpMinWeight_Overflow_Throws) {
    // 10 个点、每对代价 INF-1：5 对之和必然超出 long long。
    const Weight huge = INF - 1;
    Matrix cost(10, std::vector<Weight>(10, huge));
    for (int i = 0; i < 10; ++i) {
        cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)] = 0;
    }
    DpMinWeightPerfectMatching matching;
    CHECK_THROW(matching.solve(cost), std::overflow_error);
}

TEST(DpMinWeight_ZeroCosts_ReturnsZero) {
    const Matrix cost(4, std::vector<Weight>(4, 0));
    DpMinWeightPerfectMatching matching;
    const MinWeightPerfectMatchingResult result = matching.solve(cost);
    CHECK(result.ok);
    CHECK_EQ(result.totalCost, 0);
    CHECK_EQ(result.match[0], 1);
    CHECK_EQ(result.match[2], 3);
}

TEST(DpMinWeight_InterfacePolymorphism_MatchesBruteForce) {
    std::mt19937 rng(kSeed + 7);
    const Matrix cost = randomSymmetricCost(rng, 8, 30);
    DpMinWeightPerfectMatching dp;
    const MinWeightPerfectMatching& solver = dp;
    const MinWeightPerfectMatchingResult result = solver.solve(cost);
    CHECK(result.ok);
    CHECK_EQ(result.totalCost, bruteForcePerfectMatchingCost(cost));
}

// ---------------------------------------------------------------------------
// BlossomMinWeightPerfectMatching：加权带花树
// ---------------------------------------------------------------------------

TEST(BlossomMinWeight_EmptyMatrix_ReturnsOkWithEmptyMatch) {
    BlossomMinWeightPerfectMatching matching;
    const MinWeightPerfectMatchingResult result = matching.solve(Matrix{});
    CHECK(result.ok);
    CHECK(result.match.empty());
    CHECK_EQ(result.totalCost, 0);
}

TEST(BlossomMinWeight_TwoVertices_ReturnsPair) {
    const Matrix cost = {
        {0, 7},
        {7, 0},
    };
    BlossomMinWeightPerfectMatching matching;
    const MinWeightPerfectMatchingResult result = matching.solve(cost);
    CHECK(result.ok);
    CHECK_EQ(result.totalCost, 7);
    CHECK_EQ(result.match[0], 1);
    CHECK_EQ(result.match[1], 0);
}

TEST(BlossomMinWeight_FourVertices_KnownOptimum) {
    const Matrix cost = {
        {0, 1, 10, 4},
        {1, 0, 4, 10},
        {10, 4, 0, 2},
        {4, 10, 2, 0},
    };
    BlossomMinWeightPerfectMatching matching;
    const MinWeightPerfectMatchingResult result = matching.solve(cost);
    CHECK(result.ok);
    CHECK_EQ(result.totalCost, 3);
    CHECK_EQ(result.match[0], 1);
    CHECK_EQ(result.match[1], 0);
    CHECK_EQ(result.match[2], 3);
    CHECK_EQ(result.match[3], 2);
}

TEST(BlossomMinWeight_MatchesDpOnRandomCompleteGraphs) {
    std::mt19937 rng(kSeed + 11);
    BlossomMinWeightPerfectMatching blossom;
    DpMinWeightPerfectMatching dp;
    for (int k = 2; k <= 10; k += 2) {
        for (int iteration = 0; iteration < 60; ++iteration) {
            const Matrix cost = randomSymmetricCost(rng, k, 50);
            const MinWeightPerfectMatchingResult expected = dp.solve(cost);
            const MinWeightPerfectMatchingResult actual = blossom.solve(cost);
            CHECK_EQ(actual.ok, expected.ok);
            CHECK_EQ(actual.totalCost, expected.totalCost);
            checkMatchingResult(cost, actual);
        }
    }
}

TEST(BlossomMinWeight_MatchesDpOnMediumGraphs) {
    // k = 12/14/16：比小图更容易触发多层花收缩；k = 18/20 进一步逼近 DP 上限。
    std::mt19937 rng(kSeed + 14);
    BlossomMinWeightPerfectMatching blossom;
    DpMinWeightPerfectMatching dp;
    for (int k = 12; k <= 20; k += 2) {
        const int iterations = (k <= 16) ? 15 : 8;
        for (int iteration = 0; iteration < iterations; ++iteration) {
            const Matrix cost = randomSymmetricCost(rng, k, 100);
            const MinWeightPerfectMatchingResult expected = dp.solve(cost);
            const MinWeightPerfectMatchingResult actual = blossom.solve(cost);
            CHECK_EQ(actual.ok, expected.ok);
            CHECK_EQ(actual.totalCost, expected.totalCost);
            checkMatchingResult(cost, actual);
        }
    }
}

TEST(BlossomMinWeight_MatchesDpOnRandomSparseGraphs) {
    std::mt19937 rng(kSeed + 12);
    BlossomMinWeightPerfectMatching blossom;
    DpMinWeightPerfectMatching dp;
    for (int k = 2; k <= 10; k += 2) {
        for (int iteration = 0; iteration < 50; ++iteration) {
            const Matrix cost = randomSparseCost(rng, k, 30, 35);
            const MinWeightPerfectMatchingResult expected = dp.solve(cost);
            const MinWeightPerfectMatchingResult actual = blossom.solve(cost);
            CHECK_EQ(actual.ok, expected.ok);
            CHECK_EQ(actual.totalCost, expected.totalCost);
            checkMatchingResult(cost, actual);
        }
    }
}

TEST(BlossomMinWeight_HugeBaseCost_ShiftAndScalePreserveOptimum) {
    // 所有代价都很大但跨度很小：平移/缩放后仍是精确最优。
    const Weight base = 1000000000000000LL;  // 10^15
    const Matrix cost = {
        {0, base + 1, base + 10, base + 4},
        {base + 1, 0, base + 4, base + 10},
        {base + 10, base + 4, 0, base + 2},
        {base + 4, base + 10, base + 2, 0},
    };
    BlossomMinWeightPerfectMatching blossom;
    DpMinWeightPerfectMatching dp;
    const MinWeightPerfectMatchingResult actual = blossom.solve(cost);
    const MinWeightPerfectMatchingResult expected = dp.solve(cost);
    CHECK(actual.ok);
    CHECK_EQ(actual.totalCost, expected.totalCost);
    CHECK_EQ(actual.totalCost, 2 * base + 3);
    checkMatchingResult(cost, actual);
}

TEST(BlossomMinWeight_OddSize_ReturnsNotOk) {
    BlossomMinWeightPerfectMatching matching;
    const Matrix cost = {
        {0, 1, 2},
        {1, 0, 3},
        {2, 3, 0},
    };
    const MinWeightPerfectMatchingResult result = matching.solve(cost);
    CHECK(!result.ok);
    CHECK_EQ(result.match.size(), std::size_t{3});
    for (int value : result.match) {
        CHECK_EQ(value, -1);
    }
}

TEST(BlossomMinWeight_NonSquare_Throws) {
    BlossomMinWeightPerfectMatching matching;
    const Matrix cost = {
        {0, 1},
        {1, 0},
        {2, 2},
    };
    CHECK_THROW(matching.solve(cost), std::invalid_argument);
}

TEST(BlossomMinWeight_NegativeEntry_Throws) {
    BlossomMinWeightPerfectMatching matching;
    Matrix cost = {
        {0, -1},
        {-1, 0},
    };
    CHECK_THROW(matching.solve(cost), std::invalid_argument);
}

TEST(BlossomMinWeight_ExceedsThreshold_Throws) {
    BlossomMinWeightPerfectMatching matching(4);
    Matrix cost(6, std::vector<Weight>(6, 1));
    for (int i = 0; i < 6; ++i) {
        cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)] = 0;
    }
    CHECK_THROW(matching.solve(cost), std::invalid_argument);
}

TEST(BlossomMinWeight_CustomThreshold_LimitsSize) {
    CHECK_EQ(BlossomMinWeightPerfectMatching::kDefaultMaxVertices, 1000);
    BlossomMinWeightPerfectMatching matching(4);
    CHECK_EQ(matching.maxVertices(), 4);

    Matrix cost(4, std::vector<Weight>(4, 1));
    for (int i = 0; i < 4; ++i) {
        cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)] = 0;
    }
    const MinWeightPerfectMatchingResult result = matching.solve(cost);
    CHECK(result.ok);
    CHECK_EQ(result.totalCost, 2);
}

TEST(BlossomMinWeight_InvalidThreshold_Throws) {
    CHECK_THROW(BlossomMinWeightPerfectMatching(-1), std::invalid_argument);
    CHECK_THROW(BlossomMinWeightPerfectMatching(100001), std::invalid_argument);
}

TEST(BlossomMinWeight_UnreachableInf_ReturnsNotOk) {
    Matrix cost(4, std::vector<Weight>(4, INF));
    for (int i = 0; i < 4; ++i) {
        cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)] = 0;
    }
    cost[0][1] = cost[1][0] = 1;  // 点 2、3 没有可配对的边。
    BlossomMinWeightPerfectMatching matching;
    const MinWeightPerfectMatchingResult result = matching.solve(cost);
    CHECK(!result.ok);
    CHECK_EQ(result.totalCost, 0);
    for (int value : result.match) {
        CHECK_EQ(value, -1);
    }
}

TEST(BlossomMinWeight_InfButFeasible_FindsAlternativePairing) {
    Matrix cost(4, std::vector<Weight>(4, INF));
    for (int i = 0; i < 4; ++i) {
        cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)] = 0;
    }
    cost[0][1] = cost[1][0] = 2;
    cost[2][3] = cost[3][2] = 4;
    cost[0][3] = cost[3][0] = 1;
    cost[1][2] = cost[2][1] = 3;
    BlossomMinWeightPerfectMatching matching;
    const MinWeightPerfectMatchingResult result = matching.solve(cost);
    CHECK(result.ok);
    CHECK_EQ(result.totalCost, 4);  // 0-3 + 1-2 = 1 + 3。
    checkMatchingResult(cost, result);
}

TEST(BlossomMinWeight_ZeroCosts_ReturnsZero) {
    const Matrix cost(4, std::vector<Weight>(4, 0));
    BlossomMinWeightPerfectMatching matching;
    const MinWeightPerfectMatchingResult result = matching.solve(cost);
    CHECK(result.ok);
    CHECK_EQ(result.totalCost, 0);
    checkMatchingResult(cost, result);
}

TEST(BlossomMinWeight_InterfacePolymorphism_MatchesDp) {
    std::mt19937 rng(kSeed + 13);
    const Matrix cost = randomSymmetricCost(rng, 8, 40);
    BlossomMinWeightPerfectMatching blossom;
    DpMinWeightPerfectMatching dp;
    const MinWeightPerfectMatching& solver = blossom;
    const MinWeightPerfectMatchingResult actual = solver.solve(cost);
    const MinWeightPerfectMatchingResult expected = dp.solve(cost);
    CHECK_EQ(actual.ok, expected.ok);
    CHECK_EQ(actual.totalCost, expected.totalCost);
    checkMatchingResult(cost, actual);
}

// ---------------------------------------------------------------------------
// ChinesePostman：结构与边界
// ---------------------------------------------------------------------------

TEST(ChinesePostman_EmptyGraph_ReturnsTrivialTour) {
    const Graph g(0);
    ChinesePostman solver;
    const ChinesePostmanResult result = solver.solve(g);
    checkRoute(g, result, 0);
}

TEST(ChinesePostman_SingleVertexWithoutEdges_ReturnsSinglePointTour) {
    const Graph g(1);
    ChinesePostman solver;
    const ChinesePostmanResult result = solver.solve(g);
    checkRoute(g, result, 0);
    CHECK_EQ(result.route.size(), std::size_t{1});
    CHECK_EQ(result.route[0], 0);
}

TEST(ChinesePostman_IsolatedVerticesOnly_ReturnsTrivialTour) {
    const Graph g(4);
    ChinesePostman solver;
    const ChinesePostmanResult result = solver.solve(g);
    checkRoute(g, result, 0);
    CHECK_EQ(result.route[0], 0);
}

TEST(ChinesePostman_Triangle_EulerianNoDuplication) {
    Graph g(3);
    g.addEdge(0, 1, 1);
    g.addEdge(1, 2, 2);
    g.addEdge(2, 0, 3);
    ChinesePostman solver;
    const ChinesePostmanResult result = solver.solve(g);
    checkRoute(g, result, 6);
    CHECK(result.duplicatedEdgeIds.empty());
    CHECK_EQ(result.routeEdgeIds.size(), std::size_t{3});
    checkIntVectorsEqual(sortedCopy(result.routeEdgeIds), std::vector<int>{0, 1, 2});
}

TEST(ChinesePostman_CycleC4_NoDuplication) {
    Graph g(4);
    g.addEdge(0, 1, 5);
    g.addEdge(1, 2, 1);
    g.addEdge(2, 3, 2);
    g.addEdge(3, 0, 4);
    ChinesePostman solver;
    const ChinesePostmanResult result = solver.solve(g);
    checkRoute(g, result, 12);
    CHECK(result.duplicatedEdgeIds.empty());
}

TEST(ChinesePostman_PathTwoOddVertices_DuplicatesWholePath) {
    Graph g(4);
    g.addEdge(0, 1, 1);
    g.addEdge(1, 2, 1);
    g.addEdge(2, 3, 1);
    ChinesePostman solver;
    const ChinesePostmanResult result = solver.solve(g);
    // 奇度点 0 与 3，最短路就是整条路径：总权 3 + 3 = 6。
    checkRoute(g, result, 6);
    CHECK_EQ(result.duplicatedEdgeIds.size(), std::size_t{3});
    checkIntVectorsEqual(sortedCopy(result.duplicatedEdgeIds), std::vector<int>{0, 1, 2});
    CHECK_EQ(result.routeEdgeIds.size(), std::size_t{6});
    CHECK_EQ(result.route.front(), 0);
}

TEST(ChinesePostman_SingleEdge_DoublesIt) {
    Graph g(2);
    g.addEdge(0, 1, 5);
    ChinesePostman solver;
    const ChinesePostmanResult result = solver.solve(g);
    checkRoute(g, result, 10);
    checkIntVectorsEqual(result.duplicatedEdgeIds, std::vector<int>{0});
    checkIntVectorsEqual(result.route, std::vector<int>{0, 1, 0});
}

TEST(ChinesePostman_StarFourOddLeaves_OptimalPairing) {
    Graph g(5);
    g.addEdge(0, 1, 1);  // 边 0
    g.addEdge(0, 2, 2);  // 边 1
    g.addEdge(0, 3, 3);  // 边 2
    g.addEdge(0, 4, 4);  // 边 3
    ChinesePostman solver;
    const ChinesePostmanResult result = solver.solve(g);
    // 4 个奇度叶子；任两两配对的“叶子对距离和”都等于 10，总权 = 10 + 10 = 20。
    checkRoute(g, result, 20);
    CHECK_EQ(result.duplicatedEdgeIds.size(), std::size_t{4});
    checkIntVectorsEqual(sortedCopy(result.duplicatedEdgeIds), std::vector<int>{0, 1, 2, 3});
}

TEST(ChinesePostman_CompleteGraphK4_AllOdd) {
    Graph g(4);
    for (int u = 0; u < 4; ++u) {
        for (int v = u + 1; v < 4; ++v) {
            g.addEdge(u, v, 1);
        }
    }
    ChinesePostman solver;
    const ChinesePostmanResult result = solver.solve(g);
    // K4 每个点度 3（奇），任意配对距离都是 1 + 1 = 2，总权 6 + 2 = 8。
    checkRoute(g, result, 8);
    CHECK_EQ(result.duplicatedEdgeIds.size(), std::size_t{2});
}

TEST(ChinesePostman_HeavyDirectEdge_AvoidedByShortestPath) {
    Graph g(4);
    g.addEdge(0, 1, 100);  // 边 0：直连但很贵
    g.addEdge(0, 2, 1);    // 边 1
    g.addEdge(0, 3, 1);    // 边 2
    g.addEdge(1, 2, 1);    // 边 3
    g.addEdge(1, 3, 1);    // 边 4
    g.addEdge(2, 3, 1);    // 边 5
    ChinesePostman solver;
    const ChinesePostmanResult result = solver.solve(g);
    // 原图权和 100+1+1+1+1+1 = 105；K4 四个奇度点的最优匹配代价 2
    //（(0,2)+(1,3) 或 (0,3)+(1,2)），总权 105 + 2 = 107。
    checkRoute(g, result, 107);
    // 最优解绝不会复制那条 100 的直连边。
    CHECK(std::find(result.duplicatedEdgeIds.begin(), result.duplicatedEdgeIds.end(), 0) ==
          result.duplicatedEdgeIds.end());
}

TEST(ChinesePostman_ParallelEdges_AlreadyEulerian) {
    Graph g(2);
    g.addEdge(0, 1, 2);
    g.addEdge(0, 1, 3);
    ChinesePostman solver;
    const ChinesePostmanResult result = solver.solve(g);
    checkRoute(g, result, 5);
    CHECK(result.duplicatedEdgeIds.empty());
}

TEST(ChinesePostman_SelfLoopOnly_Eulerian) {
    Graph g(2);
    g.addEdge(0, 0, 7);
    ChinesePostman solver;
    const ChinesePostmanResult result = solver.solve(g);
    checkRoute(g, result, 7);
    CHECK(result.duplicatedEdgeIds.empty());
    checkIntVectorsEqual(result.route, std::vector<int>{0, 0});
    checkIntVectorsEqual(result.routeEdgeIds, std::vector<int>{0});
}

TEST(ChinesePostman_ZeroWeightEdges_Allowed) {
    Graph g(3);
    g.addEdge(0, 1, 0);
    g.addEdge(1, 2, 0);
    ChinesePostman solver;
    const ChinesePostmanResult result = solver.solve(g);
    checkRoute(g, result, 0);
    CHECK_EQ(result.duplicatedEdgeIds.size(), std::size_t{2});
}

TEST(ChinesePostman_DisconnectedTwoEdges_ReturnsNotOk) {
    Graph g(4);
    g.addEdge(0, 1, 1);
    g.addEdge(2, 3, 1);
    ChinesePostman solver;
    const ChinesePostmanResult result = solver.solve(g);
    CHECK(!result.ok);
    CHECK_EQ(result.totalCost, 0);
    CHECK(result.route.empty());
    CHECK(result.routeEdgeIds.empty());
    CHECK(result.duplicatedEdgeIds.empty());
}

TEST(ChinesePostman_DisconnectedWithIsolatedVertex_StillOk) {
    Graph g(4);
    g.addEdge(0, 1, 2);
    g.addEdge(1, 2, 2);
    g.addEdge(2, 0, 2);
    // 顶点 3 是孤立点，不影响可行性。
    ChinesePostman solver;
    const ChinesePostmanResult result = solver.solve(g);
    checkRoute(g, result, 6);
}

TEST(ChinesePostman_DisconnectedSelfLoopComponent_ReturnsNotOk) {
    Graph g(3);
    g.addEdge(0, 0, 1);  // 顶点 0 是一个含边块（自环）
    g.addEdge(1, 2, 1);  // 顶点 1-2 是另一个含边块
    ChinesePostman solver;
    const ChinesePostmanResult result = solver.solve(g);
    CHECK(!result.ok);
    CHECK_EQ(result.totalCost, 0);
    CHECK(result.route.empty());
}

TEST(ChinesePostman_NegativeEdge_Throws) {
    Graph g(3);
    g.addEdge(0, 1, 1);
    g.addEdge(1, 2, -1);
    ChinesePostman solver;
    CHECK_THROW(solver.solve(g), std::invalid_argument);
}

TEST(ChinesePostman_NegativeSelfLoop_Throws) {
    Graph g(2);
    g.addEdge(0, 0, -3);
    ChinesePostman solver;
    CHECK_THROW(solver.solve(g), std::invalid_argument);
}

TEST(ChinesePostman_NegativeAndDisconnected_NegativeWins) {
    // 负权检查优先于连通性检查：抛异常而不是返回 ok=false。
    Graph g(4);
    g.addEdge(0, 1, -1);
    g.addEdge(2, 3, 1);
    ChinesePostman solver;
    CHECK_THROW(solver.solve(g), std::invalid_argument);
}

TEST(ChinesePostman_ManyOddVertices_AutoUsesBlossom) {
    // 星形：中心度 22（偶），22 个叶子度为 1（奇）→ k = 22 > 默认 DP 阈值 20。
    // 任意两叶子距离 2，匹配 11 对 → 重复边权和 22；总权 = 22 + 22 = 44。
    Graph g(23);
    for (int leaf = 1; leaf <= 22; ++leaf) {
        g.addEdge(0, leaf, 1);
    }
    ChinesePostman solver;
    const ChinesePostmanResult result = solver.solve(g);
    checkRoute(g, result, 44);
}

TEST(ChinesePostman_ManyOddVertices_ExplicitDpThrows) {
    Graph g(23);
    for (int leaf = 1; leaf <= 22; ++leaf) {
        g.addEdge(0, leaf, 1);
    }
    ChinesePostman solver(ChinesePostman::Strategy::Dp);
    CHECK_THROW(solver.solve(g), std::invalid_argument);
}

TEST(ChinesePostman_InvalidDpThreshold_Throws) {
    CHECK_THROW(ChinesePostman(ChinesePostman::Strategy::Auto, -1), std::invalid_argument);
    CHECK_THROW(ChinesePostman(ChinesePostman::Strategy::Auto, 31), std::invalid_argument);
}

TEST(ChinesePostman_BlossomMaxVertices_ConfigurableAndValidated) {
    Graph g(5);
    g.addEdge(0, 1, 1);
    g.addEdge(0, 2, 2);
    g.addEdge(0, 3, 3);
    g.addEdge(0, 4, 4);

    ChinesePostman enough(ChinesePostman::Strategy::Blossom, 20, 4);
    CHECK_EQ(enough.blossomMaxVertices(), 4);
    const ChinesePostmanResult result = enough.solve(g);
    CHECK(result.ok);

    ChinesePostman tooSmall(ChinesePostman::Strategy::Blossom, 20, 3);
    CHECK_THROW(tooSmall.solve(g), std::invalid_argument);

    CHECK_THROW(ChinesePostman(ChinesePostman::Strategy::Auto, 20, -1), std::invalid_argument);
    CHECK_THROW(ChinesePostman(ChinesePostman::Strategy::Auto, 20, 100001), std::invalid_argument);
}

TEST(ChinesePostman_BlossomStrategy_MatchesDefaultOnSmallGraph) {
    Graph g(5);
    g.addEdge(0, 1, 1);
    g.addEdge(0, 2, 2);
    g.addEdge(0, 3, 3);
    g.addEdge(0, 4, 4);

    ChinesePostman defaultSolver;
    ChinesePostman blossomSolver(ChinesePostman::Strategy::Blossom);
    const ChinesePostmanResult byDefault = defaultSolver.solve(g);
    const ChinesePostmanResult byBlossom = blossomSolver.solve(g);
    CHECK_EQ(byBlossom.ok, byDefault.ok);
    CHECK_EQ(byBlossom.totalCost, byDefault.totalCost);
    checkRoute(g, byBlossom, byDefault.totalCost);
}

TEST(ChinesePostman_LargeStar_BlossomRouteValid) {
    // 40 个奇度叶子，k = 40 > 默认阈值；Auto 必须走加权带花树。
    // 匹配代价 = 2 * 20 = 40；总权 = 40 + 40 = 80。
    Graph g(41);
    for (int leaf = 1; leaf <= 40; ++leaf) {
        g.addEdge(0, leaf, 1);
    }
    ChinesePostman solver;
    const ChinesePostmanResult result = solver.solve(g);
    checkRoute(g, result, 80);
}

// ---------------------------------------------------------------------------
// ChinesePostman：匹配策略注入
// ---------------------------------------------------------------------------

TEST(ChinesePostman_InjectedDpMatcher_MatchesDefault) {
    Graph g(5);
    g.addEdge(0, 1, 1);
    g.addEdge(0, 2, 2);
    g.addEdge(0, 3, 3);
    g.addEdge(0, 4, 4);

    ChinesePostman solver;
    DpMinWeightPerfectMatching dp;
    const ChinesePostmanResult byDefault = solver.solve(g);
    const ChinesePostmanResult byInjection = solver.solve(g, dp);
    CHECK_EQ(byInjection.ok, byDefault.ok);
    CHECK_EQ(byInjection.totalCost, byDefault.totalCost);
    checkIntVectorsEqual(byInjection.routeEdgeIds, byDefault.routeEdgeIds);
}

TEST(ChinesePostman_FailingMatcher_ReturnsNotOk) {
    Graph g(4);
    g.addEdge(0, 1, 1);
    g.addEdge(1, 2, 1);
    g.addEdge(2, 3, 1);

    AlwaysFailMatcher matcher;
    ChinesePostman solver;
    const ChinesePostmanResult result = solver.solve(g, matcher);
    CHECK(!result.ok);
    CHECK_EQ(result.totalCost, 0);
    CHECK(result.route.empty());
}

TEST(ChinesePostman_InvalidMatcher_ThrowsLogicError) {
    Graph g(4);
    g.addEdge(0, 1, 1);
    g.addEdge(1, 2, 1);
    g.addEdge(2, 3, 1);

    SelfPairMatcher matcher;
    ChinesePostman solver;
    CHECK_THROW(solver.solve(g, matcher), std::logic_error);
}

// ---------------------------------------------------------------------------
// ChinesePostman：随机小图与暴力对拍
// ---------------------------------------------------------------------------

TEST(ChinesePostman_RandomGraphs_MatchBruteForceClosedWalk) {
    std::mt19937 rng(kSeed + 1);
    ChinesePostman solver;
    for (int iteration = 0; iteration < 60; ++iteration) {
        const Graph g = randomConnectedGraph(rng);
        const Weight expected = bruteForceClosedWalkCost(g);
        CHECK(expected < INF);

        const ChinesePostmanResult result = solver.solve(g);
        checkRoute(g, result, expected);

        // 确定性：同一输入两次求解结果一致。
        const ChinesePostmanResult again = solver.solve(g);
        CHECK_EQ(again.ok, result.ok);
        CHECK_EQ(again.totalCost, result.totalCost);
        checkIntVectorsEqual(again.route, result.route);
        checkIntVectorsEqual(again.routeEdgeIds, result.routeEdgeIds);
        checkIntVectorsEqual(again.duplicatedEdgeIds, result.duplicatedEdgeIds);
    }
}

TEST(ChinesePostman_RandomGraphs_MatchMatchingFormula) {
    std::mt19937 rng(kSeed + 2);
    ChinesePostman solver;
    for (int iteration = 0; iteration < 60; ++iteration) {
        const Graph g = randomConnectedGraph(rng);
        const Weight expected = matchingFormulaCost(g);
        const ChinesePostmanResult result = solver.solve(g);
        CHECK(result.ok);
        CHECK_EQ(result.totalCost, expected);

        // duplicatedEdgeIds 的总权 = 总权 - 原图权和。
        Weight originalSum = 0;
        for (const Edge& edge : g.edges()) {
            originalSum += edge.w;
        }
        Weight duplicatedSum = 0;
        for (int edgeId : result.duplicatedEdgeIds) {
            duplicatedSum += g.edge(edgeId).w;
        }
        CHECK_EQ(originalSum + duplicatedSum, result.totalCost);
    }
}

TEST(ChinesePostman_RandomGraphs_BlossomMatchesDefault) {
    std::mt19937 rng(kSeed + 3);
    ChinesePostman defaultSolver;
    ChinesePostman blossomSolver(ChinesePostman::Strategy::Blossom);
    for (int iteration = 0; iteration < 40; ++iteration) {
        const Graph g = randomConnectedGraph(rng);
        const Weight expected = matchingFormulaCost(g);
        const ChinesePostmanResult result = defaultSolver.solve(g);
        const ChinesePostmanResult byBlossom = blossomSolver.solve(g);
        CHECK(result.ok);
        CHECK_EQ(byBlossom.ok, result.ok);
        CHECK_EQ(byBlossom.totalCost, result.totalCost);
        CHECK_EQ(byBlossom.totalCost, expected);
        checkRoute(g, byBlossom, expected);
    }
}

TEST(ChinesePostman_LongerPath_RouteStartsAtSmallestNonIsolatedVertex) {
    Graph g(6);
    // 顶点 0 是孤立点，含边部分从 1 开始。
    g.addEdge(1, 2, 1);
    g.addEdge(2, 3, 1);
    g.addEdge(3, 4, 1);
    g.addEdge(4, 5, 1);
    ChinesePostman solver;
    const ChinesePostmanResult result = solver.solve(g);
    checkRoute(g, result, 8);  // 4 + 4
    CHECK_EQ(result.route.front(), 1);
}

// ---------------------------------------------------------------------------
// 极值权值
// ---------------------------------------------------------------------------

TEST(ChinesePostman_LargeWeights_TotalOverflowThrows) {
    // 三条 MAX/2 的路径边：原图权和已经溢出，必须报 overflow_error。
    const Weight huge = std::numeric_limits<Weight>::max() / 2;
    Graph g(4);
    g.addEdge(0, 1, huge);
    g.addEdge(1, 2, huge);
    g.addEdge(2, 3, huge);

    ChinesePostman solver;
    CHECK_THROW(solver.solve(g), std::overflow_error);
    CHECK_THROW(ChinesePostman(ChinesePostman::Strategy::Blossom).solve(g), std::overflow_error);
}

TEST(ChinesePostman_LargeWeights_RouteCostExact) {
    // 三个 INF/8 的路径边：奇度端点为 0、3，重复整条路径后总权 6*INF/8，仍可表示。
    const Weight huge = INF / 8;
    Graph g(4);
    g.addEdge(0, 1, huge);
    g.addEdge(1, 2, huge);
    g.addEdge(2, 3, huge);

    ChinesePostman solver;
    const ChinesePostmanResult result = solver.solve(g);
    checkRoute(g, result, 6 * huge);
    CHECK_EQ(result.duplicatedEdgeIds.size(), static_cast<std::size_t>(3));
}
