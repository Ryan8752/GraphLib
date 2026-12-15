#pragma once

#include "graphlib/core/graph.hpp"
#include "graphlib/core/result_types.hpp"

namespace graphlib {

/// @brief 二分图判定（算法 3.1，DFS 二着色）。
///
/// 对每个连通块独立做二着色；遇到两端同色的边即判定非二分图。
///
/// 约定：
/// - 自环 (u,u) 会使两端同色，直接判非二分图。
/// - 重边不影响结果。
/// - 孤立点可任意染色；本实现把所有连通块起点染 0，因此孤立点为 0。
/// - 判定失败时 `color` 可能仍有 -1（未访问/未染色）的点。
///
/// 复杂度：O(n + m)。
class BipartiteChecker {
public:
    /// @param g 无向图，可含重边/自环、可不连通。
    /// @return BipartiteResult；isBipartite 为 false 时 color 只保证是部分染色。
    BipartiteResult solve(const Graph& g) const;
};

}  // namespace graphlib
