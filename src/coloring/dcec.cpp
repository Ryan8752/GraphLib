#include "graphlib/coloring/dcec.hpp"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <stdexcept>
#include <vector>

#include "../matching/matching_common.hpp"
#include "edge_subgraph.hpp"
#include "graphlib/coloring/mdmatching.hpp"
#include "graphlib/euler/euler_partition.hpp"

namespace graphlib {
namespace {

int maxDegreeOfEdges(const Graph& g, const std::vector<int>& edgeIds) {
    std::vector<int> degree(static_cast<std::size_t>(g.vertexCount()), 0);
    for (int edgeId : edgeIds) {
        const Edge& edge = g.edge(edgeId);
        ++degree[static_cast<std::size_t>(edge.u)];
        ++degree[static_cast<std::size_t>(edge.v)];
    }
    int delta = 0;
    for (int value : degree) {
        delta = std::max(delta, value);
    }
    return delta;
}

/// @brief 用 EulerPartition 把边集按每条极长迹上的奇偶位置分成 E1/E2。
void splitByEulerPartition(const Graph& g, const std::vector<int>& edgeIds,
                           std::vector<int>& e1, std::vector<int>& e2) {
    if (edgeIds.empty()) {
        return;
    }
    const detail::EdgeSubgraph subgraph = detail::makeEdgeSubgraph(g, edgeIds);
    const EulerPartitionResult partition = EulerPartition{}.solve(subgraph.graph);
    for (const EulerTrailSegment& trail : partition.trails) {
        for (std::size_t i = 0; i < trail.edgeIds.size(); ++i) {
            const int original =
                subgraph.originalEdgeIds[static_cast<std::size_t>(trail.edgeIds[i])];
            if (i % 2 == 0) {
                e1.push_back(original);
            } else {
                e2.push_back(original);
            }
        }
    }
}

}  // namespace

EdgeColoringResult DCEC::solve(const Graph& g) const {
    const detail::Bipartition partition = detail::makeAutoBipartition(g);
    EdgeColoringResult result;
    result.color.assign(static_cast<std::size_t>(g.edgeCount()), 0);

    if (g.edgeCount() == 0) {
        return result;
    }

    std::vector<int> allEdges;
    allEdges.reserve(static_cast<std::size_t>(g.edgeCount()));
    for (int edgeId = 0; edgeId < g.edgeCount(); ++edgeId) {
        allEdges.push_back(edgeId);
    }

    // 递归染色；baseColor 是当前子问题颜色区间的第一个颜色。
    std::function<void(const std::vector<int>&, int)> colorSubset =
        [&](const std::vector<int>& edgeIds, int baseColor) {
            if (edgeIds.empty()) {
                return;
            }
            const int delta = maxDegreeOfEdges(g, edgeIds);
            if (delta == 0) {
                return;
            }
            if (delta == 1) {
                for (int edgeId : edgeIds) {
                    result.color[static_cast<std::size_t>(edgeId)] = baseColor;
                }
                return;
            }

            if (delta % 2 == 0) {
                std::vector<int> e1;
                std::vector<int> e2;
                splitByEulerPartition(g, edgeIds, e1, e2);
                colorSubset(e1, baseColor);
                colorSubset(e2, baseColor + delta / 2);
                return;
            }

            // Δ 为奇数：先取一个使最大度降为 Δ−1 的匹配，匹配边独占一种颜色。
            const detail::EdgeSubgraph subgraph = detail::makeEdgeSubgraph(g, edgeIds);
            const MatchingResult matching =
                MDMatching{}.solve(subgraph.graph, partition.left, partition.right);
            if (matching.edgeIds.empty()) {
                throw std::logic_error("DCEC: MDMatching returned an empty matching");
            }

            std::vector<char> inMatching(static_cast<std::size_t>(g.edgeCount()), 0);
            for (int subEdgeId : matching.edgeIds) {
                const int original =
                    subgraph.originalEdgeIds[static_cast<std::size_t>(subEdgeId)];
                inMatching[static_cast<std::size_t>(original)] = 1;
                result.color[static_cast<std::size_t>(original)] = baseColor;
            }

            std::vector<int> remaining;
            remaining.reserve(edgeIds.size() - matching.edgeIds.size());
            for (int edgeId : edgeIds) {
                if (inMatching[static_cast<std::size_t>(edgeId)] == 0) {
                    remaining.push_back(edgeId);
                }
            }

            std::vector<int> e1;
            std::vector<int> e2;
            splitByEulerPartition(g, remaining, e1, e2);
            const int half = (delta - 1) / 2;
            colorSubset(e1, baseColor + 1);
            colorSubset(e2, baseColor + 1 + half);
        };

    colorSubset(allEdges, 1);

    int maxColor = 0;
    for (int color : result.color) {
        if (color <= 0) {
            throw std::logic_error("DCEC: an edge was left uncolored");
        }
        maxColor = std::max(maxColor, color);
    }
    result.colorCount = maxColor;
    return result;
}

}  // namespace graphlib
