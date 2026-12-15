#include "graphlib/directed/ford_fulkerson.hpp"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <vector>

#include "max_flow_common.hpp"

namespace graphlib {

FlowResult FordFulkerson::solve(const Digraph& g, int s, int t) const {
    detail::checkMaxFlowInputs(g, s, t, "FordFulkerson");

    const int n = g.vertexCount();
    detail::ResidualNetwork network(g);
    Weight value = 0;

    while (true) {
        // 迭代 DFS：在残量网络里找一条 s-t 简单路。
        std::vector<int> parentEdge(static_cast<std::size_t>(n), -1);
        std::vector<int> nextEdge(static_cast<std::size_t>(n), 0);
        std::vector<char> visited(static_cast<std::size_t>(n), 0);
        std::vector<int> stack;
        stack.reserve(static_cast<std::size_t>(n));
        stack.push_back(s);
        visited[static_cast<std::size_t>(s)] = 1;

        while (!stack.empty() && parentEdge[static_cast<std::size_t>(t)] < 0) {
            const int u = stack.back();
            bool advanced = false;
            while (nextEdge[static_cast<std::size_t>(u)] <
                   static_cast<int>(network.adj[static_cast<std::size_t>(u)].size())) {
                const int edgeId =
                    network.adj[static_cast<std::size_t>(u)]
                               [static_cast<std::size_t>(nextEdge[static_cast<std::size_t>(u)]++)];
                const detail::ResidualEdge& edge =
                    network.edges[static_cast<std::size_t>(edgeId)];
                if (edge.cap > 0 && visited[static_cast<std::size_t>(edge.to)] == 0) {
                    visited[static_cast<std::size_t>(edge.to)] = 1;
                    parentEdge[static_cast<std::size_t>(edge.to)] = edgeId;
                    stack.push_back(edge.to);
                    advanced = true;
                    break;
                }
            }
            if (!advanced && parentEdge[static_cast<std::size_t>(t)] < 0) {
                stack.pop_back();
            }
        }

        if (parentEdge[static_cast<std::size_t>(t)] < 0) {
            break;  // 不存在增广路，当前流最大。
        }

        // 沿增广路取瓶颈容量。
        Weight delta = std::numeric_limits<Weight>::max();
        for (int v = t; v != s;) {
            const int edgeId = parentEdge[static_cast<std::size_t>(v)];
            delta = std::min(delta, network.edges[static_cast<std::size_t>(edgeId)].cap);
            v = network.edges[static_cast<std::size_t>(
                network.edges[static_cast<std::size_t>(edgeId)].rev)]
                    .to;
        }

        // 推流：正向减、反向加。
        for (int v = t; v != s;) {
            const int edgeId = parentEdge[static_cast<std::size_t>(v)];
            detail::ResidualEdge& edge = network.edges[static_cast<std::size_t>(edgeId)];
            edge.cap -= delta;
            network.edges[static_cast<std::size_t>(edge.rev)].cap += delta;
            v = network.edges[static_cast<std::size_t>(edge.rev)].to;
        }

        value = detail::addFlowValue(value, delta, "FordFulkerson");
    }

    return detail::makeFlowResult(g, network, value);
}

}  // namespace graphlib
