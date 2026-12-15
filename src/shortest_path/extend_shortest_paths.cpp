#include "graphlib/shortest_path/extend_shortest_paths.hpp"

#include <stdexcept>
#include <string>

#include "apsp_common.hpp"

namespace graphlib {

DistanceMatrix ExtendShortestPaths::extend(const DistanceMatrix& left, const DistanceMatrix& right) {
    detail::validateSquareMatrix(left, "ExtendShortestPaths");
    detail::validateSquareMatrix(right, "ExtendShortestPaths");
    if (left.size() != right.size()) {
        throw std::invalid_argument(std::string("ExtendShortestPaths: matrix dimensions differ: ") +
                                    std::to_string(left.size()) + " vs " + std::to_string(right.size()));
    }
    return detail::extendDistanceMatrices(left, right);
}

}  // namespace graphlib
