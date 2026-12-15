#pragma once

#include "graphlib/core/graph.hpp"
#include "graphlib/core/result_types.hpp"

namespace graphlib {

/// @brief 欧拉迹存在性判定（算法 3.2 / 3.3 的公共前提）。
///
/// 判定准则（推论 3.1）：
/// - 所有含边顶点属于同一连通块（含边连通块个数 <= 1）；
/// - 奇度顶点数为 0（欧拉回路）或 2（欧拉迹）。
///
/// 约定：
/// - 输入为无向多重图，允许重边与自环；自环对度数贡献 2、在迹中恰好走一次；
/// - 边权被忽略；孤立点不影响判定；
/// - 无边图视为存在空欧拉迹（`hasEulerTrail = isCircuit = true`）。
///
/// 复杂度：O(n + m)。
/// 异常：不抛异常（顶点/边编号由 Graph 保证合法）。
EulerTrailAnalysis analyzeEulerTrail(const Graph& g);

/// @brief 欧拉迹/欧拉回路求解器抽象接口（算法 3.2 Fleury、3.3 Hierholzer）。
///
/// 约定：
/// - 无状态：`solve` 不修改求解器，可反复用于不同图；
/// - 输入可为多重图（重边、自环），边权忽略；
/// - 图不含欧拉迹时返回 `EulerResult::exists == false`，不抛异常；
/// - 成功时 `edgeIds` 长度 = m、`vertices` 长度 = m + 1，每条边恰好出现一次；
/// - m = 0 时返回空的 `edgeIds`，n > 0 时 `vertices = {0}`、n = 0 时为空。
class EulerTrailSolver {
public:
    virtual ~EulerTrailSolver() = default;

    /// @brief 求一条欧拉迹/欧拉回路。
    /// @param g 无向图，可含重边/自环、可不连通。
    /// @return EulerResult；无解时 exists=false 且两个序列为空。
    virtual EulerResult solve(const Graph& g) const = 0;
};

}  // namespace graphlib
