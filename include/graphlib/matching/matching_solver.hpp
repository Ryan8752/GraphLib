#pragma once

#include "graphlib/core/graph.hpp"
#include "graphlib/core/result_types.hpp"

namespace graphlib {

/// @brief 匹配算法抽象接口（算法 5.1 / 5.3 / 花算法共用）。
///
/// 实现类接收无向图并返回 `MatchingResult`；二分图专用实现会在入口检查
/// 二分性/左右部划分，一般图实现接受任意无向图。
class MatchingSolver {
public:
    virtual ~MatchingSolver() = default;

    /// @param g 无向图，可含重边、自环、可不连通；具体算法可对二分性/自环
    ///          提出额外前提，并在不满足时抛 `std::invalid_argument`。
    /// @return 匹配结果；`match[v]` 为配对点，未匹配为 -1。
    virtual MatchingResult solve(const Graph& g) const = 0;
};

}  // namespace graphlib
