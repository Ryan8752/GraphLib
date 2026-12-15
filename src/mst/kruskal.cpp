#include "graphlib/mst/kruskal.hpp"

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <vector>

#include "graphlib/core/dsu.hpp"
#include "mst_common.hpp"

namespace graphlib {

MSTResult KruskalMST::solve(const Graph& g) const {
    const int n = g.vertexCount();
    const int m = g.edgeCount();
    MSTResult result;
    if (n == 0) {
        return result;
    }

    std::vector<int> order(static_cast<std::size_t>(m));
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&g](int lhs, int rhs) {
        const Edge& left = g.edge(lhs);
        const Edge& right = g.edge(rhs);
        if (left.w != right.w) {
            return left.w < right.w;
        }
        return lhs < rhs;
    });

    DSU dsu(n);
    result.edgeIds.reserve(static_cast<std::size_t>(n - 1));
    for (int edgeId : order) {
        const Edge& edge = g.edge(edgeId);
        // 自环不会连接两个不同集合；显式跳过，避免无意义 DSU 操作。
        if (edge.u == edge.v) {
            continue;
        }
        if (!dsu.unite(edge.u, edge.v)) {
            continue;
        }
        result.edgeIds.push_back(edgeId);
        result.totalWeight = detail::checkedAddWeight(result.totalWeight, edge.w);
    }

    result.connected = dsu.componentCount() == 1;
    return result;
}

}  // namespace graphlib
