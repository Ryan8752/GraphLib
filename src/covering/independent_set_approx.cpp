#include "graphlib/covering/independent_set_approx.hpp"

#include <algorithm>
#include <cstddef>

#include "covering_common.hpp"

namespace graphlib {

std::vector<int> IndependentSetApprox::solve(const Graph& g) const {
    // 有自环的顶点不能进入独立集；构造时直接把它们从当前图中删除。
    detail::ActiveSimpleGraph state(g, true);
    std::vector<int> result;
    result.reserve(static_cast<std::size_t>(g.vertexCount()));

    while (!state.empty()) {
        const int v = state.pickMinDegree();
        result.push_back(v);
        state.removeClosedNeighborhood(v);
    }

    std::sort(result.begin(), result.end());
    return result;
}

}  // namespace graphlib
