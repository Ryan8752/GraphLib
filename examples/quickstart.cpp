#include <cstddef>
#include <iostream>

#include "graphlib/core/dsu.hpp"
#include "graphlib/core/graph.hpp"

int main() {
    graphlib::Graph g(5);
    g.addEdge(0, 1, 2);
    g.addEdge(1, 2, 3);
    g.addEdge(2, 3, 1);
    g.addEdge(3, 4, 4);
    g.addEdge(4, 0, 5);

    std::cout << "graphlib demo\n";
    std::cout << "vertices: " << g.vertexCount() << ", edges: " << g.edgeCount() << '\n';
    std::cout << "isSimple: " << (g.isSimple() ? "true" : "false") << '\n';

    const std::vector<graphlib::Edge>& edges = g.edges();
    for (std::size_t i = 0; i < edges.size(); ++i) {
        std::cout << "  edge " << i << ": " << edges[i].u << " -- " << edges[i].v << " (w=" << edges[i].w << ")\n";
    }

    graphlib::DSU dsu(g.vertexCount());
    for (const graphlib::Edge& e : g.edges()) {
        dsu.unite(e.u, e.v);
    }
    std::cout << "DSU components: " << dsu.componentCount() << '\n';

    const graphlib::Graph triangle = g.vertexInduced({0, 1, 2});
    std::cout << "induced on {0,1,2}: " << triangle.vertexCount() << " vertices, " << triangle.edgeCount()
              << " edges\n";
    return 0;
}
