#pragma once

#include <ostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "graphlib/core/types.hpp"

namespace graphlib {

/// @brief 全源最短路距离矩阵：dist[i][j]，不可达用 INF。
using DistanceMatrix = std::vector<std::vector<Weight>>;

/// @brief 构造 n x n、初值全为 fill 的距离矩阵。
/// @throws std::invalid_argument n < 0。
inline DistanceMatrix makeDistanceMatrix(int n, Weight fill = INF) {
    if (n < 0) {
        throw std::invalid_argument("makeDistanceMatrix: size must be non-negative");
    }
    return DistanceMatrix(static_cast<std::size_t>(n), std::vector<Weight>(static_cast<std::size_t>(n), fill));
}

/// @brief 距离是否为有限值（小于 INF）。
inline bool isFiniteDistance(Weight w) noexcept { return w < INF; }

/// @brief 距离转字符串；INF 输出 "INF"，其余按十进制输出。
inline std::string formatDistance(Weight w) { return isFiniteDistance(w) ? std::to_string(w) : std::string("INF"); }

/// @brief 逐行打印距离矩阵，INF 显示为 "INF"，元素间用空格分隔。
inline void printDistanceMatrix(std::ostream& os, const DistanceMatrix& matrix) {
    for (const std::vector<Weight>& row : matrix) {
        for (std::size_t j = 0; j < row.size(); ++j) {
            if (j != 0) {
                os << ' ';
            }
            os << formatDistance(row[j]);
        }
        os << '\n';
    }
}

}  // namespace graphlib
