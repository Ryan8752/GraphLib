#pragma once

#include <vector>

#include "graphlib/mst/mst_solver.hpp"

namespace graphlib {

/// @brief GENERIC-MST 模板方法框架（算法 23）。
///
/// `solve` 定义“初始化空森林 A → 反复选一条对 A 安全的边 → 加入 A”的骨架；
/// 选边步骤由虚函数 `selectSafeEdge` 完成。默认实现按割性质工作：
/// 取当前森林中含最小编号顶点的、仍有出边的连通块，选择横跨该割的最轻边
/// （权值相同取边编号较小者）。子类可以覆盖 `selectSafeEdge` 换用其它策略。
///
/// 约定：
/// - 输入/输出语义与 `MSTAlgorithm` 相同；
/// - 允许重边、自环、负权、不连通图；
/// - 默认策略复杂度 O(n(n+m))（每次选边重建 DSU 并扫描顶点和边，O(n+m)；至多 n−1 轮），用于演示割性质；
/// - 子类策略必须返回连接当前森林两个不同连通块的边，并对 A 安全（通常由割性质保证）；
///   `solve` 只校验该边不是自环、不会在 A 上成环，安全性本身由策略负责；违反时抛 `std::logic_error`；
/// - 选中边权之和超出 `Weight` 范围时抛 `std::overflow_error`。
class GenericMST : public MSTAlgorithm {
public:
    MSTResult solve(const Graph& g) const final;

protected:
    /// @brief 选择一条对当前森林 A 安全的边（策略钩子）。
    /// @param g 原图。
    /// @param selectedEdgeIds 当前已选边，保证构成森林；顺序为加入顺序。
    /// @return 安全边编号；不存在安全边时返回 -1。
    ///
    /// 默认实现：选择当前森林中含最小编号顶点的、存在出边的连通块，
    /// 再取横跨该割的最轻边。该边由割性质保证安全。
    virtual int selectSafeEdge(const Graph& g, const std::vector<int>& selectedEdgeIds) const;
};

}  // namespace graphlib
