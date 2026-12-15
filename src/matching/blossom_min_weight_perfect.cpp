#include "graphlib/matching/min_weight_perfect.hpp"

#include <cstddef>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// 第三方加权带花树实现（MIT License，来源与许可证见 THIRD_PARTY_NOTICES.md）。
// 用 pragma / system_header 包住 include，避免第三方代码的告警污染本库的 /W4 构建。
#if defined(_MSC_VER)
#pragma warning(push, 0)
#endif
#include "detail/mwmatching_include.hpp"
#if defined(_MSC_VER)
#pragma warning(pop)
#endif

namespace graphlib {
namespace {

/// @brief 硬上限：只是防止无意义的巨大分配；真正的可用规模由内存决定。
constexpr int kHardMaxVertices = BlossomMinWeightPerfectMatching::kHardMaxVertices;

/// @brief 非负整数的安全加法；溢出返回 false。
bool tryAddNonNegative(Weight a, Weight b, Weight& out) {
    if (a < 0 || b < 0) {
        return false;
    }
    if (a > std::numeric_limits<Weight>::max() - b) {
        return false;
    }
    out = a + b;
    return true;
}

/// @brief 非负整数的安全乘法；溢出返回 false。
bool tryMultiplyNonNegative(Weight a, Weight b, Weight& out) {
    if (a < 0 || b < 0) {
        return false;
    }
    if (a == 0 || b == 0) {
        out = 0;
        return true;
    }
    if (a > std::numeric_limits<Weight>::max() / b) {
        return false;
    }
    out = a * b;
    return true;
}

}  // namespace

BlossomMinWeightPerfectMatching::BlossomMinWeightPerfectMatching(int maxVertices)
    : maxVertices_(maxVertices) {
    if (maxVertices < 0 || maxVertices > kHardMaxVertices) {
        throw std::invalid_argument("BlossomMinWeightPerfectMatching: maxVertices must be in [0, " +
                                    std::to_string(kHardMaxVertices) + "]");
    }
}

MinWeightPerfectMatchingResult BlossomMinWeightPerfectMatching::solve(
    const std::vector<std::vector<Weight>>& cost) const {
    const int k = static_cast<int>(cost.size());
    for (const std::vector<Weight>& row : cost) {
        if (static_cast<int>(row.size()) != k) {
            throw std::invalid_argument(
                "BlossomMinWeightPerfectMatching: cost matrix must be square");
        }
        for (Weight value : row) {
            if (value < 0) {
                throw std::invalid_argument(
                    "BlossomMinWeightPerfectMatching: cost entries must be non-negative");
            }
        }
    }
    if (k > maxVertices_) {
        throw std::invalid_argument("BlossomMinWeightPerfectMatching: k = " + std::to_string(k) +
                                    " exceeds the configured threshold " +
                                    std::to_string(maxVertices_));
    }

    MinWeightPerfectMatchingResult result;
    result.match.assign(static_cast<std::size_t>(k), -1);
    if (k == 0) {
        result.ok = true;
        return result;
    }
    if (k % 2 != 0) {
        return result;  // 奇数个点不可能完美匹配：正常无解。
    }

    // 1. 找出所有允许配对（代价 < INF）与最小有限代价。
    Weight minCost = INF;
    bool hasAnyEdge = false;
    bool everyVertexHasEdge = true;
    std::vector<char> hasIncident(static_cast<std::size_t>(k), 0);
    for (int i = 0; i < k; ++i) {
        for (int j = i + 1; j < k; ++j) {
            const Weight value = cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
            if (value >= INF) {
                continue;
            }
            hasAnyEdge = true;
            hasIncident[static_cast<std::size_t>(i)] = 1;
            hasIncident[static_cast<std::size_t>(j)] = 1;
            if (value < minCost) {
                minCost = value;
            }
        }
    }
    if (!hasAnyEdge) {
        return result;
    }
    for (int v = 0; v < k; ++v) {
        if (hasIncident[static_cast<std::size_t>(v)] == 0) {
            everyVertexHasEdge = false;
            break;
        }
    }
    if (!everyVertexHasEdge) {
        return result;  // 有孤立点，不可能完美匹配。
    }

    // 2. 平移 + 缩放：cost' = (cost - minCost) / g。
    //    完美匹配恒有 k/2 条边，因此平移不改变最优配对；除以公因数也不改变。
    Weight scale = 0;
    std::vector<std::vector<Weight>> shifted(
        static_cast<std::size_t>(k), std::vector<Weight>(static_cast<std::size_t>(k), 0));
    for (int i = 0; i < k; ++i) {
        for (int j = i + 1; j < k; ++j) {
            const Weight value = cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
            if (value >= INF) {
                continue;
            }
            const Weight delta = value - minCost;  // 非负，且不会溢出
            shifted[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] = delta;
            scale = std::gcd(scale, delta);
        }
    }
    if (scale == 0) {
        scale = 1;
    }
    if (scale > 1) {
        for (int i = 0; i < k; ++i) {
            for (int j = i + 1; j < k; ++j) {
                shifted[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] /= scale;
            }
        }
    }

    // 3. 构造最大权匹配实例：边权取 -cost'，再由基数优先调整保证先最大化匹配数。
    std::vector<mwmatching::Edge<Weight>> edges;
    edges.reserve(static_cast<std::size_t>(k) * static_cast<std::size_t>(k - 1) / 2);
    for (int i = 0; i < k; ++i) {
        for (int j = i + 1; j < k; ++j) {
            if (cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] >= INF) {
                continue;
            }
            const Weight scaledCost = shifted[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
            edges.emplace_back(static_cast<mwmatching::VertexId>(i),
                               static_cast<mwmatching::VertexId>(j), -scaledCost);
        }
    }

    std::vector<mwmatching::Edge<Weight>> adjusted;
    std::vector<mwmatching::VertexPair> pairs;
    try {
        adjusted = mwmatching::adjust_weights_for_maximum_cardinality_matching(edges);
        pairs = mwmatching::maximum_weight_matching(adjusted);
    } catch (const std::invalid_argument& ex) {
        // 上游把“权重超出安全范围”也表示为 invalid_argument；此处输入已校验，
        // 剩下的只可能是数值范围问题，按 overflow_error 报告。
        throw std::overflow_error(
            std::string("BlossomMinWeightPerfectMatching: cost magnitude exceeds supported range: ") +
            ex.what());
    }

    // 4. 还原配对并校验。
    std::vector<int> match(static_cast<std::size_t>(k), -1);
    int matchedVertices = 0;
    for (const mwmatching::VertexPair& pair : pairs) {
        if (pair.first >= static_cast<mwmatching::VertexId>(k) ||
            pair.second >= static_cast<mwmatching::VertexId>(k) || pair.first == pair.second) {
            throw std::logic_error(
                "BlossomMinWeightPerfectMatching: weighted blossom returned an invalid pair");
        }
        const int u = static_cast<int>(pair.first);
        const int v = static_cast<int>(pair.second);
        if (match[static_cast<std::size_t>(u)] != -1 || match[static_cast<std::size_t>(v)] != -1) {
            throw std::logic_error(
                "BlossomMinWeightPerfectMatching: weighted blossom returned overlapping pairs");
        }
        match[static_cast<std::size_t>(u)] = v;
        match[static_cast<std::size_t>(v)] = u;
        matchedVertices += 2;
    }

    if (matchedVertices != k) {
        return result;  // 最大基数 < k/2：不存在完美匹配。
    }

    // 5. 用原始代价重算总权：scaledSum * scale + (k/2) * minCost。
    Weight scaledSum = 0;
    for (int i = 0; i < k; ++i) {
        const int j = match[static_cast<std::size_t>(i)];
        if (j < i) {
            continue;
        }
        const Weight scaledCost = shifted[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
        if (!tryAddNonNegative(scaledSum, scaledCost, scaledSum)) {
            throw std::overflow_error(
                "BlossomMinWeightPerfectMatching: optimal total cost overflows Weight");
        }
    }

    Weight scaledPart = 0;
    if (!tryMultiplyNonNegative(scaledSum, scale, scaledPart)) {
        throw std::overflow_error(
            "BlossomMinWeightPerfectMatching: optimal total cost overflows Weight");
    }
    Weight basePart = 0;
    if (!tryMultiplyNonNegative(static_cast<Weight>(k / 2), minCost, basePart)) {
        throw std::overflow_error(
            "BlossomMinWeightPerfectMatching: optimal total cost overflows Weight");
    }
    Weight totalCost = 0;
    if (!tryAddNonNegative(scaledPart, basePart, totalCost)) {
        throw std::overflow_error(
            "BlossomMinWeightPerfectMatching: optimal total cost overflows Weight");
    }

    result.ok = true;
    result.match = std::move(match);
    result.totalCost = totalCost;
    return result;
}

}  // namespace graphlib
