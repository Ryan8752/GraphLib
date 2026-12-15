#pragma once

#include "graphlib/core/digraph.hpp"
#include "graphlib/core/graph.hpp"
#include "graphlib/core/result_types.hpp"

namespace graphlib {

/// @brief 无向图单源最短路求解器抽象接口。
///
/// 约定：
/// - 无状态：`solve` 不修改求解器，可反复用于不同图；
/// - 输入 `Graph` 为无向多重图，允许重边、自环；
/// - 返回 `ShortestPathResult`：不可达点 `dist = INF`、`parentEdge = -1`；
/// - 有限距离必须严格落在 `(-INF, INF)`；松弛和越界抛 `std::overflow_error`；
/// - `parentEdge` 是原图边编号（无向边按起点到终点方向使用）；
/// - 具体算法在入口检查权值/环等前提，违反时抛 `std::invalid_argument`。
class ShortestPathSolver {
public:
    virtual ~ShortestPathSolver() = default;

    /// @param g 无向图，可含重边、自环、可不连通。
    /// @param source 起点，0-based。
    /// @return 单源最短路结果。
    /// @throws std::out_of_range source 越界；具体算法还可能抛 `std::invalid_argument`。
    /// @throws std::overflow_error 有限松弛和越界（不在 (-INF, INF) 内）。
    virtual ShortestPathResult solve(const Graph& g, int source) const = 0;
};

/// @brief 有向图单源最短路求解器抽象接口。
///
/// 与 `ShortestPathSolver` 分开是因为 `Graph`/`Digraph` 是两种独立的图类型；
/// Dijkstra/Bellman–Ford 同时实现两个接口，DAG-SP 只实现有向版本。
class DirectedShortestPathSolver {
public:
    virtual ~DirectedShortestPathSolver() = default;

    /// @param g 有向图，可含重弧、自环、可不连通。
    /// @param source 起点，0-based。
    /// @return 单源最短路结果；`parentEdge` 是原图弧编号。
    /// @throws std::out_of_range source 越界；具体算法还可能抛 `std::invalid_argument`。
    /// @throws std::overflow_error 有限松弛和越界（不在 (-INF, INF) 内）。
    virtual ShortestPathResult solve(const Digraph& g, int source) const = 0;
};

}  // namespace graphlib
