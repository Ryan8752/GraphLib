#pragma once

#include "graphlib/core/graph.hpp"
#include "graphlib/core/result_types.hpp"

namespace graphlib {

/// @brief 最小生成树/最小生成森林算法抽象接口（算法 23 / 6.2 / 6.3）。
///
/// 约定：
/// - 输入为无向多重图 `Graph`；允许重边、自环与负权边；
/// - 自环不进入生成树/森林（自环不能连接两个不同连通块）；
/// - 图不连通时返回最小生成森林（每个连通块一棵生成树），`connected = false`；
/// - `n == 0` 时返回空边集、总权 0、`connected = true`（空图按平凡连通处理）；
/// - 连通时 `edgeIds.size() == n - 1`；不连通时 `edgeIds.size() == n - componentCount`；
/// - `edgeIds` 按算法选边顺序排列，不要求升序；`totalWeight` 为选中边权之和；
/// - 平局（相同权值）时各实现的选边可能不同，但总权值相同；实现内部使用边编号做确定性平局。
///
/// 复杂度由具体实现决定：Prim 为 O(m log n)，Kruskal 为 O(m log m)，
/// GenericMST 取决于 `selectSafeEdge` 策略。
class MSTAlgorithm {
public:
    virtual ~MSTAlgorithm() = default;

    /// @brief 求最小生成树/森林。
    /// @param g 无向多重图，可含重边、自环、负权边、可不连通。
    /// @return MSTResult；不连通时 `connected = false`，结果为最小生成森林。
    /// @throws std::overflow_error 选中边权之和超出 `Weight` 可表示范围。
    virtual MSTResult solve(const Graph& g) const = 0;
};

}  // namespace graphlib
