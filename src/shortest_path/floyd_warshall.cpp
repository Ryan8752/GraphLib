#include "graphlib/shortest_path/floyd_warshall.hpp"

#include "apsp_common.hpp"

namespace graphlib {

APSPResult FloydWarshall::solve(const Graph& g) const {
    return detail::floydWarshallFromWeightMatrix(detail::makeUndirectedWeightMatrix(g));
}

APSPResult FloydWarshall::solve(const Digraph& g) const {
    return detail::floydWarshallFromWeightMatrix(detail::makeDirectedWeightMatrix(g));
}

}  // namespace graphlib
