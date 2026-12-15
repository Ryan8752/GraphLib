#include "graphlib/planarity/dmp.hpp"

#include <algorithm>
#include <cstddef>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

#include "graphlib/traversal/biconnected_components.hpp"
#include "graphlib/traversal/bipartite.hpp"

namespace graphlib {
namespace {

/// @brief DMP 中的一个碎片：尚未嵌入 H 的自由点连通块，或一条 H 弦。
struct Fragment {
    std::vector<int> vertices;  ///< 自由点；弦碎片为空。
    std::vector<int> attach;    ///< H 中的附着点。
    int chordU = -1;            ///< 弦的端点（局部编号）。
    int chordV = -1;
    bool isChord = false;
};

/// @brief 在一个点双连通块内运行 DMP 路径添加法。
class BlockDmp {
public:
    BlockDmp(const Graph& graph, const std::vector<int>& vertices, const std::vector<int>& edgeIds)
        : graph_(graph),
          k_(static_cast<int>(vertices.size())),
          m_(static_cast<int>(edgeIds.size())),
          local_(graph.vertexCount(), -1),
          edgeU_(edgeIds.size(), 0),
          edgeV_(edgeIds.size(), 0),
          adjacency_(vertices.size()) {
        for (int i = 0; i < k_; ++i) {
            local_[static_cast<std::size_t>(vertices[static_cast<std::size_t>(i)])] = i;
        }
        for (int i = 0; i < m_; ++i) {
            const Edge& edge = graph_.edge(edgeIds[static_cast<std::size_t>(i)]);
            const int u = local_[static_cast<std::size_t>(edge.u)];
            const int v = local_[static_cast<std::size_t>(edge.v)];
            edgeU_[static_cast<std::size_t>(i)] = u;
            edgeV_[static_cast<std::size_t>(i)] = v;
            adjacency_[static_cast<std::size_t>(u)].push_back(EdgeRef{v, i});
            adjacency_[static_cast<std::size_t>(v)].push_back(EdgeRef{u, i});
        }
    }

