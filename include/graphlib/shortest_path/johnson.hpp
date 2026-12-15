#pragma once

#include "graphlib/shortest_path/all_pairs_solver.hpp"

namespace graphlib {

/// @brief JOHNSON。
///
/// 先加虚拟源点 s（到所有顶点权 0），用 Bellman–Ford 求势函数 h(v)；
/// 若检测到负环直接返回 `hasNegativeCycle = true`。否则把每条边/弧重赋权为
/// `w'(u,v) = w(u,v) + h(u) - h(v) >= 0`，再对每个源点跑 Dijkstra，
/// 最后用 `d(u,v) = d'(u,v) + h(v) - h(u)` 还原距离。
///
/// 约定：
/// - 支持 `Graph` 与 `Digraph`；无向图每条边按两个方向参与势函数与 Dijkstra；
/// - 允许重边、自环、不连通；
/// - 检测的是**任意位置**的负环（虚拟源点可达所有顶点），不只是某个源点可达的负环；
/// - `hasNegativeCycle = true` 时 `dist` 为 n x n、全部 `INF`，内容不保证最短距离；
/// - 无向图的负权边等价于长度 2 的负环，会被检测到；
/// - 重赋权或还原距离时发生有限值越界（不在 `(-INF, INF)` 内）抛 `std::overflow_error`。
///
/// 复杂度：O(n² log n + nm)（n 次 Dijkstra + 一次 Bellman–Ford）。
class JohnsonAPSP : public AllPairsSolver, public DirectedAllPairsSolver {
public:
    /// @brief 无向图上的 Johnson。
    APSPResult solve(const Graph& g) const override;

    /// @brief 有向图上的 Johnson。
    APSPResult solve(const Digraph& g) const override;
};

}  // namespace graphlib
