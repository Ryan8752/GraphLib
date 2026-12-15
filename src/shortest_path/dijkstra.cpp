#include "graphlib/shortest_path/dijkstra.hpp"

#include <stdexcept>

#include "shortest_path_common.hpp"

namespace graphlib {

ShortestPathResult Dijkstra::solve(const Graph& g, int source) const {
    detail::checkShortestPathSource(g.vertexCount(), source, "Dijkstra");
    for (const Edge& edge : g.edges()) {
        if (edge.w < 0) {
            throw std::invalid_argument("Dijkstra: graph contains a negative edge");
        }
    }
    return detail::dijkstraFromAdjacency(detail::makeUndirectedAdjacency(g), source);
}

ShortestPathResult Dijkstra::solve(const Digraph& g, int source) const {
    detail::checkShortestPathSource(g.vertexCount(), source, "Dijkstra");
    for (const Arc& arc : g.arcs()) {
        if (arc.w < 0) {
            throw std::invalid_argument("Dijkstra: graph contains a negative arc");
        }
    }
    return detail::dijkstraFromAdjacency(detail::makeDirectedAdjacency(g), source);
}

}  // namespace graphlib
