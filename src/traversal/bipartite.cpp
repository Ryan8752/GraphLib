#include "graphlib/traversal/bipartite.hpp"

#include <vector>

namespace graphlib {

BipartiteResult BipartiteChecker::solve(const Graph& g) const {
    const int n = g.vertexCount();
    BipartiteResult result;
    result.color.assign(static_cast<std::size_t>(n), -1);

    std::vector<int> stack;
    stack.reserve(static_cast<std::size_t>(n));

    for (int start = 0; start < n; ++start) {
        if (result.color[static_cast<std::size_t>(start)] != -1) {
            continue;
        }

        result.color[static_cast<std::size_t>(start)] = 0;
        stack.push_back(start);

        while (!stack.empty()) {
            const int u = stack.back();
            stack.pop_back();
            const int colorU = result.color[static_cast<std::size_t>(u)];
            const std::vector<EdgeRef>& adj = g.adjacent(u);

            for (const EdgeRef& ref : adj) {
                const int v = ref.to;
                if (result.color[static_cast<std::size_t>(v)] == -1) {
                    result.color[static_cast<std::size_t>(v)] = colorU ^ 1;
                    stack.push_back(v);
                } else if (result.color[static_cast<std::size_t>(v)] == colorU) {
                    result.isBipartite = false;
                    return result;
                }
            }
        }
    }

    return result;
}

}  // namespace graphlib
