#include "graphlib/matching/hungarian.hpp"

#include <cstddef>
#include <vector>

#include "matching_common.hpp"

namespace graphlib {
namespace {

MatchingResult solvePartitioned(const Graph& g, const detail::Bipartition& partition) {
    const int n = g.vertexCount();
    MatchingResult result;
    result.match.assign(static_cast<std::size_t>(n), -1);

    std::vector<int> match(static_cast<std::size_t>(n), -1);
    std::vector<int> matchEdge(static_cast<std::size_t>(n), -1);

    struct Frame {
        int u;
        std::size_t next;
    };

    int matchingSize = 0;

    for (int root : partition.left) {
        if (match[static_cast<std::size_t>(root)] != -1) {
            continue;
        }

        std::vector<char> visited(static_cast<std::size_t>(n), 0);
        std::vector<int> parent(static_cast<std::size_t>(n), -1);
        std::vector<int> parentEdge(static_cast<std::size_t>(n), -1);
        std::vector<Frame> stack;
        stack.push_back(Frame{root, 0});

        bool found = false;
        while (!stack.empty() && !found) {
            const std::size_t frameIndex = stack.size() - 1;
            const int u = stack[frameIndex].u;
            const std::vector<EdgeRef>& adj = g.adjacent(u);
            bool descended = false;

            while (stack[frameIndex].next < adj.size()) {
                const EdgeRef ref = adj[stack[frameIndex].next++];
                const int v = ref.to;
                if (visited[static_cast<std::size_t>(v)] != 0) {
                    continue;
                }
                if (match[static_cast<std::size_t>(u)] == v) {
                    // 匹配边不能作为从 u 出发的第一条交替边。
                    continue;
                }

                visited[static_cast<std::size_t>(v)] = 1;
                parent[static_cast<std::size_t>(v)] = u;
                parentEdge[static_cast<std::size_t>(v)] = ref.edgeId;

                if (match[static_cast<std::size_t>(v)] == -1) {
                    int curV = v;
                    while (curV != -1) {
                        const int curU = parent[static_cast<std::size_t>(curV)];
                        const int edgeId = parentEdge[static_cast<std::size_t>(curV)];
                        const int oldV = match[static_cast<std::size_t>(curU)];

                        match[static_cast<std::size_t>(curU)] = curV;
                        match[static_cast<std::size_t>(curV)] = curU;
                        matchEdge[static_cast<std::size_t>(curU)] = edgeId;
                        matchEdge[static_cast<std::size_t>(curV)] = edgeId;
                        curV = oldV;
                    }
                    ++matchingSize;
                    found = true;
                    break;
                }

                stack.push_back(Frame{match[static_cast<std::size_t>(v)], 0});
                descended = true;
                break;
            }

            if (!found && !descended) {
                stack.pop_back();
            }
        }
    }

    result.match = match;
    result.edgeIds.reserve(static_cast<std::size_t>(matchingSize));
    for (int u : partition.left) {
        if (match[static_cast<std::size_t>(u)] != -1) {
            result.edgeIds.push_back(matchEdge[static_cast<std::size_t>(u)]);
        }
    }
    result.size = matchingSize;
    return result;
}

}  // namespace

MatchingResult HungarianMatcher::solve(const Graph& g) const {
    return solvePartitioned(g, detail::makeAutoBipartition(g));
}

MatchingResult HungarianMatcher::solve(const Graph& g, const std::vector<int>& left,
                                       const std::vector<int>& right) const {
    return solvePartitioned(g, detail::makeExplicitBipartition(g, left, right));
}

}  // namespace graphlib
