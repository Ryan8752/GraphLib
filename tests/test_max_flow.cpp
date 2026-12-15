#include "graphlib/core/digraph.hpp"
#include "graphlib/directed/dinic.hpp"
#include "graphlib/directed/ford_fulkerson.hpp"
#include "graphlib/directed/max_flow_solver.hpp"
#include "test_framework.hpp"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>

using graphlib::Arc;
using graphlib::Digraph;
using graphlib::DinicMaxFlow;
using graphlib::FlowResult;
using graphlib::FordFulkerson;
using graphlib::INF;
using graphlib::MaxFlowSolver;
using graphlib::Weight;

TEST_GROUP("max_flow")

namespace {

constexpr unsigned kSeed = 20261213u;

/// @brief 校验一个流结果：容量约束、自环流量为 0、流量守恒、value = 净流出源点。
void checkFlow(const Digraph& g, int s, int t, const FlowResult& result) {
    const int n = g.vertexCount();
    CHECK_EQ(result.flow.size(), static_cast<std::size_t>(g.arcCount()));
    CHECK(result.value >= 0);

    std::vector<Weight> balance(static_cast<std::size_t>(n), 0);
    for (int arcId = 0; arcId < g.arcCount(); ++arcId) {
        const Arc& arc = g.arc(arcId);
        const Weight flow = result.flow[static_cast<std::size_t>(arcId)];
        CHECK(flow >= 0);
        CHECK(flow <= arc.w);
        if (arc.from == arc.to) {
            CHECK_EQ(flow, 0);
        }
        balance[static_cast<std::size_t>(arc.from)] -= flow;
        balance[static_cast<std::size_t>(arc.to)] += flow;
    }

    for (int v = 0; v < n; ++v) {
        if (v == s) {
            CHECK_EQ(balance[static_cast<std::size_t>(v)], -result.value);
        } else if (v == t) {
            CHECK_EQ(balance[static_cast<std::size_t>(v)], result.value);
        } else {
            CHECK_EQ(balance[static_cast<std::size_t>(v)], 0);
        }
    }
}

/// @brief 暴力最小割：枚举包含 s、不包含 t 的顶点集，取跨割容量和的最小值。
Weight minCutBruteForce(const Digraph& g, int s, int t) {
    const int n = g.vertexCount();
    Weight best = INF;
    const int maskCount = 1 << n;
    for (int mask = 0; mask < maskCount; ++mask) {
        if ((mask & (1 << s)) == 0 || (mask & (1 << t)) != 0) {
            continue;
        }
        Weight cut = 0;
        for (const Arc& arc : g.arcs()) {
            const bool fromInside = (mask & (1 << arc.from)) != 0;
            const bool toInside = (mask & (1 << arc.to)) != 0;
            if (fromInside && !toInside) {
                cut += arc.w;
            }
        }
        best = std::min(best, cut);
    }
    return best;
}

/// @brief 随机有向图：n = 2..8，m = 0..16，容量 0..10，可能出现自环/重弧/反向弧。
Digraph randomDigraph(std::mt19937& rng) {
    std::uniform_int_distribution<int> vertexCountDist(2, 8);
    std::uniform_int_distribution<int> arcCountDist(0, 16);
    std::uniform_int_distribution<int> capacityDist(0, 10);

    const int n = vertexCountDist(rng);
    const int m = arcCountDist(rng);
    std::uniform_int_distribution<int> vertexDist(0, n - 1);

    Digraph g(n);
    for (int i = 0; i < m; ++i) {
        g.addArc(vertexDist(rng), vertexDist(rng), capacityDist(rng));
    }
    return g;
}

}  // namespace

TEST(MaxFlow_EmptyGraph_ThrowsOutOfRange) {
    const Digraph g(0);
    FordFulkerson ff;
    DinicMaxFlow dinic;
    CHECK_THROW(ff.solve(g, 0, 1), std::out_of_range);
    CHECK_THROW(dinic.solve(g, 0, 1), std::out_of_range);
}

TEST(MaxFlow_InvalidVertices_Throw) {
    const Digraph g(3);
    FordFulkerson ff;
    DinicMaxFlow dinic;
    CHECK_THROW(ff.solve(g, -1, 2), std::out_of_range);
    CHECK_THROW(ff.solve(g, 1, 3), std::out_of_range);
    CHECK_THROW(ff.solve(g, 1, 1), std::invalid_argument);
    CHECK_THROW(dinic.solve(g, -1, 2), std::out_of_range);
    CHECK_THROW(dinic.solve(g, 1, 3), std::out_of_range);
    CHECK_THROW(dinic.solve(g, 1, 1), std::invalid_argument);
}

