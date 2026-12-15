#pragma once

#include "graphlib/core/graph.hpp"
#include "graphlib/core/result_types.hpp"
#include "graphlib/matching/min_weight_perfect.hpp"

namespace graphlib {

/// @brief 中国邮递员问题（Edmonds–Johnson，算法 6.4）。
///
/// 在连通、非负权的无向多重图上，求一条从某点出发、**覆盖每条边至少一次**、回到起点、
/// 总权最小的闭路线（邮递员路线）。流程：
/// 1. 检查非负权与连通性；
/// 2. 求奇度点集 O，k = |O|；
/// 3. 以原图最短路距离为权，在 O 上建完全图；
/// 4. 求该完全图的最小权完美匹配；
/// 5. 对每个匹配对沿最短路复制边，得到全偶度的多重图；
/// 6. 在多重图上跑 `HierholzerEulerTrail` 得到欧拉回路。
///
/// 匹配策略（构造参数，默认 `Auto`）：
/// - `Auto`：k ≤ dpThreshold（默认 20）用 `DpMinWeightPerfectMatching`，
///   否则用 `BlossomMinWeightPerfectMatching`（加权带花树，多项式）；
/// - `Dp`：始终用 DP；k 超过 dpThreshold 时抛 `std::invalid_argument`（DP 策略行为）；
/// - `Blossom`：始终用加权带花树；k 超过 blossomMaxVertices（默认 1000）时抛
///   `std::invalid_argument`；可通过构造参数放宽到硬上限 100000，或调用
///   `solve(g, matcher)` 注入自定义匹配器。
///
/// 约定：
/// - 负权边（含负权自环）→ 抛 `std::invalid_argument`；
/// - 忽略孤立点后仍有 ≥ 2 个含边连通块 → 返回 `ok = false`（正常无解，不抛异常）；
/// - `n == 0` 或 `m == 0` → `ok = true`、`totalCost = 0`；`n > 0` 时 `route = {0}`；
/// - `route` 为顶点序列，`routeEdgeIds` 为对应的原图边编号，`duplicatedEdgeIds` 为被复制的原边；
/// - 总权加法溢出抛 `std::overflow_error`；内部不变量（欧拉回路缺失、匹配器返回非法配对）
///   被破坏时抛 `std::logic_error`。
///
/// 复杂度：O(k·((n + m) log n) + matching + m)，k 为奇度点个数；
/// 匹配部分在 `Auto` 下：k ≤ dpThreshold 为 O(2^k·k)（默认 k ≤ 20 的常数规模），
/// k 较大时为加权带花树的 O(k³)，因此对 n 是多项式。
class ChinesePostman {
public:
    /// @brief 最小权完美匹配的实现选择。
    enum class Strategy {
        Auto,    ///< k ≤ dpThreshold 用 DP，否则用加权带花树。
        Dp,      ///< 始终用 bitmask DP（k 超过阈值抛异常）。
        Blossom  ///< 始终用加权带花树。
    };

    /// @brief 构造中国邮递员求解器。
    /// @param strategy 匹配策略，默认 `Auto`。
    /// @param dpThreshold `Auto`/`Dp` 使用 DP 的最大奇度点数（0..30），默认 20。
    /// @param blossomMaxVertices `Auto`/`Blossom` 使用加权带花树时的最大奇度点数
    ///        （0..100000），默认 1000。
    /// @throws std::invalid_argument dpThreshold 不在 [0, 30] 内，或
    ///         blossomMaxVertices 不在 [0, 100000] 内。
    explicit ChinesePostman(
        Strategy strategy = Strategy::Auto,
        int dpThreshold = DpMinWeightPerfectMatching::kDefaultMaxVertices,
        int blossomMaxVertices = BlossomMinWeightPerfectMatching::kDefaultMaxVertices);

    /// @brief 按构造时选择的策略求解（默认 Auto：小 k 用 DP，大 k 用加权带花树）。
    /// @param g 无向多重图；允许重边、自环、孤立点，边权必须非负。
    /// @return 邮递员路线；不连通时 `ok = false`。
    /// @throws std::invalid_argument 存在负权边，或匹配器规模超限。
    /// @throws std::overflow_error 总权值或匹配代价溢出。
    /// @throws std::logic_error 内部不变量被破坏。
    ChinesePostmanResult solve(const Graph& g) const;

    /// @brief 用注入的最小权完美匹配实现求解（例如自定义的加权带花树）。
    ///
    /// 只校验 `matcher` 返回的配对是否合法（对称、完美、代价值小于 `INF`），
    /// 不校验它是否最优——最优性由调用方选择的匹配器负责。
    /// @param g 同 `solve(const Graph&)`。
    /// @param matcher 匹配器，必须比本次调用活得久。
    /// @return 邮递员路线；不连通或匹配器返回无解时 `ok = false`。
    /// @throws std::invalid_argument 存在负权边。
    /// @throws std::overflow_error 总权值溢出。
    /// @throws std::logic_error 匹配器返回非法配对，或欧拉回路缺失。
    ChinesePostmanResult solve(const Graph& g, const MinWeightPerfectMatching& matcher) const;

    /// @brief 当前匹配策略。
    Strategy strategy() const noexcept { return strategy_; }

    /// @brief 当前 DP 阈值。
    int dpThreshold() const noexcept { return dpThreshold_; }

    /// @brief 当前加权带花树规模上限。
    int blossomMaxVertices() const noexcept { return blossomMaxVertices_; }

private:
    Strategy strategy_;
    int dpThreshold_;
    int blossomMaxVertices_;
};

}  // namespace graphlib
