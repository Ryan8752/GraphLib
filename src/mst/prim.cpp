#include "graphlib/mst/prim.hpp"

#include <cstddef>
#include <queue>
#include <vector>

#include "mst_common.hpp"

namespace graphlib {
namespace {

struct PrimCandidate {
    Weight key = 0;
    int vertex = -1;
};

struct PrimCandidateGreater {
    bool operator()(const PrimCandidate& lhs, const PrimCandidate& rhs) const {
        if (lhs.key != rhs.key) {
            return lhs.key > rhs.key;
        }
        return lhs.vertex > rhs.vertex;
    }
};

}  // namespace

MSTResult PrimMST::solve(const Graph& g) const {
    const int n = g.vertexCount();
    MSTResult result;
    if (n == 0) {
        // 空图按平凡连通处理：没有边，总权为 0。
        return result;
    }

    std::vector<char> inTree(static_cast<std::size_t>(n), 0);
    std::vector<char> hasBest(static_cast<std::size_t>(n), 0);
    std::vector<Weight> best(static_cast<std::size_t>(n), 0);
    std::vector<int> bestEdge(static_cast<std::size_t>(n), -1);

    std::priority_queue<PrimCandidate, std::vector<PrimCandidate>, PrimCandidateGreater> queue;
    int componentCount = 0;

    for (int start = 0; start < n; ++start) {
        if (inTree[static_cast<std::size_t>(start)] != 0) {
            continue;
        }

        ++componentCount;
        hasBest[static_cast<std::size_t>(start)] = 1;
        best[static_cast<std::size_t>(start)] = 0;
        bestEdge[static_cast<std::size_t>(start)] = -1;
        queue.push(PrimCandidate{0, start});

        while (!queue.empty()) {
            const PrimCandidate current = queue.top();
            queue.pop();

            const int v = current.vertex;
            const std::size_t vIndex = static_cast<std::size_t>(v);
            if (inTree[vIndex] != 0 || hasBest[vIndex] == 0 || current.key != best[vIndex]) {
                continue;
            }
            inTree[vIndex] = 1;

            const int parentEdge = bestEdge[vIndex];
            if (parentEdge != -1) {
                const Edge& edge = g.edge(parentEdge);
                result.edgeIds.push_back(parentEdge);
                result.totalWeight = detail::checkedAddWeight(result.totalWeight, edge.w);
            }

            for (const EdgeRef& ref : g.adjacent(v)) {
                const int to = ref.to;
                const std::size_t toIndex = static_cast<std::size_t>(to);
                if (to == v || inTree[toIndex] != 0) {
                    continue;
                }

                const Edge& edge = g.edge(ref.edgeId);
                const bool improves =
                    hasBest[toIndex] == 0 || edge.w < best[toIndex] ||
                    (edge.w == best[toIndex] &&
                     (bestEdge[toIndex] == -1 || ref.edgeId < bestEdge[toIndex]));
                if (!improves) {
                    continue;
                }

                hasBest[toIndex] = 1;
                best[toIndex] = edge.w;
                bestEdge[toIndex] = ref.edgeId;
                queue.push(PrimCandidate{edge.w, to});
            }
        }
    }

    result.connected = componentCount == 1;
    return result;
}

}  // namespace graphlib
