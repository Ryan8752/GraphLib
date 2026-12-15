#pragma once

#include <vector>

#include "graphlib/core/types.hpp"

namespace graphlib {

/// @brief 最小权完美匹配结果（算法 6.4 第 3 步的返回结构）。
///
/// 约定：
/// - `match.size()` 恒等于输入点数 k；`match[i]` 是 i 的配对点，未匹配为 -1；
/// - 成功时 `match` 是对称的完美配对：`match[match[i]] == i`，`match[i] != i`；
/// - `ok = false` 时 `match` 全为 -1、`totalCost = 0`（不让调用方读到半成品）。
struct MinWeightPerfectMatchingResult {
    bool ok = false;         ///< 是否存在总权有限（每对代价 < INF）的完美匹配。
    std::vector<int> match;  ///< match[i] = 配对点；未匹配为 -1；长度 = k。
    Weight totalCost = 0;    ///< 匹配对的代价之和；ok = false 时为 0。
};

/// @brief 一般图最小权完美匹配抽象接口（算法 6.4：Edmonds–Johnson 中国邮递员的第 3 步）。
///
/// 输入为 k×k 代价矩阵 `cost`（k 个点两两配对的代价）：
/// - `k == 0` 视为空匹配，返回 `ok = true`；
/// - 只读取上三角 `cost[i][j] (i < j)`，对角线元素被忽略；调用方应传入对称矩阵；
/// - 元素必须**非负**，出现负代价抛 `std::invalid_argument`（本接口服务于最短路距离型代价）；
/// - `cost[i][j] >= INF` 视为“i、j 不允许配对”，不会参与加法。
///
/// 语义：
/// - “无完美匹配”（k 为奇数，或有限代价的配对无法覆盖全部点）返回 `ok = false`，**不抛异常**；
/// - 输入不是方阵属于前提违反，抛 `std::invalid_argument`；
/// - 具体实现可以设置规模上限，超过上限抛 `std::invalid_argument`；
/// - 最优总权超出 `Weight` 可表示范围时抛 `std::overflow_error`。
class MinWeightPerfectMatching {
public:
    virtual ~MinWeightPerfectMatching() = default;

    /// @brief 求最小权完美匹配。
    /// @param cost k×k 非负代价矩阵，`INF` 表示不允许配对。
    /// @return 配对 `match` 与总代价；无解时 `ok = false`。
    /// @throws std::invalid_argument 矩阵非方阵、含负代价或规模超过实现上限。
    /// @throws std::overflow_error 最优总权超出 `Weight` 可表示范围。
    virtual MinWeightPerfectMatchingResult solve(const std::vector<std::vector<Weight>>& cost) const = 0;
};

/// @brief bitmask DP 版最小权完美匹配（正确性优先实现，作为加权带花树的 oracle）。
///
/// 递推：`dp[mask]` = 让 `mask` 中的点两两配对的有限最小代价。
/// 取 `mask` 的最低位 i，枚举 `j ∈ mask \ {i}`，转移
/// `dp[mask] = min(cost[i][j] + dp[mask ^ (1<<i) ^ (1<<j)])`，用 `choice[mask]` 恢复配对。
///
/// 复杂度：O(2^k · k) 时间、O(2^k) 空间，k 为点数。
///
/// 规模阈值：`k > maxVertices`（构造参数，默认 20）抛 `std::invalid_argument`；
/// 该阈值是资源保护，不是“无解”。大 k 由加权带花树承担。
///
/// 约定：
/// - 允许 k = 0（返回 `ok = true`、空 `match`）；
/// - k 为奇数或有限代价无法覆盖全部点时返回 `ok = false`；
/// - 内部用安全加法，避免 `long long` 溢出；最优总权不可表示时抛 `std::overflow_error`。
class DpMinWeightPerfectMatching : public MinWeightPerfectMatching {
public:
    /// @brief 默认规模阈值：奇度点数超过 20 时 DP 内存/时间不可接受。
    static constexpr int kDefaultMaxVertices = 20;

    /// @brief 构造 DP 匹配器。
    /// @param maxVertices 允许的最大点数（0..30），默认 20。
    /// @throws std::invalid_argument maxVertices 为负或超过硬上限 30。
    explicit DpMinWeightPerfectMatching(int maxVertices = kDefaultMaxVertices);

    /// @copydoc MinWeightPerfectMatching::solve
    MinWeightPerfectMatchingResult solve(const std::vector<std::vector<Weight>>& cost) const override;

    /// @brief 当前规模阈值。
    int maxVertices() const noexcept { return maxVertices_; }

private:
    int maxVertices_;
};

/// @brief Edmonds 加权带花树版最小权完美匹配（多项式实现）。
///
/// 实现方式：把最小权完美匹配转化为“最大权、最大基数匹配”——
/// 先对所有有限代价做平移与等比缩放（不改变最优配对），再把缩放后的代价取负作为边权，
/// 调用 MIT 许可的加权带花树实现求解（来源见仓库根目录 `THIRD_PARTY_NOTICES.md`），
/// 最后用原始代价重算总权。变换细节：
/// - `shifted = cost - minCost`，因任意完美匹配都恰有 k/2 条边，平移不改变最优配对；
/// - 再除以所有 `shifted` 的最大公约数，缩小数值范围；
/// - 边权取 `-shifted/g`，并用“基数优先”权重调整，保证先取最大基数、再取最小代价。
///
/// 语义与 `MinWeightPerfectMatching` 一致：
/// - `k == 0` 返回 `ok = true`、空 `match`；
/// - `k` 为奇数或有限代价无法覆盖全部点返回 `ok = false`；
/// - 非方阵、含负代价、`k > maxVertices` 抛 `std::invalid_argument`；
/// - 代价跨度超出内部缩放的安全范围，或最优总权超出 `Weight` 可表示范围，
///   抛 `std::overflow_error`（不会返回错误的匹配）。
///
/// 复杂度：O(k³)（上游 C++ 实现的界；与边数无关的稠密实现），空间 O(k² + m)。
/// 默认 `maxVertices = 1000`，完全图约 50 万条边。
class BlossomMinWeightPerfectMatching : public MinWeightPerfectMatching {
public:
    /// @brief 默认规模上限：k = 1000 时完全图约 50 万条边。
    static constexpr int kDefaultMaxVertices = 1000;
    /// @brief 构造参数 maxVertices 的硬上限。
    static constexpr int kHardMaxVertices = 100000;

    /// @brief 构造加权带花树匹配器。
    /// @param maxVertices 允许的最大点数（0..100000），默认 1000。
    /// @throws std::invalid_argument maxVertices 为负或超过硬上限 100000。
    explicit BlossomMinWeightPerfectMatching(int maxVertices = kDefaultMaxVertices);

    /// @copydoc MinWeightPerfectMatching::solve
    MinWeightPerfectMatchingResult solve(const std::vector<std::vector<Weight>>& cost) const override;

    /// @brief 当前规模阈值。
    int maxVertices() const noexcept { return maxVertices_; }

private:
    int maxVertices_;
};

}  // namespace graphlib
