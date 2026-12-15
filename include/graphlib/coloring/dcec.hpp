#pragma once

#include "graphlib/coloring/edge_coloring_solver.hpp"

namespace graphlib {

/// @brief 二分图边染色的 DCEC 算法（算法 9.1，Δ 色）。
///
/// 分治过程：
/// - Δ = 1：所有边染同一种颜色；
/// - Δ 为奇数：用 `MDMatching` 取一个使最大度降为 Δ−1 的匹配，匹配边用一个新颜色，
///   删除匹配后把剩余边递归分成两半；
/// - Δ 为偶数：用 `EulerPartition` 把边集划分为极长迹，按迹上的奇偶位置分成两个子图，
///   分别递归染色；
/// - 两个子图使用不重叠的颜色区间，最终使用 Δ(G) 种颜色。
///
/// 约定：
/// - 输入必须是二分图，否则抛 `std::invalid_argument`；自环导致非二分，也会抛异常。
/// - 自环/奇数环不支持；重边支持（按边编号区分）。
/// - 返回 `color[e]` 为 1..colorCount 的颜色，空图 `colorCount = 0`。
/// - 边权忽略；不修改输入图。
class DCEC : public EdgeColoringSolver {
public:
    /// @brief 对二分图做 Δ 色边染色。
    /// @throws std::invalid_argument 图不是二分图。
    EdgeColoringResult solve(const Graph& g) const override;
};

}  // namespace graphlib
