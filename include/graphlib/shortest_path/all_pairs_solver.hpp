#pragma once

#include "graphlib/core/digraph.hpp"
#include "graphlib/core/graph.hpp"
#include "graphlib/core/result_types.hpp"

namespace graphlib {

/// @brief 无向图全源最短路求解器抽象接口。
///
/// 约定：
/// - 无状态：`solve` 不修改求解器，可反复用于不同图；
/// - 输入 `Graph` 为无向多重图；不可达点对的距离为 `INF`；
/// - 返回 `APSPResult`，负环检测结果放在 `hasNegativeCycle`；
/// - 有限距离必须严格落在 `(-INF, INF)`；松弛和越界抛 `std::overflow_error`；
/// - 是否支持负权、是否检测负环由具体算法文档说明。
class AllPairsSolver {
public:
    virtual ~AllPairsSolver() = default;

    /// @param g 无向图，可含重边、自环、可不连通。
    /// @return n x n 距离矩阵；`dist[i][j]` 为 i 到 j 的最短距离。
    virtual APSPResult solve(const Graph& g) const = 0;
};

/// @brief 有向图全源最短路求解器抽象接口。
///
/// 与 `AllPairsSolver` 分开是为了让 `Graph` / `Digraph` 保持类型安全；
/// 需要同时支持两种图的算法会同时实现两个接口。
class DirectedAllPairsSolver {
public:
    virtual ~DirectedAllPairsSolver() = default;

    /// @param g 有向图，可含重弧、自环、可不连通。
    /// @return n x n 距离矩阵；`dist[i][j]` 为 i 到 j 的最短距离。
    virtual APSPResult solve(const Digraph& g) const = 0;
};

}  // namespace graphlib
