#pragma once

#include <vector>

#include "graphlib/matching/matching_solver.hpp"

namespace graphlib {

/// @brief Hopcroft–Karp 二分图最大匹配（算法 5.3，HKInit 5.4 / HKBFS 5.5）。
///
/// 每一轮先用 BFS 从所有未饱和左部点出发，在“非匹配边 左→右、匹配边 右→左”
/// 的交替图上分层，得到最短增广路长度；其中初始化与分层分别对应内部过程
/// `HKInit`（5.4）与 `HKBFS`（5.5）；再用迭代 DFS 只沿层号 +1 的方向一次性
/// 找出若干条顶点不相交的最短增广路并翻转。增广路长度每轮严格增加，轮数为
/// O(√n)，总复杂度 O(√n·(n+m))。
///
/// 调用方式与 `HungarianMatcher` 相同：`solve(g)` 自动二着色；
/// `solve(g, left, right)` 使用显式左右部划分（每条边必须跨左右部）。
/// 支持重边；自环会导致二分性/划分检查失败。`match` 与 `edgeIds` 的约定
/// 同 `MatchingResult`，`edgeIds` 按左部点给定顺序排列。
class HopcroftKarpMatcher : public MatchingSolver {
public:
    /// @brief 自动二着色后求最大匹配。
    /// @throws std::invalid_argument 图不是二分图。
    MatchingResult solve(const Graph& g) const override;

    /// @brief 在显式左右部划分上求最大匹配。
    /// @throws std::invalid_argument 集合越界/重复/相交，或有边不跨左右部。
    MatchingResult solve(const Graph& g, const std::vector<int>& left,
                         const std::vector<int>& right) const;
};

}  // namespace graphlib
