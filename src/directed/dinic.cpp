#include "graphlib/directed/dinic.hpp"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <queue>
#include <stdexcept>
#include <vector>

#include "max_flow_common.hpp"

namespace graphlib {

FlowResult DinicMaxFlow::solve(const Digraph& g, int s, int t) const {
    detail::checkMaxFlowInputs(g, s, t, "DinicMaxFlow");

    const int n = g.vertexCount();
    detail::ResidualNetwork network(g);
    Weight value = 0;
    std::vector<int> level(static_cast<std::size_t>(n), -1);

    while (true) {
        // 1. BFS 建层次图。
        std::fill(level.begin(), level.end(), -1);
        std::queue<int> queue;
        level[static_cast<std::size_t>(s)] = 0;
        queue.push(s);
        while (!queue.empty()) {
            const int u = queue.front();
            queue.pop();
            for (int edgeId : network.adj[static_cast<std::size_t>(u)]) {
                const detail::ResidualEdge& edge =
                    network.edges[static_cast<std::size_t>(edgeId)];
                if (edge.cap > 0 && level[static_cast<std::size_t>(edge.to)] < 0) {
                    level[static_cast<std::size_t>(edge.to)] =
                        level[static_cast<std::size_t>(u)] + 1;
                    queue.push(edge.to);
                }
            }
        }
        if (level[static_cast<std::size_t>(t)] < 0) {
            break;  // 层次图中无汇点，当前流最大。
        }

        // 2. 当前弧 + 阻塞流（显式栈实现，避免递归深度过大）。
        std::vector<int> current(static_cast<std::size_t>(n), 0);
        std::vector<int> pathVertices;
        std::vector<int> pathEdges;
        std::vector<Weight> bottleneck;
        pathVertices.reserve(static_cast<std::size_t>(n));
        pathEdges.reserve(static_cast<std::size_t>(n));
        bottleneck.reserve(static_cast<std::size_t>(n) + 1);
        pathVertices.push_back(s);
        bottleneck.push_back(std::numeric_limits<Weight>::max());

        while (!pathVertices.empty()) {
            const int u = pathVertices.back();
            if (u == t) {
                // 沿当前路推瓶颈流量。
                const Weight pushed = bottleneck.back();
                for (int edgeId : pathEdges) {
                    detail::ResidualEdge& edge =
                        network.edges[static_cast<std::size_t>(edgeId)];
                    edge.cap -= pushed;
                    network.edges[static_cast<std::size_t>(edge.rev)].cap += pushed;
                }
                value = detail::addFlowValue(value, pushed, "DinicMaxFlow");

                // 回退到第一条被推满的边，继续从它的弧尾找下一条路。
                std::size_t saturated = 0;
                while (saturated < pathEdges.size() &&
                       network.edges[static_cast<std::size_t>(pathEdges[saturated])].cap > 0) {
                    ++saturated;
                }
                if (saturated == pathEdges.size()) {
                    throw std::logic_error(
                        "DinicMaxFlow: internal error: no saturated edge on augmenting path");
                }
                pathEdges.resize(saturated);
                pathVertices.resize(saturated + 1);
                // 残余路径上的边容量已经减少，必须重算瓶颈（不能沿用旧值）。
                bottleneck.assign(saturated + 1, std::numeric_limits<Weight>::max());
                for (std::size_t i = 0; i < saturated; ++i) {
                    bottleneck[i + 1] =
                        std::min(bottleneck[i],
                                 network.edges[static_cast<std::size_t>(pathEdges[i])].cap);
                }
                continue;
            }

            bool advanced = false;
            while (current[static_cast<std::size_t>(u)] <
                   static_cast<int>(network.adj[static_cast<std::size_t>(u)].size())) {
                const int edgeId =
                    network.adj[static_cast<std::size_t>(u)]
                               [static_cast<std::size_t>(current[static_cast<std::size_t>(u)]++)];
                const detail::ResidualEdge& edge =
                    network.edges[static_cast<std::size_t>(edgeId)];
                if (edge.cap > 0 &&
                    level[static_cast<std::size_t>(edge.to)] ==
                        level[static_cast<std::size_t>(u)] + 1) {
                    pathEdges.push_back(edgeId);
                    pathVertices.push_back(edge.to);
                    bottleneck.push_back(std::min(bottleneck.back(), edge.cap));
                    advanced = true;
                    break;
                }
            }

            if (!advanced) {
                // u 在当前层次图中已无可用出边，剪掉，回退。
                level[static_cast<std::size_t>(u)] = -1;
                pathVertices.pop_back();
                if (!pathEdges.empty()) {
                    pathEdges.pop_back();
                }
                bottleneck.pop_back();
            }
        }
    }

    return detail::makeFlowResult(g, network, value);
}

}  // namespace graphlib
