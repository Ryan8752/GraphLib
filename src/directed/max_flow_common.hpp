#pragma once

#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

#include "graphlib/core/digraph.hpp"
#include "graphlib/core/result_types.hpp"

namespace graphlib {
namespace detail {

/// @brief 残量网络中的一条边（有向）。
struct ResidualEdge {
    int to = 0;      ///< 弧头。
    Weight cap = 0;  ///< 剩余容量。
    int rev = -1;    ///< 反向边在 edges 中的下标。
};

/// @brief 最大流公共输入校验。
///
/// 顺序与最短路算法保持一致：先检查源/汇范围，再检查 s == t，最后检查容量非负。
inline void checkMaxFlowInputs(const Digraph& g, int s, int t, const char* algorithm) {
    const int n = g.vertexCount();
    if (s < 0 || s >= n) {
        throw std::out_of_range(std::string(algorithm) +
                                ": source vertex out of range: " + std::to_string(s));
    }
    if (t < 0 || t >= n) {
        throw std::out_of_range(std::string(algorithm) +
                                ": sink vertex out of range: " + std::to_string(t));
    }
    if (s == t) {
        throw std::invalid_argument(std::string(algorithm) +
                                    ": source and sink must be different");
    }
    for (const Arc& arc : g.arcs()) {
        if (arc.w < 0) {
            throw std::invalid_argument(std::string(algorithm) +
                                        ": negative arc capacity: " + std::to_string(arc.w));
        }
    }
}

/// @brief 由原图构造残量网络。
///
/// 每条非自环原弧对应一对残量边：正向容量 = 原容量，反向容量 = 0。
/// 自环不建残量边，`forward[arcId] = -1`，其流量固定为 0。
struct ResidualNetwork {
    std::vector<std::vector<int>> adj;  ///< 每个顶点的残量边下标。
    std::vector<ResidualEdge> edges;    ///< 残量边表；正反边成对，下标 i 与 i^1 互反。
    std::vector<int> forward;           ///< 每条原弧对应的正向残量边下标；自环为 -1。

    explicit ResidualNetwork(const Digraph& g)
        : adj(static_cast<std::size_t>(g.vertexCount())),
          forward(static_cast<std::size_t>(g.arcCount()), -1) {
        edges.reserve(static_cast<std::size_t>(g.arcCount()) * 2);
        for (int arcId = 0; arcId < g.arcCount(); ++arcId) {
            const Arc& arc = g.arc(arcId);
            if (arc.from == arc.to) {
                continue;  // 自环不参与流。
            }
            forward[static_cast<std::size_t>(arcId)] = static_cast<int>(edges.size());
            addEdge(arc.from, arc.to, arc.w);
        }
    }

    /// @brief 加一对正向/反向残量边。
    void addEdge(int from, int to, Weight capacity) {
        const int forwardIndex = static_cast<int>(edges.size());
        edges.push_back(ResidualEdge{to, capacity, forwardIndex + 1});
        edges.push_back(ResidualEdge{from, 0, forwardIndex});
        adj[static_cast<std::size_t>(from)].push_back(forwardIndex);
        adj[static_cast<std::size_t>(to)].push_back(forwardIndex + 1);
    }
};

/// @brief 把残量网络还原为 `FlowResult`。
inline FlowResult makeFlowResult(const Digraph& g, const ResidualNetwork& network, Weight value) {
    FlowResult result;
    result.value = value;
    result.flow.assign(static_cast<std::size_t>(g.arcCount()), 0);
    for (int arcId = 0; arcId < g.arcCount(); ++arcId) {
        const int forwardIndex = network.forward[static_cast<std::size_t>(arcId)];
        if (forwardIndex < 0) {
            continue;  // 自环流量为 0。
        }
        result.flow[static_cast<std::size_t>(arcId)] =
            g.arc(arcId).w - network.edges[static_cast<std::size_t>(forwardIndex)].cap;
    }
    return result;
}

/// @brief 最大流值的安全加法；溢出抛 `std::overflow_error`。
inline Weight addFlowValue(Weight total, Weight amount, const char* algorithm) {
    if (amount > 0 && total > std::numeric_limits<Weight>::max() - amount) {
        throw std::overflow_error(std::string(algorithm) + ": max flow value overflows Weight");
    }
    return total + amount;
}

}  // namespace detail
}  // namespace graphlib
