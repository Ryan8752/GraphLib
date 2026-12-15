#pragma once

#include <vector>

#include "graphlib/core/types.hpp"

namespace graphlib {

/// @brief DFS 结果（算法 2.1）。
struct DFSResult {
    std::vector<int> order;   ///< 访问顺序（顶点编号）。
    std::vector<int> parent;  ///< DFS 树父结点，根为 -1。
    std::vector<int> dfn;     ///< 首次访问时间戳（1-based），未访问为 0。
};

/// @brief BFS 结果（算法 2.3）。
struct BFSResult {
    std::vector<int> order;       ///< 发现顺序（顶点编号）。
    std::vector<int> parent;      ///< BFS 树父结点，根为 -1。
    std::vector<int> parentEdge;  ///< BFS 树边编号，根为 -1。
    std::vector<int> dist;        ///< 到源点的边数距离，不可达为 -1。
};

/// @brief 二分图判定结果（算法 3.1）。
struct BipartiteResult {
    bool isBipartite = true;   ///< 是否为二分图。
    std::vector<int> color;    ///< 0/1 两色；-1 表示未染色（判定失败时可能有剩余点）。
};

/// @brief 割点结果（算法 2.2）。
struct CutVerticesResult {
    std::vector<char> isCutVertex;  ///< 长度为 n，1 表示割点。
    std::vector<int> cutVertices;   ///< 割点编号，升序。
};

/// @brief 桥结果（算法 2.2 的 low 判定推论：low[v] > dfn[u]）。
struct BridgesResult {
    std::vector<int> edgeIds;   ///< 桥的边编号，升序。
    std::vector<char> isBridge; ///< 长度为 m，1 表示桥。
};

/// @brief 一个点双连通分量（块）。
///
/// 约定：
/// - `edgeIds` 与 `vertices` 均升序；
/// - 孤立点（度为 0）单独成块：`edgeIds` 为空、`vertices` 只有一个点；
/// - 自环单独成块：`edgeIds` 只含该自环、`vertices` 只含其端点；
/// - 割点可以出现在多个块的 `vertices` 中。
struct BiconnectedComponent {
    std::vector<int> edgeIds;  ///< 块内边编号，0-based，升序。
    std::vector<int> vertices; ///< 块内顶点编号，升序。
};

/// @brief 点双连通分量结果（算法 4.1）。
///
/// `components` 按“最小边编号”升序排列；无边块（孤立点）排在最后，
/// 并按顶点编号升序。保证每条边恰好属于一个块。
struct BiconnectedComponentsResult {
    std::vector<BiconnectedComponent> components;
};

/// @brief 平面性判定结果（算法 10.1，DMP）。
///
/// `isPlanar` 为 true 表示图可以画在平面上且边只在公共端点相交。空图、
/// 孤立点、森林、桥和只由 K2 块组成的图都按平面图处理。
struct PlanarityResult {
    bool isPlanar = true;  ///< 图是否可平面。
};

/// @brief 匹配结果（二分图/一般图/极大匹配共用）。
struct MatchingResult {
    int size = 0;              ///< 匹配边数。
    std::vector<int> match;    ///< match[v] = 配对点，未匹配为 -1。
    std::vector<int> edgeIds;  ///< 匹配边编号，0-based。
};

/// @brief 单源最短路结果。
struct ShortestPathResult {
    std::vector<Weight> dist;      ///< 到各点的最短距离，不可达为 INF。
    std::vector<int> parentEdge;   ///< 最短路树上指向该点的边编号，源点为 -1。
    bool hasNegativeCycle = false; ///< 仅 Bellman-Ford 类算法会置 true；表示从源点可达的负环。
};

/// @brief 拓扑排序结果（Kahn）。
struct TopologicalSortResult {
    bool ok = false;             ///< 是否为 DAG（false 表示存在有向环）。
    std::vector<int> order;      ///< 拓扑序；有环时只包含已成功出队的顶点，是部分序。
};

/// @brief 全源最短路结果。
struct APSPResult {
    std::vector<std::vector<Weight>> dist;  ///< n x n 距离矩阵，不可达为 INF。
    bool hasNegativeCycle = false;          ///< 检测到负环时为 true；Floyd/Johnson 会填写。
};

/// @brief 布尔可达矩阵：0/1，按行存储。
using BooleanMatrix = std::vector<std::vector<char>>;

/// @brief 传递闭包结果。
struct TransitiveClosureResult {
    BooleanMatrix reachable;  ///< n x n 布尔矩阵；reachable[i][j] = 1 表示 i 可到达 j。
};

/// @brief 最小生成树/森林结果。
struct MSTResult {
    Weight totalWeight = 0;    ///< 选中边的权值和。
    std::vector<int> edgeIds;  ///< 选中边编号，0-based。
    bool connected = true;     ///< 原图是否连通；false 时结果为最小生成森林。
};

/// @brief 中国邮递员（Edmonds–Johnson，算法 6.4）结果。
///
/// 约定：
/// - `n > 0` 时 `route` 为**闭合顶点序列**（`front == back`），长度 = `routeEdgeIds.size() + 1`；
///   无边图 `n > 0` 时为 `{0}`；`n == 0` 时 `route` 与 `routeEdgeIds` 都为空；
/// - `routeEdgeIds[i]` 是第 i 步走过的**原图边编号**，复制出来的边映射回被复制的原边，
///   因此同一条原边可以出现多次；长度 = 原图边数 + `duplicatedEdgeIds.size()`；
/// - `duplicatedEdgeIds` 每额外复制一条边追加一个原边编号，按复制顺序、允许重复；
/// - `totalCost` = 原图所有边权之和 + 重复边权之和（加法溢出抛 `std::overflow_error`）；
/// - `ok = false`（不连通等无解情形）时 `totalCost = 0`、三个序列均为空。
struct ChinesePostmanResult {
    bool ok = false;                    ///< 是否存在可行的邮递员闭路线。
    Weight totalCost = 0;               ///< 路线总权值。
    std::vector<int> route;             ///< 顶点序列，闭合；长度 = routeEdgeIds.size() + 1。
    std::vector<int> routeEdgeIds;      ///< 每一步对应的原图边编号，0-based，可重复。
    std::vector<int> duplicatedEdgeIds; ///< 被额外复制的原边编号，每条复制边一个元素。
};

/// @brief 最大流结果。
struct FlowResult {
    Weight value = 0;          ///< 最大流值。
    std::vector<Weight> flow;  ///< 每条原弧上的流量，下标为弧编号。
};

/// @brief 欧拉迹/欧拉回路结果。
struct EulerResult {
    bool exists = false;       ///< 是否存在满足要求的欧拉迹/回路。
    std::vector<int> vertices; ///< 顶点序列，长度 = edgeIds.size() + 1。
    std::vector<int> edgeIds;  ///< 依次经过的边编号，0-based。
};

/// @brief 欧拉迹存在性分析（算法 3.2 / 3.3 的公共前提检查）。
///
/// 判定准则（推论 3.1）：所有含边顶点属于同一连通块，且奇度顶点数为 0 或 2。
/// 无边图按存在空欧拉迹处理：`hasEulerTrail = isCircuit = true`。
struct EulerTrailAnalysis {
    bool hasEulerTrail = false;    ///< 是否存在欧拉迹/欧拉回路。
    bool isCircuit = false;        ///< 是否要求欧拉回路：奇度顶点为 0 个（m = 0 时也为 true）。
    std::vector<int> oddVertices;  ///< 奇度顶点编号，升序；无解时也会列出，便于诊断。
    int startVertex = -1;          ///< 建议起点：最小奇度点，否则最小非孤立点；无解或 n = 0 时为 -1。
    int edgeComponentCount = 0;    ///< 含边连通块个数；> 1 时不存在欧拉迹。
};

/// @brief 欧拉划分（算法 9.3）中的一条极长迹/极长闭迹。
struct EulerTrailSegment {
    std::vector<int> vertices; ///< 顶点序列，长度 = edgeIds.size() + 1。
    std::vector<int> edgeIds;  ///< 依次经过的边编号，0-based。
};

/// @brief 欧拉划分结果（算法 9.3）。
struct EulerPartitionResult {
    std::vector<EulerTrailSegment> trails; ///< 边不交的极长迹/闭迹，按生成顺序。
};

/// @brief 强连通分量结果。
struct SCCResult {
    int componentCount = 0;                    ///< 分量个数。
    std::vector<int> component;                ///< component[v] = 所属分量编号，0-based。
    std::vector<std::vector<int>> components;  ///< 每个分量的顶点列表。
};

/// @brief 边染色结果。
struct EdgeColoringResult {
    int colorCount = 0;    ///< 使用到的颜色数。
    std::vector<int> color; ///< color[edgeId] = 颜色编号，1..colorCount。
};

/// @brief 点染色结果。
struct VertexColoringResult {
    int colorCount = 0;    ///< 使用到的颜色数。
    std::vector<int> color; ///< color[v] = 颜色编号，1..colorCount。
};

}  // namespace graphlib
