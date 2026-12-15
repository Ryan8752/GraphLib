#pragma once

#include <algorithm>
#include <cstddef>
#include <vector>

#include "graphlib/core/graph.hpp"

namespace graphlib {
namespace detail {

/// @brief 构造底层简单图的邻接表：去掉自环，重边只保留一次。
///
/// 点覆盖/独立集/支配集的定义只依赖“两个顶点之间是否有边”，
/// 因此贪心过程中按这个简单图计算度，避免平行边重复计数。
inline std::vector<std::vector<int>> buildSimpleAdjacency(const Graph& g) {
    const int n = g.vertexCount();
    std::vector<std::vector<int>> adj(static_cast<std::size_t>(n));
    for (const Edge& edge : g.edges()) {
        if (edge.u == edge.v) {
            continue;
        }
        adj[static_cast<std::size_t>(edge.u)].push_back(edge.v);
        adj[static_cast<std::size_t>(edge.v)].push_back(edge.u);
    }
    for (std::vector<int>& neighbors : adj) {
        std::sort(neighbors.begin(), neighbors.end());
        neighbors.erase(std::unique(neighbors.begin(), neighbors.end()), neighbors.end());
    }
    return adj;
}

/// @brief 标记存在自环的顶点。
inline std::vector<char> selfLoopVertices(const Graph& g) {
    std::vector<char> hasLoop(static_cast<std::size_t>(g.vertexCount()), 0);
    for (const Edge& edge : g.edges()) {
        if (edge.u == edge.v) {
            hasLoop[static_cast<std::size_t>(edge.u)] = 1;
        }
    }
    return hasLoop;
}

/// @brief 维护“当前图”的活跃顶点与简单图度数的辅助类。
///
/// `active` 为 0 的顶点已从当前图中删除；`degree[v]` 只统计仍活跃的简单邻居。
/// `removeClosedNeighborhood(v)` 删除 v 及其所有活跃邻居，并增量维护剩余点的度数，
/// 因而一次完整贪心为 O(n² + m)，而不是每轮重建图。
class ActiveSimpleGraph {
public:
    /// @param g 原图。
    /// @param dropSelfLoopVertices 为 true 时，带自环的顶点从一开始就不可选
    ///        （用于独立集：自环使该点不能进入独立集）。
    explicit ActiveSimpleGraph(const Graph& g, bool dropSelfLoopVertices = false)
        : adj_(buildSimpleAdjacency(g)),
          active_(static_cast<std::size_t>(g.vertexCount()), 1),
          degree_(static_cast<std::size_t>(g.vertexCount()), 0) {
        if (dropSelfLoopVertices) {
            const std::vector<char> hasLoop = selfLoopVertices(g);
            for (int v = 0; v < g.vertexCount(); ++v) {
                if (hasLoop[static_cast<std::size_t>(v)] != 0) {
                    active_[static_cast<std::size_t>(v)] = 0;
                }
            }
        }

        for (int v = 0; v < g.vertexCount(); ++v) {
            if (active_[static_cast<std::size_t>(v)] == 0) {
                continue;
            }
            ++remaining_;
            for (int neighbor : adj_[static_cast<std::size_t>(v)]) {
                if (active_[static_cast<std::size_t>(neighbor)] != 0) {
                    ++degree_[static_cast<std::size_t>(v)];
                }
            }
        }
    }

    /// @brief 当前图是否已空。
    bool empty() const noexcept { return remaining_ == 0; }

    /// @brief 取当前图中度最小的活跃顶点；平局取编号最小者。
    /// @return 顶点编号；图为空时返回 -1。
    int pickMinDegree() const {
        int best = -1;
        for (int v = 0; v < static_cast<int>(active_.size()); ++v) {
            if (active_[static_cast<std::size_t>(v)] == 0) {
                continue;
            }
            if (best < 0 || degree_[static_cast<std::size_t>(v)] <
                                degree_[static_cast<std::size_t>(best)]) {
                best = v;
            }
        }
        return best;
    }

    /// @brief 取当前图中度最大的活跃顶点；平局取编号最小者。
    /// @return 顶点编号；图为空时返回 -1。
    int pickMaxDegree() const {
        int best = -1;
        for (int v = 0; v < static_cast<int>(active_.size()); ++v) {
            if (active_[static_cast<std::size_t>(v)] == 0) {
                continue;
            }
            if (best < 0 || degree_[static_cast<std::size_t>(v)] >
                                degree_[static_cast<std::size_t>(best)]) {
                best = v;
            }
        }
        return best;
    }

    /// @brief 从当前图删除 v 及其所有活跃邻居（闭邻域）。
    /// @return 被删除的顶点数；v 已不活跃时返回 0。
    int removeClosedNeighborhood(int v) {
        if (v < 0 || v >= static_cast<int>(active_.size()) ||
            active_[static_cast<std::size_t>(v)] == 0) {
            return 0;
        }

        // 先固定闭邻域，避免删除过程中邻接关系变化导致漏删。
        std::vector<int> toRemove;
        toRemove.push_back(v);
        for (int neighbor : adj_[static_cast<std::size_t>(v)]) {
            if (active_[static_cast<std::size_t>(neighbor)] != 0) {
                toRemove.push_back(neighbor);
            }
        }

        int removed = 0;
        for (int x : toRemove) {
            if (active_[static_cast<std::size_t>(x)] == 0) {
                continue;
            }
            active_[static_cast<std::size_t>(x)] = 0;
            --remaining_;
            ++removed;
            for (int neighbor : adj_[static_cast<std::size_t>(x)]) {
                if (active_[static_cast<std::size_t>(neighbor)] != 0) {
                    --degree_[static_cast<std::size_t>(neighbor)];
                }
            }
        }
        return removed;
    }

private:
    std::vector<std::vector<int>> adj_;
    std::vector<char> active_;
    std::vector<int> degree_;
    int remaining_ = 0;
};

}  // namespace detail
}  // namespace graphlib
