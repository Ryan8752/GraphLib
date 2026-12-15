#pragma once

#include "graphlib/core/digraph.hpp"
#include "graphlib/core/graph.hpp"
#include "graphlib/core/result_types.hpp"

namespace graphlib {

/// @brief TRANSITIVE-CLOSURE。
///
/// 用布尔 Floyd–Warshall 求可达性矩阵；与全源最短路的区别只是把
/// `min/+` 换成 `∨/∧`，忽略边权。
///
/// 约定：
/// - `reachable[i][i] = 1`（长度为 0 的路径）；
/// - 无向图 `Graph` 的每条边按两个方向置为可达；
/// - 有向图 `Digraph` 只沿弧尾到弧头方向置为可达；
/// - 允许重边、自环、不连通；n = 0 返回空矩阵。
///
/// 复杂度：O(n³)，空间 O(n²)。
class TransitiveClosure {
public:
    /// @brief 无向图的可达性矩阵。
    TransitiveClosureResult solve(const Graph& g) const;

    /// @brief 有向图的可达性矩阵。
    TransitiveClosureResult solve(const Digraph& g) const;
};

}  // namespace graphlib
