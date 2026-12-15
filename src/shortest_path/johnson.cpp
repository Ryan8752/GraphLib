#include "graphlib/shortest_path/johnson.hpp"

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "apsp_common.hpp"

namespace graphlib {
namespace {

/// @brief 安全减法：等价于 a + (-b)，并检查 LLONG_MIN 取反溢出。
bool trySubtractWeight(Weight a, Weight b, Weight& out) {
    if (b == std::numeric_limits<Weight>::min()) {
        return false;
    }
    return detail::tryAddWeight(a, -b, out);
}

APSPResult johnsonFromAdjacency(const detail::WeightedAdjacency& adjacency) {
    const int n = static_cast<int>(adjacency.size());
    APSPResult result;
    result.dist = makeDistanceMatrix(n, INF);
    if (n == 0) {
        return result;
    }

    // G' = G + 虚拟源点 s；s -> v 的权为 0。Bellman–Ford 在这里同时检测
    // 任意位置的负环（因为 s 可达所有顶点）。
    detail::WeightedAdjacency augmented(static_cast<std::size_t>(n) + 1);
    for (int u = 0; u < n; ++u) {
        augmented[static_cast<std::size_t>(u)] = adjacency[static_cast<std::size_t>(u)];
    }
    for (int v = 0; v < n; ++v) {
        augmented[static_cast<std::size_t>(n)].push_back(detail::WeightedArc{v, 0, -1});
    }

    const ShortestPathResult potentials = detail::bellmanFordFromAdjacency(augmented, n);
    if (potentials.hasNegativeCycle) {
        result.hasNegativeCycle = true;
        return result;
    }

    std::vector<Weight> h(static_cast<std::size_t>(n), 0);
    for (int v = 0; v < n; ++v) {
        h[static_cast<std::size_t>(v)] = potentials.dist[static_cast<std::size_t>(v)];
        if (h[static_cast<std::size_t>(v)] == INF) {
            throw std::invalid_argument("JohnsonAPSP: failed to compute a finite potential");
        }
    }

    // 重赋权：w'(u,v) = w(u,v) + h(u) - h(v)。
    detail::WeightedAdjacency reduced(static_cast<std::size_t>(n));
    for (int u = 0; u < n; ++u) {
        for (const detail::WeightedArc& arc : adjacency[static_cast<std::size_t>(u)]) {
            if (arc.weight == INF) {
                continue;
            }
            Weight withPotential = 0;
            if (!detail::tryAddWeight(arc.weight, h[static_cast<std::size_t>(u)], withPotential)) {
                throw std::overflow_error("JohnsonAPSP: weight overflow while reweighting");
            }
            Weight reducedWeight = 0;
            if (!trySubtractWeight(withPotential, h[static_cast<std::size_t>(arc.to)], reducedWeight)) {
                throw std::overflow_error("JohnsonAPSP: weight overflow while reweighting");
            }
            if (reducedWeight < 0) {
                throw std::invalid_argument("JohnsonAPSP: reweighting produced a negative edge");
            }
            reduced[static_cast<std::size_t>(u)].push_back(
                detail::WeightedArc{arc.to, reducedWeight, arc.id});
        }
    }

    for (int source = 0; source < n; ++source) {
        const ShortestPathResult shortest = detail::dijkstraFromAdjacency(reduced, source);
        for (int target = 0; target < n; ++target) {
            if (shortest.dist[static_cast<std::size_t>(target)] == INF) {
                continue;
            }
            Weight withPotential = 0;
            if (!detail::tryAddWeight(shortest.dist[static_cast<std::size_t>(target)],
                                      h[static_cast<std::size_t>(target)], withPotential)) {
                throw std::overflow_error("JohnsonAPSP: weight overflow while restoring distances");
            }
            Weight actualDistance = 0;
            if (!trySubtractWeight(withPotential, h[static_cast<std::size_t>(source)], actualDistance)) {
                throw std::overflow_error("JohnsonAPSP: weight overflow while restoring distances");
            }
            result.dist[static_cast<std::size_t>(source)][static_cast<std::size_t>(target)] = actualDistance;
        }
    }
    return result;
}

}  // namespace

APSPResult JohnsonAPSP::solve(const Graph& g) const {
    return johnsonFromAdjacency(detail::makeUndirectedAdjacency(g));
}

APSPResult JohnsonAPSP::solve(const Digraph& g) const {
    return johnsonFromAdjacency(detail::makeDirectedAdjacency(g));
}

}  // namespace graphlib
