# TESTING.md — 测试策略与运行方式

## 1. 测试框架

测试是仓库内的一个轻量框架（`tests/test_framework.hpp`），不依赖 GoogleTest：

```cpp
TEST_GROUP("matching")

TEST(HopcroftKarp_MatchesHungarian_Random) {
    // ...
    CHECK_EQ(result.size, expected);
    CHECK_THROW(solver.solve(nonBipartite), std::invalid_argument);
}
```

| 宏 | 作用 |
| --- | --- |
| `TEST_GROUP("name")` | 声明当前文件的测试组；同一文件只能有一个 |
| `TEST(name)` | 定义一个测试；名字在组内唯一 |
| `CHECK(condition)` | 断言表达式为真 |
| `CHECK_EQ(actual, expected)` | 断言相等，失败时打印两侧表达式和值 |
| `CHECK_THROW(expr, ExceptionType)` | 断言抛出指定异常 |

失败会打印 `文件:行号` 和实际/期望值；进程返回非 0。`--list` 列出所有组和测试，`--group <name>` 只跑一组。组名以 `stress` 开头的测试是 opt-in：默认全量运行和 `ctest` 都跳过，只有显式 `--group stress` 才执行。

## 2. 分组与规模

| 组 | 测试数 | 覆盖内容 |
| --- | ---: | --- |
| `core` | 31 | `Graph` / `Digraph` / `DSU` 的编号、度、子图、值语义、异常 |
| `traversal` | 50 | DFS/BFS/二分图/割点/桥/BCC |
| `euler` | 50 | 欧拉迹存在性、Fleury、Hierholzer、EulerPartition |
| `directed` | 26 | TarjanSCC、StrongOrientation |
| `matching` | 37 | 匈牙利、Hopcroft–Karp、带花树、极大匹配、最小边覆盖 |
| `shortest_path` | 55 | 拓扑排序、Dijkstra、Bellman–Ford、DAG-SP |
| `apsp` | 70 | EXTEND、SLOW、FASTER、Floyd–Warshall、传递闭包、Johnson |
| `mst` | 21 | GenericMST、Prim、Kruskal |
| `chinese_postman` | 65 | 最小权完美匹配（DP/加权带花树）、中国邮递员 |
| `max_flow` | 16 | Ford–Fulkerson、Dinic |
| `covering` | 35 | 点覆盖/点独立集/点支配集近似 |
| `edge_coloring` | 22 | MDMatching、DCEC |
| `coloring` | 14 | Mishra–Gries、贪心点染色 |
| `planarity` | 12 | DMP 平面性判定 |
| **常规合计** | **504** | 默认全量运行 |
| `stress` | 16 | 20 000 点级别的性能/栈安全测试（opt-in） |

`ctest` 默认注册 15 项：`graphlib_all` 加 14 个常规组；`stress` 需要 `-DGRAPHLIB_ENABLE_STRESS_TESTS=ON` 或手动运行。

## 3. 测试策略

### 3.1 小图穷举

很多算法在极小的图上穷举所有简单图/二分图，直接和定义比对：

- `Blossom_AllSimpleGraphs_FiveVertices`：5 个顶点的全部 1 024 个简单图，和暴力最大匹配比对；
- `DMP_AllSimpleGraphsOnFiveVertices`：同样 1 024 个图，和已知平面/非平面集合比对；
- `MishraGries_ExhaustiveSmallSimpleGraphs`、`GreedyVertex_ExhaustiveSmallSimpleGraphs`：5 个顶点以内全部简单图，检查染色合法性和颜色数；`GreedyVertex_Path5_ExactLabelsMatchPseudocode` 另行校验 5 点路径输出 `[2,1,2,1,2]`、颜色标签未被重编号；
- `MDMatching_ExhaustiveSmallBipartite`、`DCEC_ExhaustiveSmallBipartite`：3×4 以内全部二分图；
- `MinimumEdgeCover_Random_Optimal`、`Blossom_MatchesBruteForce_Random`：小图暴力枚举匹配。

穷举的价值是覆盖“边界结构”（三角形、奇环、割点、K5 等），这些是随机大图不容易碰到的；平行边、自环和多重图语义由 `core` 与各算法的专项用例覆盖。

### 3.2 暴力 oracle

对每个算法，尽量用一个独立、慢但容易写对的实现做 oracle：

| 被测算法 | oracle |
| --- | --- |
| DFS/BFS | 递归参考实现、Floyd 距离 |
| 割点/桥/BCC | 删除顶点/边后重算连通性、块计数公式 |
| 欧拉迹 | 暴力枚举所有边序列（小图）、存在性判定 |
| 匈牙利/HK/带花树 | 暴力枚举匹配、HK 与匈牙利交叉 |
| 最小边覆盖 | 暴力枚举边集 |
| Dijkstra/Bellman–Ford/DAG-SP | Floyd–Warshall、算法之间交叉 |
| EXTEND/SLOW/FASTER/Johnson | Floyd、Dijkstra、Bellman–Ford |
| MST | 暴力枚举生成树、Prim/Kruskal/Generic 三方一致 |
| 中国邮递员 | 暴力枚举闭合 walk、匹配公式 |
| 最大流 | 暴力枚举割 |
| 覆盖近似 | 暴力最优解 + 近似比上界 |
| DCEC | 暴力色数、Δ 色合法性 |
| DMP | 已知平面图集合、Kuratowski 细分 |

