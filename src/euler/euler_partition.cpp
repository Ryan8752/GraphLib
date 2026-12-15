#include "graphlib/euler/euler_partition.hpp"

#include <cstddef>
#include <set>
#include <utility>
#include <vector>

namespace graphlib {

EulerPartitionResult EulerPartition::solve(const Graph& g) const {
    const int n = g.vertexCount();
    const int m = g.edgeCount();

    EulerPartitionResult result;
    if (m == 0) {
        return result;
    }

    std::vector<char> usedEdge(static_cast<std::size_t>(m), 0);
    std::vector<int> remainingDegree(static_cast<std::size_t>(n), 0);
    std::vector<int> nextIndex(static_cast<std::size_t>(n), 0);
    std::set<int> oddVertices;     // 剩余度数为奇数的顶点
    std::set<int> activeVertices;  // 剩余度数 > 0 的顶点

    for (int v = 0; v < n; ++v) {
        remainingDegree[static_cast<std::size_t>(v)] = g.degree(v);
        if (remainingDegree[static_cast<std::size_t>(v)] > 0) {
            activeVertices.insert(v);
        }
        if (remainingDegree[static_cast<std::size_t>(v)] % 2 != 0) {
            oddVertices.insert(v);
        }
    }

    // 普通边让两个端点的度数各减 1，奇偶性翻转。
    const auto decreaseByOne = [&](int v) {
        const std::size_t index = static_cast<std::size_t>(v);
        if (remainingDegree[index] % 2 != 0) {
            oddVertices.erase(v);
        } else {
            oddVertices.insert(v);
        }
        --remainingDegree[index];
        if (remainingDegree[index] == 0) {
            activeVertices.erase(v);
        }
    };

    while (!activeVertices.empty()) {
        const int start = !oddVertices.empty() ? *oddVertices.begin() : *activeVertices.begin();

        EulerTrailSegment segment;
        segment.vertices.push_back(start);
        int current = start;

        while (true) {
            const std::vector<EdgeRef>& adj = g.adjacent(current);
            int& cursor = nextIndex[static_cast<std::size_t>(current)];
            while (cursor < static_cast<int>(adj.size()) &&
                   usedEdge[static_cast<std::size_t>(adj[static_cast<std::size_t>(cursor)].edgeId)] != 0) {
                ++cursor;
            }
            if (cursor >= static_cast<int>(adj.size())) {
                break;
            }

            const EdgeRef ref = adj[static_cast<std::size_t>(cursor++)];
            usedEdge[static_cast<std::size_t>(ref.edgeId)] = 1;
            segment.edgeIds.push_back(ref.edgeId);

            if (ref.to == current) {
                // 自环消耗 2 度，奇偶性不变。
                remainingDegree[static_cast<std::size_t>(current)] -= 2;
                if (remainingDegree[static_cast<std::size_t>(current)] == 0) {
                    activeVertices.erase(current);
                }
            } else {
                decreaseByOne(current);
                decreaseByOne(ref.to);
            }

            current = ref.to;
            segment.vertices.push_back(current);
        }

        result.trails.push_back(std::move(segment));
    }

    return result;
}

}  // namespace graphlib
