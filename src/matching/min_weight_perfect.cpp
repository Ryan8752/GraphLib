#include "graphlib/matching/min_weight_perfect.hpp"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace graphlib {
namespace {

/// @brief 硬上限：保证 `1u << k` 在 uint32_t 内合法；真正的可用规模由内存决定（2^k 项）。
constexpr int kHardMaxVertices = 30;

/// @brief 安全加法；溢出返回 false，不抛异常（由调用方决定是“跳过”还是报错）。
bool tryAddWeight(Weight a, Weight b, Weight& out) {
    if (b > 0 && a > std::numeric_limits<Weight>::max() - b) {
        return false;
    }
    if (b < 0 && a < std::numeric_limits<Weight>::min() - b) {
        return false;
    }
    out = a + b;
    return true;
}

}  // namespace

DpMinWeightPerfectMatching::DpMinWeightPerfectMatching(int maxVertices) : maxVertices_(maxVertices) {
    if (maxVertices < 0 || maxVertices > kHardMaxVertices) {
        throw std::invalid_argument("DpMinWeightPerfectMatching: maxVertices must be in [0, " +
                                    std::to_string(kHardMaxVertices) + "]");
    }
}

MinWeightPerfectMatchingResult DpMinWeightPerfectMatching::solve(
    const std::vector<std::vector<Weight>>& cost) const {
    const int k = static_cast<int>(cost.size());
    for (const std::vector<Weight>& row : cost) {
        if (static_cast<int>(row.size()) != k) {
            throw std::invalid_argument("DpMinWeightPerfectMatching: cost matrix must be square");
        }
        for (Weight value : row) {
            if (value < 0) {
                throw std::invalid_argument("DpMinWeightPerfectMatching: cost entries must be non-negative");
            }
        }
    }
    if (k > maxVertices_) {
        throw std::invalid_argument("DpMinWeightPerfectMatching: k = " + std::to_string(k) +
                                    " exceeds the configured threshold " + std::to_string(maxVertices_));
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

    const std::uint32_t full = (std::uint32_t{1} << k) - 1u;
    const std::size_t stateCount = static_cast<std::size_t>(full) + 1;
    std::vector<char> feasible(stateCount, 0);   // 只用“允许配对”(< INF) 能否完美匹配
    std::vector<char> reachable(stateCount, 0);  // 是否存在总权可表示的完美匹配
    std::vector<Weight> dp(stateCount, 0);
    std::vector<int> choice(stateCount, -1);
    feasible[0] = 1;
    reachable[0] = 1;
    dp[0] = 0;

    for (std::uint32_t mask = 1; mask <= full; ++mask) {
        int i = 0;
        while (((mask >> i) & 1u) == 0u) {
            ++i;
        }

        bool anyFeasible = false;
        bool anyReachable = false;
        Weight best = 0;
        int bestPartner = -1;

        for (int j = i + 1; j < k; ++j) {
            if (((mask >> j) & 1u) == 0u) {
                continue;
            }
            const Weight pairCost = cost[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)];
            if (pairCost >= INF) {
                continue;  // 该对不允许配对。
            }
            const std::uint32_t rest = mask ^ (std::uint32_t{1} << i) ^ (std::uint32_t{1} << j);
            const std::size_t restIndex = static_cast<std::size_t>(rest);
            if (feasible[restIndex] == 0) {
                continue;
            }
            anyFeasible = true;
            if (reachable[restIndex] == 0) {
                continue;  // 剩余部分的任何完美匹配都已溢出，扩展后只会更大。
            }
            Weight candidate = 0;
            if (!tryAddWeight(pairCost, dp[restIndex], candidate)) {
                continue;  // 这一对会溢出；非负代价下不可能优于已找到的可行解。
            }
            if (!anyReachable || candidate < best) {
                best = candidate;
                bestPartner = j;
                anyReachable = true;
            }
        }

        feasible[static_cast<std::size_t>(mask)] = anyFeasible ? 1 : 0;
        reachable[static_cast<std::size_t>(mask)] = anyReachable ? 1 : 0;
        if (anyReachable) {
            dp[static_cast<std::size_t>(mask)] = best;
            choice[static_cast<std::size_t>(mask)] = bestPartner;
        }
    }

    if (feasible[static_cast<std::size_t>(full)] == 0) {
        return result;  // 无完美匹配
    }
    if (reachable[static_cast<std::size_t>(full)] == 0) {
        throw std::overflow_error("DpMinWeightPerfectMatching: optimal total cost overflows Weight");
    }

    result.ok = true;
    result.totalCost = dp[static_cast<std::size_t>(full)];
    std::uint32_t mask = full;
    while (mask != 0u) {
        int i = 0;
        while (((mask >> i) & 1u) == 0u) {
            ++i;
        }
        const int j = choice[static_cast<std::size_t>(mask)];
        result.match[static_cast<std::size_t>(i)] = j;
        result.match[static_cast<std::size_t>(j)] = i;
        mask ^= (std::uint32_t{1} << i) ^ (std::uint32_t{1} << j);
    }
    return result;
}

}  // namespace graphlib
