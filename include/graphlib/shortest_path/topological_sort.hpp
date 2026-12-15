#pragma once

#include "graphlib/core/digraph.hpp"
#include "graphlib/core/result_types.hpp"

namespace graphlib {

/// @brief Kahn 拓扑排序（DAG-SP 的前置过程）。
///
/// 反复取出入度为 0 的顶点，删除其出弧并更新入度；若最终出队顶点数小于 n，
/// 则图中存在有向环。允许重弧与自环；自环会直接使对应顶点无法入队。
///
/// 约定：
/// - 初始化队列按顶点编号升序，出弧按加弧顺序扫描，因此结果确定；
/// - 有环时返回 `ok = false`，`order` 只包含已出队的部分序，不抛异常；
/// - n = 0 返回 `ok = true` 与空 `order`。
///
/// 复杂度：O(n + m)。
class TopologicalSort {
public:
    /// @param g 有向图，可含重弧、自环、可不连通。
    /// @return 拓扑排序结果；有环时 ok=false。
    TopologicalSortResult solve(const Digraph& g) const;
};

}  // namespace graphlib
