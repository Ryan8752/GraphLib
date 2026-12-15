#include "graphlib/shortest_path/topological_sort.hpp"

#include <queue>
#include <vector>

namespace graphlib {

TopologicalSortResult TopologicalSort::solve(const Digraph& g) const {
    const int n = g.vertexCount();
    std::vector<int> indegree(static_cast<std::size_t>(n), 0);
    for (const Arc& arc : g.arcs()) {
        ++indegree[static_cast<std::size_t>(arc.to)];
    }

    std::queue<int> queue;
    for (int v = 0; v < n; ++v) {
        if (indegree[static_cast<std::size_t>(v)] == 0) {
            queue.push(v);
        }
    }

    TopologicalSortResult result;
    result.order.reserve(static_cast<std::size_t>(n));
    while (!queue.empty()) {
        const int u = queue.front();
        queue.pop();
        result.order.push_back(u);

        for (const ArcRef& ref : g.outArcs(u)) {
            int& degree = indegree[static_cast<std::size_t>(ref.to)];
            --degree;
            if (degree == 0) {
                queue.push(ref.to);
            }
        }
    }

    result.ok = static_cast<int>(result.order.size()) == n;
    return result;
}

}  // namespace graphlib
