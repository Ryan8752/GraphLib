#pragma once

#include "graphlib/core/digraph.hpp"
#include "graphlib/core/result_types.hpp"

namespace graphlib {

/// @brief 塔尔真强连通分支算法（算法 7.2 主过程 + 7.3 DFSSCC）。
///
/// 7.3 DFSSCC 对应 `solve` 内部的显式栈迭代 DFS 过程（维护 dfn/low 与 Tarjan 顶点栈）。
///
/// 约定：
/// - 显式 DFS 栈 + Tarjan 顶点栈迭代实现，不依赖递归调用栈；
/// - 支持自环、重弧与不连通图；
/// - `components` 按“最小顶点编号”升序排列，分量内顶点也升序；
///   `component[v]` 为重排后的 0-based 分量编号；
/// - 缩点后的分量编号不保证拓扑序（本实现优先保证输出确定、可复现）。
///
/// 复杂度：O(n + m)。
/// 异常：不抛异常（弧编号由 Digraph 保证合法）。
class TarjanSCC {
public:
    /// @param g 有向多重图，可含自环/重弧、可不连通。
    /// @return SCCResult；n = 0 时 componentCount = 0，components 为空。
    SCCResult solve(const Digraph& g) const;
};

}  // namespace graphlib
