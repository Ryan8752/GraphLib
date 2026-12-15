#pragma once

#include "graphlib/core/digraph.hpp"
#include "graphlib/core/result_types.hpp"

namespace graphlib {

/// @brief 有向图最大流求解器抽象接口（算法 7.4 的公共入口）。
///
/// 约定：
/// - 容量取 `Arc::w`，必须是**非负整数**；负容量抛 `std::invalid_argument`；
/// - 源点/汇点必须不同且在 `[0, n)` 内，越界抛 `std::out_of_range`，`s == t` 抛
///   `std::invalid_argument`；
/// - 自环不参与流（`flow = 0`），但仍检查其容量非负；重弧、反向弧均支持；
/// - 返回 `FlowResult{value, flow}`：`flow` 按原弧编号给出每条弧的流量，
///   满足 `0 <= flow[e] <= capacity[e]`、流量守恒与反对称残量关系；
/// - 无 s-t 路径时返回 `value = 0`、`flow` 全 0（正常结果，不抛异常）；
/// - 最大流值超出 `Weight` 可表示范围时抛 `std::overflow_error`。
class MaxFlowSolver {
public:
    virtual ~MaxFlowSolver() = default;

    /// @brief 求 s 到 t 的最大流。
    /// @param g 有向多重图；允许重弧、自环、反向弧。
    /// @param s 源点，0-based。
    /// @param t 汇点，0-based。
    /// @return 最大流值 + 每条原弧的流量。
    virtual FlowResult solve(const Digraph& g, int s, int t) const = 0;
};

}  // namespace graphlib
