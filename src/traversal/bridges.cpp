#include "graphlib/traversal/bridges.hpp"

#include <algorithm>
#include <vector>

namespace graphlib {

BridgesResult Bridges::solve(const Graph& g) const {
    const int n = g.vertexCount();
    const int m = g.edgeCount();
    BridgesResult result;
    result.isBridge.assign(static_cast<std::size_t>(m), 0);
    if (n == 0) {
        return result;
    }

    std::vector<int> dfn(static_cast<std::size_t>(n), 0);
    std::vector<int> low(static_cast<std::size_t>(n), 0);
    std::vector<int> parent(static_cast<std::size_t>(n), -1);
    std::vector<int> parentEdge(static_cast<std::size_t>(n), -1);
    std::vector<int> nextEdge(static_cast<std::size_t>(n), 0);
    std::vector<int> stack;
    stack.reserve(static_cast<std::size_t>(n));

    int timer = 0;

    for (int root = 0; root < n; ++root) {
        if (dfn[static_cast<std::size_t>(root)] != 0) {
            continue;
        }

        dfn[static_cast<std::size_t>(root)] = low[static_cast<std::size_t>(root)] = ++timer;
        parent[static_cast<std::size_t>(root)] = -1;
        parentEdge[static_cast<std::size_t>(root)] = -1;
        nextEdge[static_cast<std::size_t>(root)] = 0;
        stack.push_back(root);

        while (!stack.empty()) {
            const int u = stack.back();
            const std::vector<EdgeRef>& adj = g.adjacent(u);

            if (nextEdge[static_cast<std::size_t>(u)] < static_cast<int>(adj.size())) {
                const EdgeRef ref = adj[static_cast<std::size_t>(nextEdge[static_cast<std::size_t>(u)]++)];
                if (ref.edgeId == parentEdge[static_cast<std::size_t>(u)]) {
                    continue;
                }

                const int v = ref.to;
                if (dfn[static_cast<std::size_t>(v)] == 0) {
                    parent[static_cast<std::size_t>(v)] = u;
                    parentEdge[static_cast<std::size_t>(v)] = ref.edgeId;
                    dfn[static_cast<std::size_t>(v)] = low[static_cast<std::size_t>(v)] = ++timer;
                    nextEdge[static_cast<std::size_t>(v)] = 0;
                    stack.push_back(v);
                } else {
                    low[static_cast<std::size_t>(u)] =
                        std::min(low[static_cast<std::size_t>(u)], dfn[static_cast<std::size_t>(v)]);
                }
            } else {
                stack.pop_back();
                if (!stack.empty()) {
                    const int p = stack.back();
                    low[static_cast<std::size_t>(p)] =
                        std::min(low[static_cast<std::size_t>(p)], low[static_cast<std::size_t>(u)]);
                    if (parent[static_cast<std::size_t>(u)] == p &&
                        low[static_cast<std::size_t>(u)] > dfn[static_cast<std::size_t>(p)]) {
                        const int edgeId = parentEdge[static_cast<std::size_t>(u)];
                        if (edgeId >= 0) {
                            result.isBridge[static_cast<std::size_t>(edgeId)] = 1;
                        }
                    }
                }
            }
        }
    }

    for (int edgeId = 0; edgeId < m; ++edgeId) {
        if (result.isBridge[static_cast<std::size_t>(edgeId)] != 0) {
            result.edgeIds.push_back(edgeId);
        }
    }

    return result;
}

}  // namespace graphlib
