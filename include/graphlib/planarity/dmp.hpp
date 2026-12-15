#pragma once

#include "graphlib/core/graph.hpp"
#include "graphlib/core/result_types.hpp"

namespace graphlib {

/// @brief DMP 平面性判定（算法 10.1）。
///
/// 对简单无向图先做欧拉公式剪枝（m <= 3n-6；二分图再收紧到 m <= 2n-4），
/// 再按点双连通块分解，对每个至少 3 个顶点的块运行 DMP 路径添加法。
/// 块之间只在割点相接，因此整张图可平面当且仅当每个块都可平面。
/// 实现以最长基本圈作为初始嵌入 H，维护面顶点循环表与碎片附着点来执行路径添加，是 DMP 的等价重构。
///
/// 约定：
/// - 只接受简单图；自环或重边抛 `std::invalid_argument`。
/// - 空图、孤立点、树/森林、桥和 K2 块均视为平面。
/// - 输入图不被修改；边权忽略。
///
/// 复杂度：剪枝后每个块边数 O(块点数)，DMP 为 O(n²)（最坏按整图规模计）。
class DMPPlanarityTester {
public:
    /// @param g 无向简单图；可不连通、可含孤立点和桥。
    /// @return `PlanarityResult::isPlanar` 表示是否可平面。
    /// @throws std::invalid_argument 图含自环或重边。
    PlanarityResult solve(const Graph& g) const;
};

}  // namespace graphlib
