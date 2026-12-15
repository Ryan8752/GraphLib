#pragma once

#include "graphlib/core/distance_matrix.hpp"

namespace graphlib {

/// @brief EXTEND-SHORTEST-PATHS：min-plus 矩阵乘法。
///
/// 给定“至多 m−1 条边”的距离矩阵 `left` 与权矩阵 `right`，返回“至多 m 条边”的
/// 距离矩阵：`out[i][j] = min_k (left[i][k] + right[k][j])`。
///
/// 约定：
/// - 两个输入都必须是 n x n 方阵，且维数相同；
/// - 矩阵元素只能是 `INF`（不可达）或严格落在 `(-INF, INF)` 内的有限值；
/// - `INF` 表示不可达，不参与加法；两个有限值相加若不在 `(-INF, INF)` 内抛 `std::overflow_error`；
/// - 不修改输入；n = 0 返回空矩阵。
///
/// 复杂度：O(n³)。
class ExtendShortestPaths {
public:
    /// @param left 左矩阵（通常是 L^(m−1)）。
    /// @param right 右矩阵（通常是 W 或 L^(m)）。
    /// @return n x n 的 min-plus 乘积。
    /// @throws std::invalid_argument 矩阵不是方阵，或两个矩阵维数不同。
    /// @throws std::overflow_error 矩阵含越界有限值，或候选和越出 `(-INF, INF)`。
    static DistanceMatrix extend(const DistanceMatrix& left, const DistanceMatrix& right);

    /// @brief 与 `extend` 等价，便于与其它算法对象的 `solve` 调用风格统一。
    DistanceMatrix solve(const DistanceMatrix& left, const DistanceMatrix& right) const {
        return extend(left, right);
    }

    /// @brief `extend(left, right)` 的函数对象形式，便于作为策略调用。
    DistanceMatrix operator()(const DistanceMatrix& left, const DistanceMatrix& right) const {
        return extend(left, right);
    }
};

}  // namespace graphlib
