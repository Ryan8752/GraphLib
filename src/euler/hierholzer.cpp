#include "graphlib/euler/hierholzer.hpp"

#include <cstddef>
#include <vector>

namespace graphlib {

EulerResult HierholzerEulerTrail::solve(const Graph& g) const {
    const int n = g.vertexCount();
    const int m = g.edgeCount();

    EulerResult result;
    const EulerTrailAnalysis analysis = analyzeEulerTrail(g);
    if (!analysis.hasEulerTrail) {
        return result;
    }

    result.exists = true;
    if (m == 0) {
        if (n > 0) {
            result.vertices.push_back(0);
        }
        return result;
    }

    std::vector<char> usedEdge(static_cast<std::size_t>(m), 0);
    std::vector<int> nextIndex(static_cast<std::size_t>(n), 0);
    std::vector<int> vertexStack;
    std::vector<int> edgeStack;
    std::vector<int> reversedVertices;
    std::vector<int> reversedEdges;
    vertexStack.reserve(static_cast<std::size_t>(m) + 1);
    edgeStack.reserve(static_cast<std::size_t>(m));
    reversedVertices.reserve(static_cast<std::size_t>(m) + 1);
    reversedEdges.reserve(static_cast<std::size_t>(m));

    vertexStack.push_back(analysis.startVertex);
    while (!vertexStack.empty()) {
        const int u = vertexStack.back();
        const std::vector<EdgeRef>& adj = g.adjacent(u);
        int& cursor = nextIndex[static_cast<std::size_t>(u)];
        while (cursor < static_cast<int>(adj.size()) &&
               usedEdge[static_cast<std::size_t>(adj[static_cast<std::size_t>(cursor)].edgeId)] != 0) {
            ++cursor;
        }

        if (cursor < static_cast<int>(adj.size())) {
            const EdgeRef ref = adj[static_cast<std::size_t>(cursor++)];
            usedEdge[static_cast<std::size_t>(ref.edgeId)] = 1;
            edgeStack.push_back(ref.edgeId);
            vertexStack.push_back(ref.to);
        } else {
            reversedVertices.push_back(u);
            vertexStack.pop_back();
            if (!edgeStack.empty()) {
                reversedEdges.push_back(edgeStack.back());
                edgeStack.pop_back();
            }
        }
    }

    result.vertices.assign(reversedVertices.rbegin(), reversedVertices.rend());
    result.edgeIds.assign(reversedEdges.rbegin(), reversedEdges.rend());

    if (result.edgeIds.size() != static_cast<std::size_t>(m)) {
        result.exists = false;
        result.vertices.clear();
        result.edgeIds.clear();
    }
    return result;
}

}  // namespace graphlib
