# ALGORITHMS.md — 算法覆盖表

本文件是算法覆盖的单一事实来源：逐项列出算法编号、类名、文件、复杂度与测试组。`README.md` 只保留模块摘要，两者冲突时以本文件为准。

覆盖结论：本学期学习的 **41 个图算法全部实现**。另外提供桥（2.2 的推论）与 Dinic 最大流（bonus）。

## 0. 基础设施（不计入 41 项）

| 组件 | 类 / 文件 | 说明 | 复杂度 | 测试组 |
| --- | --- | --- | --- | --- |
| 无向多重图 | `graphlib::Graph`<br>`include/graphlib/core/graph.hpp`<br>`src/core/graph.cpp` | 0-based 顶点/边编号；允许重边、自环；`addEdge` 返回稳定边编号；点/边导出子图；值语义 | `addEdge` O(1)；`degree`/`adjacent` O(1)；`isSimple` O(m log m)；`vertexInduced`/`edgeInduced` O(n+m) | `core` |
| 有向多重图 | `graphlib::Digraph`<br>`include/graphlib/core/digraph.hpp`<br>`src/core/digraph.cpp` | 出弧表 + 入弧表；允许重弧、自环；`addArc` 返回稳定弧编号；点/弧导出子图 | `addArc` O(1)；`outDegree`/`inDegree` O(1)；`isSimple` O(m log m) | `core` |
| 并查集 | `graphlib::DSU`<br>`include/graphlib/core/dsu.hpp` | 路径压缩 + 按秩合并；维护集合大小与集合个数 | 近似 O(α(n)) / 操作 | `core` |
| 距离矩阵 | `graphlib::DistanceMatrix`<br>`include/graphlib/core/distance_matrix.hpp` | `INF`、`makeDistanceMatrix`、`formatDistance`、`printDistanceMatrix` | 构造 O(n²) | `core` |
| 权值类型 | `graphlib::Weight` / `graphlib::INF`<br>`include/graphlib/core/types.hpp` | 边权统一 `long long`；`INF = LLONG_MAX / 4` | — | `core` |
| 结果结构 | `DFSResult`、`BFSResult`、`BipartiteResult`、`CutVerticesResult`、`BridgesResult`、`BiconnectedComponent`、`BiconnectedComponentsResult`、`PlanarityResult`、`MatchingResult`、`ShortestPathResult`、`TopologicalSortResult`、`APSPResult`、`BooleanMatrix`、`TransitiveClosureResult`、`MSTResult`、`ChinesePostmanResult`、`FlowResult`、`EulerResult`、`EulerTrailAnalysis`、`EulerTrailSegment`、`EulerPartitionResult`、`SCCResult`、`EdgeColoringResult`、`VertexColoringResult`<br>`include/graphlib/core/result_types.hpp` | 各算法统一返回结构；正常“无解”用 `bool` 字段表示；`BooleanMatrix` 为 0/1 `char` 矩阵 | — | `core` |
| 测试框架 | `tests/test_framework.hpp` | `TEST_GROUP`/`TEST`/`CHECK`/`CHECK_EQ`/`CHECK_THROW`；`--list`、`--group`；失败打印文件/行号 | — | 自身 |
| 欧拉迹接口 | `graphlib::EulerTrailSolver`<br>`graphlib::analyzeEulerTrail` / `EulerTrailAnalysis`<br>`include/graphlib/euler/euler_trail.hpp`<br>`src/euler/euler_trail.cpp` | 抽象求解接口（Fleury / Hierholzer 实现）；存在性判定：含边点同一连通块、奇度点 0 或 2 | O(n+m) | `euler` |
| 匹配接口 | `graphlib::MatchingSolver`<br>`include/graphlib/matching/matching_solver.hpp` | 抽象匹配接口（匈牙利 / HK / 带花树 / 极大匹配 / MDMatching 实现）；返回 `MatchingResult` | — | `matching` |
| 最短路接口 | `graphlib::ShortestPathSolver`<br>`graphlib::DirectedShortestPathSolver`<br>`include/graphlib/shortest_path/shortest_path_solver.hpp` | 无向/有向单源最短路抽象接口；`Dijkstra`、`BellmanFord` 同时实现两者，`DagShortestPath` 只实现有向版 | — | `shortest_path` |
| 全源最短路接口 | `graphlib::AllPairsSolver`<br>`graphlib::DirectedAllPairsSolver`<br>`include/graphlib/shortest_path/all_pairs_solver.hpp` | 无向/有向全源最短路抽象接口；Slow/Faster/Floyd/Johnson 同时实现两者 | — | `apsp` |
| 最小生成树接口 | `graphlib::MSTAlgorithm`<br>`include/graphlib/mst/mst_solver.hpp` | 无向 `Graph` 上的 MST/MSF 抽象接口；GenericMST/Prim/Kruskal 实现 | — | `mst` |
| 最大流接口 | `graphlib::MaxFlowSolver`<br>`include/graphlib/directed/max_flow_solver.hpp` | 有向图最大流抽象接口；Ford–Fulkerson/Dinic 实现，返回 `FlowResult` | — | `max_flow` |
| 边染色接口 | `graphlib::EdgeColoringSolver`<br>`include/graphlib/coloring/edge_coloring_solver.hpp` | 无向图边染色抽象接口；`DCEC`、`MishraGriesEdgeColoring` 实现，返回 `EdgeColoringResult` | — | `edge_coloring` |
| 最小权完美匹配接口 | `graphlib::MinWeightPerfectMatching`<br>`graphlib::MinWeightPerfectMatchingResult`<br>`graphlib::DpMinWeightPerfectMatching`<br>`graphlib::BlossomMinWeightPerfectMatching`<br>`include/graphlib/matching/min_weight_perfect.hpp`<br>`src/matching/min_weight_perfect.cpp`<br>`src/matching/blossom_min_weight_perfect.cpp` | 一般图最小权完美匹配；DP 版用于小 k（正确性 oracle），加权带花树用于大 k；无完美匹配返回 `ok=false`，规模超阈值/非方阵/负代价抛 `std::invalid_argument`。加权带花树底层为 MIT 第三方实现，见 `THIRD_PARTY_NOTICES.md` | DP O(2^k·k)，k ≤ 20（默认阈值）；Blossom O(k³)，默认 k ≤ 1000（可配置到 100000） | `chinese_postman` |
| 拓扑排序 | `graphlib::TopologicalSort`<br>`include/graphlib/shortest_path/topological_sort.hpp`<br>`src/shortest_path/topological_sort.cpp` | Kahn 拓扑排序；DAG-SP 的前置过程；有环返回 `ok=false` | O(n+m) | `shortest_path` |

