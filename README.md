# graphlib

一个 C++17 的面向对象图算法库，覆盖本学期学习的 **41 个图算法**，并附带一个 Dinic 最大流 bonus。库提供统一的图数据结构、10 个抽象算法接口、完整测试与可运行的 OJ 应用示例。

graphlib is a C++17, interface-oriented graph algorithm library. It implements all 41 graph algorithms studied this semester, plus Dinic max-flow as a bonus. The library ships with a small multigraph core, ten abstract solver interfaces, a deterministic in-repo test suite, and runnable examples.

## 特性

- **覆盖完整**：本学期学习的 41 个图算法全部实现；桥作为 2.2 的推论额外提供，Dinic 作为 bonus 提供。
- **面向对象**：`Graph` / `Digraph` 值语义数据层，10 个抽象接口与 23 个接口实现类，另有拓扑排序、传递闭包、最小边覆盖等独立算法类；`GenericMST` 使用模板方法，`ChinesePostman` 使用策略注入，复杂算法由小算法组合而成。
- **接口统一**：算法是无状态对象，统一 `solve(...) const`；正常“无解”用结果结构的 `bool` 字段表示，输入错误才抛异常。
- **可验证**：504 个常规测试 + 16 个压力测试，包含小图穷举、暴力 oracle、算法交叉验证与固定种子随机测试。
- **工程化**：CMake、CTest、GitHub Actions（Ubuntu/Windows/macOS + ASan/UBSan）、构建/测试/示例脚本、`.gitattributes` 换行规范。
- **可运行示例**：`quickstart`、`gallery`（6 个算法）、OJ P1007/P1017 完整程序。

## 快速开始

要求：支持 C++17 的编译器（GCC 9+、Clang 10+、MSVC 2019+），CMake ≥ 3.16；或者直接用 `g++` 脚本。

### Linux / macOS

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
cd build
ctest --output-on-failure
```

### Windows（Visual Studio 生成器）

```powershell
cmake -S . -B build
cmake --build build --config Release --parallel
cd build
ctest -C Release --output-on-failure
```

### 一键脚本

```bash
# Linux / macOS
./scripts/run_tests.sh
```

```powershell
# Windows PowerShell
# 若默认 ExecutionPolicy 为 Restricted，直接运行 .ps1 会报“禁止运行脚本”；
# 用 -ExecutionPolicy Bypass 仅对本次进程放开，或先在当前窗口临时放开：
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run_tests.ps1

# 或只对当前 PowerShell 进程临时放开，再直接运行
Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass
.\scripts\run_tests.ps1
```

脚本会完成配置、构建和 CTest；成功时 15 个 CTest 项全部通过（不同 CTest 版本的摘要文案略有差异，例如 `100% tests passed, 0 tests failed out of 15` 或 `100% tests passed out of 15`）。

### 不依赖 CMake

```bash
./scripts/build_gpp.sh          # 编译并直接运行全部测试
./build/gpp/graphlib_tests      # 之后再单独运行
```

## 运行示例

```bash
./build/graphlib_demo       # Graph / Digraph / DSU 基本操作
./build/graphlib_gallery    # BFS、Dijkstra、Prim、HK、DCEC、DMP
./scripts/run_examples.sh   # gallery + 两个 OJ 样例自动核对
```

Windows 下可执行文件在 `build/Release/`：

```powershell
.\build\Release\graphlib_demo.exe
.\build\Release\graphlib_gallery.exe

# 运行示例核对脚本（ExecutionPolicy 为 Restricted 时使用）
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run_examples.ps1

# 或只对当前 PowerShell 进程临时放开，再直接运行
Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass
.\scripts\run_examples.ps1
```

## 使用示例

```cpp
#include <iostream>
#include <vector>

#include "graphlib/core/graph.hpp"
#include "graphlib/shortest_path/dijkstra.hpp"

