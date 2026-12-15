#pragma once

#include "graphlib/shortest_path/all_pairs_solver.hpp"

namespace graphlib {

/// @brief FLOYD-WARSHALL。
///
/// 按中间顶点集合逐步松弛，原地更新 n x n 距离矩阵；支持负权，
/// 算法结束后检查对角线是否出现负值来检测负环。
///
/// 约定：
/// - 支持 `Graph` 与 `Digraph`；无向图每条边按两个方向初始化；
/// - 允许重边、自环、不连通；不可达为 `INF`；
/// - `hasNegativeCycle = true` 时 `dist` 是 Floyd 迭代后的矩阵，**不保证**最短距离；
///   调用方应先检查该标志；
/// - 若输入无负环，`dist[i][j]` 是 i 到 j 的最短距离；
/// - 有限松弛和越界（不在 `(-INF, INF)` 内）抛 `std::overflow_error`。
///
/// 复杂度：O(n³)，空间 O(n²)。
class FloydWarshall : public AllPairsSolver, public DirectedAllPairsSolver {
public:
    /// @brief 无向图上的 Floyd–Warshall。
    APSPResult solve(const Graph& g) const override;

    /// @brief 有向图上的 Floyd–Warshall。
    APSPResult solve(const Digraph& g) const override;
};

}  // namespace graphlib
