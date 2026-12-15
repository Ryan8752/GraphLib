// =============================================================================
// P1017 最短路的变化（OJ 应用示例）
// -----------------------------------------------------------------------------
// 题意：连通无向带权图，把第 i 条边的权值改为 1..M 的整数。
//   - 基础题（输入没有 t）：统计使任意点最短路发生变化的方案数；
//   - 进阶题（输入末尾有 t）：只统计使 d(s, t) 发生变化的方案数。
//
// 最短路与桥判定都调用 graphlib：
//   graphlib::Dijkstra  -> d[] 与 dt[]（从 t 出发）
//   graphlib::Bridges   -> 在最短路子图 H 上找 s-t 必经边
// OJ 特有的计数公式写在下面的注释里。
// =============================================================================

#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

#include "graphlib/core/graph.hpp"
#include "graphlib/shortest_path/dijkstra.hpp"
#include "graphlib/traversal/bridges.hpp"

namespace {

struct InputEdge {
    int u = 0;
    int v = 0;
    graphlib::Weight w = 0;
};

}  // namespace

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n = 0;
    int m = 0;
    int s = 0;
    long long M = 0;
    if (!(std::cin >> n >> m >> s >> M)) {
        return 0;
    }

    graphlib::Graph graph(n);
    std::vector<InputEdge> edges;
    edges.reserve(m);
    for (int i = 0; i < m; ++i) {
        int u = 0;
        int v = 0;
        long long w = 0;
        std::cin >> u >> v >> w;
        --u;
        --v;
        graph.addEdge(u, v, w);
        edges.push_back(InputEdge{u, v, w});
    }

    const std::vector<graphlib::Weight> dist = graphlib::Dijkstra().solve(graph, s - 1).dist;

    // tight[i] = 0：不在最短路 DAG 上；1：u -> v；2：v -> u。
    std::vector<char> tight(m, 0);
    std::vector<int> head(m, 0);
    std::vector<int> indeg(n, 0);
    for (int i = 0; i < m; ++i) {
        const InputEdge& e = edges[i];
        if (dist[e.u] != graphlib::INF && dist[e.u] + e.w == dist[e.v]) {
            tight[i] = 1;
            head[i] = e.v;
            ++indeg[e.v];
        } else if (dist[e.v] != graphlib::INF && dist[e.v] + e.w == dist[e.u]) {
            tight[i] = 2;
            head[i] = e.u;
            ++indeg[e.u];
        }
    }

    // 基础题：改大只影响“唯一最短路入边”，改小由 delta 决定。
    long long baseAnswer = 0;
    for (int i = 0; i < m; ++i) {
        const InputEdge& e = edges[i];
        if (tight[i] != 0 && indeg[head[i]] == 1 && M > e.w) {
            baseAnswer += M - e.w;
        }
        const long long delta = dist[e.u] > dist[e.v] ? dist[e.u] - dist[e.v] : dist[e.v] - dist[e.u];
        if (delta >= 2) {
            baseAnswer += std::min<long long>(delta - 1, M);
        }
    }

    int t = 0;
    if (!(std::cin >> t)) {
        std::cout << baseAnswer << '\n';
        return 0;
    }
    --t;

    const std::vector<graphlib::Weight> distToTarget = graphlib::Dijkstra().solve(graph, t).dist;
    const graphlib::Weight shortest = dist[t];

    // 进阶题·改大：只保留位于某条 s->t 最短路上的紧边，构成 H；
    // 这些边中“所有 s->t 最短路都要经过”的边正是 H 的桥。
    graphlib::Graph h(n);
    std::vector<int> hEdgeToOriginal;
    for (int i = 0; i < m; ++i) {
        if (tight[i] == 0) {
            continue;
        }
        const InputEdge& e = edges[i];
        const int u = tight[i] == 1 ? e.u : e.v;
        const int v = tight[i] == 1 ? e.v : e.u;
        if (dist[u] != graphlib::INF && distToTarget[v] != graphlib::INF &&
            dist[u] + e.w + distToTarget[v] == shortest) {
            h.addEdge(u, v, e.w);
            hEdgeToOriginal.push_back(i);
        }
    }

    long long answer = 0;
    const graphlib::BridgesResult bridges = graphlib::Bridges().solve(h);
    for (const int edgeId : bridges.edgeIds) {
        const graphlib::Weight w = edges[hEdgeToOriginal[edgeId]].w;
        if (M > w) {
            answer += M - w;
        }
    }

    // 进阶题·改小：经过第 i 条边的新 s->t 路长度为
    //   d[u] + x + dt[v]（或反方向），故 T = max(D-d[u]-dt[v], D-d[v]-dt[u])，
    //   x < T 时距离变小，贡献 min(M, T-1)。
    for (int i = 0; i < m; ++i) {
        const InputEdge& e = edges[i];
        const long long first = shortest - dist[e.u] - distToTarget[e.v];
        const long long second = shortest - dist[e.v] - distToTarget[e.u];
        const long long threshold = std::max(first, second);
        if (threshold >= 2) {
            answer += std::min<long long>(threshold - 1, M);
        }
    }

    std::cout << answer << '\n';
    return 0;
}