    /// @return 块是否可平面。
    bool solve() {
        if (m_ == 0) {
            return true;
        }

        const std::vector<std::vector<EdgeRef>>& adj = adjacency_;

        // 1. 用 DFS 树找一条最长的基本圈作为初始 H。
        std::vector<int> parent(static_cast<std::size_t>(k_), -1);
        std::vector<int> depth(static_cast<std::size_t>(k_), -1);
        std::vector<int> nextEdge(static_cast<std::size_t>(k_), 0);
        std::vector<char> treeEdge(static_cast<std::size_t>(m_), 0);

        depth[0] = 0;
        std::vector<int> stack;
        stack.push_back(0);
        while (!stack.empty()) {
            const int u = stack.back();
            bool advanced = false;
            while (nextEdge[static_cast<std::size_t>(u)] <
                   static_cast<int>(adj[static_cast<std::size_t>(u)].size())) {
                const EdgeRef ref = adj[static_cast<std::size_t>(u)]
                                        [static_cast<std::size_t>(nextEdge[static_cast<std::size_t>(u)]++)];
                const int v = ref.to;
                if (depth[static_cast<std::size_t>(v)] < 0) {
                    depth[static_cast<std::size_t>(v)] = depth[static_cast<std::size_t>(u)] + 1;
                    parent[static_cast<std::size_t>(v)] = u;
                    treeEdge[static_cast<std::size_t>(ref.edgeId)] = 1;
                    stack.push_back(v);
                    advanced = true;
                    break;
                }
            }
            if (!advanced) {
                stack.pop_back();
            }
        }

        int bestLength = -1;
        int bestU = -1;
        int bestV = -1;
        for (int u = 0; u < k_; ++u) {
            for (const EdgeRef& ref : adj[static_cast<std::size_t>(u)]) {
                if (treeEdge[static_cast<std::size_t>(ref.edgeId)] != 0) {
                    continue;
                }
                const int v = ref.to;
                if (depth[static_cast<std::size_t>(v)] < depth[static_cast<std::size_t>(u)] &&
                    depth[static_cast<std::size_t>(u)] - depth[static_cast<std::size_t>(v)] >
                        bestLength) {
                    bestLength = depth[static_cast<std::size_t>(u)] -
                                 depth[static_cast<std::size_t>(v)];
                    bestU = u;
                    bestV = v;
                }
            }
        }
        if (bestU < 0) {
            return true;  // 没有圈：块是树，必然可平面。
        }

        std::vector<int> cycle;
        {
            int a = bestU;
            int b = bestV;
            std::vector<int> left;
            std::vector<int> right;
            while (depth[static_cast<std::size_t>(a)] > depth[static_cast<std::size_t>(b)]) {
                left.push_back(a);
                a = parent[static_cast<std::size_t>(a)];
            }
            while (a != b) {
                left.push_back(a);
                right.push_back(b);
                a = parent[static_cast<std::size_t>(a)];
                b = parent[static_cast<std::size_t>(b)];
            }
            left.push_back(a);
            for (std::size_t i = right.size(); i > 0; --i) {
                left.push_back(right[i - 1]);
            }
            cycle = std::move(left);
        }

        // 2. 初始 H = 该圈，初始面为圈的两个方向。
        std::vector<char> inH(static_cast<std::size_t>(k_), 0);
        std::vector<char> usedEdge(static_cast<std::size_t>(m_), 0);
        for (int v : cycle) {
            inH[static_cast<std::size_t>(v)] = 1;
        }
        for (std::size_t i = 0; i < cycle.size(); ++i) {
            const int u = cycle[i];
            const int v = cycle[(i + 1) % cycle.size()];
            const int edgeId = edgeAt(u, v);
            usedEdge[static_cast<std::size_t>(edgeId)] = 1;
        }
        int remaining = m_ - static_cast<int>(cycle.size());

        std::vector<std::vector<int>> faces;
        std::vector<std::set<int>> vertexFaces(static_cast<std::size_t>(k_));
        faces.push_back(cycle);
        faces.push_back(std::vector<int>(cycle.rbegin(), cycle.rend()));
        for (int f = 0; f < 2; ++f) {
            for (int v : faces[static_cast<std::size_t>(f)]) {
                vertexFaces[static_cast<std::size_t>(v)].insert(f);
            }
        }

        // 3. 初始碎片：自由点连通块 + H 内部的未用弦。
        std::vector<Fragment> fragments;
        std::vector<char> fragmentAlive;
        std::vector<int> aliveList;
        std::vector<int> positionInAlive;
        std::vector<char> inPool(static_cast<std::size_t>(k_), 0);
        std::vector<char> visited(static_cast<std::size_t>(k_), 0);
        std::vector<int> attachMark(static_cast<std::size_t>(k_), 0);
        int attachVersion = 0;

        auto addFragment = [&](Fragment fragment) {
            fragments.push_back(std::move(fragment));
            fragmentAlive.push_back(1);
            positionInAlive.push_back(static_cast<int>(aliveList.size()));
            aliveList.push_back(static_cast<int>(fragments.size()) - 1);
        };

        auto addChord = [&](int u, int v) {
            Fragment fragment;
            fragment.isChord = true;
            fragment.chordU = u;
            fragment.chordV = v;
            fragment.attach = {u, v};
            addFragment(std::move(fragment));
        };

        // 把 pool 中的自由点按连通性拆成若干碎片，并收集每个碎片的 H 附着点。
        auto splitComponents = [&](const std::vector<int>& pool) {
            for (int v : pool) {
                inPool[static_cast<std::size_t>(v)] = 1;
            }
            std::vector<int> queue;
            for (int start : pool) {
                if (visited[static_cast<std::size_t>(start)] != 0) {
                    continue;
                }
                queue.clear();
                queue.push_back(start);
                visited[static_cast<std::size_t>(start)] = 1;
                for (std::size_t qi = 0; qi < queue.size(); ++qi) {
                    const int u = queue[qi];
                    for (const EdgeRef& ref : adj[static_cast<std::size_t>(u)]) {
                        const int v = ref.to;
                        if (inH[static_cast<std::size_t>(v)] == 0 &&
                            inPool[static_cast<std::size_t>(v)] != 0 &&
                            visited[static_cast<std::size_t>(v)] == 0) {
                            visited[static_cast<std::size_t>(v)] = 1;
                            queue.push_back(v);
                        }
                    }
                }

                ++attachVersion;
                std::vector<int> attach;
                for (int u : queue) {
                    for (const EdgeRef& ref : adj[static_cast<std::size_t>(u)]) {
                        const int v = ref.to;
                        if (inH[static_cast<std::size_t>(v)] != 0 &&
                            attachMark[static_cast<std::size_t>(v)] != attachVersion) {
                            attachMark[static_cast<std::size_t>(v)] = attachVersion;
                            attach.push_back(v);
                        }
                    }
                }
                std::sort(attach.begin(), attach.end());
                Fragment fragment;
                fragment.vertices = queue;
                fragment.attach = std::move(attach);
                addFragment(std::move(fragment));
            }
            for (int v : pool) {
                inPool[static_cast<std::size_t>(v)] = 0;
                visited[static_cast<std::size_t>(v)] = 0;
            }
        };

        {
            std::vector<int> pool;
            for (int v = 0; v < k_; ++v) {
                if (inH[static_cast<std::size_t>(v)] == 0) {
                    pool.push_back(v);
                }
            }
            splitComponents(pool);
        }
        for (int i = 0; i < m_; ++i) {
            if (usedEdge[static_cast<std::size_t>(i)] != 0) {
                continue;
            }
            const int u = edgeU_[static_cast<std::size_t>(i)];
            const int v = edgeV_[static_cast<std::size_t>(i)];
            if (inH[static_cast<std::size_t>(u)] != 0 && inH[static_cast<std::size_t>(v)] != 0) {
                addChord(u, v);
            }
        }

        // 4. 路径添加主循环。
        std::vector<int> bfsParent(static_cast<std::size_t>(k_), -1);
        std::vector<int> visitedMark(static_cast<std::size_t>(k_), 0);
        std::vector<int> memberMark(static_cast<std::size_t>(k_), 0);
        std::vector<int> pathMark(static_cast<std::size_t>(k_), 0);
        int visitedVersion = 0;
        int memberVersion = 0;
        int pathVersion = 0;

        while (remaining > 0) {
            // 4.1 选择可放置面最少的碎片；0 个立即判非平面。
            int fragmentIndex = -1;
            int bestCount = 3;
            for (int id : aliveList) {
                const Fragment& fragment = fragments[static_cast<std::size_t>(id)];
                if (fragment.attach.empty()) {
                    return false;
                }
                int pivot = fragment.attach[0];
                for (int a : fragment.attach) {
                    if (vertexFaces[static_cast<std::size_t>(a)].size() <
                        vertexFaces[static_cast<std::size_t>(pivot)].size()) {
                        pivot = a;
                    }
                }
                int count = 0;
                for (int face : vertexFaces[static_cast<std::size_t>(pivot)]) {
                    bool placeable = true;
                    for (int a : fragment.attach) {
                        if (vertexFaces[static_cast<std::size_t>(a)].count(face) == 0) {
                            placeable = false;
                            break;
                        }
                    }
                    if (placeable && ++count >= 2) {
                        break;
                    }
                }
                if (count == 0) {
                    return false;
                }
                if (count < bestCount) {
                    bestCount = count;
                    fragmentIndex = id;
                    if (count == 1) {
                        break;
                    }
                }
            }
            if (fragmentIndex < 0) {
                return false;
            }

            Fragment& fragment = fragments[static_cast<std::size_t>(fragmentIndex)];
            {
                const int position = positionInAlive[static_cast<std::size_t>(fragmentIndex)];
                const int last = aliveList.back();
                aliveList[static_cast<std::size_t>(position)] = last;
                positionInAlive[static_cast<std::size_t>(last)] = position;
                aliveList.pop_back();
                fragmentAlive[static_cast<std::size_t>(fragmentIndex)] = 0;
            }

            // 4.2 任选一个可放置面（最小候选数已保证安全）。
            int pivot = fragment.attach[0];
            for (int a : fragment.attach) {
                if (vertexFaces[static_cast<std::size_t>(a)].size() <
                    vertexFaces[static_cast<std::size_t>(pivot)].size()) {
                    pivot = a;
                }
            }
            int face = -1;
            for (int f : vertexFaces[static_cast<std::size_t>(pivot)]) {
                bool placeable = true;
                for (int a : fragment.attach) {
                    if (vertexFaces[static_cast<std::size_t>(a)].count(f) == 0) {
                        placeable = false;
                        break;
                    }
                }
                if (placeable) {
                    face = f;
                    break;
                }
            }
            if (face < 0) {
                return false;
            }

            // 4.3 找一条两端为附着点、内部点全在碎片中的路。
            std::vector<int> path;
            if (fragment.isChord) {
                path.push_back(fragment.chordU);
                path.push_back(fragment.chordV);
            } else {
                const int a0 = fragment.attach[0];
                ++memberVersion;
                for (int v : fragment.vertices) {
                    memberMark[static_cast<std::size_t>(v)] = memberVersion;
                }
                ++visitedVersion;
                bfsParent[static_cast<std::size_t>(a0)] = -1;
                std::vector<int> queue;
                for (const EdgeRef& ref : adj[static_cast<std::size_t>(a0)]) {
                    const int v = ref.to;
                    if (memberMark[static_cast<std::size_t>(v)] == memberVersion &&
                        visitedMark[static_cast<std::size_t>(v)] != visitedVersion) {
                        visitedMark[static_cast<std::size_t>(v)] = visitedVersion;
                        bfsParent[static_cast<std::size_t>(v)] = a0;
                        queue.push_back(v);
                    }
                }

                int hit = -1;
                int hitVertex = -1;
                for (std::size_t qi = 0; qi < queue.size() && hit < 0; ++qi) {
                    const int u = queue[qi];
                    for (const EdgeRef& ref : adj[static_cast<std::size_t>(u)]) {
                        const int v = ref.to;
                        if (inH[static_cast<std::size_t>(v)] != 0 && v != a0) {
                            hit = u;
                            hitVertex = v;
                            break;
                        }
                    }
                    if (hit >= 0) {
                        break;
                    }
                    for (const EdgeRef& ref : adj[static_cast<std::size_t>(u)]) {
                        const int v = ref.to;
                        if (memberMark[static_cast<std::size_t>(v)] == memberVersion &&
                            visitedMark[static_cast<std::size_t>(v)] != visitedVersion) {
                            visitedMark[static_cast<std::size_t>(v)] = visitedVersion;
                            bfsParent[static_cast<std::size_t>(v)] = u;
                            queue.push_back(v);
                        }
                    }
                }
                if (hit < 0) {
                    return false;
                }

                std::vector<int> reversed;
                for (int x = hit; x != -1; x = bfsParent[static_cast<std::size_t>(x)]) {
                    reversed.push_back(x);
                }
                path.assign(reversed.rbegin(), reversed.rend());
                path.push_back(hitVertex);
            }

            // 4.4 把路画进面里，面裂成两个简单圈。
            const std::vector<int> faceVertices = faces[static_cast<std::size_t>(face)];
            const auto firstIt = std::find(faceVertices.begin(), faceVertices.end(), path.front());
            if (firstIt == faceVertices.end()) {
                throw std::logic_error("DMP: path start is not on the chosen face");
            }
            const int first = static_cast<int>(firstIt - faceVertices.begin());

            std::vector<int> rotated;
            rotated.reserve(faceVertices.size());
            for (std::size_t i = 0; i < faceVertices.size(); ++i) {
                rotated.push_back(faceVertices[(static_cast<std::size_t>(first) + i) %
                                               faceVertices.size()]);
            }
            const auto lastIt = std::find(rotated.begin(), rotated.end(), path.back());
            if (lastIt == rotated.end()) {
                throw std::logic_error("DMP: path end is not on the chosen face");
            }
            const int last = static_cast<int>(lastIt - rotated.begin());

            std::vector<int> sideA(rotated.begin() + 1, rotated.begin() + last);
            std::vector<int> sideB(rotated.begin() + last + 1, rotated.end());
            std::vector<int> middle(path.begin() + 1, path.end() - 1);

            std::vector<int> faceOne;
            faceOne.reserve(middle.size() + sideB.size() + 2);
            faceOne.push_back(path.front());
            for (int x : middle) {
                faceOne.push_back(x);
            }
            faceOne.push_back(path.back());
            for (int x : sideB) {
                faceOne.push_back(x);
            }

            std::vector<int> faceTwo;
            faceTwo.reserve(sideA.size() + middle.size() + 2);
            faceTwo.push_back(path.front());
            for (int x : sideA) {
                faceTwo.push_back(x);
            }
            faceTwo.push_back(path.back());
            for (std::size_t i = middle.size(); i > 0; --i) {
                faceTwo.push_back(middle[i - 1]);
            }

            for (int v : faceVertices) {
                vertexFaces[static_cast<std::size_t>(v)].erase(face);
            }
            faces[static_cast<std::size_t>(face)].clear();

            const int faceOneId = static_cast<int>(faces.size());
            faces.push_back(std::move(faceOne));
            const int faceTwoId = static_cast<int>(faces.size());
            faces.push_back(std::move(faceTwo));
            for (int v : faces[static_cast<std::size_t>(faceOneId)]) {
                vertexFaces[static_cast<std::size_t>(v)].insert(faceOneId);
            }
            for (int v : faces[static_cast<std::size_t>(faceTwoId)]) {
                vertexFaces[static_cast<std::size_t>(v)].insert(faceTwoId);
            }

            // 4.5 把路径并入 H。
            for (std::size_t i = 0; i + 1 < path.size(); ++i) {
                const int edgeId = edgeAt(path[i], path[i + 1]);
                if (usedEdge[static_cast<std::size_t>(edgeId)] != 0) {
                    throw std::logic_error("DMP: path uses an edge already in H");
                }
                usedEdge[static_cast<std::size_t>(edgeId)] = 1;
                --remaining;
            }
            for (std::size_t i = 1; i + 1 < path.size(); ++i) {
                inH[static_cast<std::size_t>(path[i])] = 1;
            }

            // 4.6 重新拆分剩余自由点，并登记路径内部点带来的新弦。
            const bool wasChord = fragment.isChord;
            std::vector<int> oldVertices = std::move(fragment.vertices);
            fragment.vertices.clear();
            fragment.attach.clear();

            if (!wasChord) {
                std::vector<int> pool;
                pool.reserve(oldVertices.size());
                for (int v : oldVertices) {
                    if (inH[static_cast<std::size_t>(v)] == 0) {
                        pool.push_back(v);
                    }
                }
                splitComponents(pool);
            }

            ++pathVersion;
            for (std::size_t i = 1; i + 1 < path.size(); ++i) {
                pathMark[static_cast<std::size_t>(path[i])] = pathVersion;
            }
            for (std::size_t i = 1; i + 1 < path.size(); ++i) {
                const int x = path[i];
                for (const EdgeRef& ref : adj[static_cast<std::size_t>(x)]) {
                    const int y = ref.to;
                    if (inH[static_cast<std::size_t>(y)] == 0 ||
                        usedEdge[static_cast<std::size_t>(ref.edgeId)] != 0) {
                        continue;
                    }
                    if (pathMark[static_cast<std::size_t>(y)] == pathVersion && y < x) {
                        continue;
                    }
                    addChord(x, y);
                }
            }
        }

        return true;
    }

private:
    int edgeAt(int u, int v) const {
        for (const EdgeRef& ref : adjacency_[static_cast<std::size_t>(u)]) {
            if (ref.to == v) {
                return ref.edgeId;
            }
        }
        throw std::logic_error("DMP: edge not found");
    }

