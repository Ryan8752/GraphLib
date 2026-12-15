#include "graphlib/matching/minimum_edge_cover.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include "graphlib/matching/blossom.hpp"

namespace graphlib {

std::vector<int> MinimumEdgeCover::solve(const Graph& g) const {
    const int n = g.vertexCount();
    for (int v = 0; v < n; ++v) {
        if (g.degree(v) == 0) {
            throw std::invalid_argument("MinimumEdgeCover: graph must have no isolated vertices");
        }
    }

    if (n == 0) {
        return {};
    }

    const MatchingResult matching = BlossomMatcher{}.solve(g);
    std::vector<char> covered(static_cast<std::size_t>(n), 0);
    std::vector<char> chosen(static_cast<std::size_t>(g.edgeCount()), 0);
    std::vector<int> result;
    result.reserve(static_cast<std::size_t>(n));

    for (int edgeId : matching.edgeIds) {
        const Edge& edge = g.edge(edgeId);
        chosen[static_cast<std::size_t>(edgeId)] = 1;
        covered[static_cast<std::size_t>(edge.u)] = 1;
        covered[static_cast<std::size_t>(edge.v)] = 1;
        result.push_back(edgeId);
    }

    for (int v = 0; v < n; ++v) {
        if (covered[static_cast<std::size_t>(v)] != 0) {
            continue;
        }

        int pick = -1;
        for (const EdgeRef& ref : g.adjacent(v)) {
            if (chosen[static_cast<std::size_t>(ref.edgeId)] == 0) {
                pick = ref.edgeId;
                break;
            }
        }
        if (pick == -1) {
            throw std::logic_error("MinimumEdgeCover: no available edge for uncovered vertex");
        }

        const Edge& edge = g.edge(pick);
        chosen[static_cast<std::size_t>(pick)] = 1;
        covered[static_cast<std::size_t>(edge.u)] = 1;
        covered[static_cast<std::size_t>(edge.v)] = 1;
        result.push_back(pick);
    }

    std::sort(result.begin(), result.end());
    return result;
}

}  // namespace graphlib
