#pragma once

#include <vector>

#include "graphlib/matching/matching_solver.hpp"

namespace graphlib {

/// @brief 匈牙利算法求二分图最大匹配（算法 5.1，增广路搜索 5.2 DFSAP）。
///
/// 对每个未饱和左部点用显式栈迭代寻找一条增广路（5.2 DFSAP 的内部过程实现），找到后沿路翻转匹配；
/// 当所有左部点都尝试过且找不到增广路时，由贝尔热定理知当前匹配最大。
///
/// 两种调用方式：
/// - `solve(g)`：用 `BipartiteChecker` 对每个连通块二着色，颜色 0 为左部、
///   颜色 1 为右部；非二分图抛 `std::invalid_argument`。
/// - `solve(g, left, right)`：显式指定左右部点集。要求两个集合不相交、
///   编号合法，且**每条边的两个端点分属左右部**；未出现在集合中的点按孤立点
///   处理（不参与匹配）。
///
/// 约定：
/// - 支持重边；自环会使二分性/交叉边检查失败，抛 `std::invalid_argument`；
/// - `match` 长度为 n，未匹配为 -1；`edgeIds` 按左部点给定顺序排列；
/// - 复杂度 O(n(n+m))，n 为参与匹配的顶点数。
class HungarianMatcher : public MatchingSolver {
public:
    /// @brief 自动二着色后求最大匹配。
    /// @throws std::invalid_argument 图不是二分图。
    MatchingResult solve(const Graph& g) const override;

    /// @brief 在显式左右部划分上求最大匹配。
    /// @param left 左部顶点编号（0-based，可任意顺序）。
    /// @param right 右部顶点编号（0-based，可任意顺序）。
    /// @throws std::invalid_argument 集合越界/重复/相交，或有边不跨左右部。
    MatchingResult solve(const Graph& g, const std::vector<int>& left,
                         const std::vector<int>& right) const;
};

}  // namespace graphlib
