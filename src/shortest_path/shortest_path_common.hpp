#pragma once

#include <cstddef>
#include <functional>
#include <queue>
#include <stdexcept>
#include <string>
#include <vector>

#include "graphlib/core/digraph.hpp"
#include "graphlib/core/graph.hpp"
#include "graphlib/core/result_types.hpp"

namespace graphlib {
namespace detail {

/// @brief 统一的最短路工作视图：邻接表项 + 原图边/弧编号。
struct WeightedArc {
    int to = 0;
    Weight weight = 0;
    int id = -1;
};

using WeightedAdjacency = std::vector<std::vector<WeightedArc>>;

/// @brief 把无向图展开为双向邻接表；同一无向边在两个方向共享原边编号。
inline WeightedAdjacency makeUndirectedAdjacency(const Graph& g) {
    WeightedAdjacency adj(static_cast<std::size_t>(g.vertexCount()));
    const std::vector<Edge>& edges = g.edges();
    for (std::size_t i = 0; i < edges.size(); ++i) {
        const Edge& edge = edges[i];
        const int id = static_cast<int>(i);
        adj[static_cast<std::size_t>(edge.u)].push_back(WeightedArc{edge.v, edge.w, id});
        adj[static_cast<std::size_t>(edge.v)].push_back(WeightedArc{edge.u, edge.w, id});
    }
    return adj;
}

/// @brief 把有向图展开为出弧邻接表。
inline WeightedAdjacency makeDirectedAdjacency(const Digraph& g) {
    WeightedAdjacency adj(static_cast<std::size_t>(g.vertexCount()));
    const std::vector<Arc>& arcs = g.arcs();
    for (std::size_t i = 0; i < arcs.size(); ++i) {
        const Arc& arc = arcs[i];
        adj[static_cast<std::size_t>(arc.from)].push_back(
            WeightedArc{arc.to, arc.w, static_cast<int>(i)});
    }
    return adj;
}

/// @brief 检查起点；n = 0 时任何起点都非法。
inline void checkShortestPathSource(int n, int source, const char* algorithm) {
    if (source < 0 || source >= n) {
        throw std::out_of_range(std::string(algorithm) + ": source vertex out of range: " +
                                std::to_string(source));
    }
}

/// @brief 安全加法：`INF` 表示不可达并直接跳过；
/// 有限操作数或两数之和若落在开区间 `(-INF, INF)` 之外，抛 `std::overflow_error`。
///
/// 最短路统一契约：有限距离必须严格小于 `INF` 且大于 `-INF`，避免与“不可达 = INF”
/// 混淆；溢出不再静默丢弃，而是显式抛 `std::overflow_error`。
inline bool tryAddWeight(Weight a, Weight b, Weight& out) {
    if (a == INF) {
        return false;
    }
    if (a <= -INF || a >= INF || b <= -INF || b >= INF) {
        throw std::overflow_error("graphlib: shortest-path distance is outside (-INF, INF)");
    }
    if (b > 0 && a >= INF - b) {
        throw std::overflow_error("graphlib: shortest-path distance is outside (-INF, INF)");
    }
    if (b < 0 && a <= -INF - b) {
        throw std::overflow_error("graphlib: shortest-path distance is outside (-INF, INF)");
    }
    out = a + b;
    return true;
}

/// @brief Dijkstra 的公共实现。
inline ShortestPathResult dijkstraFromAdjacency(const WeightedAdjacency& adj, int source) {
    const int n = static_cast<int>(adj.size());
    ShortestPathResult result;
    result.dist.assign(static_cast<std::size_t>(n), INF);
    result.parentEdge.assign(static_cast<std::size_t>(n), -1);
    result.dist[static_cast<std::size_t>(source)] = 0;

    using QueueItem = std::pair<Weight, int>;
    std::priority_queue<QueueItem, std::vector<QueueItem>, std::greater<QueueItem>> queue;
    queue.push(QueueItem{0, source});

    while (!queue.empty()) {
        const QueueItem item = queue.top();
        queue.pop();
        const Weight du = item.first;
        const int u = item.second;
        if (du != result.dist[static_cast<std::size_t>(u)]) {
            continue;
        }

        for (const WeightedArc& arc : adj[static_cast<std::size_t>(u)]) {
            Weight candidate = 0;
            if (!tryAddWeight(du, arc.weight, candidate)) {
                continue;
            }
            if (candidate < result.dist[static_cast<std::size_t>(arc.to)]) {
                result.dist[static_cast<std::size_t>(arc.to)] = candidate;
                result.parentEdge[static_cast<std::size_t>(arc.to)] = arc.id;
                queue.push(QueueItem{candidate, arc.to});
            }
        }
    }
    return result;
}

/// @brief Bellman–Ford 的公共实现；第 n 轮只检测，不再写入距离。
inline ShortestPathResult bellmanFordFromAdjacency(const WeightedAdjacency& adj, int source) {
    const int n = static_cast<int>(adj.size());
    ShortestPathResult result;
    result.dist.assign(static_cast<std::size_t>(n), INF);
    result.parentEdge.assign(static_cast<std::size_t>(n), -1);
    result.dist[static_cast<std::size_t>(source)] = 0;

    for (int round = 0; round < n - 1; ++round) {
        bool changed = false;
        for (int u = 0; u < n; ++u) {
            const Weight du = result.dist[static_cast<std::size_t>(u)];
            if (du == INF) {
                continue;
            }
            for (const WeightedArc& arc : adj[static_cast<std::size_t>(u)]) {
                Weight candidate = 0;
                if (!tryAddWeight(du, arc.weight, candidate)) {
                    continue;
                }
                if (candidate < result.dist[static_cast<std::size_t>(arc.to)]) {
                    result.dist[static_cast<std::size_t>(arc.to)] = candidate;
                    result.parentEdge[static_cast<std::size_t>(arc.to)] = arc.id;
                    changed = true;
                }
            }
        }
        if (!changed) {
            break;
        }
    }

    // 第 n 轮：还能松弛说明存在从源点可达的负环。
    for (int u = 0; u < n; ++u) {
        const Weight du = result.dist[static_cast<std::size_t>(u)];
        if (du == INF) {
            continue;
        }
        for (const WeightedArc& arc : adj[static_cast<std::size_t>(u)]) {
            Weight candidate = 0;
            if (!tryAddWeight(du, arc.weight, candidate)) {
                continue;
            }
            if (candidate < result.dist[static_cast<std::size_t>(arc.to)]) {
                result.hasNegativeCycle = true;
                return result;
            }
        }
    }
    return result;
}

}  // namespace detail
}  // namespace graphlib
