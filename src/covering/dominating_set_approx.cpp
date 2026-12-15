#include "graphlib/covering/dominating_set_approx.hpp"

#include <algorithm>
#include <cstddef>

#include "covering_common.hpp"

namespace graphlib {

std::vector<int> DominatingSetApprox::solve(const Graph& g) const {
    detail::ActiveSimpleGraph state(g);
    std::vector<int> result;
    result.reserve(static_cast<std::size_t>(g.vertexCount()));

    while (!state.empty()) {
        const int v = state.pickMaxDegree();
        result.push_back(v);
        state.removeClosedNeighborhood(v);
    }

    std::sort(result.begin(), result.end());
    return result;
}

}  // namespace graphlib
