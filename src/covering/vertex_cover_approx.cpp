#include "graphlib/covering/vertex_cover_approx.hpp"

#include <cstddef>
#include <vector>

#include "covering_common.hpp"
#include "graphlib/matching/maximal_matching.hpp"

namespace graphlib {

std::vector<int> VertexCoverApprox::solve(const Graph& g) const {
    const int n = g.vertexCount();
    std::vector<char> inCover = detail::selfLoopVertices(g);

    // 极大匹配的两端点放入覆盖集；自环不能进入匹配，已在上一行单独处理。
    const MatchingResult matching = MaximalMatching{}.solve(g);
    for (int edgeId : matching.edgeIds) {
        const Edge& edge = g.edge(edgeId);
        inCover[static_cast<std::size_t>(edge.u)] = 1;
        inCover[static_cast<std::size_t>(edge.v)] = 1;
    }

    std::vector<int> result;
    result.reserve(static_cast<std::size_t>(n));
    for (int v = 0; v < n; ++v) {
        if (inCover[static_cast<std::size_t>(v)] != 0) {
            result.push_back(v);
        }
    }
    return result;
}

}  // namespace graphlib
