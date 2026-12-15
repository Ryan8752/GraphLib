#include "graphlib/coloring/mishra_gries.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include "coloring_common.hpp"

namespace graphlib {
namespace {

bool isFree(const Graph& g, const std::vector<int>& color, int v, int c) {
    for (const EdgeRef& ref : g.adjacent(v)) {
        if (color[static_cast<std::size_t>(ref.edgeId)] == c) {
            return false;
        }
    }
    return true;
}

int firstFreeColor(const Graph& g, const std::vector<int>& color, int v, int palette) {
    for (int c = 1; c <= palette; ++c) {
        if (isFree(g, color, v, c)) {
            return c;
        }
    }
    throw std::logic_error("MishraGriesEdgeColoring: no free color");
}

int edgeAt(const Graph& g, int u, int v) {
    for (const EdgeRef& ref : g.adjacent(u)) {
        if (ref.to == v) {
            return ref.edgeId;
        }
    }
    throw std::logic_error("MishraGriesEdgeColoring: fan edge not found");
}

/// @brief 若 u、v 有共同缺色，直接染色；这是扇构造前的快速路径。
bool tryDirectColor(const Graph& g, std::vector<int>& color, int edgeId, int u, int v,
                    int palette) {
    std::vector<char> usedU(static_cast<std::size_t>(palette + 1), 0);
    std::vector<char> usedV(static_cast<std::size_t>(palette + 1), 0);
    for (const EdgeRef& ref : g.adjacent(u)) {
        const int c = color[static_cast<std::size_t>(ref.edgeId)];
        if (c > 0) {
            usedU[static_cast<std::size_t>(c)] = 1;
        }
    }
    for (const EdgeRef& ref : g.adjacent(v)) {
        const int c = color[static_cast<std::size_t>(ref.edgeId)];
        if (c > 0) {
            usedV[static_cast<std::size_t>(c)] = 1;
        }
    }
    for (int c = 1; c <= palette; ++c) {
        if (usedU[static_cast<std::size_t>(c)] == 0 &&
            usedV[static_cast<std::size_t>(c)] == 0) {
            color[static_cast<std::size_t>(edgeId)] = c;
            return true;
        }
    }
    return false;
}

std::vector<int> buildMaximalFan(const Graph& g, const std::vector<int>& color, int u, int v,
                                 int palette) {
    const int n = g.vertexCount();
    std::vector<int> fan;
    fan.push_back(v);
    std::vector<char> inFan(static_cast<std::size_t>(n), 0);
    inFan[static_cast<std::size_t>(v)] = 1;

    while (true) {
        const int last = fan.back();
        int next = -1;
        for (int c = 1; c <= palette && next < 0; ++c) {
            if (!isFree(g, color, last, c)) {
                continue;
            }
            for (const EdgeRef& ref : g.adjacent(u)) {
                if (inFan[static_cast<std::size_t>(ref.to)] == 0 &&
                    color[static_cast<std::size_t>(ref.edgeId)] == c) {
                    next = ref.to;
                    break;
                }
            }
        }
        if (next < 0) {
            break;
        }
        fan.push_back(next);
        inFan[static_cast<std::size_t>(next)] = 1;
    }
    return fan;
}

/// @brief 反转以 u 为起点、颜色为 c/d 的极大交替路。
void invertAlternatingPath(const Graph& g, std::vector<int>& color, int u, int c, int d) {
    if (isFree(g, color, u, d)) {
        return;  // d 已是 u 的缺色，交替路为空。
    }

    const int n = g.vertexCount();
    const int m = g.edgeCount();
    std::vector<char> seenVertex(static_cast<std::size_t>(n), 0);
    std::vector<char> seenEdge(static_cast<std::size_t>(m), 0);
    seenVertex[static_cast<std::size_t>(u)] = 1;

    std::vector<int> path;
    int current = u;
    int expected = d;  // c 是 u 的缺色，因此第一条边只能是 d。
    while (true) {
        int nextEdge = -1;
        for (const EdgeRef& ref : g.adjacent(current)) {
            if (seenEdge[static_cast<std::size_t>(ref.edgeId)] == 0 &&
                color[static_cast<std::size_t>(ref.edgeId)] == expected) {
                nextEdge = ref.edgeId;
                break;
            }
        }
        if (nextEdge < 0) {
            break;
        }

        seenEdge[static_cast<std::size_t>(nextEdge)] = 1;
        path.push_back(nextEdge);
        const Edge& edge = g.edge(nextEdge);
        const int other = (edge.u == current) ? edge.v : edge.u;
        if (seenVertex[static_cast<std::size_t>(other)] != 0) {
            break;  // 正常输入不会成环；保留保护以避免死循环。
        }
        seenVertex[static_cast<std::size_t>(other)] = 1;
        current = other;
        expected = (expected == c) ? d : c;
    }

    for (int edgeId : path) {
        int& value = color[static_cast<std::size_t>(edgeId)];
        value = (value == c) ? d : c;
    }
}

/// @brief 反转交替路后，找满足「前缀仍是扇且 d 在前缀末端为空闲色」的末端下标。
int findRotationEnd(const Graph& g, const std::vector<int>& color, int u,
                    const std::vector<int>& fan, int d) {
    for (std::size_t w = 0; w < fan.size(); ++w) {
        bool prefixIsFan = true;
        for (std::size_t i = 0; i < w; ++i) {
            const int edgeId = edgeAt(g, u, fan[i + 1]);
            const int edgeColor = color[static_cast<std::size_t>(edgeId)];
            if (edgeColor == 0 || !isFree(g, color, fan[i], edgeColor)) {
                prefixIsFan = false;
                break;
            }
        }
        if (prefixIsFan && isFree(g, color, fan[w], d)) {
            return static_cast<int>(w);
        }
    }
    return -1;
}

}  // namespace

EdgeColoringResult MishraGriesEdgeColoring::solve(const Graph& g) const {
    if (!g.isSimple()) {
        throw std::invalid_argument("MishraGriesEdgeColoring requires a simple graph");
    }

    EdgeColoringResult result;
    result.color.assign(static_cast<std::size_t>(g.edgeCount()), 0);
    if (g.edgeCount() == 0) {
        return result;
    }

    int delta = 0;
    for (int v = 0; v < g.vertexCount(); ++v) {
        delta = std::max(delta, g.degree(v));
    }

    // Δ=1 时所有边互不相邻，统一用颜色 1；可减少不必要的扇构造。
    if (delta <= 1) {
        std::fill(result.color.begin(), result.color.end(), 1);
        result.colorCount = 1;
        return result;
    }

    const int palette = delta + 1;
    for (int edgeId = 0; edgeId < g.edgeCount(); ++edgeId) {
        if (result.color[static_cast<std::size_t>(edgeId)] != 0) {
            continue;
        }

        const Edge& edge = g.edge(edgeId);
        const int u = edge.u;
        const int v = edge.v;
        if (tryDirectColor(g, result.color, edgeId, u, v, palette)) {
            continue;
        }

        const std::vector<int> fan = buildMaximalFan(g, result.color, u, v, palette);
        const int c = firstFreeColor(g, result.color, u, palette);
        const int d = firstFreeColor(g, result.color, fan.back(), palette);

        invertAlternatingPath(g, result.color, u, c, d);

        if (!isFree(g, result.color, u, d)) {
            throw std::logic_error("MishraGriesEdgeColoring: inversion did not free d at u");
        }
        const int w = findRotationEnd(g, result.color, u, fan, d);
        if (w < 0) {
            throw std::logic_error("MishraGriesEdgeColoring: no valid rotation prefix");
        }

        // 旋转前缀：把 (u,fan[i+1]) 的颜色移到 (u,fan[i])，然后给扇尾边染 d。
        std::vector<int> shifted(static_cast<std::size_t>(w), 0);
        for (int i = 0; i < w; ++i) {
            const int source = edgeAt(g, u, fan[static_cast<std::size_t>(i + 1)]);
            shifted[static_cast<std::size_t>(i)] = result.color[static_cast<std::size_t>(source)];
        }
        for (int i = 0; i < w; ++i) {
            const int target = edgeAt(g, u, fan[static_cast<std::size_t>(i)]);
            result.color[static_cast<std::size_t>(target)] = shifted[static_cast<std::size_t>(i)];
        }
        const int lastEdge = edgeAt(g, u, fan[static_cast<std::size_t>(w)]);
        result.color[static_cast<std::size_t>(lastEdge)] = d;
    }

    for (int edgeId = 0; edgeId < g.edgeCount(); ++edgeId) {
        if (result.color[static_cast<std::size_t>(edgeId)] <= 0 ||
            result.color[static_cast<std::size_t>(edgeId)] > palette) {
            throw std::logic_error("MishraGriesEdgeColoring: edge left uncolored or out of range");
        }
    }
    result.colorCount = detail::normalizeColors(result.color);
    return result;
}

}  // namespace graphlib
