#pragma once

#include <limits>
#include <stdexcept>
#include <vector>

#include "graphlib/core/dsu.hpp"
#include "graphlib/core/graph.hpp"
#include "graphlib/core/types.hpp"

namespace graphlib {
namespace detail {

/// @brief MST 总权值加法；溢出时抛出 std::overflow_error，避免有符号溢出 UB。
inline Weight checkedAddWeight(Weight a, Weight b) {
    if (b > 0 && a > std::numeric_limits<Weight>::max() - b) {
        throw std::overflow_error("MST: total weight overflow");
    }
    if (b < 0 && a < std::numeric_limits<Weight>::min() - b) {
        throw std::overflow_error("MST: total weight underflow");
    }
    return a + b;
}

/// @brief 由已选边构造森林的并查集；调用方保证 selectedEdgeIds 中编号合法。
inline DSU buildForestDsu(int n, const Graph& g, const std::vector<int>& selectedEdgeIds) {
    DSU dsu(n);
    for (int edgeId : selectedEdgeIds) {
        const Edge& edge = g.edge(edgeId);
        dsu.unite(edge.u, edge.v);
    }
    return dsu;
}

}  // namespace detail
}  // namespace graphlib
