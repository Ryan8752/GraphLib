#pragma once

#include "graphlib/coloring/edge_coloring_solver.hpp"

namespace graphlib {

/// @brief Misra–Gries 一般图边染色（算法 9.4，Δ+1 色）。
///
/// 每轮取一条未染色边 (u,v0)，构造以 u 为中心的极大扇；取 u 的缺色 c_u 与扇尾
/// v_l 的缺色 c_l，必要时反转以 u 为起点的 c_u/c_l 交替路，再旋转一个前缀扇并
/// 用 c_l 给新的扇尾边染色。最终每条边使用 1..colorCount 的颜色。
///
/// 约定：
/// - 只接受简单图；自环或重边抛 `std::invalid_argument`（Mishra–Gries 的扇要求
///   同一端点的邻居互不相同）。
/// - 边权忽略；不修改输入图。
/// - 空图返回 `colorCount = 0`；非空图 `colorCount ≤ Δ(G)+1`。
class MishraGriesEdgeColoring : public EdgeColoringSolver {
public:
    /// @throws std::invalid_argument 图不是简单图。
    EdgeColoringResult solve(const Graph& g) const override;
};

}  // namespace graphlib