TEST(MaxFlow_NegativeCapacity_Throws) {
    Digraph g(2);
    g.addArc(0, 1, -1);
    FordFulkerson ff;
    DinicMaxFlow dinic;
    CHECK_THROW(ff.solve(g, 0, 1), std::invalid_argument);
    CHECK_THROW(dinic.solve(g, 0, 1), std::invalid_argument);
}

TEST(MaxFlow_NegativeSelfLoopCapacity_Throws) {
    Digraph g(2);
    g.addArc(0, 0, -3);
    g.addArc(0, 1, 4);
    FordFulkerson ff;
    DinicMaxFlow dinic;
    CHECK_THROW(ff.solve(g, 0, 1), std::invalid_argument);
    CHECK_THROW(dinic.solve(g, 0, 1), std::invalid_argument);
}

TEST(MaxFlow_SingleArc_ReturnsCapacity) {
    Digraph g(2);
    g.addArc(0, 1, 7);
    FordFulkerson ff;
    DinicMaxFlow dinic;
    for (const MaxFlowSolver* solver : {static_cast<const MaxFlowSolver*>(&ff),
                                        static_cast<const MaxFlowSolver*>(&dinic)}) {
        const FlowResult result = solver->solve(g, 0, 1);
        CHECK_EQ(result.value, 7);
        CHECK_EQ(result.flow.size(), std::size_t{1});
        CHECK_EQ(result.flow[0], 7);
        checkFlow(g, 0, 1, result);
    }
}

TEST(MaxFlow_ParallelArcs_SumCapacity) {
    Digraph g(2);
    g.addArc(0, 1, 3);
    g.addArc(0, 1, 4);
    FordFulkerson ff;
    DinicMaxFlow dinic;
    CHECK_EQ(ff.solve(g, 0, 1).value, 7);
    CHECK_EQ(dinic.solve(g, 0, 1).value, 7);
}

TEST(MaxFlow_NoPath_ReturnsZero) {
    Digraph g(4);
    g.addArc(0, 1, 5);
    g.addArc(2, 3, 5);
    FordFulkerson ff;
    DinicMaxFlow dinic;
    const FlowResult ffResult = ff.solve(g, 0, 3);
    const FlowResult dinicResult = dinic.solve(g, 0, 3);
    CHECK_EQ(ffResult.value, 0);
    CHECK_EQ(dinicResult.value, 0);
    checkFlow(g, 0, 3, ffResult);
    checkFlow(g, 0, 3, dinicResult);
}

TEST(MaxFlow_SelfLoop_Ignored) {
    Digraph g(2);
    g.addArc(0, 0, 9);
    g.addArc(0, 1, 2);
    FordFulkerson ff;
    DinicMaxFlow dinic;
    const FlowResult result = ff.solve(g, 0, 1);
    CHECK_EQ(result.value, 2);
    CHECK_EQ(result.flow[0], 0);  // 自环不参与流。
    CHECK_EQ(result.flow[1], 2);
    CHECK_EQ(dinic.solve(g, 0, 1).value, 2);
    checkFlow(g, 0, 1, result);
}

TEST(MaxFlow_AntiParallelArcs_UsesResidualCorrectly) {
    Digraph g(2);
    g.addArc(0, 1, 5);
    g.addArc(1, 0, 3);
    FordFulkerson ff;
    DinicMaxFlow dinic;
    for (const MaxFlowSolver* solver : {static_cast<const MaxFlowSolver*>(&ff),
                                        static_cast<const MaxFlowSolver*>(&dinic)}) {
        const FlowResult result = solver->solve(g, 0, 1);
        CHECK_EQ(result.value, 5);
        CHECK_EQ(result.flow[0], 5);
        CHECK_EQ(result.flow[1], 0);
        checkFlow(g, 0, 1, result);
    }
}

TEST(MaxFlow_ResidualReroute_FindsTwoUnits) {
    // 经典需要“反悔”的图：先走 0-1-2-3，再通过残量边 2->1 改道。
    Digraph g(4);
    g.addArc(0, 1, 1);
    g.addArc(0, 2, 1);
    g.addArc(1, 2, 1);
    g.addArc(1, 3, 1);
    g.addArc(2, 3, 1);
    FordFulkerson ff;
    DinicMaxFlow dinic;
    for (const MaxFlowSolver* solver : {static_cast<const MaxFlowSolver*>(&ff),
                                        static_cast<const MaxFlowSolver*>(&dinic)}) {
        const FlowResult result = solver->solve(g, 0, 3);
        CHECK_EQ(result.value, 2);
        checkFlow(g, 0, 3, result);
    }
}