## 1. 图算法（41 项 + Dinic bonus）

> 表中按算法编号逐项列出 41 个图算法（其中 5.2/5.4/5.5/7.3 为对应主算法类的内部过程实现，已单独列行）；桥（2.2 推论）与 Dinic（bonus）两行不计入 41 项。

| 编号 | 算法 | 类 | 文件 | 复杂度 | 测试组 |
| --- | --- | --- | --- | --- | --- |
| 2.1 | 深度优先搜索（DFS） | `graphlib::DepthFirstSearch` | `include/graphlib/traversal/dfs.hpp`<br>`src/traversal/dfs.cpp` | O(n+m) | `traversal` |
| 2.2 | 割点（DFSCV） | `graphlib::CutVertices` | `include/graphlib/traversal/cut_vertices.hpp`<br>`src/traversal/cut_vertices.cpp` | O(n+m) | `traversal` |
| 2.2（推论） | 桥（割边） | `graphlib::Bridges` | `include/graphlib/traversal/bridges.hpp`<br>`src/traversal/bridges.cpp` | O(n+m) | `traversal` |
| 2.3 | 广度优先搜索（BFS） | `graphlib::BreadthFirstSearch` | `include/graphlib/traversal/bfs.hpp`<br>`src/traversal/bfs.cpp` | O(n+m) | `traversal` |
| 3.1 | 二分图判定（DFSBpt） | `graphlib::BipartiteChecker` | `include/graphlib/traversal/bipartite.hpp`<br>`src/traversal/bipartite.cpp` | O(n+m) | `traversal` |
| 3.2 | 弗勒里算法（Fleury） | `graphlib::FleuryEulerTrail` | `include/graphlib/euler/fleury.hpp`<br>`src/euler/fleury.cpp` | O(n + m·(n + m)) | `euler` |
| 3.3 | 希尔霍尔策算法（Hierholzer） | `graphlib::HierholzerEulerTrail` | `include/graphlib/euler/hierholzer.hpp`<br>`src/euler/hierholzer.cpp` | O(n+m) | `euler` |
| 4.1 | 点双连通分量（DFSBlk） | `graphlib::BiconnectedComponents` | `include/graphlib/traversal/biconnected_components.hpp`<br>`src/traversal/biconnected_components.cpp` | O(n+m) | `traversal` |
| 5.1 | 匈牙利算法 | `graphlib::HungarianMatcher` | `include/graphlib/matching/hungarian.hpp`<br>`src/matching/hungarian.cpp` | O(n(n+m)) | `matching` |
| 5.2 | 增广路搜索（DFSAP，内部过程） | `graphlib::HungarianMatcher` 内部迭代 DFS | `src/matching/hungarian.cpp` | 每次增广 O(n+m) | `matching` |
| 5.3 | 霍普克罗夫特–卡普（Hopcroft–Karp） | `graphlib::HopcroftKarpMatcher` | `include/graphlib/matching/hopcroft_karp.hpp`<br>`src/matching/hopcroft_karp.cpp` | O(√n·(n+m)) | `matching` |
| 5.4 | HKInit（初始化，内部过程） | `HopcroftKarpImpl::hkInit` | `src/matching/hopcroft_karp.cpp` | O(n) | `matching` |
| 5.5 | HKBFS（交替图分层，内部过程） | `HopcroftKarpImpl::hkBfs` | `src/matching/hopcroft_karp.cpp` | O(n+m) | `matching` |
| 花算法 | Edmonds 带花树（一般图最大匹配） | `graphlib::BlossomMatcher` | `include/graphlib/matching/blossom.hpp`<br>`src/matching/blossom.cpp` | O(n³) | `matching` |
| 6.1 | 戴克斯特拉算法（Dijkstra） | `graphlib::Dijkstra` | `include/graphlib/shortest_path/dijkstra.hpp`<br>`src/shortest_path/dijkstra.cpp` | O((n+m) log n) | `shortest_path` |
| Bellman–Ford | 贝尔曼–福特（可负权、判负环） | `graphlib::BellmanFord` | `include/graphlib/shortest_path/bellman_ford.hpp`<br>`src/shortest_path/bellman_ford.cpp` | O(nm) | `shortest_path` |
| DAG-SHORTEST-PATHS | DAG 单源最短路 | `graphlib::DagShortestPath` | `include/graphlib/shortest_path/dag_shortest_path.hpp`<br>`src/shortest_path/dag_shortest_path.cpp` | O(n+m) | `shortest_path` |
| 17 | EXTEND-SHORTEST-PATHS | `graphlib::ExtendShortestPaths` | `include/graphlib/shortest_path/extend_shortest_paths.hpp`<br>`src/shortest_path/extend_shortest_paths.cpp` | Θ(n³) | `apsp` |
| 18 | SLOW-ALL-PAIRS-SHORTEST-PATHS | `graphlib::SlowAPSP` | `include/graphlib/shortest_path/slow_apsp.hpp`<br>`src/shortest_path/slow_apsp.cpp` | Θ(n⁴) | `apsp` |
| 19 | FASTER-ALL-PAIRS-SHORTEST-PATHS | `graphlib::FasterAPSP` | `include/graphlib/shortest_path/faster_apsp.hpp`<br>`src/shortest_path/faster_apsp.cpp` | Θ(n³ log n) | `apsp` |
| 20 | FLOYD-WARSHALL | `graphlib::FloydWarshall` | `include/graphlib/shortest_path/floyd_warshall.hpp`<br>`src/shortest_path/floyd_warshall.cpp` | Θ(n³) | `apsp` |
| 21 | TRANSITIVE-CLOSURE | `graphlib::TransitiveClosure` | `include/graphlib/shortest_path/transitive_closure.hpp`<br>`src/shortest_path/transitive_closure.cpp` | Θ(n³) | `apsp` |
| 22 | JOHNSON | `graphlib::JohnsonAPSP` | `include/graphlib/shortest_path/johnson.hpp`<br>`src/shortest_path/johnson.cpp` | O(n² log n + nm) | `apsp` |
| 23 | GENERIC-MST | `graphlib::GenericMST` | `include/graphlib/mst/generic_mst.hpp`<br>`src/mst/generic_mst.cpp` | 取决于 `selectSafeEdge`；默认 O(n(n+m))（每轮选边 O(n+m)，至多 n−1 轮） | `mst` |
| 6.2 | 普里姆算法（Prim） | `graphlib::PrimMST` | `include/graphlib/mst/prim.hpp`<br>`src/mst/prim.cpp` | O(m log n) | `mst` |
| 6.3 | 克拉斯克尔算法（Kruskal） | `graphlib::KruskalMST` | `include/graphlib/mst/kruskal.hpp`<br>`src/mst/kruskal.cpp` | O(m log m) | `mst` |
| 6.4 | Edmonds–Johnson 中国邮递员 | `graphlib::ChinesePostman` | `include/graphlib/mst/chinese_postman.hpp`<br>`src/mst/chinese_postman.cpp` | O(k·((n+m) log n) + matching + m)，k = 奇度点数；matching：k ≤ 20 为 O(2^k·k)，否则加权带花树 O(k³) | `chinese_postman` |
| 7.1 | 强连通定向（Robbins） | `graphlib::StrongOrientation` | `include/graphlib/directed/strong_orientation.hpp`<br>`src/directed/strong_orientation.cpp` | O(n+m) | `directed` |
| 7.2 | 塔尔真强连通分支（TarjanSCC） | `graphlib::TarjanSCC` | `include/graphlib/directed/tarjan_scc.hpp`<br>`src/directed/tarjan_scc.cpp` | O(n+m) | `directed` |
| 7.3 | DFSSCC（迭代 DFS，内部过程） | `TarjanSCC::solve` 内部迭代 DFS | `src/directed/tarjan_scc.cpp` | O(n+m) | `directed` |
| 7.4 | Ford–Fulkerson 最大流 | `graphlib::FordFulkerson` | `include/graphlib/directed/ford_fulkerson.hpp`<br>`src/directed/ford_fulkerson.cpp` | O(m·F)，F = 最大流值（整数容量） | `max_flow` |
| bonus | Dinic 最大流（分层图 + 阻塞流） | `graphlib::DinicMaxFlow` | `include/graphlib/directed/dinic.hpp`<br>`src/directed/dinic.cpp` | O(n²·m) | `max_flow` |
| 8.1 | 最小边覆盖集 | `graphlib::MinimumEdgeCover` | `include/graphlib/matching/minimum_edge_cover.hpp`<br>`src/matching/minimum_edge_cover.cpp` | O(n³ + n + m) | `matching` |
| 8.2 | 极大边独立集（极大匹配） | `graphlib::MaximalMatching` | `include/graphlib/matching/maximal_matching.hpp`<br>`src/matching/maximal_matching.cpp` | O(n+m) | `matching` |
| 8.3 | 最大点独立集近似（每次取最小度） | `graphlib::IndependentSetApprox` | `include/graphlib/covering/independent_set_approx.hpp`<br>`src/covering/independent_set_approx.cpp` | O(n²+m) | `covering` |
| 8.4 | 最小点覆盖近似（2-近似） | `graphlib::VertexCoverApprox` | `include/graphlib/covering/vertex_cover_approx.hpp`<br>`src/covering/vertex_cover_approx.cpp` | O(n+m) | `covering` |
| 8.5 | 最小点支配集近似（每次取最大度） | `graphlib::DominatingSetApprox` | `include/graphlib/covering/dominating_set_approx.hpp`<br>`src/covering/dominating_set_approx.cpp` | O(n²+m) | `covering` |
| 9.1 | DCEC 二分图边染色（Δ 色） | `graphlib::DCEC` | `include/graphlib/coloring/dcec.hpp`<br>`src/coloring/dcec.cpp` | O(√n·m log Δ) | `edge_coloring` |
| 9.2 | MDMatching（使最大度降为 Δ−1 的匹配） | `graphlib::MDMatching` | `include/graphlib/coloring/mdmatching.hpp`<br>`src/coloring/mdmatching.cpp` | 计入 9.1（内部两次 HK + 路/圈取边） | `edge_coloring` |
| 9.3 | 欧拉划分（EulerPartition） | `graphlib::EulerPartition` | `include/graphlib/euler/euler_partition.hpp`<br>`src/euler/euler_partition.cpp` | O((n+m) log n) | `euler` |
| 9.4 | Mishra–Gries 一般图边染色（Δ+1 色） | `graphlib::MishraGriesEdgeColoring` | `include/graphlib/coloring/mishra_gries.hpp`<br>`src/coloring/mishra_gries.cpp` | O(mn) | `coloring` |
| 9.5 | 贪心点染色（Δ+1 色） | `graphlib::GreedyVertexColoring` | `include/graphlib/coloring/greedy_vertex_coloring.hpp`<br>`src/coloring/greedy_vertex_coloring.cpp` | O(n²+m) | `coloring` |
| 10.1 | DMP 平面性判定 | `graphlib::DMPPlanarityTester` | `include/graphlib/planarity/dmp.hpp`<br>`src/planarity/dmp.cpp` | O(n²)（剪枝后；含 O(n+m) 的 BCC 分解） | `planarity` |

