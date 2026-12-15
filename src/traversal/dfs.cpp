#include "graphlib/traversal/dfs.hpp"

#include <stdexcept>
#include <string>
#include <vector>

namespace graphlib {

DFSResult DepthFirstSearch::solve(const Graph& g, int source) const {
    const int n = g.vertexCount();
    if (source < 0 || source >= n) {
        throw std::out_of_range("DepthFirstSearch: source vertex out of range: " + std::to_string(source));
    }

    DFSResult result;
    result.order.reserve(static_cast<std::size_t>(n));
    result.parent.assign(static_cast<std::size_t>(n), -1);
    result.dfn.assign(static_cast<std::size_t>(n), 0);

    std::vector<int> nextEdge(static_cast<std::size_t>(n), 0);
    std::vector<int> stack;
    stack.reserve(static_cast<std::size_t>(n));

    int timer = 1;
    result.dfn[static_cast<std::size_t>(source)] = timer;
    result.order.push_back(source);
    stack.push_back(source);

    while (!stack.empty()) {
        const int u = stack.back();
        const std::vector<EdgeRef>& adj = g.adjacent(u);
        if (nextEdge[static_cast<std::size_t>(u)] < static_cast<int>(adj.size())) {
            const EdgeRef ref = adj[static_cast<std::size_t>(nextEdge[static_cast<std::size_t>(u)]++)];
            const int v = ref.to;
            if (result.dfn[static_cast<std::size_t>(v)] == 0) {
                result.parent[static_cast<std::size_t>(v)] = u;
                result.dfn[static_cast<std::size_t>(v)] = ++timer;
                result.order.push_back(v);
                stack.push_back(v);
            }
        } else {
            stack.pop_back();
        }
    }

    return result;
}

}  // namespace graphlib
