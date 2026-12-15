#pragma once

#include "graphlib/euler/euler_trail.hpp"

namespace graphlib {

/// @brief 弗勒里算法（算法 3.2）：每步优先走非割边，只剩割边时才走割边。
///
/// 约定：
/// - 起点：有奇度点时取最小编号奇度点，全偶度时取最小编号非孤立点；
/// - 每一步在当前剩余图上重新判定割边，直接复用 `Bridges`；
/// - 自环不是割边，自环在邻接表中出现两次但按边编号只走一次；
/// - 与 `HierholzerEulerTrail` 得到的迹可能不同，但都合法；
/// - 图不含欧拉迹时返回 `EulerResult::exists == false`。
///
/// 复杂度：O(n + m·(n + m))（算法 3.2 的界）；每步重建剩余图并判桥，
/// 只适合小图与教学演示，生产代码优先用 Hierholzer。
/// 异常：不抛异常。
class FleuryEulerTrail : public EulerTrailSolver {
public:
    /// @copydoc EulerTrailSolver::solve
    EulerResult solve(const Graph& g) const override;
};

}  // namespace graphlib
