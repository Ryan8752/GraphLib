# DESIGN.md — 架构与面向对象设计

本文说明 graphlib 的分层、接口、对象协作方式和实现约定。算法覆盖与复杂度见 [`ALGORITHMS.md`](ALGORITHMS.md)，测试策略见 [`TESTING.md`](TESTING.md)。

## 1. 目标与边界

graphlib 是一个 C++17 的图算法库，目标是把本学期学习的图算法放进同一套可组合、可测试的接口里：

- **统一数据模型**：无向图 `Graph`、有向图 `Digraph`、并查集 `DSU`，顶点统一 0-based，边/弧编号稳定。
- **统一调用方式**：算法是无状态对象，`solve(...) const` 接收图，返回结果结构；同一个算法可以在不修改调用方的前提下替换实现。
- **统一错误语义**：输入语义错误抛 `std::invalid_argument`，编号越界抛 `std::out_of_range`，权值溢出抛 `std::overflow_error`；"无解"是正常结果，用结果结构里的 `bool` 字段表示。
- **可验证**：每个算法都有独立测试组；复杂算法用暴力实现或第二个实现做 oracle。

不包含：命令行工具、图可视化、文件格式解析、并行/GPU 实现。示例程序只用于演示 API，不属于库的公共接口。

## 2. 分层结构

```text
examples/                  应用示例（quickstart / gallery / OJ）
        │
        ▼
算法层                     23 个接口实现类（另有独立算法类），实现 10 个抽象接口
  traversal/ euler/ directed/ matching/ covering/ coloring/ planarity/
  shortest_path/ mst/
        │
        ▼
结果层                     result_types.hpp：DFSResult、MatchingResult、MSTResult …
        │
        ▼
数据层                     Graph / Digraph / DSU / Weight / INF
```

依赖方向始终向下：算法层依赖数据层和结果层，算法之间按“小算法组合成大算法”复用；数据层不依赖任何算法。示例层只依赖公共头文件，不访问实现细节。

## 3. 数据层

### 3.1 Graph

`graphlib::Graph` 是无向多重图：

- 顶点编号 `[0, n)`，边编号 `[0, m)`，都由 `addEdge` 分配，生命周期内稳定。
- 允许重边、自环；边权 `Weight = long long`。
- `adjacent(v)` 返回 `EdgeRef{to, edgeId}`，`edges()` 返回 `Edge{u, v, w}`；端点保持 `addEdge(u, v)` 的传入顺序。
- `degree(v)` 统计自环两次；`isSimple()` 检查无自环、无重边。
- `vertexInduced(vertices)` / `edgeInduced(edgeIds)` 返回子图，保留原图的相对结构；边编号在子图中重新分配。
- 值语义：拷贝是独立副本；算法不修改传入的图。

不变量：所有端点都在 `[0, n)`；`edges().size() == edgeCount()`；边编号与 `edges()` 下标一致。构造/加边时越界抛 `std::out_of_range`，`n < 0` 抛 `std::invalid_argument`。

### 3.2 Digraph

`graphlib::Digraph` 是有向多重图：

- 同时维护出弧表 `outArcs(u)` 和入弧表 `inArcs(v)`，分别返回 `ArcRef{to, arcId}` 和 `InArcRef{from, arcId}`。
- 允许重弧、自环；`addArc` 返回稳定弧编号；`outDegree` / `inDegree` 分开统计。
- `isSimple()`、点导出子图、弧导出子图与 `Graph` 同构。

### 3.3 DSU

`graphlib::DSU` 是路径压缩 + 按秩合并的并查集，维护每个集合的大小和当前集合个数；`find`、`unite`、`size`、`count` 都是近似 O(α(n))。

### 3.4 权值与距离

- `Weight = long long`；`INF = LLONG_MAX / 4`，保证 `INF + INF` 不溢出。
- 不可达距离一律用 `INF`；有限最短路距离必须严格落在 `(-INF, INF)`，有限松弛和越界统一抛 `std::overflow_error`；BFS 的边数距离是 `int`，不可达用 `-1`。
- 距离矩阵用 `DistanceMatrix = std::vector<std::vector<Weight>>`，配套 `makeDistanceMatrix`、`printDistanceMatrix`。

## 4. 抽象接口与多态

