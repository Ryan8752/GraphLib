#include "graphlib/matching/hopcroft_karp.hpp"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <queue>
#include <vector>

#include "matching_common.hpp"

namespace graphlib {
namespace {

class HopcroftKarpImpl {
public:
    HopcroftKarpImpl(const Graph& graph, const detail::Bipartition& partition)
        : g(graph),
          part(partition),
          match(static_cast<std::size_t>(graph.vertexCount()), -1),
          matchEdge(static_cast<std::size_t>(graph.vertexCount()), -1),
          dist(static_cast<std::size_t>(graph.vertexCount()), -1),
          ptr(static_cast<std::size_t>(graph.vertexCount()), 0),
          choice(static_cast<std::size_t>(graph.vertexCount()), -1),
          choiceEdge(static_cast<std::size_t>(graph.vertexCount()), -1) {}

    MatchingResult solve() {
        while (hkBfs()) {
            std::fill(ptr.begin(), ptr.end(), 0);
            for (int u : part.left) {
                if (match[static_cast<std::size_t>(u)] == -1 &&
                    dist[static_cast<std::size_t>(u)] == 0 && augment(u)) {
                    ++matchingSize;
                }
            }
        }

        MatchingResult result;
        result.match = match;
        result.edgeIds.reserve(static_cast<std::size_t>(matchingSize));
        for (int u : part.left) {
            if (match[static_cast<std::size_t>(u)] != -1) {
                result.edgeIds.push_back(matchEdge[static_cast<std::size_t>(u)]);
            }
        }
        result.size = matchingSize;
        return result;
    }

private:
    static constexpr int kInf = std::numeric_limits<int>::max();

    /// @brief HKInit：把所有未饱和左部点作为 BFS 源点。
    void hkInit(std::queue<int>& queue) {
        for (int u : part.left) {
            if (match[static_cast<std::size_t>(u)] == -1) {
                dist[static_cast<std::size_t>(u)] = 0;
                queue.push(u);
            } else {
                dist[static_cast<std::size_t>(u)] = -1;
            }
        }
        distNil = kInf;
    }

    /// @brief HKBFS：在交替图上分层，求最短增广路长度 distNil。
    bool hkBfs() {
        std::queue<int> queue;
        hkInit(queue);

        while (!queue.empty()) {
            const int u = queue.front();
            queue.pop();
            if (dist[static_cast<std::size_t>(u)] >= distNil) {
                continue;
            }

            for (const EdgeRef& ref : g.adjacent(u)) {
                const int v = ref.to;
                if (match[static_cast<std::size_t>(v)] == -1) {
                    distNil = std::min(distNil, dist[static_cast<std::size_t>(u)] + 1);
                } else {
                    const int nextU = match[static_cast<std::size_t>(v)];
                    if (dist[static_cast<std::size_t>(nextU)] == -1) {
                        dist[static_cast<std::size_t>(nextU)] =
                            dist[static_cast<std::size_t>(u)] + 1;
                        queue.push(nextU);
                    }
                }
            }
        }
        return distNil != kInf;
    }

    /// @brief 在分层图上从自由左点 u0 找一条最短增广路并翻转。
    bool augment(int u0) {
        std::vector<int> stack;
        stack.push_back(u0);

        while (!stack.empty()) {
            const int u = stack.back();
            const std::vector<EdgeRef>& adj = g.adjacent(u);
            bool descended = false;

            while (ptr[static_cast<std::size_t>(u)] < adj.size()) {
                const EdgeRef ref = adj[ptr[static_cast<std::size_t>(u)]++];
                const int v = ref.to;
                if (match[static_cast<std::size_t>(u)] == v) {
                    continue;
                }

                if (match[static_cast<std::size_t>(v)] == -1) {
                    if (dist[static_cast<std::size_t>(u)] + 1 == distNil) {
                        choice[static_cast<std::size_t>(u)] = v;
                        choiceEdge[static_cast<std::size_t>(u)] = ref.edgeId;

                        for (int w : stack) {
                            const int right = choice[static_cast<std::size_t>(w)];
                            const int edgeId = choiceEdge[static_cast<std::size_t>(w)];
                            match[static_cast<std::size_t>(w)] = right;
                            match[static_cast<std::size_t>(right)] = w;
                            matchEdge[static_cast<std::size_t>(w)] = edgeId;
                            matchEdge[static_cast<std::size_t>(right)] = edgeId;
                        }
                        return true;
                    }
                } else {
                    const int nextU = match[static_cast<std::size_t>(v)];
                    if (dist[static_cast<std::size_t>(nextU)] ==
                        dist[static_cast<std::size_t>(u)] + 1) {
                        choice[static_cast<std::size_t>(u)] = v;
                        choiceEdge[static_cast<std::size_t>(u)] = ref.edgeId;
                        stack.push_back(nextU);
                        descended = true;
                        break;
                    }
                }
            }

            if (!descended) {
                dist[static_cast<std::size_t>(u)] = -1;  // 本轮不再可达终点
                stack.pop_back();
            }
        }
        return false;
    }

    const Graph& g;
    const detail::Bipartition& part;
    std::vector<int> match;
    std::vector<int> matchEdge;
    std::vector<int> dist;
    std::vector<std::size_t> ptr;
    std::vector<int> choice;
    std::vector<int> choiceEdge;
    int distNil = kInf;
    int matchingSize = 0;
};

}  // namespace

MatchingResult HopcroftKarpMatcher::solve(const Graph& g) const {
    return HopcroftKarpImpl(g, detail::makeAutoBipartition(g)).solve();
}

MatchingResult HopcroftKarpMatcher::solve(const Graph& g, const std::vector<int>& left,
                                          const std::vector<int>& right) const {
    return HopcroftKarpImpl(g, detail::makeExplicitBipartition(g, left, right)).solve();
}

}  // namespace graphlib