### 实现说明

- **内部过程编号（5.2 / 5.4 / 5.5 / 7.3）**：不单独提供公开类，公开入口通过对应主算法类调用；实现位置已在表中逐行标注（`HungarianMatcher` 的迭代 DFS 增广路、`HopcroftKarpImpl::hkInit` / `hkBfs`、`TarjanSCC` 的迭代 DFS）。
- **MDMatching（9.2）**：在 `M1 △ M2` 的每条极长路/偶圈上分别尝试奇、偶两种交错取边，选择能覆盖更多 Δ 度点的方案。正确性依据：`M1` 饱和 `X\X'`、`M2` 饱和 `Y\Y'`；因此每条极大交替路的内部顶点被任一交错选择覆盖、两个端点至多一个是 Δ 度点，取覆盖更多 Δ 度点的方案即可覆盖全部 Δ 度点，删去匹配后最大度降为 Δ−1。实现是算法思想的等价重构，而非逐行照抄伪代码。
- **DMP（10.1）**：以最长基本圈作为初始嵌入 H，维护面顶点循环表与碎片附着点来执行路径添加；是对 DMP 路径添加法的等价重构，而非逐行照抄伪代码。

## 2. 接口约定摘要

- **Graph / Digraph**：0-based、允许重边/自环、编号稳定、值语义；`Graph` 的自环计 2 度，`Digraph` 的出入度分开；`isSimple` 检查无自环且无重边/重弧。
- **遍历/连通性**：DFS/BFS/割点/桥/BCC 全部为显式栈/队列迭代实现，支持不连通图；BCC 的孤立点单独成块、自环单独成块。
- **欧拉**：Fleury/Hierholzer 支持重边、自环（自环计 2 度且恰好走一次）；含边顶点必须在同一连通块，奇度点 0 或 2；无边图按约定返回空迹。
- **有向**：`TarjanSCC` 迭代实现，`components` 按最小顶点编号升序、分量内升序；`StrongOrientation` 要求连通且无桥，否则抛 `std::invalid_argument`，输出弧按输入边编号排列。
- **匹配**：匈牙利/HK 可自动二着色，也可显式给左右部（每条边必须跨左右部）；`BlossomMatcher` 接受任意无向图，自环不进入匹配；`MinimumEdgeCover` 要求无孤立点（自环可作为覆盖边）。
- **最短路**：`Dijkstra`/`BellmanFord` 同时支持 `Graph` 与 `Digraph`；无向图每条边按两个方向松弛，`parentEdge` 为原边/原弧编号；`DagShortestPath` 只接受 `Digraph`，有环抛 `std::invalid_argument`；负环只报告从源点可达者；有限距离必须严格落在 `(-INF, INF)`，有限松弛和越界统一抛 `std::overflow_error`。
- **全源最短路**：`SlowAPSP`/`FasterAPSP` 前置条件是无负环且不检测负环；`FloydWarshall`/`JohnsonAPSP` 检测负环并写 `hasNegativeCycle`；Johnson 检测任意位置负环，负环时 `dist` 全 `INF`；`TransitiveClosure` 返回 `BooleanMatrix`，对角线为 1；有限距离/重赋权/还原越界统一抛 `std::overflow_error`。
- **MST**：允许重边、自环、负权；自环不进入 MST/MSF；不连通返回最小生成森林且 `connected=false`；平局按边编号确定性处理；总权溢出抛 `std::overflow_error`。
- **中国邮递员**：只对连通、非负权无向图有定义；负权抛 `std::invalid_argument`；忽略孤立点后仍有多个含边连通块时返回 `ok=false`；`route` 为闭合顶点序列，`routeEdgeIds` 为原图边编号，复制边映射回原边；`Strategy::Auto` 在 k ≤ 20 用 DP，否则用加权带花树；带花树默认规模上限 `blossomMaxVertices = 1000`，可在构造函数第三个参数配置（硬上限 100000），超限抛 `std::invalid_argument`；`Strategy::Dp` 在 k > dpThreshold 时抛 `std::invalid_argument`。
- **最大流**：只对 `Digraph` 定义，容量取 `Arc::w` 且必须非负；自环忽略；源/汇越界抛 `std::out_of_range`，`s == t` 或负容量抛 `std::invalid_argument`；最大流值溢出抛 `std::overflow_error`。
- **覆盖近似**：只依赖底层简单图（重边不重复计数、边权忽略）；`VertexCoverApprox` 保证 2-近似；`IndependentSetApprox` 每轮取最小度点并删闭邻域；`DominatingSetApprox` 每轮取最大度点并删闭邻域；自环端点/顶点按各自规则处理。
- **染色**：`DCEC` 只接受二分图，非二分图/自环抛 `std::invalid_argument`，非空二分图使用恰好 Δ(G) 色；`MDMatching` 支持自动/显式左右部；`MishraGriesEdgeColoring` 只接受简单图，使用 Δ+1 色；`GreedyVertexColoring` 按度降序（平局编号升序）取最小可用正整数颜色，保留实际分配的颜色标签、不按顶点编号重编号（5 点路径 0-1-2-3-4 输出 `[2,1,2,1,2]`），自环抛异常，重边允许。
- **平面性**：`DMPPlanarityTester` 只接受简单图，自环/重边抛 `std::invalid_argument`；先做欧拉公式剪枝（简单图 m ≤ 3n−6，二分图 m ≤ 2n−4），再按 BCC 分解，对每个至少 3 个点的块运行 DMP；空图/孤立点/森林/K2 块均可平面。

## 3. OJ 应用示例

| 题目 | 用到的库组件 | 文件 |
| --- | --- | --- |
| P1007 最短路 | `Dijkstra` | `examples/oj/p1007_shortest_path.cpp` |
| P1017 最短路的变化 | `Dijkstra`、`Bridges` | `examples/oj/p1017_shortest_path_changes.cpp` |

两个示例都是完整标准输入输出程序，样例与做法见 `examples/oj/README.md`。
