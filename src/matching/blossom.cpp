#include "graphlib/matching/blossom.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace graphlib {
namespace {

/// @brief P1013 带花树模板的库内重构：邻接表去 IO、匹配结果转 MatchingResult。
class BlossomImpl {
public:
    explicit BlossomImpl(const Graph& graph)
        : g(graph),
          n(graph.vertexCount()),
          adj(static_cast<std::size_t>(n)),
          match(static_cast<std::size_t>(n), -1),
          parent(static_cast<std::size_t>(n), -1),
          base(static_cast<std::size_t>(n)),
          used(static_cast<std::size_t>(n), 0),
          blossom(static_cast<std::size_t>(n), 0) {
        for (int v = 0; v < n; ++v) {
            base[static_cast<std::size_t>(v)] = v;
        }
        for (const Edge& edge : g.edges()) {
            adj[static_cast<std::size_t>(edge.u)].push_back(edge.v);
            adj[static_cast<std::size_t>(edge.v)].push_back(edge.u);
        }
    }

    MatchingResult solve() {
        for (int root = 0; root < n; ++root) {
            if (match[static_cast<std::size_t>(root)] != -1) {
                continue;
            }

            int v = findPath(root);
            while (v != -1) {
                const int pv = parent[static_cast<std::size_t>(v)];
                const int next = match[static_cast<std::size_t>(pv)];
                match[static_cast<std::size_t>(v)] = pv;
                match[static_cast<std::size_t>(pv)] = v;
                v = next;
            }
        }

        MatchingResult result;
        result.match = match;
        for (int u = 0; u < n; ++u) {
            const int v = match[static_cast<std::size_t>(u)];
            if (v == -1 || u > v) {
                continue;
            }

            int edgeId = -1;
            for (const EdgeRef& ref : g.adjacent(u)) {
                if (ref.to == v) {
                    edgeId = ref.edgeId;
                    break;
                }
            }
            if (edgeId == -1) {
                throw std::logic_error("BlossomMatcher: matched pair has no edge");
            }
            result.edgeIds.push_back(edgeId);
        }
        result.size = static_cast<int>(result.edgeIds.size());
        return result;
    }

private:
    /// @brief 沿交替树父指针找 a、b 的最近公共花托。
    int lca(int a, int b) {
        std::vector<char> seen(static_cast<std::size_t>(n), 0);
        for (;;) {
            a = base[static_cast<std::size_t>(a)];
            seen[static_cast<std::size_t>(a)] = 1;
            if (match[static_cast<std::size_t>(a)] == -1) {
                break;
            }
            a = parent[static_cast<std::size_t>(match[static_cast<std::size_t>(a)])];
        }

        for (;;) {
            b = base[static_cast<std::size_t>(b)];
            if (seen[static_cast<std::size_t>(b)] != 0) {
                return b;
            }
            if (match[static_cast<std::size_t>(b)] == -1) {
                return b;
            }
            b = parent[static_cast<std::size_t>(match[static_cast<std::size_t>(b)])];
        }
    }

    /// @brief 把 v 到花托 b 的路径标记进花，并把父指针重接到 child。
    void markPath(int v, int b, int child) {
        while (base[static_cast<std::size_t>(v)] != b) {
            blossom[static_cast<std::size_t>(base[static_cast<std::size_t>(v)])] = 1;
            blossom[static_cast<std::size_t>(base[static_cast<std::size_t>(
                match[static_cast<std::size_t>(v)])])] = 1;
            parent[static_cast<std::size_t>(v)] = child;
            child = match[static_cast<std::size_t>(v)];
            v = parent[static_cast<std::size_t>(match[static_cast<std::size_t>(v)])];
        }
    }

    /// @brief 从自由点 root 找一条增广路，返回另一端点；找不到返回 -1。
    int findPath(int root) {
        std::fill(used.begin(), used.end(), '\0');
        std::fill(parent.begin(), parent.end(), -1);
        for (int i = 0; i < n; ++i) {
            base[static_cast<std::size_t>(i)] = i;
        }

        used[static_cast<std::size_t>(root)] = 1;
        std::vector<int> queue;
        queue.reserve(static_cast<std::size_t>(n));
        queue.push_back(root);
        std::size_t head = 0;

        while (head < queue.size()) {
            const int v = queue[head++];
            for (int to : adj[static_cast<std::size_t>(v)]) {
                if (base[static_cast<std::size_t>(v)] == base[static_cast<std::size_t>(to)] ||
                    match[static_cast<std::size_t>(v)] == to) {
                    continue;
                }

                if (to == root ||
                    (match[static_cast<std::size_t>(to)] != -1 &&
                     parent[static_cast<std::size_t>(
                         match[static_cast<std::size_t>(to)])] != -1)) {
                    // 找到奇圈：收缩成一个花。
                    const int curBase = lca(v, to);
                    std::fill(blossom.begin(), blossom.end(), '\0');
                    markPath(v, curBase, to);
                    markPath(to, curBase, v);

                    for (int i = 0; i < n; ++i) {
                        if (blossom[static_cast<std::size_t>(base[static_cast<std::size_t>(i)])] != 0) {
                            base[static_cast<std::size_t>(i)] = curBase;
                            if (used[static_cast<std::size_t>(i)] == 0) {
                                used[static_cast<std::size_t>(i)] = 1;
                                queue.push_back(i);
                            }
                        }
                    }
                } else if (parent[static_cast<std::size_t>(to)] == -1) {
                    parent[static_cast<std::size_t>(to)] = v;
                    if (match[static_cast<std::size_t>(to)] == -1) {
                        return to;
                    }
                    const int next = match[static_cast<std::size_t>(to)];
                    used[static_cast<std::size_t>(next)] = 1;
                    queue.push_back(next);
                }
            }
        }
        return -1;
    }

    const Graph& g;
    int n;
    std::vector<std::vector<int>> adj;
    std::vector<int> match;
    std::vector<int> parent;
    std::vector<int> base;
    std::vector<char> used;
    std::vector<char> blossom;
};

}  // namespace

MatchingResult BlossomMatcher::solve(const Graph& g) const {
    return BlossomImpl(g).solve();
}

}  // namespace graphlib
