#pragma once

#include "graphlib/core/graph.hpp"
#include "graphlib/core/result_types.hpp"

namespace graphlib {

/// @brief 求割点（算法 2.2，DFSCV），迭代实现。
///
/// 维护 dfn/low：根结点在孩子数 >= 2 时是割点；非根结点存在孩子 v 使
/// low[v] >= dfn[u] 时是割点。
///
/// 约定：
/// - 对不连通图逐连通块处理。
/// - 按边编号跳过 DFS 树边的反向边，因此重边不会被误判为树边。
/// - 自环只更新 low（无效果），不会使端点成为割点。
/// - 割点定义采用“删除后连通分量数增加”；孤立点和 K2 的端点都不是割点。
///
/// 复杂度：O(n + m)。
class CutVertices {
public:
    /// @param g 无向图，可含重边/自环、可不连通。
    /// @return CutVerticesResult；cutVertices 升序。
    CutVerticesResult solve(const Graph& g) const;
};

}  // namespace graphlib
