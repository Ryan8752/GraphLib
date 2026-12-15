#pragma once

#include "graphlib/mst/mst_solver.hpp"

namespace graphlib {

/// @brief Kruskal 最小生成树（算法 6.3，排序 + 并查集加边法）。
///
/// 将所有边按 `(权值, 边编号)` 升序排序，依次考察；若两端点属于不同集合则加入。
/// 图不连通时自然得到每个连通块的一棵生成树，即最小生成森林。
///
/// 约定：
/// - 允许重边、自环、负权边；自环不会进入结果；
/// - 平局按边编号升序处理，结果确定；
/// - `n == 0` 时返回空结果，`connected = true`；
/// - 不连通时 `connected = false`，`edgeIds.size() == n - componentCount`；
/// - 选中边权之和超出 `Weight` 范围时抛 `std::overflow_error`。
///
/// 复杂度：O(m log m)（排序为主，DSU 近似 O(α(n))）。
class KruskalMST : public MSTAlgorithm {
public:
    MSTResult solve(const Graph& g) const override;
};

}  // namespace graphlib