int main() {
    graphlib::Graph g(5);          // 顶点编号 0..4
    g.addEdge(0, 1, 4);
    g.addEdge(0, 2, 1);
    g.addEdge(1, 2, 2);
    g.addEdge(2, 3, 5);
    g.addEdge(3, 4, 3);

    const graphlib::ShortestPathResult result =
        graphlib::Dijkstra().solve(g, 0);

    for (int v = 0; v < g.vertexCount(); ++v) {
        if (result.dist[v] == graphlib::INF) {
            std::cout << v << ": unreachable\n";
        } else {
            std::cout << v << ": " << result.dist[v] << '\n';
        }
    }
    return 0;
}
```

通过抽象接口调用，替换算法时不需要改调用代码：

```cpp
const graphlib::ShortestPathSolver& solver = graphlib::Dijkstra();
const graphlib::ShortestPathResult r = solver.solve(g, 0);
```

### 各类算法调用速览

下表按模块给出最短调用片段和返回结果的主要字段；每项的完整前提、异常与复杂度见对应头文件注释和 [`docs/ALGORITHMS.md`](docs/ALGORITHMS.md)。

| 模块 | 调用片段（`g` 为 `Graph`，`dg` 为 `Digraph`） | 返回类型与主要字段 |
| --- | --- | --- |
| 遍历与连通性 | `DepthFirstSearch{}.solve(g, 0)`；`BreadthFirstSearch{}.solve(g, 0)`；`CutVertices{}.solve(g)`；`Bridges{}.solve(g)`；`BiconnectedComponents{}.solve(g)`；`BipartiteChecker{}.solve(g)` | `DFSResult{order,parent,dfn}`；`BFSResult{order,parent,parentEdge,dist}`；`CutVerticesResult{isCutVertex,cutVertices}`；`BridgesResult{edgeIds,isBridge}`；`BiconnectedComponentsResult{components}`；`BipartiteResult{isBipartite,color}` |
| 欧拉 | `HierholzerEulerTrail{}.solve(g)`；`FleuryEulerTrail{}.solve(g)`；`EulerPartition{}.solve(g)`；`analyzeEulerTrail(g)` | `EulerResult{exists,vertices,edgeIds}`；`EulerPartitionResult{trails}`；`EulerTrailAnalysis{hasEulerTrail,isCircuit,oddVertices,startVertex,edgeComponentCount}` |
| 有向与最大流 | `TarjanSCC{}.solve(dg)`；`StrongOrientation{}.solve(g)`；`FordFulkerson{}.solve(dg, s, t)`；`DinicMaxFlow{}.solve(dg, s, t)` | `SCCResult{componentCount,component,components}`；`Digraph`；`FlowResult{value,flow}` |
| 匹配 | `HungarianMatcher{}.solve(g)`；`HopcroftKarpMatcher{}.solve(g)`；`BlossomMatcher{}.solve(g)`；`MaximalMatching{}.solve(g)`；`MinimumEdgeCover{}.solve(g)`；`BlossomMinWeightPerfectMatching{}.solve(cost)` | `MatchingResult{size,match,edgeIds}`；`std::vector<int>`（最小边覆盖的边编号）；`MinWeightPerfectMatchingResult{ok,match,totalCost}` |
| 覆盖近似 | `VertexCoverApprox{}.solve(g)`；`IndependentSetApprox{}.solve(g)`；`DominatingSetApprox{}.solve(g)` | `std::vector<int>`（顶点编号，升序） |
| 染色 | `DCEC{}.solve(g)`；`MishraGriesEdgeColoring{}.solve(g)`；`GreedyVertexColoring{}.solve(g)` | `EdgeColoringResult{colorCount,color}`（按边编号）；`VertexColoringResult{colorCount,color}`（按顶点编号） |
| 平面性 | `DMPPlanarityTester{}.solve(g)` | `PlanarityResult{isPlanar}` |
| 单源最短路 | `Dijkstra{}.solve(g, s)`；`BellmanFord{}.solve(g, s)`；`DagShortestPath{}.solve(dg, s)`；`TopologicalSort{}.solve(dg)` | `ShortestPathResult{dist,parentEdge,hasNegativeCycle}`；`TopologicalSortResult{ok,order}` |
| 全源最短路 | `FloydWarshall{}.solve(g)`；`JohnsonAPSP{}.solve(g)`；`SlowAPSP{}.solve(g)`；`FasterAPSP{}.solve(g)`；`ExtendShortestPaths::extend(left, right)`；`TransitiveClosure{}.solve(g)` | `APSPResult{dist,hasNegativeCycle}`；`DistanceMatrix`；`TransitiveClosureResult{reachable}` |
| 最小生成树 | `PrimMST{}.solve(g)`；`KruskalMST{}.solve(g)`；`GenericMST{}.solve(g)` | `MSTResult{totalWeight,edgeIds,connected}` |
| 中国邮递员 | `ChinesePostman{}.solve(g)`；`ChinesePostman{}.solve(g, matcher)` | `ChinesePostmanResult{ok,totalCost,route,routeEdgeIds,duplicatedEdgeIds}` |

`ShortestPathResult::dist` 与 `APSPResult::dist` 以 `INF` 表示不可达；有限距离必须严格落在 `(-INF, INF)`，有限松弛和越界统一抛 `std::overflow_error`。二分图匹配的左右部可用 `solve(g, left, right)` 显式指定。

在自己的 CMake 项目中使用（源码集成）：

```cmake
add_subdirectory(path/to/graphlib)
target_link_libraries(my_app PRIVATE graphlib)
```

库是静态库 `graphlib`，公共头文件目录通过 `target_include_directories(... PUBLIC ...)` 自动传递。

也可以安装后通过 `find_package` 使用：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DGRAPHLIB_BUILD_TESTS=OFF -DGRAPHLIB_BUILD_EXAMPLES=OFF
cmake --build build --parallel
cmake --install build --prefix <安装前缀>
```

