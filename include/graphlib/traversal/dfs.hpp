#pragma once

#include "graphlib/core/graph.hpp"
#include "graphlib/core/result_types.hpp"

namespace graphlib {

/// @brief 深度优先搜索（算法 2.1），迭代实现。
///
/// 从 `source` 出发，按邻接表顺序做 DFS，返回访问顺序、DFS 树父结点与时间戳。
///
/// 约定：
/// - 只访问 `source` 所在连通块；不连通图中未访问点的 dfn = 0、parent = -1。
/// - 允许重边与自环；自环不会产生新的树边。
/// - 返回 `DFSResult{order, parent, dfn}`；不维护 low（割点/桥/BCC 在各自算法内部计算）。
///
/// 复杂度：O(n + m)。
class DepthFirstSearch {
public:
    /// @param g 无向图，可含重边/自环。
    /// @param source 起点，0-based。
    /// @return DFSResult；`dfn` 为 1-based 时间戳，`order` 为发现顺序。
    /// @throws std::out_of_range source 越界。
    DFSResult solve(const Graph& g, int source) const;
};

}  // namespace graphlib
