#pragma once

#include "graphlib/core/graph.hpp"
#include "graphlib/core/result_types.hpp"

namespace graphlib {

/// @brief 点双连通分量/块（算法 4.1，DFSBlk），边栈版迭代实现。
///
/// 在 DFS 过程中把树边和后代指向祖先的后向边压入边栈；当孩子 v 满足
/// low[v] >= dfn[u] 时，从栈中弹出到树边 (u,v) 为止，得到一“块”。
///
/// 约定：
/// - 对不连通图逐连通块处理。
/// - 每条边恰好属于一个块，割点可以属于多个块。
/// - 桥自成一个 K2 块。
/// - 自环单独成块（`edgeIds` 只含该自环、`vertices` 只含端点）。
/// - 孤立点（度为 0）单独成块（`edgeIds` 为空、`vertices` 只有一个点）。
/// - 每个块内 `edgeIds`/`vertices` 升序；组件按最小边编号升序，无边块排在最后并按顶点编号升序。
///
/// 复杂度：O(n + m)。
class BiconnectedComponents {
public:
    /// @param g 无向图，可含重边/自环、可不连通。
    /// @return BiconnectedComponentsResult；保证边集不重不漏。
    BiconnectedComponentsResult solve(const Graph& g) const;
};

}  // namespace graphlib
