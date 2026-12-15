#include "graphlib/coloring/greedy_vertex_coloring.hpp"

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace graphlib {

VertexColoringResult GreedyVertexColoring::solve(const Graph& g) const {
    const int n = g.vertexCount();
    VertexColoringResult result;
    result.color.assign(static_cast<std::size_t>(n), 0);

    for (int edgeId = 0; edgeId < g.edgeCount(); ++edgeId) {
        const Edge& edge = g.edge(edgeId);
        if (edge.u == edge.v) {
            throw std::invalid_argument("GreedyVertexColoring does not support self-loops");
        }
    }
    if (n == 0) {
        return result;
    }

    std::vector<int> order(static_cast<std::size_t>(n));
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int a, int b) {
        const int da = g.degree(a);
        const int db = g.degree(b);
        if (da != db) {
            return da > db;
        }
        return a < b;
    });

    std::vector<int> usedByNeighbor(static_cast<std::size_t>(n + 2), 0);
    int maxColor = 0;
    for (int v : order) {
        std::fill(usedByNeighbor.begin(), usedByNeighbor.end(), 0);
        for (const EdgeRef& ref : g.adjacent(v)) {
            const int neighborColor = result.color[static_cast<std::size_t>(ref.to)];
            if (neighborColor > 0) {
                usedByNeighbor[static_cast<std::size_t>(neighborColor)] = 1;
            }
        }

        int color = 1;
        while (color < static_cast<int>(usedByNeighbor.size()) &&
               usedByNeighbor[static_cast<std::size_t>(color)] != 0) {
            ++color;
        }
        result.color[static_cast<std::size_t>(v)] = color;
        maxColor = std::max(maxColor, color);
    }

    // 按算法 9.5 的伪代码：保留每个顶点实际分配到的颜色标签，不按顶点编号重排。
    // 贪心使用最小可用正整数，因此颜色标签天然连续，最大标签即颜色数。
    result.colorCount = maxColor;
    return result;
}

}  // namespace graphlib