### 3.3 交叉验证与不变量

除了“和 oracle 比数值”，还检查结构不变量：

- 匹配：`match` 对称、`edgeIds` 与 `match` 一致、每条边只出现一次；
- 生成树：边数 `n-1`、无环、总权等于边权和；
- 最短路：`parentEdge` 构成树、三角不等式、负环标记；
- 欧拉迹：边恰好走一次、相邻顶点相接、起点终点符合奇度；
- 流：容量约束、流量守恒、值等于源点净流出；
- 染色：相邻边/点不同色、颜色数不超过承诺上界；
- 平面性：删边/加边后的单调性、块分解一致性。

### 3.4 随机测试与确定性

随机测试统一使用固定种子（`kSeed` 系列），失败可复现；不依赖 `std::random_device` 或当前时间。随机图的生成器覆盖：

- 一般简单图、多重图（平行边/自环）；
- 连通/不连通、DAG、二分图、平面图；
- 负权但无负环、含负环；
- 极端权值（接近 `INF`、大正数/大负数），检查溢出路径。

### 3.5 压力测试

`stress` 组只验证“不会崩、不会爆栈、结果仍然合法”，不做大规模 oracle：

- 150×150 网格上的 DFS/BFS/割点/桥/BCC 一致性；
- 20 000 点 SCC、5 000 点强连通定向；
- 50 000 边 MST；
- 20 000 点中国邮递员（倍增树/长路径）；
- 大网格与 Kuratowski 细分的平面性；
- 大二分图边染色、2 000 点贪心点染色。

这些用例默认不跑，避免拖慢日常回归；发布前建议手动跑一次。

## 4. 运行方式

### 4.1 脚本（推荐）

Linux / macOS：

```bash
./scripts/run_tests.sh
```

Windows PowerShell：

```powershell
# ExecutionPolicy 为 Restricted 时，用 -ExecutionPolicy Bypass 仅对本次进程放开
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run_tests.ps1

# 或只对当前 PowerShell 进程临时放开后直接运行
Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass
.\scripts\run_tests.ps1
```

脚本会配置、构建并运行 `ctest`，最后打印 15/15 或失败详情。

手动运行全量/单组/压力：

```bash
./build/graphlib_tests
./build/graphlib_tests --group matching
./build/graphlib_tests --list
./build/graphlib_tests --group stress
```

Windows 多配置生成器的可执行文件在 `build/Release/`。

### 4.2 ctest

```bash
cd build
ctest --output-on-failure -C Release
```

Windows 必须带 `-C Release`；Linux/macOS 单配置生成器可以省略，但带上也无害。

### 4.3 直接 g++

```bash
./scripts/build_gpp.sh          # 编译并直接运行全部测试
./build/gpp/graphlib_tests      # 之后再单独运行
```

`scripts/build_gpp.sh` 不依赖 CMake，用 `g++ -std=c++17 -O2` 直接编译 `src/` 与 `tests/`，适合快速验证。

### 4.4 CI

`.github/workflows/ci.yml` 有四个 job：

| job | 平台 | 内容 |
| --- | --- | --- |
| `build-and-test` | Ubuntu / Windows / macOS | CMake Release 构建 + `ctest` |
| `sanitizers` | Ubuntu | Debug + ASan/UBSan，跑常规 504 个测试 |
| `linux-scripts` | Ubuntu | 直接运行 `scripts/run_tests.sh`、`scripts/build_gpp.sh` 和 `scripts/run_examples.sh`，并运行 `examples/oj/oj_diff_check.py` OJ 差分测试 |
| `windows-scripts` | Windows | 在 Windows PowerShell 5.1 下直接运行 `scripts/run_tests.ps1` 和 `scripts/run_examples.ps1` |

`linux-scripts` 在 `run_examples.sh` 之后执行 `python3 examples/oj/oj_diff_check.py --cases 120`，确保 OJ 差分测试可从仓库直接复现。`windows-scripts` 以 `powershell -NoProfile -ExecutionPolicy Bypass -File ...` 方式执行两个 PowerShell 脚本，验证 Windows 一键脚本的配置、构建、CTest 与示例核对。CI 使用 `-DGRAPHLIB_ENABLE_STRESS_TESTS=OFF`（默认），不跑压力组；需要时本地手动跑。

## 5. 新增测试

1. 在 `tests/test_<module>.cpp` 里用 `TEST_GROUP("module")` 和 `TEST(Name)` 添加用例。
2. 需要随机图时复用固定种子；不要用 `random_device`。
3. 尽量加一个独立 oracle（暴力/第二个算法），不要只验证“输出非空”。
4. 如果是新组，在 `CMakeLists.txt` 的 `GRAPHLIB_TEST_GROUPS` 中追加组名。
5. 更新本文件的组表和 `docs/ALGORITHMS.md` 的测试组列。

## 6. 已知限制

- 没有接入代码覆盖率工具（gcov/llvm-cov）；覆盖率靠分组表和 oracle 设计保证。
- `stress` 组默认不进入 `ctest`，CI 不跑；发布前手动执行。
- ASan/UBSan 只在 CI 的 Ubuntu job 跑；Windows 本地用 MSVC `/W4` 做编译期检查。
- 测试框架是单进程、遇错即停；一个测试失败不会继续跑后续用例，便于看第一条失败信息。