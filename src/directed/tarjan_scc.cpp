#include "graphlib/directed/tarjan_scc.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

namespace graphlib {

SCCResult TarjanSCC::solve(const Digraph& g) const {
    const int n = g.vertexCount();
    SCCResult result;
    result.component.assign(static_cast<std::size_t>(n), -1);
    if (n == 0) {
        return result;
    }

    std::vector<int> dfn(static_cast<std::size_t>(n), 0);
    std::vector<int> low(static_cast<std::size_t>(n), 0);
    std::vector<int> nextIndex(static_cast<std::size_t>(n), 0);
    std::vector<char> onStack(static_cast<std::size_t>(n), 0);
    std::vector<int> dfsStack;
    std::vector<int> tarjanStack;
    std::vector<std::vector<int>> rawComponents;
    dfsStack.reserve(static_cast<std::size_t>(n));
    tarjanStack.reserve(static_cast<std::size_t>(n));

    int timer = 0;

    for (int root = 0; root < n; ++root) {
        if (dfn[static_cast<std::size_t>(root)] != 0) {
            continue;
        }

        dfn[static_cast<std::size_t>(root)] = low[static_cast<std::size_t>(root)] = ++timer;
        onStack[static_cast<std::size_t>(root)] = 1;
        tarjanStack.push_back(root);
        dfsStack.push_back(root);

        while (!dfsStack.empty()) {
            const int u = dfsStack.back();
            const std::vector<ArcRef>& out = g.outArcs(u);
            int& cursor = nextIndex[static_cast<std::size_t>(u)];

            if (cursor < static_cast<int>(out.size())) {
                const int v = out[static_cast<std::size_t>(cursor++)].to;
                if (dfn[static_cast<std::size_t>(v)] == 0) {
                    dfn[static_cast<std::size_t>(v)] = low[static_cast<std::size_t>(v)] = ++timer;
                    onStack[static_cast<std::size_t>(v)] = 1;
                    tarjanStack.push_back(v);
                    dfsStack.push_back(v);
                } else if (onStack[static_cast<std::size_t>(v)] != 0) {
                    low[static_cast<std::size_t>(u)] =
                        std::min(low[static_cast<std::size_t>(u)], dfn[static_cast<std::size_t>(v)]);
                }
            } else {
                dfsStack.pop_back();
                if (!dfsStack.empty()) {
                    const int parent = dfsStack.back();
                    low[static_cast<std::size_t>(parent)] =
                        std::min(low[static_cast<std::size_t>(parent)], low[static_cast<std::size_t>(u)]);
                }

                if (low[static_cast<std::size_t>(u)] == dfn[static_cast<std::size_t>(u)]) {
                    std::vector<int> component;
                    while (true) {
                        const int v = tarjanStack.back();
                        tarjanStack.pop_back();
                        onStack[static_cast<std::size_t>(v)] = 0;
                        component.push_back(v);
                        if (v == u) {
                            break;
                        }
                    }
                    rawComponents.push_back(std::move(component));
                }
            }
        }
    }

    // 规范化：分量内顶点升序，分量按最小顶点升序，再分配 0-based 编号。
    for (std::vector<int>& component : rawComponents) {
        std::sort(component.begin(), component.end());
    }
    std::sort(rawComponents.begin(), rawComponents.end(),
              [](const std::vector<int>& lhs, const std::vector<int>& rhs) {
                  return lhs.front() < rhs.front();
              });

    result.componentCount = static_cast<int>(rawComponents.size());
    for (int componentId = 0; componentId < result.componentCount; ++componentId) {
        for (int v : rawComponents[static_cast<std::size_t>(componentId)]) {
            result.component[static_cast<std::size_t>(v)] = componentId;
        }
    }
    result.components = std::move(rawComponents);
    return result;
}

}  // namespace graphlib
