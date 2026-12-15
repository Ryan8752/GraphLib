#include "graphlib/mst/generic_mst.hpp"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "graphlib/core/dsu.hpp"
#include "mst_common.hpp"

namespace graphlib {

int GenericMST::selectSafeEdge(const Graph& g, const std::vector<int>& selectedEdgeIds) const {
    const int n = g.vertexCount();
    if (n == 0) {
        return -1;
    }

    DSU forest = detail::buildForestDsu(n, g, selectedEdgeIds);

    // 标记哪些当前连通块还有横跨割的边。
    std::vector<char> hasCrossing(static_cast<std::size_t>(n), 0);
    for (const Edge& edge : g.edges()) {
        if (edge.u == edge.v) {
            continue;
        }
        const int rootU = forest.find(edge.u);
        const int rootV = forest.find(edge.v);
        if (rootU != rootV) {
            hasCrossing[static_cast<std::size_t>(rootU)] = 1;
            hasCrossing[static_cast<std::size_t>(rootV)] = 1;
        }
    }

    // 选含最小编号顶点、仍有出边的连通块作为割的一侧。
    for (int v = 0; v < n; ++v) {
        const int root = forest.find(v);
        if (hasCrossing[static_cast<std::size_t>(root)] == 0) {
            continue;
        }

        int bestEdgeId = -1;
        Weight bestWeight = 0;
        for (int edgeId = 0; edgeId < g.edgeCount(); ++edgeId) {
            const Edge& edge = g.edge(edgeId);
            if (edge.u == edge.v) {
                continue;
            }
            const int rootU = forest.find(edge.u);
            const int rootV = forest.find(edge.v);
            if (rootU == rootV) {
                continue;
            }
            if (rootU != root && rootV != root) {
                continue;
            }
            if (bestEdgeId == -1 || edge.w < bestWeight ||
                (edge.w == bestWeight && edgeId < bestEdgeId)) {
                bestEdgeId = edgeId;
                bestWeight = edge.w;
            }
        }
        return bestEdgeId;
    }

    return -1;
}

MSTResult GenericMST::solve(const Graph& g) const {
    const int n = g.vertexCount();
    MSTResult result;
    if (n == 0) {
        return result;
    }

    std::vector<int> selected;
    selected.reserve(static_cast<std::size_t>(n - 1));

    while (static_cast<int>(selected.size()) < n - 1) {
        const int edgeId = selectSafeEdge(g, selected);
        if (edgeId < 0) {
            break;
        }
        if (edgeId >= g.edgeCount()) {
            throw std::logic_error("GenericMST: selectSafeEdge returned an invalid edge id: " +
                                   std::to_string(edgeId));
        }

        const Edge& edge = g.edge(edgeId);
        DSU forest = detail::buildForestDsu(n, g, selected);
        if (edge.u == edge.v || forest.same(edge.u, edge.v)) {
            throw std::logic_error("GenericMST: selectSafeEdge returned an edge that does not connect two components of A");
        }

        selected.push_back(edgeId);
        result.totalWeight = detail::checkedAddWeight(result.totalWeight, edge.w);
    }

    result.edgeIds = std::move(selected);
    DSU forest = detail::buildForestDsu(n, g, result.edgeIds);
    result.connected = forest.componentCount() == 1;
    return result;
}

}  // namespace graphlib
