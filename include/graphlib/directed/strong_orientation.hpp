#pragma once

#include "graphlib/core/digraph.hpp"
#include "graphlib/core/graph.hpp"

namespace graphlib {

/// @brief 强连通定向（算法 7.1，罗宾斯定理的构造性证明）。
///
/// 输入必须是**连通且无桥**的无向图；输出同顶点数的有向图：
/// - DFS 树边由父指向子；
/// - 非树边（无向 DFS 中即后向边）由后代指向祖先；
/// - 自环保留为 u -> u；
/// - 输出弧按输入边编号排列：弧 i 对应边 i（方向可能翻转），权重不变。
///
/// 复杂度：O(n + m)（连通性检查 + 桥检查 + 一次迭代 DFS）。
///
/// 异常：
/// - 图不连通（n > 1 时存在孤立点或分离的连通块）抛 `std::invalid_argument`；
/// - 图存在桥抛 `std::invalid_argument`（此时强连通定向不存在）；
/// - n = 0 返回空有向图；n = 1 视为平凡强连通（无向边不存在，自环保留）。
class StrongOrientation {
public:
    /// @param g 无向图，可含重边/自环。
    /// @return 强连通定向后的有向图，顶点数与原图相同。
    /// @throws std::invalid_argument 图不连通或存在桥。
    Digraph solve(const Graph& g) const;
};

}  // namespace graphlib
