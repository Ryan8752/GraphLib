#pragma once

#include "graphlib/shortest_path/shortest_path_solver.hpp"

namespace graphlib {

/// @brief Bellman–Ford 单源最短路（可负权、判负环）。
///
/// 对所有边做 n−1 轮松弛；若第 n 轮仍能松弛，说明存在从源点可达的负权圈。
///
/// 约定：
/// - 无向图 `Graph`：每条无向边按两个方向松弛，`parentEdge` 为原边编号。
///   注意无向负权边会形成长度为 2 的负圈，因此会被判为负环；
/// - 有向图 `Digraph`：只沿弧尾到弧头方向松弛，`parentEdge` 为原弧编号；
/// - 允许重边、自环、不连通；不可达点 `dist = INF`、`parentEdge = -1`；
/// - 负环只报告**从源点可达**的负环；`hasNegativeCycle = true` 时
///   `dist/parentEdge` 是第 n−1 轮后的中间状态，不保证是最短路树；
///   当前只提供布尔标记，不重建负环顶点序列；
/// - 不抛负权异常（与 Dijkstra 不同）；
/// - 有限松弛和越界（不在 `(-INF, INF)` 内）抛 `std::overflow_error`，负环使距离越界时同样如此；
///
/// 复杂度：O(nm)。
class BellmanFord : public ShortestPathSolver, public DirectedShortestPathSolver {
public:
    /// @brief 无向图上的 Bellman–Ford。
    /// @throws std::out_of_range source 越界。
    ShortestPathResult solve(const Graph& g, int source) const override;

    /// @brief 有向图上的 Bellman–Ford。
    /// @throws std::out_of_range source 越界。
    ShortestPathResult solve(const Digraph& g, int source) const override;
};

}  // namespace graphlib
