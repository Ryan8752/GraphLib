#pragma once

#include "graphlib/core/graph.hpp"
#include "graphlib/core/result_types.hpp"

namespace graphlib {

/// @brief 边染色算法抽象接口（算法 9.1 DCEC 与 9.4 Mishra–Gries 共用）。
///
/// 实现类接收无向图，返回每条边的颜色；颜色编号从 1 开始连续编号。
class EdgeColoringSolver {
public:
    virtual ~EdgeColoringSolver() = default;

    /// @param g 无向图；具体算法可对二分性/简单性提出额外前提，并在不满足时抛
    ///          `std::invalid_argument`。
    /// @return 边染色结果；`color[e]` 为边 e 的颜色，1..colorCount。
    virtual EdgeColoringResult solve(const Graph& g) const = 0;
};

}  // namespace graphlib
