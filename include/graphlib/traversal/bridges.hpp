#pragma once

#include "graphlib/core/graph.hpp"
#include "graphlib/core/result_types.hpp"

namespace graphlib {

/// @brief 求桥（割边），基于算法 2.2 的 low 判定：low[v] > dfn[u]。
///
/// 约定：
/// - 对不连通图逐连通块处理。
/// - 按边编号跳过 DFS 树边的反向边；重边会形成后向边，因此不会误判为桥。
/// - 自环不可能是桥。
///
/// 复杂度：O(n + m)。
class Bridges {
public:
    /// @param g 无向图，可含重边/自环、可不连通。
    /// @return BridgesResult；edgeIds 升序，isBridge 长度为 edgeCount()。
    BridgesResult solve(const Graph& g) const;
};

}  // namespace graphlib
