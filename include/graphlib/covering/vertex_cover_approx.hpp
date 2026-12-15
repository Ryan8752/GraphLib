#pragma once

#include <vector>

#include "graphlib/core/graph.hpp"

namespace graphlib {

/// @brief 最小点覆盖的 2-近似（算法 8.4）。
///
/// 先调用 `MaximalMatching` 求一个极大匹配 M（算法 8.2），
/// 把 M 中每条边的两个端点都放入覆盖集 C。极大性保证每条非自环边至少有一个端点
/// 被 M 饱和（或本身在 M 中），因此 C 是点覆盖；又因为 M 中每条边至少需要 C* 中
/// 一个不同顶点覆盖，`|C| = 2|M| <= 2|C*|`。
///
/// 约定：
/// - 自环不能进入匹配，但其端点必须放入 C（自环边只能由该点覆盖）；
/// - 重边/自环均可出现；重边不会改变点覆盖问题，匹配按边编号扫描；
/// - 孤立点不进入 C（没有边需要覆盖）；
/// - 返回顶点编号升序、无重复；`n = 0` 返回空集；
/// - 边权忽略；复杂度 O(n + m)。
class VertexCoverApprox {
public:
    /// @brief 求点覆盖的 2-近似。
    /// @param g 无向图，可含重边、自环、孤立点。
    /// @return 覆盖顶点编号（升序）。
    std::vector<int> solve(const Graph& g) const;
};

}  // namespace graphlib
