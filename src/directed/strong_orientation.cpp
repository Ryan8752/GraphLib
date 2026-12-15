#include "graphlib/directed/strong_orientation.hpp"

#include "graphlib/core/dsu.hpp"
#include "graphlib/traversal/bridges.hpp"

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace graphlib {

Digraph StrongOrientation::solve(const Graph& g) const {
    const int n = g.vertexCount();
    const int m = g.edgeCount();

    if (n == 0) {
        return Digraph(0);
    }
    if (m == 0) {
        if (n == 1) {
            return Digraph(1);
        }
        throw std::invalid_argument("StrongOrientation: graph must be connected");
    }

    // 强连通定向要求整张图连通。
    DSU dsu(n);
    for (int edgeId = 0; edgeId < m; ++edgeId) {
        const Edge& edge = g.edge(edgeId);
        dsu.unite(edge.u, edge.v);
    }
    for (int v = 1; v < n; ++v) {
        if (!dsu.same(0, v)) {
            throw std::invalid_argument("StrongOrientation: graph must be connected");
        }
    }

    // 罗宾斯定理：连通无向图存在强连通定向当且仅当无桥。
    const BridgesResult bridges = Bridges{}.solve(g);
    if (!bridges.edgeIds.empty()) {
        throw std::invalid_argument("StrongOrientation: graph must be bridgeless");
    }

    // 迭代 DFS 分类每条边：树边父 -> 子，非树边后代 -> 祖先。
    std::vector<int> arcFrom(static_cast<std::size_t>(m), -1);
    std::vector<int> arcTo(static_cast<std::size_t>(m), -1);
    std::vector<int> dfn(static_cast<std::size_t>(n), 0);
    std::vector<int> parentEdge(static_cast<std::size_t>(n), -1);
    std::vector<int> nextIndex(static_cast<std::size_t>(n), 0);
    std::vector<int> stack;
    stack.reserve(static_cast<std::size_t>(n));

    int timer = 1;
    dfn[0] = timer;
    stack.push_back(0);

    while (!stack.empty()) {
        const int u = stack.back();
        const std::vector<EdgeRef>& adj = g.adjacent(u);
        int& cursor = nextIndex[static_cast<std::size_t>(u)];

        if (cursor < static_cast<int>(adj.size())) {
            const EdgeRef ref = adj[static_cast<std::size_t>(cursor++)];
            if (ref.edgeId == parentEdge[static_cast<std::size_t>(u)] ||
                arcFrom[static_cast<std::size_t>(ref.edgeId)] != -1) {
                continue;
            }

            const int v = ref.to;
            if (dfn[static_cast<std::size_t>(v)] == 0) {
                arcFrom[static_cast<std::size_t>(ref.edgeId)] = u;
                arcTo[static_cast<std::size_t>(ref.edgeId)] = v;
                parentEdge[static_cast<std::size_t>(v)] = ref.edgeId;
                dfn[static_cast<std::size_t>(v)] = ++timer;
                stack.push_back(v);
            } else if (dfn[static_cast<std::size_t>(u)] > dfn[static_cast<std::size_t>(v)]) {
                arcFrom[static_cast<std::size_t>(ref.edgeId)] = u;
                arcTo[static_cast<std::size_t>(ref.edgeId)] = v;
            } else {
                arcFrom[static_cast<std::size_t>(ref.edgeId)] = v;
                arcTo[static_cast<std::size_t>(ref.edgeId)] = u;
            }
        } else {
            stack.pop_back();
        }
    }

    // 连通性检查已保证所有顶点可达；这里防御性确认每条边都已分类。
    for (int v = 0; v < n; ++v) {
        if (dfn[static_cast<std::size_t>(v)] == 0) {
            throw std::invalid_argument("StrongOrientation: graph must be connected");
        }
    }
    for (int edgeId = 0; edgeId < m; ++edgeId) {
        if (arcFrom[static_cast<std::size_t>(edgeId)] == -1) {
            throw std::invalid_argument("StrongOrientation: graph must be connected");
        }
    }

    // 按输入边编号输出弧：弧 i 对应边 i，权重保持不变。
    Digraph result(n);
    for (int edgeId = 0; edgeId < m; ++edgeId) {
        const Edge& edge = g.edge(edgeId);
        result.addArc(arcFrom[static_cast<std::size_t>(edgeId)],
                      arcTo[static_cast<std::size_t>(edgeId)], edge.w);
    }
    return result;
}

}  // namespace graphlib
