#include "graphlib/euler/fleury.hpp"

#include "graphlib/traversal/bridges.hpp"

#include <algorithm>
#include <cstddef>
#include <vector>

namespace graphlib {

EulerResult FleuryEulerTrail::solve(const Graph& g) const {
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

    int current = analysis.startVertex;
    result.vertices.push_back(current);
    result.vertices.reserve(static_cast<std::size_t>(m) + 1);
    result.edgeIds.reserve(static_cast<std::size_t>(m));

    std::vector<char> usedEdge(static_cast<std::size_t>(m), 0);
    std::vector<int> unusedEdgeIds;
    unusedEdgeIds.reserve(static_cast<std::size_t>(m));
    std::vector<int> originalToResidualEdge(static_cast<std::size_t>(m), -1);

    for (int step = 0; step < m; ++step) {
        // 构造剩余图；edgeInduced 保持边顺序，因此残量图边编号 i 对应 unusedEdgeIds[i]。
        unusedEdgeIds.clear();
        for (int edgeId = 0; edgeId < m; ++edgeId) {
            if (usedEdge[static_cast<std::size_t>(edgeId)] == 0) {
                unusedEdgeIds.push_back(edgeId);
            }
        }
        std::fill(originalToResidualEdge.begin(), originalToResidualEdge.end(), -1);
        for (std::size_t i = 0; i < unusedEdgeIds.size(); ++i) {
            originalToResidualEdge[static_cast<std::size_t>(unusedEdgeIds[i])] = static_cast<int>(i);
        }

        const Graph residual = g.edgeInduced(unusedEdgeIds);
        const BridgesResult bridges = Bridges{}.solve(residual);

        // 优先选第一条非割边；全是割边时退回第一条剩余边。
        int chosenEdge = -1;
        int fallbackEdge = -1;
        for (const EdgeRef& ref : g.adjacent(current)) {
            if (usedEdge[static_cast<std::size_t>(ref.edgeId)] != 0) {
                continue;
            }
            if (fallbackEdge < 0) {
                fallbackEdge = ref.edgeId;
            }
            const int residualEdgeId = originalToResidualEdge[static_cast<std::size_t>(ref.edgeId)];
            if (residualEdgeId >= 0 && bridges.isBridge[static_cast<std::size_t>(residualEdgeId)] == 0) {
                chosenEdge = ref.edgeId;
                break;
            }
        }
        if (chosenEdge < 0) {
            chosenEdge = fallbackEdge;
        }
        if (chosenEdge < 0) {
            // 存在性判定保证不会发生；防御性返回无解。
            result.exists = false;
            result.vertices.clear();
            result.edgeIds.clear();
            return result;
        }

        usedEdge[static_cast<std::size_t>(chosenEdge)] = 1;
        result.edgeIds.push_back(chosenEdge);
        const Edge& edge = g.edge(chosenEdge);
        current = (edge.u == current) ? edge.v : edge.u;
        result.vertices.push_back(current);
    }

    if (result.edgeIds.size() != static_cast<std::size_t>(m)) {
        result.exists = false;
        result.vertices.clear();
        result.edgeIds.clear();
    }
    return result;
}

}  // namespace graphlib
