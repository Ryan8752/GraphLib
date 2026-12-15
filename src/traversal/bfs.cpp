#include "graphlib/traversal/bfs.hpp"

#include <queue>
#include <stdexcept>
#include <string>
#include <vector>

namespace graphlib {

BFSResult BreadthFirstSearch::solve(const Graph& g, int source) const {
    const int n = g.vertexCount();
    if (source < 0 || source >= n) {
        throw std::out_of_range("BreadthFirstSearch: source vertex out of range: " + std::to_string(source));
    }

    BFSResult result;
    result.order.reserve(static_cast<std::size_t>(n));
    result.parent.assign(static_cast<std::size_t>(n), -1);
    result.parentEdge.assign(static_cast<std::size_t>(n), -1);
    result.dist.assign(static_cast<std::size_t>(n), -1);

    std::queue<int> queue;
    result.dist[static_cast<std::size_t>(source)] = 0;
    result.order.push_back(source);
    queue.push(source);

    while (!queue.empty()) {
        const int u = queue.front();
        queue.pop();
        const std::vector<EdgeRef>& adj = g.adjacent(u);
        for (const EdgeRef& ref : adj) {
            const int v = ref.to;
            if (result.dist[static_cast<std::size_t>(v)] != -1) {
                continue;
            }
            result.dist[static_cast<std::size_t>(v)] = result.dist[static_cast<std::size_t>(u)] + 1;
            result.parent[static_cast<std::size_t>(v)] = u;
            result.parentEdge[static_cast<std::size_t>(v)] = ref.edgeId;
            result.order.push_back(v);
            queue.push(v);
        }
    }

    return result;
}

}  // namespace graphlib
