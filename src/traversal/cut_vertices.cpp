#include "graphlib/traversal/cut_vertices.hpp"

#include <algorithm>
#include <vector>

namespace graphlib {

CutVerticesResult CutVertices::solve(const Graph& g) const {
    const int n = g.vertexCount();
    CutVerticesResult result;
    result.isCutVertex.assign(static_cast<std::size_t>(n), 0);
    if (n == 0) {
        return result;
    }

    std::vector<int> dfn(static_cast<std::size_t>(n), 0);
    std::vector<int> low(static_cast<std::size_t>(n), 0);
    std::vector<int> parent(static_cast<std::size_t>(n), -1);
    std::vector<int> parentEdge(static_cast<std::size_t>(n), -1);
    std::vector<int> childCount(static_cast<std::size_t>(n), 0);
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
        childCount[static_cast<std::size_t>(root)] = 0;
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
                    ++childCount[static_cast<std::size_t>(u)];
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
                    if (parent[static_cast<std::size_t>(u)] == p && parent[static_cast<std::size_t>(p)] != -1 &&
                        low[static_cast<std::size_t>(u)] >= dfn[static_cast<std::size_t>(p)]) {
                        result.isCutVertex[static_cast<std::size_t>(p)] = 1;
                    }
                }
            }
        }

        if (childCount[static_cast<std::size_t>(root)] >= 2) {
            result.isCutVertex[static_cast<std::size_t>(root)] = 1;
        }
    }

    for (int v = 0; v < n; ++v) {
        if (result.isCutVertex[static_cast<std::size_t>(v)] != 0) {
            result.cutVertices.push_back(v);
        }
    }

    return result;
}

}  // namespace graphlib
