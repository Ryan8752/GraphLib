#pragma once

#include "graphlib/matching/matching_solver.hpp"

namespace graphlib {

/// @brief Edmonds 带花树算法求一般图最大匹配（花算法）。
///
/// 采用 P1013 的经典 BFS 带花树实现，核心过程：
/// - `lca(a,b)`：沿交替树父指针找最近公共花托；
/// - `markPath(v,b,child)`：把一条到花托的路径标记进花，并重接父指针；
/// - `findPath(root)`：从自由点 root 做 BFS，遇到奇圈就收缩，遇到未匹配点
///   即找到增广路。
///
/// 约定：
/// - 支持任意无向图（可不连通），允许重边；自环不会被选入匹配（匹配边要求
///   两个不同端点），但其余边照常处理；
/// - `match[v]` 为配对点，未匹配为 -1；`edgeIds` 每个匹配对选一条实际边，
///   按配对中较小端点升序排列；
/// - 复杂度 O(n³)（P1013 模板；n 为顶点数）。
class BlossomMatcher : public MatchingSolver {
public:
    MatchingResult solve(const Graph& g) const override;
};

}  // namespace graphlib
