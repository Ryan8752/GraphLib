#include "graphlib/shortest_path/dag_shortest_path.hpp"

#include <cstddef>
#include <stdexcept>
#include <vector>

#include "graphlib/shortest_path/topological_sort.hpp"
#include "shortest_path_common.hpp"

namespace graphlib {

ShortestPathResult DagShortestPath::solve(const Digraph& g, int source) const {
    detail::checkShortestPathSource(g.vertexCount(), source, "DagShortestPath");

    const TopologicalSortResult topological = TopologicalSort{}.solve(g);
    if (!topological.ok) {
        throw std::invalid_argument("DagShortestPath: graph contains a directed cycle");
    }

    const int n = g.vertexCount();
    const detail::WeightedAdjacency adj = detail::makeDirectedAdjacency(g);
    ShortestPathResult result;
    result.dist.assign(static_cast<std::size_t>(n), INF);
    result.parentEdge.assign(static_cast<std::size_t>(n), -1);
    result.dist[static_cast<std::size_t>(source)] = 0;

    for (int u : topological.order) {
        const Weight du = result.dist[static_cast<std::size_t>(u)];
        if (du == INF) {
            continue;
        }
        for (const detail::WeightedArc& arc : adj[static_cast<std::size_t>(u)]) {
            Weight candidate = 0;
            if (!detail::tryAddWeight(du, arc.weight, candidate)) {
                continue;
            }
            if (candidate < result.dist[static_cast<std::size_t>(arc.to)]) {
                result.dist[static_cast<std::size_t>(arc.to)] = candidate;
                result.parentEdge[static_cast<std::size_t>(arc.to)] = arc.id;
            }
        }
    }
    return result;
}

}  // namespace graphlib
