#include "graphlib/shortest_path/transitive_closure.hpp"

#include <cstddef>
#include <utility>
#include <vector>

namespace graphlib {
namespace {

BooleanMatrix transitiveClosure(BooleanMatrix reachable) {
    const std::size_t n = reachable.size();
    for (std::size_t k = 0; k < n; ++k) {
        for (std::size_t i = 0; i < n; ++i) {
            if (reachable[i][k] == 0) {
                continue;
            }
            for (std::size_t j = 0; j < n; ++j) {
                if (reachable[k][j] != 0) {
                    reachable[i][j] = 1;
                }
            }
        }
    }
    return reachable;
}

}  // namespace

TransitiveClosureResult TransitiveClosure::solve(const Graph& g) const {
    const int n = g.vertexCount();
    BooleanMatrix reachable(static_cast<std::size_t>(n), std::vector<char>(static_cast<std::size_t>(n), 0));
    for (int i = 0; i < n; ++i) {
        reachable[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)] = 1;
    }
    for (const Edge& edge : g.edges()) {
        reachable[static_cast<std::size_t>(edge.u)][static_cast<std::size_t>(edge.v)] = 1;
        reachable[static_cast<std::size_t>(edge.v)][static_cast<std::size_t>(edge.u)] = 1;
    }

    TransitiveClosureResult result;
    result.reachable = transitiveClosure(std::move(reachable));
    return result;
}

TransitiveClosureResult TransitiveClosure::solve(const Digraph& g) const {
    const int n = g.vertexCount();
    BooleanMatrix reachable(static_cast<std::size_t>(n), std::vector<char>(static_cast<std::size_t>(n), 0));
    for (int i = 0; i < n; ++i) {
        reachable[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)] = 1;
    }
    for (const Arc& arc : g.arcs()) {
        reachable[static_cast<std::size_t>(arc.from)][static_cast<std::size_t>(arc.to)] = 1;
    }

    TransitiveClosureResult result;
    result.reachable = transitiveClosure(std::move(reachable));
    return result;
}

}  // namespace graphlib