10 个抽象接口把"算法做什么"和"算法怎么做"分开。调用方只依赖接口，替换实现时不需要改调用代码。

| 接口 | 输入 | 具体实现 | 结果 |
| --- | --- | --- | --- |
| `MatchingSolver` | `Graph` | `HungarianMatcher`、`HopcroftKarpMatcher`、`BlossomMatcher`、`MaximalMatching`、`MDMatching` | `MatchingResult` |
| `EulerTrailSolver` | `Graph` | `FleuryEulerTrail`、`HierholzerEulerTrail` | `EulerResult` |
| `MaxFlowSolver` | `Digraph` | `FordFulkerson`、`DinicMaxFlow` | `FlowResult` |
| `MSTAlgorithm` | `Graph` | `GenericMST`、`PrimMST`、`KruskalMST` | `MSTResult` |
| `ShortestPathSolver` | `Graph` | `Dijkstra`、`BellmanFord` | `ShortestPathResult` |
| `DirectedShortestPathSolver` | `Digraph` | `Dijkstra`、`BellmanFord`、`DagShortestPath` | `ShortestPathResult` |
| `AllPairsSolver` | `Graph` | `SlowAPSP`、`FasterAPSP`、`FloydWarshall`、`JohnsonAPSP` | `APSPResult` |
| `DirectedAllPairsSolver` | `Digraph` | `SlowAPSP`、`FasterAPSP`、`FloydWarshall`、`JohnsonAPSP` | `APSPResult` |
| `EdgeColoringSolver` | `Graph` | `DCEC`、`MishraGriesEdgeColoring` | `EdgeColoringResult` |
| `MinWeightPerfectMatching` | 代价矩阵 | `DpMinWeightPerfectMatching`、`BlossomMinWeightPerfectMatching` | `MinWeightPerfectMatchingResult` |

`Dijkstra` 和 `BellmanFord` 同时实现无向/有向两个最短路接口；四个全源算法同时实现无向/有向两个接口。这样同一份调用代码可以只改图类型，不需要改算法类型。

表中是 23 个接口实现类；其余独立算法（`DepthFirstSearch`、`BreadthFirstSearch`、`BipartiteChecker`、`CutVertices`、`Bridges`、`BiconnectedComponents`、`EulerPartition`、`TarjanSCC`、`StrongOrientation`、`MinimumEdgeCover`、`ChinesePostman`、`VertexCoverApprox`、`IndependentSetApprox`、`DominatingSetApprox`、`GreedyVertexColoring`、`TopologicalSort`、`TransitiveClosure`、`ExtendShortestPaths`、`DMPPlanarityTester`）直接暴露 `solve`，不强行套接口。

### 类图（核心）

```mermaid
classDiagram
    class Graph {
        +int vertexCount()
        +int edgeCount()
        +int addEdge(u, v, w)
        +const vector~Edge~& edges()
        +Graph vertexInduced(vertices)
        +Graph edgeInduced(edgeIds)
    }
    class Digraph {
        +int addArc(u, v, w)
        +const vector~Arc~& arcs()
    }
    class ShortestPathSolver {
        <<interface>>
        +solve(Graph, int) ShortestPathResult
    }
    class MSTAlgorithm {
        <<interface>>
        +solve(Graph) MSTResult
    }
    class MatchingSolver {
        <<interface>>
        +solve(Graph) MatchingResult
    }
    class Dijkstra
    class BellmanFord
    class PrimMST
    class KruskalMST
    class HopcroftKarpMatcher
    class BlossomMatcher
    ShortestPathSolver <|.. Dijkstra
    ShortestPathSolver <|.. BellmanFord
    MSTAlgorithm <|.. PrimMST
    MSTAlgorithm <|.. KruskalMST
    MatchingSolver <|.. HopcroftKarpMatcher
    MatchingSolver <|.. BlossomMatcher
```

## 5. 对象协作与设计模式

### 5.1 模板方法：GenericMST

`GenericMST::solve` 是 `final`，固定"初始化空森林 → 反复选安全边 → 加入森林"的骨架；`selectSafeEdge` 是 `protected virtual` 策略钩子，默认按割性质选最轻边。子类可以覆盖它替换选边策略，而不需要重写整个 MST 流程。`solve` 会校验策略返回的边确实连接两个不同连通块，违反时抛 `std::logic_error`。

