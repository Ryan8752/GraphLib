#pragma once

#include "graphlib/shortest_path/all_pairs_solver.hpp"

namespace graphlib {

/// @brief FASTER-ALL-PAIRS-SHORTEST-PATHS。
///
/// 用倍增把“至多 m 条边”扩展为“至多 2m 条边”，只需 ceil(log2(n−1)) 次
/// EXTEND 就能覆盖所有可能的最短路（无负环时至多 n−1 条边）。
///
/// 约定：
/// - 支持 `Graph` 与 `Digraph`；无向图每条边按两个方向初始化；
/// - 允许重边、自环、不连通；不可达为 `INF`；
/// - 前置条件是**无负环**；本实现不检测负环，`hasNegativeCycle` 保持 false。
///   若输入含负环，距离矩阵内容无定义。需要负环检测请用 `FloydWarshall` 或 `JohnsonAPSP`；
/// - 有限松弛和越界（不在 `(-INF, INF)` 内）抛 `std::overflow_error`。
///
/// 复杂度：O(n³ log n)。
class FasterAPSP : public AllPairsSolver, public DirectedAllPairsSolver {
public:
    /// @brief 无向图上的 FASTER-APSP。
    APSPResult solve(const Graph& g) const override;

    /// @brief 有向图上的 FASTER-APSP。
    APSPResult solve(const Digraph& g) const override;
};

}  // namespace graphlib
