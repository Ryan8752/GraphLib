#include "graphlib/traversal/biconnected_components.hpp"

#include <algorithm>
#include <utility>
#include <vector>

namespace graphlib {
namespace {

BiconnectedComponent makeComponent(const Graph& g, std::vector<int> edgeIds) {
    std::sort(edgeIds.begin(), edgeIds.end());

    std::vector<int> vertices;
    vertices.reserve(edgeIds.size() * 2);
    for (int edgeId : edgeIds) {
        const Edge& e = g.edge(edgeId);
        vertices.push_back(e.u);
        vertices.push_back(e.v);
    }
    std::sort(vertices.begin(), vertices.end());
    vertices.erase(std::unique(vertices.begin(), vertices.end()), vertices.end());

    BiconnectedComponent component;
    component.edgeIds = std::move(edgeIds);
    component.vertices = std::move(vertices);
    return component;
}

}  // namespace

BiconnectedComponentsResult BiconnectedComponents::solve(const Graph& g) const {
    const int n = g.vertexCount();
    const int m = g.edgeCount();

    BiconnectedComponentsResult result;

    // 自环单独成块：它们在 DFS 中不会形成树边，也不会作为后向边入栈。
    std::vector<char> isSelfLoop(static_cast<std::size_t>(m), 0);
    for (int edgeId = 0; edgeId < m; ++edgeId) {
        const Edge& e = g.edge(edgeId);
        if (e.u == e.v) {
            isSelfLoop[static_cast<std::size_t>(edgeId)] = 1;
            result.components.push_back(makeComponent(g, {edgeId}));
        }
    }

    if (n == 0) {
        return result;
    }

    std::vector<int> dfn(static_cast<std::size_t>(n), 0);
    std::vector<int> low(static_cast<std::size_t>(n), 0);
    std::vector<int> parent(static_cast<std::size_t>(n), -1);
    std::vector<int> parentEdge(static_cast<std::size_t>(n), -1);
    std::vector<int> nextEdge(static_cast<std::size_t>(n), 0);
    std::vector<int> stack;
    stack.reserve(static_cast<std::size_t>(n));
    std::vector<int> edgeStack;
    edgeStack.reserve(static_cast<std::size_t>(m));

    int timer = 0;

    for (int root = 0; root < n; ++root) {
        if (dfn[static_cast<std::size_t>(root)] != 0) {
            continue;
        }

        dfn[static_cast<std::size_t>(root)] = low[static_cast<std::size_t>(root)] = ++timer;
        parent[static_cast<std::size_t>(root)] = -1;
        parentEdge[static_cast<std::size_t>(root)] = -1;
        nextEdge[static_cast<std::size_t>(root)] = 0;
        stack.push_back(root);

        while (!stack.empty()) {
            const int u = stack.back();
            const std::vector<EdgeRef>& adj = g.adjacent(u);

            if (nextEdge[static_cast<std::size_t>(u)] < static_cast<int>(adj.size())) {
                const EdgeRef ref = adj[static_cast<std::size_t>(nextEdge[static_cast<std::size_t>(u)]++)];
                if (isSelfLoop[static_cast<std::size_t>(ref.edgeId)] != 0) {
                    continue;
                }
                if (ref.edgeId == parentEdge[static_cast<std::size_t>(u)]) {
                    continue;
                }

                const int v = ref.to;
                if (dfn[static_cast<std::size_t>(v)] == 0) {
                    parent[static_cast<std::size_t>(v)] = u;
                    parentEdge[static_cast<std::size_t>(v)] = ref.edgeId;
                    edgeStack.push_back(ref.edgeId);
                    dfn[static_cast<std::size_t>(v)] = low[static_cast<std::size_t>(v)] = ++timer;
                    nextEdge[static_cast<std::size_t>(v)] = 0;
                    stack.push_back(v);
                } else if (dfn[static_cast<std::size_t>(v)] < dfn[static_cast<std::size_t>(u)]) {
                    // 只由后代一侧把后向边入栈；祖先一侧扫描到同一条边时 dfn[v] > dfn[u]。
                    edgeStack.push_back(ref.edgeId);
                    low[static_cast<std::size_t>(u)] =
                        std::min(low[static_cast<std::size_t>(u)], dfn[static_cast<std::size_t>(v)]);
                }
            } else {
                stack.pop_back();
                if (!stack.empty()) {
                    const int p = stack.back();
                    low[static_cast<std::size_t>(p)] =
                        std::min(low[static_cast<std::size_t>(p)], low[static_cast<std::size_t>(u)]);

                    if (parent[static_cast<std::size_t>(u)] == p &&
                        low[static_cast<std::size_t>(u)] >= dfn[static_cast<std::size_t>(p)]) {
                        std::vector<int> edgeIds;
                        while (!edgeStack.empty()) {
                            const int edgeId = edgeStack.back();
                            edgeStack.pop_back();
                            edgeIds.push_back(edgeId);
                            if (edgeId == parentEdge[static_cast<std::size_t>(u)]) {
                                break;
                            }
                        }
                        result.components.push_back(makeComponent(g, std::move(edgeIds)));
                    }
                }
            }
        }

        // 正常情况下一次 DFS 结束时边栈已空；清空仅用于防止异常状态污染下一个连通块。
        edgeStack.clear();
    }

    // 去掉自环后没有边的顶点：孤立点单独成块（无边）。
    for (int v = 0; v < n; ++v) {
        if (g.degree(v) == 0) {
            BiconnectedComponent component;
            component.vertices.push_back(v);
            result.components.push_back(std::move(component));
        }
    }

    // 组件按最小边编号升序；无边块排在最后，按顶点编号升序。
    std::sort(result.components.begin(), result.components.end(),
              [](const BiconnectedComponent& a, const BiconnectedComponent& b) {
                  const bool aHasEdges = !a.edgeIds.empty();
                  const bool bHasEdges = !b.edgeIds.empty();
                  if (aHasEdges != bHasEdges) {
                      return aHasEdges;
                  }
                  if (aHasEdges) {
                      return a.edgeIds.front() < b.edgeIds.front();
                  }
                  return a.vertices.front() < b.vertices.front();
              });

    return result;
}

}  // namespace graphlib
