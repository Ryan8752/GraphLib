#include "graphlib/shortest_path/faster_apsp.hpp"

#include <cstddef>
#include <utility>

#include "apsp_common.hpp"

namespace graphlib {
namespace {

APSPResult fasterAllPairs(DistanceMatrix initial) {
    const int n = static_cast<int>(initial.size());
    if (n <= 1) {
        APSPResult result;
        result.dist = std::move(initial);
        return result;
    }

    long long coveredEdges = 1;
    while (coveredEdges < static_cast<long long>(n) - 1) {
        initial = detail::extendDistanceMatrices(initial, initial);
        coveredEdges *= 2;
    }

    APSPResult result;
    result.dist = std::move(initial);
    return result;
}

}  // namespace

APSPResult FasterAPSP::solve(const Graph& g) const {
    return fasterAllPairs(detail::makeUndirectedWeightMatrix(g));
}

APSPResult FasterAPSP::solve(const Digraph& g) const {
    return fasterAllPairs(detail::makeDirectedWeightMatrix(g));
}

}  // namespace graphlib
