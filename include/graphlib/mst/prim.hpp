#pragma once

#include "graphlib/mst/mst_solver.hpp"

namespace graphlib {

/// @brief Prim 最小生成树（算法 6.2，堆优化加点法）。
///
/// 从每个连通块中编号最小的未访问顶点出发，用最小堆维护树外顶点到当前树的
/// 最轻连接边；每次取出最小的候选边并加入树。图不连通时对每个连通块重复，
/// 返回最小生成森林。
///
/// 约定：
/// - 允许重边、自环、负权边；自环不会成为选边；
/// - 相同权值时优先选择边编号较小的边，结果确定；
/// - `n == 0` 时返回空结果，`connected = true`；
/// - 不连通时 `connected = false`，`edgeIds.size() == n - componentCount`；
/// - 选中边权之和超出 `Weight` 范围时抛 `std::overflow_error`。
///
/// 复杂度：O(m log n)。
class PrimMST : public MSTAlgorithm {
public:
    MSTResult solve(const Graph& g) const override;
};

}  // namespace graphlib
