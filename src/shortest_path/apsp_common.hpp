#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "graphlib/core/digraph.hpp"
#include "graphlib/core/distance_matrix.hpp"
#include "graphlib/core/graph.hpp"
#include "graphlib/core/result_types.hpp"
#include "shortest_path_common.hpp"

namespace graphlib {
namespace detail {

/// @brief 无向图的初始权矩阵 W：对角线 0，每条无向边在两个方向取最小权。
inline DistanceMatrix makeUndirectedWeightMatrix(const Graph& g) {
    const int n = g.vertexCount();
    DistanceMatrix matrix = makeDistanceMatrix(n, INF);
    for (int i = 0; i < n; ++i) {
        matrix[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)] = 0;
    }
    for (const Edge& edge : g.edges()) {
        if (edge.w <= -INF || edge.w >= INF) {
            throw std::overflow_error("graphlib: edge weight is outside (-INF, INF)");
        }
        const std::size_t u = static_cast<std::size_t>(edge.u);
        const std::size_t v = static_cast<std::size_t>(edge.v);
        if (edge.w < matrix[u][v]) {
            matrix[u][v] = edge.w;
        }
        if (edge.w < matrix[v][u]) {
            matrix[v][u] = edge.w;
        }
    }
    return matrix;
}

/// @brief 有向图的初始权矩阵 W：对角线 0，每条弧按弧尾到弧头取最小权。
inline DistanceMatrix makeDirectedWeightMatrix(const Digraph& g) {
    const int n = g.vertexCount();
    DistanceMatrix matrix = makeDistanceMatrix(n, INF);
    for (int i = 0; i < n; ++i) {
        matrix[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)] = 0;
    }
    for (const Arc& arc : g.arcs()) {
        if (arc.w <= -INF || arc.w >= INF) {
            throw std::overflow_error("graphlib: arc weight is outside (-INF, INF)");
        }
        Weight& cell = matrix[static_cast<std::size_t>(arc.from)][static_cast<std::size_t>(arc.to)];
        if (arc.w < cell) {
            cell = arc.w;
        }
    }
    return matrix;
}

/// @brief 检查矩阵是方阵；空矩阵视为 0 x 0 方阵。有限元素必须严格落在 (-INF, INF)。
inline void validateSquareMatrix(const DistanceMatrix& matrix, const char* name) {
    const std::size_t n = matrix.size();
    for (const std::vector<Weight>& row : matrix) {
        if (row.size() != n) {
            throw std::invalid_argument(std::string(name) + ": matrix must be square");
        }
        for (Weight value : row) {
            if (value != INF && (value <= -INF || value >= INF)) {
                throw std::overflow_error(std::string(name) +
                                          ": matrix entry is outside (-INF, INF)");
            }
        }
    }
}

/// @brief min-plus 矩阵乘法；调用方保证两个矩阵是同阶方阵。
inline DistanceMatrix extendDistanceMatrices(const DistanceMatrix& left, const DistanceMatrix& right) {
    const std::size_t n = left.size();
    DistanceMatrix result = makeDistanceMatrix(static_cast<int>(n), INF);
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t k = 0; k < n; ++k) {
            const Weight leftValue = left[i][k];
            if (leftValue == INF) {
                continue;
            }
            for (std::size_t j = 0; j < n; ++j) {
                const Weight rightValue = right[k][j];
                if (rightValue == INF) {
                    continue;
                }
                Weight candidate = 0;
                if (!tryAddWeight(leftValue, rightValue, candidate)) {
                    continue;
                }
                if (candidate < result[i][j]) {
                    result[i][j] = candidate;
                }
            }
        }
    }
    return result;
}

/// @brief 距离矩阵对角线是否存在负值（Floyd 负环判定）。
inline bool hasNegativeDiagonal(const DistanceMatrix& matrix) {
    for (std::size_t i = 0; i < matrix.size(); ++i) {
        if (matrix[i][i] < 0) {
            return true;
        }
    }
    return false;
}

/// @brief 原地 Floyd–Warshall；返回矩阵与负环标志。
inline APSPResult floydWarshallFromWeightMatrix(DistanceMatrix dist) {
    const std::size_t n = dist.size();
    for (std::size_t k = 0; k < n; ++k) {
        for (std::size_t i = 0; i < n; ++i) {
            const Weight ik = dist[i][k];
            if (ik == INF) {
                continue;
            }
            for (std::size_t j = 0; j < n; ++j) {
                const Weight kj = dist[k][j];
                if (kj == INF) {
                    continue;
                }
                Weight candidate = 0;
                if (!tryAddWeight(ik, kj, candidate)) {
                    continue;
                }
                if (candidate < dist[i][j]) {
                    dist[i][j] = candidate;
                }
            }
        }
    }

    APSPResult result;
    result.dist = std::move(dist);
    result.hasNegativeCycle = hasNegativeDiagonal(result.dist);
    return result;
}

}  // namespace detail
}  // namespace graphlib