TEST(MaxFlow_ZeroCapacity_ReturnsZero) {
    Digraph g(2);
    g.addArc(0, 1, 0);
    FordFulkerson ff;
    DinicMaxFlow dinic;
    CHECK_EQ(ff.solve(g, 0, 1).value, 0);
    CHECK_EQ(dinic.solve(g, 0, 1).value, 0);
}

TEST(MaxFlow_RandomGraphs_MatchMinCut) {
    std::mt19937 rng(kSeed);
    FordFulkerson ff;
    DinicMaxFlow dinic;
    std::uniform_int_distribution<int> vertexDist(0, 7);

    for (int iteration = 0; iteration < 500; ++iteration) {
        const Digraph g = randomDigraph(rng);
        const int n = g.vertexCount();
        const int s = vertexDist(rng) % n;
        int t = vertexDist(rng) % n;
        if (t == s) {
            t = (t + 1) % n;
        }

        const Weight expected = minCutBruteForce(g, s, t);
        const FlowResult ffResult = ff.solve(g, s, t);
        const FlowResult dinicResult = dinic.solve(g, s, t);
        CHECK_EQ(ffResult.value, expected);
        CHECK_EQ(dinicResult.value, expected);
        checkFlow(g, s, t, ffResult);
        checkFlow(g, s, t, dinicResult);
    }
}

TEST(MaxFlow_InterfacePolymorphism_Works) {
    Digraph g(3);
    g.addArc(0, 1, 3);
    g.addArc(1, 2, 2);
    FordFulkerson ff;
    const MaxFlowSolver& solver = ff;
    const FlowResult result = solver.solve(g, 0, 2);
    CHECK_EQ(result.value, 2);
    checkFlow(g, 0, 2, result);
}

TEST(MaxFlow_LargeCapacities_NoOverflow) {
    // 两条容量 INF 的并联弧：值 = 2 * INF = MAX/2，仍在 Weight 范围内。
    Digraph g(2);
    g.addArc(0, 1, INF);
    g.addArc(0, 1, INF);
    FordFulkerson ff;
    DinicMaxFlow dinic;
    const FlowResult result = ff.solve(g, 0, 1);
    CHECK_EQ(result.value, 2 * INF);
    checkFlow(g, 0, 1, result);
    CHECK_EQ(dinic.solve(g, 0, 1).value, 2 * INF);
}

TEST(MaxFlow_FlowValueOverflow_Throws) {
    // 三条容量 MAX/2 的并联弧：最大流 1.5 * MAX，超出 Weight。
    const Weight huge = std::numeric_limits<Weight>::max() / 2;
    Digraph g(2);
    g.addArc(0, 1, huge);
    g.addArc(0, 1, huge);
    g.addArc(0, 1, huge);
    FordFulkerson ff;
    DinicMaxFlow dinic;
    CHECK_THROW(ff.solve(g, 0, 1), std::overflow_error);
    CHECK_THROW(dinic.solve(g, 0, 1), std::overflow_error);
}

TEST(MaxFlow_MediumRandom_FFEqualsDinic) {
    // 比暴力最小割组更大的随机图：只交叉验证 FF 与 Dinic，并检查流性质。
    std::mt19937 rng(kSeed + 9);
    std::uniform_int_distribution<int> vertexCountDist(2, 30);
    std::uniform_int_distribution<int> arcCountDist(0, 120);
    std::uniform_int_distribution<int> capacityDist(0, 1000);

    for (int trial = 0; trial < 100; ++trial) {
        const int n = vertexCountDist(rng);
        Digraph g(n);
        const int m = arcCountDist(rng);
        std::uniform_int_distribution<int> vertexDist(0, n - 1);
        for (int i = 0; i < m; ++i) {
            g.addArc(vertexDist(rng), vertexDist(rng), capacityDist(rng));
        }

        const int s = 0;
        const int t = n - 1;
        const FlowResult ff = FordFulkerson{}.solve(g, s, t);
        const FlowResult dinic = DinicMaxFlow{}.solve(g, s, t);
        CHECK_EQ(ff.value, dinic.value);
        checkFlow(g, s, t, ff);
        checkFlow(g, s, t, dinic);
    }
}
