#pragma once

#include "graphlib/core/graph.hpp"
#include "graphlib/core/result_types.hpp"

namespace graphlib {

/// @brief 欧拉划分（算法 9.3）：把边集划分成若干条边不交的极长迹/极长闭迹。
///
/// 约定：
/// - 反复从“剩余图的最小编号奇度点”出发（无奇度点时取最小编号非孤立点），
///   沿未用边走一条极长迹（走到当前顶点无未用边可走为止）；
/// - 每条边恰好属于一条 trail，trail 的顺序即生成顺序；
/// - 每条 trail 同时给出顶点序列与边编号序列，供 DCEC 把边分成两组；
/// - 生成结果确定：起点取最小编号，走边时取邻接表顺序中的第一条未用边。
///
/// 复杂度：O((n + m) log n)（用有序集合维护奇度点与非孤立点）；边权忽略。
/// 异常：不抛异常。
class EulerPartition {
public:
    /// @param g 无向图，可含重边/自环、可不连通。
    /// @return EulerPartitionResult；无边图返回空 `trails`。
    EulerPartitionResult solve(const Graph& g) const;
};

}  // namespace graphlib
