#pragma once

#include <vector>

#include "graphlib/core/graph.hpp"

namespace graphlib {

/// @brief 最小点支配集的贪心近似（算法 8.5）。
///
/// 每轮在当前图中取度最大的顶点（平局取编号最小者）加入支配集 D，
/// 然后删除该点及其全部邻居（闭邻域），直到当前图为空。
/// 结束时每个顶点要么在 D 中，要么与 D 中某点相邻，因此 D 是支配集；
/// 理论近似比为 O(ln n)，复杂度 O(n² + m)。
///
/// 约定：
/// - 自环不影响支配关系（闭邻域仍只包含该点本身）；只有自环的孤立点最终会被选入；
/// - 重边不会增加“邻居”的重复计数，度按底层简单图计算；
/// - 孤立点必须进入支配集（没有其他点能支配它）；
/// - 返回顶点编号升序、无重复；`n = 0` 返回空集；
/// - 边权忽略。
class DominatingSetApprox {
public:
    /// @brief 求最小点支配集的贪心近似。
    /// @param g 无向图，可含重边、自环、孤立点。
    /// @return 支配集顶点编号（升序）。
    std::vector<int> solve(const Graph& g) const;
};

}  // namespace graphlib
