// =============================================================================
// P1007 最短路（OJ 应用示例）
// -----------------------------------------------------------------------------
// 题意：无向正权图，起点 s。把某条边的边权改为 1..M 的整数，共 m*M 种方案，
//       统计有多少种会让 s 到所有点的距离向量发生变化。
//
// 本示例只负责 I/O 与 OJ 特有的计数逻辑，最短路本身调用 graphlib::Dijkstra。
// 计数依据：
//   把边按 d 值定向后，令 delta = d[v] - d[u]（d[u] <= d[v]）：
//   - 改小：x < delta 会让 d[v] 变小，贡献 delta - 1；
//   - 改大：只有该边是 v 的唯一最短路入边时才影响 d[v]，贡献 M - w。
// =============================================================================

#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

#include "graphlib/core/graph.hpp"
#include "graphlib/shortest_path/dijkstra.hpp"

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
    for (int i = 0; i < m; ++i) {
        int u = 0;
        int v = 0;
        long long w = 0;
        std::cin >> u >> v >> w;
        graph.addEdge(u - 1, v - 1, w);
    }

    const graphlib::ShortestPathResult sp = graphlib::Dijkstra().solve(graph, s - 1);
    const std::vector<graphlib::Weight>& dist = sp.dist;

    // cnt[v]：最短路 DAG 中以 v 为弧头的边数（平行边分别计数）。
    std::vector<int> cnt(n, 0);
    for (const graphlib::Edge& e : graph.edges()) {
        int u = e.u;
        int v = e.v;
        if (dist[u] > dist[v]) {
            std::swap(u, v);
        }
        if (dist[u] != graphlib::INF && dist[u] + e.w == dist[v]) {
            ++cnt[v];
        }
    }

    long long answer = 0;
    for (const graphlib::Edge& e : graph.edges()) {
        int u = e.u;
        int v = e.v;
        if (dist[u] > dist[v]) {
            std::swap(u, v);
        }
        if (dist[u] == graphlib::INF || dist[v] == graphlib::INF) {
            continue;
        }
        const long long delta = dist[v] - dist[u];
        if (delta >= 2) {
            answer += std::min<long long>(delta - 1, M);
        }
        if (dist[u] + e.w == dist[v] && cnt[v] == 1 && M > e.w) {
            answer += M - e.w;
        }
    }

    std::cout << answer << '\n';
    return 0;
}