Windows 多配置生成器需在构建/安装时加 `--config Release`（配置阶段不传 `CMAKE_BUILD_TYPE`）：

```powershell
cmake -S . -B build -DGRAPHLIB_BUILD_TESTS=OFF -DGRAPHLIB_BUILD_EXAMPLES=OFF
cmake --build build --config Release --parallel
cmake --install build --config Release --prefix <安装前缀>
```

安装内容包括公共头文件（`include/graphlib/`）、静态库和 CMake 包配置（位于安装前缀的 `${CMAKE_INSTALL_LIBDIR}/cmake/graphlib/`，`CMAKE_INSTALL_LIBDIR` 由 `GNUInstallDirs` 决定，通常为 `lib` 或 `lib64`）。消费方项目写法：

```cmake
find_package(graphlib CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE graphlib::graphlib)
```

## 算法覆盖

本学期学习的 **41 个图算法全部实现**。其中 DFSAP、HKInit、HKBFS、DFSSCC 作为匈牙利/Hopcroft–Karp/Tarjan 的内部过程实现，公开接口通过对应算法类调用；逐项对应关系（算法编号 → 类 → 头文件/实现文件 → 复杂度 → 测试组）见 [`docs/ALGORITHMS.md`](docs/ALGORITHMS.md)。桥（2.2 的推论）与 Dinic（bonus）额外提供。

| 模块 | 覆盖的算法内容 | 主要类 |
| --- | --- | --- |
| 遍历与连通性 | DFS 2.1、割点 2.2、桥（推论）、BFS 2.3、二分图判定 3.1、点双连通分量 4.1 | `DepthFirstSearch`、`CutVertices`、`Bridges`、`BreadthFirstSearch`、`BipartiteChecker`、`BiconnectedComponents` |
| 欧拉 | Fleury 3.2、Hierholzer 3.3、EulerPartition 9.3 | `FleuryEulerTrail`、`HierholzerEulerTrail`、`EulerPartition` |
| 匹配 | 匈牙利 5.1/5.2、Hopcroft–Karp 5.3/5.4/5.5、Edmonds 带花树、最小边覆盖 8.1、极大边独立集 8.2 | `HungarianMatcher`、`HopcroftKarpMatcher`、`BlossomMatcher`、`MinimumEdgeCover`、`MaximalMatching` |
| 单源最短路 | Dijkstra 6.1、Bellman–Ford、DAG-SP | `Dijkstra`、`BellmanFord`、`DagShortestPath` |
| 全源最短路 | EXTEND 17、SLOW 18、FASTER 19、Floyd–Warshall 20、传递闭包 21、Johnson 22 | `ExtendShortestPaths`、`SlowAPSP`、`FasterAPSP`、`FloydWarshall`、`TransitiveClosure`、`JohnsonAPSP` |
| 最小生成树与中国邮递员 | GENERIC-MST 23、Prim 6.2、Kruskal 6.3、Edmonds–Johnson 6.4 | `GenericMST`、`PrimMST`、`KruskalMST`、`ChinesePostman` |
| 有向图与最大流 | 强连通定向 7.1、TarjanSCC 7.2/7.3、Ford–Fulkerson 7.4、Dinic（bonus） | `StrongOrientation`、`TarjanSCC`、`FordFulkerson`、`DinicMaxFlow` |
| 覆盖近似 | 最大点独立集近似 8.3、最小点覆盖近似 8.4、最小点支配集近似 8.5 | `IndependentSetApprox`、`VertexCoverApprox`、`DominatingSetApprox` |
| 染色 | DCEC 9.1、MDMatching 9.2、Mishra–Gries 9.4、贪心点染色 9.5 | `DCEC`、`MDMatching`、`MishraGriesEdgeColoring`、`GreedyVertexColoring` |
| 平面性 | DMP 10.1 | `DMPPlanarityTester` |

