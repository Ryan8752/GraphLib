#pragma once

#include "graphlib/matching/matching_solver.hpp"

namespace graphlib {

/// @brief 贪心求极大边独立集/极大匹配（算法 8.2）。
///
/// 按边编号从小到大扫描：若一条非自环边的两个端点都还未匹配，就选入匹配。
/// 结束后不存在一条两端都未匹配的边，因此结果是**极大**匹配，但不保证最大。
///
/// 约定：
/// - 自环不选（匹配边两端必须不同）；
/// - 重边只可能选入第一条，后续边因端点已匹配而跳过；
/// - `edgeIds` 按选入顺序（即边编号升序）；复杂度 O(n+m)。
class MaximalMatching : public MatchingSolver {
public:
    MatchingResult solve(const Graph& g) const override;
};

}  // namespace graphlib
