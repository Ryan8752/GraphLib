#pragma once

#include "graphlib/directed/max_flow_solver.hpp"

namespace graphlib {

/// @brief Dinic 最大流（bonus；Ford–Fulkerson 的分层图优化版）。
///
/// 每轮 BFS 建立层次图，再用当前弧 + 阻塞流一次性推完所有最短增广路；
/// 复杂度 O(n²·m)，与容量大小无关。
///
/// 约定与 `FordFulkerson` 相同：自环忽略、重弧/反向弧支持、负容量/非法源汇抛异常、
/// 最大流值溢出 `Weight` 抛 `std::overflow_error`。
class DinicMaxFlow : public MaxFlowSolver {
public:
    /// @copydoc MaxFlowSolver::solve
    FlowResult solve(const Digraph& g, int s, int t) const override;
};

}  // namespace graphlib