[`docs/ALGORITHMS.md`](docs/ALGORITHMS.md) 是算法覆盖的单一事实来源，给出逐项索引：算法编号 → 类 → 头文件/实现文件 → 复杂度 → 测试组。

### 输入约束速查

`Graph` / `Digraph` 本身允许重边与自环；下列算法在入口还有额外前提，违反时抛 `std::invalid_argument`（`SlowAPSP` / `FasterAPSP` 的“无负环”是调用方前置条件）：

| 约束 | 算法 | 说明 |
| --- | --- | --- |
| **仅简单图**（无自环、无重边） | `DMPPlanarityTester`、`MishraGriesEdgeColoring` | 自环或重边直接抛异常；重边须先合并或改用其它算法 |
| 二分图（允许重边，不允许自环） | `HungarianMatcher`、`HopcroftKarpMatcher`、`MDMatching`、`DCEC` 的自动二着色 | 非二分图（含自环）抛异常；也可用 `solve(g, left, right)` 显式给左右部 |
| 无自环 | `GreedyVertexColoring` | 重边允许，按同一邻点处理 |
| 无孤立点 | `MinimumEdgeCover` | 自环可作为覆盖边 |
| 连通且无桥 | `StrongOrientation` | 否则强连通定向不存在 |
| 非负权（容量） | `Dijkstra`、`ChinesePostman`（边权）、`FordFulkerson` / `DinicMaxFlow`（容量） | 负权/负容量抛异常；MST 与 Bellman–Ford/Floyd/Johnson 允许负权 |
| 有向无环图 | `DagShortestPath` | 有环抛异常；无向图不提供该算法 |
| 无负环前置 | `SlowAPSP`、`FasterAPSP` | 不检测负环，含负环时结果无定义；需要检测请用 `FloydWarshall` / `JohnsonAPSP` |

其余算法（DFS/BFS/割点/桥/BCC/欧拉/SCC/`BlossomMatcher`/覆盖近似/Floyd/Johnson 等）按各自头文件约定支持重边和自环：例如 `BlossomMatcher` 忽略自环，`MinimumEdgeCover` 允许自环作为补充覆盖边（自环不参与匹配），`DCEC`/`MDMatching` 支持重边但不支持自环。

> **中国邮递员的匹配规模上限**：`ChinesePostman()` 默认 `Strategy::Auto`，奇度点数 `k ≤ 20` 时用 bitmask DP；`k > 20` 时改用加权带花树，默认上限 `k ≤ 1000`（`BlossomMinWeightPerfectMatching::kDefaultMaxVertices`）。`k` 超过上限会抛 `std::invalid_argument`；`Strategy::Dp` 在 `k > dpThreshold` 时同样抛异常。需要更大规模时用第三个构造参数放宽上限（硬上限 100000，实际受内存限制），例如 `ChinesePostman(ChinesePostman::Strategy::Auto, 20, 5000)`，或调用 `solve(g, matcher)` 注入自定义匹配器。

## 设计一览

- **数据层**：`Graph` / `Digraph` 是允许重边、自环的多重图；顶点 0-based，边/弧编号稳定；`DSU` 为路径压缩 + 按秩合并。
- **接口层**：`MatchingSolver`、`EulerTrailSolver`、`MaxFlowSolver`、`MSTAlgorithm`、`ShortestPathSolver`、`DirectedShortestPathSolver`、`AllPairsSolver`、`DirectedAllPairsSolver`、`EdgeColoringSolver`、`MinWeightPerfectMatching`。
- **对象协作**：`GenericMST` 的 `selectSafeEdge` 是模板方法钩子；`ChinesePostman` 可注入最小权完美匹配策略；`DCEC`、`JohnsonAPSP`、`MinimumEdgeCover`、`DMP` 由小算法组合而成。
- **约定**：算法无状态、`solve` 为 `const`；结果按值返回；“无解”不抛异常；DFS/BFS/BCC/SCC/DMP 等深递归部分使用显式栈/队列。
- **异常**：编号越界 `std::out_of_range`；语义错误 `std::invalid_argument`；权值/距离/匹配代价/最大流值溢出 `std::overflow_error`；内部不变量破坏 `std::logic_error`。

完整说明见 [`docs/DESIGN.md`](docs/DESIGN.md)。

## 测试

```text
常规：504 tests, 504 passed, 0 failed
压力： 16 tests,  16 passed, 0 failed   （--group stress，opt-in）
CTest：15/15
断言：1212 个 CHECK/CHECK_EQ/CHECK_THROW
```

