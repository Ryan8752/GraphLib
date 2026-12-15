#pragma once

#include "graphlib/shortest_path/shortest_path_solver.hpp"

namespace graphlib {

/// @brief DAG 单源最短路（DAG-SHORTEST-PATHS）。
///
/// 先用 Kahn 拓扑排序，再按拓扑序对每个顶点松弛其出弧；每条弧只处理一次，
/// 因此可处理负权（DAG 不存在负环）。
///
/// 约定：
/// - 只接受有向图 `Digraph`；无向图不是 DAG，故不提供 `Graph` 重载；
/// - 允许重弧、孤立点、不连通；自环会形成有向环；
/// - 有环时抛 `std::invalid_argument`，不返回部分结果；
/// - 不可达点 `dist = INF`、`parentEdge = -1`；
/// - 有限松弛和越界（不在 `(-INF, INF)` 内）抛 `std::overflow_error`。
///
/// 复杂度：O(n + m)。
class DagShortestPath : public DirectedShortestPathSolver {
public:
    /// @brief DAG 上的单源最短路。
    /// @throws std::out_of_range source 越界。
    /// @throws std::invalid_argument 图含有向环。
    ShortestPathResult solve(const Digraph& g, int source) const override;
};

}  // namespace graphlib
