#pragma once

#include "graphlib/euler/euler_trail.hpp"

namespace graphlib {

/// @brief 希尔霍尔策算法（算法 3.3）：有未用边就前进，无路可走就回退记录顶点，
/// 最后反转得到欧拉迹/欧拉回路。
///
/// 约定：
/// - 显式栈迭代实现，不依赖递归调用栈；
/// - 按边编号标记 `used`，自环在邻接表中出现两次但只走一次；
/// - 起点：有奇度点时取最小编号奇度点，全偶度时取最小编号非孤立点；
/// - 图不含欧拉迹时返回 `EulerResult::exists == false`。
///
/// 复杂度：O(n + m)。
/// 异常：不抛异常。
class HierholzerEulerTrail : public EulerTrailSolver {
public:
    /// @copydoc EulerTrailSolver::solve
    EulerResult solve(const Graph& g) const override;
};

}  // namespace graphlib
