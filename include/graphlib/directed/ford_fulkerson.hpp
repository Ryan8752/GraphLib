#pragma once

#include "graphlib/directed/max_flow_solver.hpp"

namespace graphlib {

/// @brief Ford–Fulkerson 最大流（算法 7.4）。
///
/// 在残量网络上反复用 DFS 找一条 s-t 增广路，沿路推瓶颈容量，直到不存在增广路。
/// 整数容量下算法必然终止；复杂度 O(m·F)，F 为最大流值，容量很大时可能很慢，
/// 大图/大容量请优先用 `DinicMaxFlow`。
///
/// 约定：
/// - 自环忽略（`flow = 0`），重弧/反向弧各自建残量边；
/// - 负容量抛 `std::invalid_argument`；源/汇越界抛 `std::out_of_range`，`s == t` 抛
///   `std::invalid_argument`；
/// - 最大流值溢出 `Weight` 抛 `std::overflow_error`。
class FordFulkerson : public MaxFlowSolver {
public:
    /// @copydoc MaxFlowSolver::solve
    FlowResult solve(const Digraph& g, int s, int t) const override;
};

}  // namespace graphlib
