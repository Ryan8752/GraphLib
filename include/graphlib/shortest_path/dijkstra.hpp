#pragma once

#include "graphlib/shortest_path/shortest_path_solver.hpp"

namespace graphlib {

/// @brief Dijkstra 单源最短路（算法 6.1）。
///
/// 用最小堆按当前距离从小到大取出顶点并定稿；只适用于边权非负的图。
///
/// 约定：
/// - 无向图 `Graph`：每条无向边按两个方向松弛，`parentEdge` 为原边编号；
/// - 有向图 `Digraph`：只沿弧尾到弧头方向松弛，`parentEdge` 为原弧编号；
/// - 允许重边、自环、不连通；自环不会改善距离；
/// - 不可达点 `dist = INF`、`parentEdge = -1`；
/// - 有限松弛和越界（不在 `(-INF, INF)` 内）抛 `std::overflow_error`；
/// - 入口扫描全部边/弧，发现任一负权立即抛 `std::invalid_argument`（即使不可达）。
///
/// 复杂度：O((n + m) log n)。
class Dijkstra : public ShortestPathSolver, public DirectedShortestPathSolver {
public:
    /// @brief 无向图上的 Dijkstra。
    /// @throws std::out_of_range source 越界。
    /// @throws std::invalid_argument 存在负权边。
    ShortestPathResult solve(const Graph& g, int source) const override;

    /// @brief 有向图上的 Dijkstra。
    /// @throws std::out_of_range source 越界。
    /// @throws std::invalid_argument 存在负权弧。
    ShortestPathResult solve(const Digraph& g, int source) const override;
};

}  // namespace graphlib
