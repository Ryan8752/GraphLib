#pragma once

#include "graphlib/core/graph.hpp"
#include "graphlib/core/result_types.hpp"

namespace graphlib {

/// @brief 广度优先搜索（算法 2.3）。
///
/// 从 `source` 出发按层遍历，返回边数距离、BFS 树父结点/父边与发现顺序。
///
/// 约定：
/// - 只访问 `source` 所在连通块；不可达点的 dist = -1、parent = -1、parentEdge = -1。
/// - 允许重边与自环；自环不会产生新的树边，重边只有第一条能成为树边。
///
/// 复杂度：O(n + m)。
class BreadthFirstSearch {
public:
    /// @param g 无向图，可含重边/自环。
    /// @param source 起点，0-based。
    /// @return BFSResult；dist 为边数距离。
    /// @throws std::out_of_range source 越界。
    BFSResult solve(const Graph& g, int source) const;
};

}  // namespace graphlib
