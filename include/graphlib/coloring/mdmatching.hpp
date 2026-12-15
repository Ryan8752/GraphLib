#pragma once

#include <vector>

#include "graphlib/core/graph.hpp"
#include "graphlib/matching/matching_solver.hpp"

namespace graphlib {

/// @brief 使最大度降为 Δ−1 的匹配（算法 9.2，DCEC 的奇数 Δ 子过程）。
///
/// 对二分图 G = (X ∪ Y, E)，令 X'、Y' 分别为 X、Y 中度数小于 Δ(G) 的顶点；
/// 在 G−X'、G−Y' 上分别求最大匹配 M1、M2，取 M = M1 ∩ M2、M' = M1 △ M2；
/// 再在 G[M'] 的每个连通分支（极长路/圈）上按交错位置取边加入 M。
/// 实现会比较每条分支上奇、偶两种交错取法，选择覆盖更多 Δ 度点的方案（等价重构，非逐行照抄伪代码）。
/// 结果 M 是一个匹配，且删除 M 后每个顶点的度数不超过 Δ(G)−1。
///
/// 约定：
/// - 非二分图抛 `std::invalid_argument`；自环会使图非二分，因而也抛异常。
/// - 重边按边编号区分；边权忽略。
/// - `Δ = 0` 返回空匹配；`Δ = 1` 时返回全部边（此时各边互不共享端点）。
/// - 返回的 `edgeIds` 升序，`match[v]` 为配对点，未匹配为 -1。
class MDMatching : public MatchingSolver {
public:
    /// @brief 自动二着色后求 MDMatching。
    /// @throws std::invalid_argument 图不是二分图。
    MatchingResult solve(const Graph& g) const override;

    /// @brief 在显式左右部划分上求 MDMatching。
    /// @throws std::invalid_argument 划分越界/重复/相交，或有边不跨左右部。
    MatchingResult solve(const Graph& g, const std::vector<int>& left,
                         const std::vector<int>& right) const;
};

}  // namespace graphlib
