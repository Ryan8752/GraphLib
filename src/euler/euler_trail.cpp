#include "graphlib/euler/euler_trail.hpp"

#include "graphlib/core/dsu.hpp"

#include <cstddef>
#include <vector>

namespace graphlib {

EulerTrailAnalysis analyzeEulerTrail(const Graph& g) {
    const int n = g.vertexCount();
    const int m = g.edgeCount();

    EulerTrailAnalysis result;
    if (m == 0) {
        // 无边图视为存在空欧拉迹；n > 0 时给一个确定性的空迹起点。
        result.hasEulerTrail = true;
        result.isCircuit = true;
        result.startVertex = n > 0 ? 0 : -1;
        return result;
    }

    DSU dsu(n);
    std::vector<char> incident(static_cast<std::size_t>(n), 0);
    for (int edgeId = 0; edgeId < m; ++edgeId) {
        const Edge& e = g.edge(edgeId);
        dsu.unite(e.u, e.v);
        incident[static_cast<std::size_t>(e.u)] = 1;
        incident[static_cast<std::size_t>(e.v)] = 1;
    }

    std::vector<char> rootSeen(static_cast<std::size_t>(n), 0);
    for (int v = 0; v < n; ++v) {
        if (incident[static_cast<std::size_t>(v)] != 0) {
            rootSeen[static_cast<std::size_t>(dsu.find(v))] = 1;
        }
    }
    int componentCount = 0;
    for (int v = 0; v < n; ++v) {
        if (rootSeen[static_cast<std::size_t>(v)] != 0) {
            ++componentCount;
        }
    }

    int firstNonIsolated = -1;
    std::vector<int> oddVertices;
    oddVertices.reserve(static_cast<std::size_t>(n));
    for (int v = 0; v < n; ++v) {
        if (incident[static_cast<std::size_t>(v)] != 0 && firstNonIsolated < 0) {
            firstNonIsolated = v;
        }
        if (g.degree(v) % 2 != 0) {
            oddVertices.push_back(v);
        }
    }

    result.oddVertices = oddVertices;
    result.edgeComponentCount = componentCount;
    result.hasEulerTrail = (oddVertices.empty() || oddVertices.size() == 2) && componentCount <= 1;
    result.isCircuit = result.hasEulerTrail && oddVertices.empty();
    if (result.hasEulerTrail) {
        result.startVertex = oddVertices.empty() ? firstNonIsolated : oddVertices.front();
    }
    return result;
}

}  // namespace graphlib
