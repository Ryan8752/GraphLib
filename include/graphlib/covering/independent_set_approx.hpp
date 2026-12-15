#pragma once

#include <vector>

#include "graphlib/core/graph.hpp"

namespace graphlib {

/// @brief 最大点独立集的贪心近似（算法 8.3）。
///
/// 每轮在当前图中取度最小的顶点（平局取编号最小者）加入独立集 I，
/// 然后删除该点及其全部邻居（闭邻域），直到当前图为空。
/// 理论近似比为 `Δ(G) + 1`，复杂度 O(n² + m)。
///
/// 约定：
/// - 自环使对应顶点不能进入独立集，算法开始时即删除这些顶点；
/// - 重边不会增加“邻居”的重复计数，度按底层简单图计算；
/// - 孤立点度为 0，会被优先选入（因此所有孤立点都会出现在结果中）；
/// - 返回顶点编号升序、无重复；`n = 0` 返回空集；
/// - 边权忽略。
class IndependentSetApprox {
public:
    /// @brief 求最大点独立集的贪心近似。
    /// @param g 无向图，可含重边、自环、孤立点。
    /// @return 独立集顶点编号（升序）。
    std::vector<int> solve(const Graph& g) const;
};

}  // namespace graphlib
