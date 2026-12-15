#pragma once

#include <cstddef>
#include <stdexcept>
#include <vector>

#include "graphlib/core/graph.hpp"
#include "graphlib/traversal/bipartite.hpp"

namespace graphlib::detail {

/// @brief 二分图左右部划分；`side[v]` 为 0（左）/1（右）/-1（不参与）。
struct Bipartition {
    std::vector<int> left;
    std::vector<int> right;
    std::vector<int> side;
};

/// @brief 用 BipartiteChecker 自动二着色；非二分图抛 std::invalid_argument。
inline Bipartition makeAutoBipartition(const Graph& g) {
    const BipartiteResult colored = BipartiteChecker{}.solve(g);
    if (!colored.isBipartite) {
        throw std::invalid_argument("matching: graph must be bipartite");
    }

    Bipartition partition;
    partition.side = colored.color;
    for (int v = 0; v < g.vertexCount(); ++v) {
        if (partition.side[static_cast<std::size_t>(v)] == 0) {
            partition.left.push_back(v);
        } else {
            partition.right.push_back(v);
        }
    }
    return partition;
}

/// @brief 校验显式左右部划分，并要求每条边的端点分属两侧。
inline Bipartition makeExplicitBipartition(const Graph& g, const std::vector<int>& left,
                                           const std::vector<int>& right) {
    const int n = g.vertexCount();
    Bipartition partition;
    partition.side.assign(static_cast<std::size_t>(n), -1);

    const auto place = [&](int v, int side, std::vector<int>& destination) {
        if (v < 0 || v >= n) {
            throw std::invalid_argument("matching: partition vertex out of range");
        }
        if (partition.side[static_cast<std::size_t>(v)] != -1) {
            throw std::invalid_argument("matching: partition sets must be disjoint");
        }
        partition.side[static_cast<std::size_t>(v)] = side;
        destination.push_back(v);
    };

    for (int v : left) {
        place(v, 0, partition.left);
    }
    for (int v : right) {
        place(v, 1, partition.right);
    }

    for (const Edge& edge : g.edges()) {
        const int su = partition.side[static_cast<std::size_t>(edge.u)];
        const int sv = partition.side[static_cast<std::size_t>(edge.v)];
        if (su == -1 || sv == -1 || su == sv) {
            throw std::invalid_argument("matching: every edge must join left and right");
        }
    }
    return partition;
}

}  // namespace graphlib::detail