默认 `selectSafeEdge` 每次重建 DSU 并扫描顶点和边（O(n+m)），至多执行 n−1 轮，因此默认整体复杂度为 O(n(n+m))；子类策略的复杂度取决于其实现。

### 5.2 策略对象：ChinesePostman

`ChinesePostman` 把"奇度点最小权完美匹配"抽成 `MinWeightPerfectMatching` 接口：

- `Strategy::Auto`：奇度点数 `k <= dpThreshold` 用 bitmask DP，否则用加权带花树；
- `Strategy::Dp`：强制 DP，超过阈值抛异常；
- `Strategy::Blossom`：强制加权带花树；
- `solve(g, matcher)` 允许注入自定义匹配器。

同一个中国邮递员流程可以换匹配实现，不需要改 Dijkstra、奇度点收集或 Hierholzer 部分。

### 5.3 组合：算法复用算法

复杂算法由小算法组合而成，而不是复制代码：

- `ChinesePostman` = Dijkstra 全源距离 + 最小权完美匹配 + Hierholzer 欧拉回路；
- `DCEC` = `MDMatching`（奇 Δ 分支）+ `EulerPartition`（偶 Δ 分支）+ 递归；
- `MinimumEdgeCover` = `BlossomMatcher` 最大匹配 + 未覆盖点补边；
- `DMPPlanarityTester` = 欧拉公式剪枝 + `BiconnectedComponents` 分解 + 块内 DMP；
- `JohnsonAPSP` = Bellman–Ford 重赋权 + 非负权 Dijkstra；
- `HungarianMatcher` / `HopcroftKarpMatcher` = `BipartiteChecker` 自动二着色 + 增广。

### 5.4 局部实现类

复杂算法的内部状态放在 `.cpp` 的局部类/匿名命名空间里，例如 `HopcroftKarpImpl`、`BlockDmp`、DMP 的片段/面结构。公共头文件只暴露算法类和结果类型，不暴露实现细节；这样头文件稳定，编译依赖小。

### 5.5 结果对象

所有算法返回独立的结果结构，不通过输出参数返回多个值，也不在正常"无解"时抛异常：

- `MatchingResult::size`、`match`、`edgeIds`；
- `MSTResult::connected`、`edgeIds`、`totalWeight`；
- `ShortestPathResult::dist`、`parentEdge`、`hasNegativeCycle`；
- `FlowResult::value`、`flow`；
- `PlanarityResult::isPlanar`；
- `ChinesePostmanResult::ok`、`route`、`routeEdgeIds`、`duplicatedEdgeIds`、`totalCost`。

调用方可以只检查需要的字段，不需要捕获"正常无解"的异常。

## 6. 实现约定

- **无状态**：算法类不保存每次调用的中间状态；`solve` 是 `const`，同一个对象可以并发调用（不修改共享数据）。
- **确定性**：相同输入产生相同输出；平局按边编号/顶点编号打破，测试使用固定随机种子。
- **迭代实现**：DFS、BFS、BCC、SCC、Bridges、Fleury、Hierholzer、DMP 的可深递归部分都用显式栈/队列，20 000 点链不会爆栈。
- **溢出检查**：MST 总权、最大流值、中国邮递员总代价、加权匹配代价在累加时检查 `Weight` 范围，溢出抛 `std::overflow_error`；最短路/全源最短路的有限距离必须严格落在 `(-INF, INF)`，有限松弛和越界统一抛 `std::overflow_error`（不再静默跳过）。
- **不修改输入**：图算法的 `solve` 接收 `const Graph&` / `const Digraph&`，内部需要副本时显式复制；`MinWeightPerfectMatching` 接收 `const` 代价矩阵。
- **忽略边权**：遍历、匹配、覆盖、染色、平面性只使用结构，不使用 `Edge::w`；需要权重的算法在文档中单独说明。
- **规模上限**：`DpMinWeightPerfectMatching` 默认 `k ≤ 20`；`BlossomMinWeightPerfectMatching` 默认 `k ≤ 1000`（可配置到硬上限 100000）。`ChinesePostman` 的 `blossomMaxVertices` 透传该上限，规模超限抛 `std::invalid_argument`，不是“无解”。