    const Graph& graph_;
    int k_;
    int m_;
    std::vector<int> local_;
    std::vector<int> edgeU_;
    std::vector<int> edgeV_;
    std::vector<std::vector<EdgeRef>> adjacency_;
};

}  // namespace

PlanarityResult DMPPlanarityTester::solve(const Graph& g) const {
    if (!g.isSimple()) {
        throw std::invalid_argument("DMPPlanarityTester requires a simple graph");
    }

    PlanarityResult result;
    const int n = g.vertexCount();
    const int m = g.edgeCount();

    if (n <= 2 || m == 0) {
        return result;
    }

    // 欧拉公式剪枝：简单平面图 m <= 3n-6。
    if (static_cast<long long>(m) > 3LL * static_cast<long long>(n) - 6LL) {
        result.isPlanar = false;
        return result;
    }

    // 二分平面图更紧：m <= 2n-4。
    const BipartiteResult bipartite = BipartiteChecker().solve(g);
    if (bipartite.isBipartite &&
        static_cast<long long>(m) > 2LL * static_cast<long long>(n) - 4LL) {
        result.isPlanar = false;
        return result;
    }

    // 图可平面当且仅当每个点双连通块可平面；K2 块和孤立点跳过。
    const BiconnectedComponentsResult blocks = BiconnectedComponents().solve(g);
    for (const BiconnectedComponent& block : blocks.components) {
        if (block.vertices.size() < 3) {
            continue;
        }
        BlockDmp blockDmp(g, block.vertices, block.edgeIds);
        if (!blockDmp.solve()) {
            result.isPlanar = false;
            return result;
        }
    }
    return result;
}

}  // namespace graphlib
