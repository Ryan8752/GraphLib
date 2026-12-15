#pragma once

#include <vector>

#include "graphlib/core/graph.hpp"

namespace graphlib {

/// @brief 由最大匹配构造最小边覆盖（算法 8.1）。
///
/// 对无孤立点的无向图，先求最大匹配 M（一般图用 `BlossomMatcher`），
/// 再把 M 中每条边加入覆盖；对每个未被 M 覆盖的顶点任选一条尚未使用的关联边
/// 加入。由 Gallai 定理 `|C| = n - ν(G)` 可知结果最小。
///
/// 约定：
/// - 图必须无孤立点：存在 `degree(v) == 0` 的顶点时抛 `std::invalid_argument`；
/// - 自环可以覆盖其端点（不参与匹配，但可作为补充边）；重边按边编号处理；
/// - n = 0 返回空集；
/// - 返回的边编号升序，且不重复。
class MinimumEdgeCover {
public:
    /// @param g 无向图，可含重边/自环，可不连通，但不能有孤立点。
    /// @return 最小边覆盖的边编号集合（升序）。
    /// @throws std::invalid_argument 存在孤立点。
    std::vector<int> solve(const Graph& g) const;
};

}  // namespace graphlib