测试组：`core`、`traversal`、`euler`、`directed`、`matching`、`shortest_path`、`apsp`、`mst`、`chinese_postman`、`max_flow`、`covering`、`edge_coloring`、`coloring`、`planarity`，外加 `stress`。

策略包括：5 顶点全部简单图穷举、暴力匹配/割/生成树/闭合 walk 对拍、Dijkstra/Bellman–Ford/Floyd/Johnson 交叉验证、固定种子随机图、20 000 点压力测试。详见 [`docs/TESTING.md`](docs/TESTING.md)。

## OJ 应用示例

`examples/oj/` 下有两个完整 OJ 程序，直接复用库组件：

| 题目 | 库组件 | 做法 |
| --- | --- | --- |
| [P1007 最短路](examples/oj/README.md) | `Dijkstra` | 最短路 DAG 入度 + 改小/改大贡献 |
| [P1017 最短路的变化](examples/oj/README.md) | `Dijkstra`、`Bridges` | 两遍 Dijkstra + 最短路子图桥 |

```bash
./build/graphlib_oj_p1007 < examples/oj/samples/p1007_sample.in
./build/graphlib_oj_p1017 < examples/oj/samples/p1017_advanced_sample.in
```

样例是自建小数据，期望输出由暴力枚举验证；仓库附带 [`examples/oj/oj_diff_check.py`](examples/oj/oj_diff_check.py)，可对两个程序运行随机小图与暴力程序的差分测试（默认 120 组，`--cases` 可调，含 `M` 小于原边权的边界）。

## 目录结构

```text
graphlib/
├── CMakeLists.txt
├── LICENSE
├── THIRD_PARTY_NOTICES.md
├── README.md
├── include/graphlib/
│   ├── core/             Graph、Digraph、DSU、Weight/INF、结果结构
│   ├── traversal/        DFS、BFS、二分图、割点、桥、BCC
│   ├── euler/            Fleury、Hierholzer、EulerPartition
│   ├── directed/         TarjanSCC、StrongOrientation、Ford–Fulkerson、Dinic
│   ├── matching/         匈牙利、HK、带花树、极大匹配、最小边覆盖、最小权完美匹配
│   ├── covering/         点覆盖/独立集/支配集近似
│   ├── coloring/         DCEC、MDMatching、Mishra–Gries、贪心点染色
│   ├── planarity/        DMP
│   ├── shortest_path/    拓扑排序、Dijkstra、Bellman–Ford、DAG-SP、APSP
│   └── mst/              GenericMST、Prim、Kruskal、中国邮递员
├── src/                  与 include 对应的实现
├── tests/                14 个常规测试组 + stress
├── examples/             quickstart、gallery、OJ 示例
├── scripts/              run_tests / run_examples / build_gpp
├── docs/                 ALGORITHMS、DESIGN、TESTING
└── .github/workflows/    CI（三平台 + sanitizers）
```

## 核心约定

- 顶点编号从 0 开始；边/弧编号由 `addEdge` / `addArc` 分配，生命周期内稳定。
- 图允许重边、自环；边权统一 `long long`，不可达距离为 `INF = LLONG_MAX / 4`。最短路/全源最短路的有限距离必须严格落在 `(-INF, INF)`，有限松弛和越界统一抛 `std::overflow_error`。
- 算法不修改输入图，结果按值返回；同一个算法对象可以重复使用。
- 正常“无解”（不连通、无完美匹配、无欧拉迹、有负环、不可平面）用结果字段表示，不抛异常。
- 异常分类：编号越界 `std::out_of_range`；输入前提/语义错误 `std::invalid_argument`；权值/距离/匹配代价/最大流值溢出 `std::overflow_error`；内部不变量破坏 `std::logic_error`。
- 平局按边编号/顶点编号确定性处理，相同输入产生相同输出。

## 文档

- [`docs/ALGORITHMS.md`](docs/ALGORITHMS.md)：41 项逐项覆盖表（类、文件、复杂度、测试组）。
- [`docs/DESIGN.md`](docs/DESIGN.md)：分层、10 个接口、类图、设计模式、异常策略、扩展指南。
- [`docs/TESTING.md`](docs/TESTING.md)：测试框架、分组、oracle、运行方式、CI。
- [`examples/README.md`](examples/README.md)：示例程序的运行方式。
- [`examples/oj/README.md`](examples/oj/README.md)：两道 OJ 题的题意、做法与样例。
- [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md)：第三方加权带花树的来源与 MIT 许可。

## License

MIT License，版权所有 (c) 2026 ASJMR。第三方代码的许可见 [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md)。