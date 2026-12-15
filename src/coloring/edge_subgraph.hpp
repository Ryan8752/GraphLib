#pragma once

#include <cstddef>
#include <vector>

#include "graphlib/core/graph.hpp"

namespace graphlib {
namespace detail {

/// @brief 只含一部分原图边的子图，以及“子图边编号 -> 原图边编号”的映射。
struct EdgeSubgraph {
    Graph graph;
    std::vector<int> originalEdgeIds;  ///< 子图边编号 -> 原图边编号
};

/// @brief 按显式边编号列表构造保留全部顶点的子图，边权置 0，并记录编号映射。
inline EdgeSubgraph makeEdgeSubgraph(const Graph& g, const std::vector<int>& edgeIds) {
    EdgeSubgraph result;
    result.graph = Graph(g.vertexCount());
    result.originalEdgeIds.reserve(edgeIds.size());
    for (int edgeId : edgeIds) {
        const Edge& edge = g.edge(edgeId);
        result.graph.addEdge(edge.u, edge.v, 0);
        result.originalEdgeIds.push_back(edgeId);
    }
    return result;
}

/// @brief 按 keepEdge 掩码构造保留全部顶点的子图，并记录边编号映射。
inline EdgeSubgraph makeEdgeSubgraph(const Graph& g, const std::vector<char>& keepEdge) {
    std::vector<int> edgeIds;
    edgeIds.reserve(static_cast<std::size_t>(g.edgeCount()));
    for (int edgeId = 0; edgeId < g.edgeCount(); ++edgeId) {
        if (keepEdge[static_cast<std::size_t>(edgeId)] != 0) {
            edgeIds.push_back(edgeId);
        }
    }
    return makeEdgeSubgraph(g, edgeIds);
}

}  // namespace detail
}  // namespace graphlib