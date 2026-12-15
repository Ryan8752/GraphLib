#include "graphlib/matching/maximal_matching.hpp"

#include <cstddef>

namespace graphlib {

MatchingResult MaximalMatching::solve(const Graph& g) const {
    const int n = g.vertexCount();
    MatchingResult result;
    result.match.assign(static_cast<std::size_t>(n), -1);

    for (int edgeId = 0; edgeId < g.edgeCount(); ++edgeId) {
        const Edge& edge = g.edge(edgeId);
        if (edge.u == edge.v) {
            continue;
        }
        if (result.match[static_cast<std::size_t>(edge.u)] == -1 &&
            result.match[static_cast<std::size_t>(edge.v)] == -1) {
            result.match[static_cast<std::size_t>(edge.u)] = edge.v;
            result.match[static_cast<std::size_t>(edge.v)] = edge.u;
            result.edgeIds.push_back(edgeId);
        }
    }

    result.size = static_cast<int>(result.edgeIds.size());
    return result;
}

}  // namespace graphlib