## 7. 异常与错误处理

| 情形 | 处理 |
| --- | --- |
| 顶点/边/弧编号越界 | `std::out_of_range` |
| `n < 0`、负权进入不支持负权的算法、非二分图、非简单图、自环、负容量、非法左右部划分 | `std::invalid_argument` |
| 匹配器规模超过配置上限 | `std::invalid_argument` |
| 权值和/匹配代价/最大流值/最短路有限距离（及松弛和）溢出 `(-INF, INF)` 或 `Weight` 范围 | `std::overflow_error` |
| 内部不变量被破坏、注入的匹配器返回非法配对、策略返回非安全边 | `std::logic_error` |
| 图不连通、无完美匹配、无欧拉迹、有负环、图不可平面 | 结果结构中的 `ok` / `connected` / `hasNegativeCycle` / `isPlanar` 字段，不抛异常 |

"输入语义错误"和"问题本身无解"严格分开：前者是调用方 bug，后者是合法输入的正常结果。

## 8. 目录结构

```text
include/graphlib/
  core/             Graph、Digraph、DSU、Weight/INF、结果结构
  traversal/        DFS、BFS、二分图、割点、桥、BCC
  euler/            Fleury、Hierholzer、EulerPartition、欧拉迹判定
  directed/         TarjanSCC、StrongOrientation、Ford–Fulkerson、Dinic
  matching/         匈牙利、HK、带花树、极大匹配、最小边覆盖、最小权完美匹配
  covering/         点覆盖/独立集/支配集近似
  coloring/         DCEC、MDMatching、Mishra–Gries、贪心点染色
  planarity/        DMP
  shortest_path/    拓扑排序、Dijkstra、Bellman–Ford、DAG-SP、EXTEND/SLOW/FASTER/Floyd/TC/Johnson
  mst/              GenericMST、Prim、Kruskal、中国邮递员
src/                与 include 对应的实现；matching/detail 下是第三方加权带花树
tests/              14 个常规测试组 + stress
examples/           quickstart、gallery、OJ 示例
scripts/            构建/测试/示例脚本
docs/               ALGORITHMS、DESIGN、TESTING
```

## 9. 如何新增一个算法

1. 在 `include/graphlib/<module>/` 放公共头文件：类声明、约定、复杂度、异常。
2. 在 `src/<module>/` 放实现；内部辅助结构放匿名命名空间或局部类。
3. 如果属于已有接口，继承对应接口并加 `override`；否则提供独立的 `solve`。
4. 在 `CMakeLists.txt` 的 `graphlib` 源文件列表中加入 `.cpp`。
5. 在 `tests/test_<module>.cpp` 加 `TEST_GROUP` 与测试；必要时用暴力实现做 oracle。
6. 在 `docs/ALGORITHMS.md` 增加一行（编号、类、文件、复杂度、测试组）。
7. 如果算法适合演示，在 `examples/gallery.cpp` 或 `examples/oj/` 加一个调用示例。

## 10. 设计取舍

- **不做通用图模板**：`Graph` 固定 `int` 顶点、`long long` 权值，换取简单稳定的 ABI 和更短的编译时间；本库的图算法不需要其他权值类型。
- **不做删除操作**：图只在构造/加边阶段增长，边编号稳定，算法不需要处理"删除后编号失效"。
- **不把 `Graph` 做成接口**：无向/有向语义差异大，强行抽象会引入运行时分支；用重载和独立接口区分更清楚。
- **加权带花树使用第三方实现**：无权带花树无法直接处理带权的最小权完美匹配，而中国邮递员在奇度点数较大时需要多项式的最小权完美匹配。第三方代码只出现在 `BlossomMinWeightPerfectMatching` 内部，MIT 许可与来源见 `THIRD_PARTY_NOTICES.md`；`DpMinWeightPerfectMatching` 作为独立 oracle 保留。
- **接口按算法族划分**：10 个抽象接口覆盖可替换的主要算法族（23 个实现类）；遍历、SCC、平面性等独立算法直接暴露 `solve`，不强行套接口，避免为单一实现引入无意义的间接层。
- **算法对象无状态**：便于测试和复用；需要配置的算法（如 `ChinesePostman`）把配置放在构造函数，而不是 `solve` 的隐藏状态。