// =============================================================================
// graphlib gallery：用统一接口演示 6 个算法
// -----------------------------------------------------------------------------
// 这个示例刻意通过抽象接口调用算法（ShortestPathSolver / MSTAlgorithm /
// MatchingSolver / EdgeColoringSolver），展示库的多态用法；具体算法可以在
// 不改调用代码的情况下替换成 BellmanFord、Kruskal、Hungarian、MishraGries 等。
// =============================================================================

#include <iostream>
#include <vector>

#include "graphlib/coloring/dcec.hpp"
#include "graphlib/core/graph.hpp"
#include "graphlib/matching/hopcroft_karp.hpp"
#include "graphlib/mst/prim.hpp"
#include "graphlib/planarity/dmp.hpp"
#include "graphlib/shortest_path/dijkstra.hpp"
#include "graphlib/traversal/bfs.hpp"

namespace {

graphlib::Graph makeWeightedGraph() {
    graphlib::Graph g(6);
    g.addEdge(0, 1, 4);
    g.addEdge(0, 2, 1);
    g.addEdge(1, 2, 2);
    g.addEdge(1, 3, 5);
    g.addEdge(2, 3, 8);
    g.addEdge(2, 4, 10);
    g.addEdge(3, 4, 2);
    g.addEdge(3, 5, 6);
    g.addEdge(4, 5, 3);
    return g;
}

graphlib::Graph makeBipartiteGraph() {
    graphlib::Graph g(6);
    g.addEdge(0, 3);
    g.addEdge(0, 4);
    g.addEdge(1, 3);
    g.addEdge(1, 4);
    g.addEdge(1, 5);
    g.addEdge(2, 4);
    g.addEdge(2, 5);
    return g;
}

graphlib::Graph makeCompleteGraph(int n) {
    graphlib::Graph g(n);
    for (int u = 0; u < n; ++u) {
        for (int v = u + 1; v < n; ++v) {
            g.addEdge(u, v);
        }
    }
    return g;
}

void printDistances(const std::vector<graphlib::Weight>& dist) {
    for (std::size_t i = 0; i < dist.size(); ++i) {
        if (i != 0) {
            std::cout << ' ';
        }
        if (dist[i] == graphlib::INF) {
            std::cout << "INF";
        } else {
            std::cout << dist[i];
        }
    }
    std::cout << '\n';
}

}  // namespace

int main() {
    const graphlib::Graph weighted = makeWeightedGraph();

    std::cout << "=== graphlib gallery ===\n\n";

    std::cout << "[1] BFS from 0\n";
    const graphlib::BFSResult bfs = graphlib::BreadthFirstSearch().solve(weighted, 0);
    std::cout << "dist:  ";
    for (std::size_t i = 0; i < bfs.dist.size(); ++i) {
        std::cout << (i == 0 ? "" : " ") << bfs.dist[i];
    }
    std::cout << "\norder: ";
    for (std::size_t i = 0; i < bfs.order.size(); ++i) {
        std::cout << (i == 0 ? "" : " ") << bfs.order[i];
    }
    std::cout << "\n\n";

    std::cout << "[2] Dijkstra from 0 (through ShortestPathSolver)\n";
    const graphlib::ShortestPathSolver& shortestPath = graphlib::Dijkstra();
    const graphlib::ShortestPathResult dijkstra = shortestPath.solve(weighted, 0);
    std::cout << "dist:  ";
    printDistances(dijkstra.dist);
    std::cout << '\n';

    std::cout << "[3] Prim MST (through MSTAlgorithm)\n";
    const graphlib::MSTAlgorithm& mst = graphlib::PrimMST();
    const graphlib::MSTResult tree = mst.solve(weighted);
    std::cout << "total weight: " << tree.totalWeight << "\n";
    std::cout << "edges: ";
    for (std::size_t i = 0; i < tree.edgeIds.size(); ++i) {
        const graphlib::Edge& e = weighted.edges()[tree.edgeIds[i]];
        std::cout << (i == 0 ? "" : " ") << e.u << '-' << e.v << '(' << e.w << ')';
    }
    std::cout << "\n\n";

    const graphlib::Graph bipartite = makeBipartiteGraph();

    std::cout << "[4] Hopcroft-Karp maximum matching (through MatchingSolver)\n";
    const graphlib::MatchingSolver& matcher = graphlib::HopcroftKarpMatcher();
    const graphlib::MatchingResult matching = matcher.solve(bipartite);
    std::cout << "size: " << matching.size << "\n";
    std::cout << "pairs:";
    for (int u = 0; u < 3; ++u) {
        if (matching.match[u] != -1) {
            std::cout << ' ' << u << '-' << matching.match[u];
        }
    }
    std::cout << "\n\n";

    std::cout << "[5] DCEC edge coloring (through EdgeColoringSolver)\n";
    const graphlib::EdgeColoringSolver& colorer = graphlib::DCEC();
    const graphlib::EdgeColoringResult coloring = colorer.solve(bipartite);
    std::cout << "colors used: " << coloring.colorCount << "\n";
    std::cout << "edge colors:";
    for (std::size_t i = 0; i < bipartite.edges().size(); ++i) {
        const graphlib::Edge& e = bipartite.edges()[i];
        std::cout << ' ' << e.u << '-' << e.v << ':' << coloring.color[i];
    }
    std::cout << "\n\n";

    std::cout << "[6] DMP planarity\n";
    const graphlib::PlanarityResult k4 = graphlib::DMPPlanarityTester().solve(makeCompleteGraph(4));
    const graphlib::PlanarityResult k5 = graphlib::DMPPlanarityTester().solve(makeCompleteGraph(5));
    std::cout << "K4: " << (k4.isPlanar ? "planar" : "not planar") << "\n";
    std::cout << "K5: " << (k5.isPlanar ? "planar" : "not planar") << "\n";

    return 0;
}