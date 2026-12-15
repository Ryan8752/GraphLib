#include "graphlib/shortest_path/bellman_ford.hpp"

#include "shortest_path_common.hpp"

namespace graphlib {

ShortestPathResult BellmanFord::solve(const Graph& g, int source) const {
    detail::checkShortestPathSource(g.vertexCount(), source, "BellmanFord");
    return detail::bellmanFordFromAdjacency(detail::makeUndirectedAdjacency(g), source);
}

ShortestPathResult BellmanFord::solve(const Digraph& g, int source) const {
    detail::checkShortestPathSource(g.vertexCount(), source, "BellmanFord");
    return detail::bellmanFordFromAdjacency(detail::makeDirectedAdjacency(g), source);
}

}  // namespace graphlib
