#include "graphlib/shortest_path/slow_apsp.hpp"

#include <cstddef>
#include <utility>

#include "apsp_common.hpp"

namespace graphlib {
namespace {

APSPResult slowAllPairs(DistanceMatrix initial) {
    const int n = static_cast<int>(initial.size());
    if (n <= 1) {
        APSPResult result;
        result.dist = std::move(initial);
        return result;
    }

    const DistanceMatrix weight = initial;
    for (int m = 2; m <= n - 1; ++m) {
        initial = detail::extendDistanceMatrices(initial, weight);
    }

    APSPResult result;
    result.dist = std::move(initial);
    return result;
}

}  // namespace

APSPResult SlowAPSP::solve(const Graph& g) const {
    return slowAllPairs(detail::makeUndirectedWeightMatrix(g));
}

APSPResult SlowAPSP::solve(const Digraph& g) const {
    return slowAllPairs(detail::makeDirectedWeightMatrix(g));
}

}  // namespace graphlib
