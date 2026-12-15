#pragma once

#include "graphlib/core/graph.hpp"
#include "graphlib/core/result_types.hpp"

namespace graphlib {

/// @brief 贪心点染色（算法 9.5，Δ+1 色）。
///
/// 按顶点度数从大到小（平局取编号较小者）依次处理；每个顶点选择不与任何已染
/// 邻点冲突的最小正整数颜色。由于每个顶点最多有 Δ 个邻点，颜色数不超过 Δ+1。
///
/// 约定：
/// - 自环使正常点染色不存在，遇到自环抛 `std::invalid_argument`；重边按同一邻点
///   处理，不影响染色合法性。
/// - 边权忽略；不修改输入图。
/// - 保留贪心过程实际分配的颜色标签，不按顶点编号重编号；`color[v]` 即顶点 `v`
///   得到的颜色，`colorCount` 为最大颜色标签。例如 5 点路径 0-1-2-3-4 按处理顺序
///   1,2,3,0,4 染色，结果为 `[2,1,2,1,2]`、`colorCount = 2`。
/// - `n = 0` 返回 `colorCount = 0`；非空图使用 1..colorCount 的颜色。
class GreedyVertexColoring {
public:
    /// @throws std::invalid_argument 图含自环。
    VertexColoringResult solve(const Graph& g) const;
};

}  // namespace graphlib
