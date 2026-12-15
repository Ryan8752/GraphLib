# OJ 应用示例

这两个程序是完整 OJ 提交（标准输入输出），算法主体调用 graphlib，只有题目特有的计数逻辑写在示例里。它们不是库的一部分，但可以作为“库能解决真实问题”的验收材料。

| 题目 | 用到的库组件 | 难度 | 文件 |
| --- | --- | --- | --- |
| P1007 最短路 | `Dijkstra` | 提高 | `p1007_shortest_path.cpp` |
| P1017 最短路的变化 | `Dijkstra`、`Bridges` | 提高+ | `p1017_shortest_path_changes.cpp` |

## 输入格式

两个程序共用同一套空白分隔的输入 schema（顶点编号均为 **1-based**，程序内部减 1 转为库使用的 0-based）：

```text
n m s M
u1 v1 w1
u2 v2 w2
...
um vm wm
[t]
```

| 字段 | 类型 | 含义 |
| --- | --- | --- |
| `n` | `int` | 顶点数 |
| `m` | `int` | 无向边数 |
| `s` | `int` | 起点，`1 <= s <= n` |
| `M` | `long long` | 每条边的新权值可选范围 `1..M` |
| `u_i v_i w_i` | `int int long long` | 第 i 条无向边，`1 <= u_i, v_i <= n`，原边权 `w_i > 0` |
| `t` | `int`，可选 | **仅 P1017**：目标点 `1 <= t <= n`；末尾有 `t` 为进阶题（只统计 `d(s,t)` 的变化），没有 `t` 为基础题 |

- 前 `m + 1` 行两个程序都要读；P1017 之后再尝试读一个整数 `t`，读到即进入进阶模式，读不到（EOF）则输出基础题答案。
- 输入为空（连 `n m s M` 都读不到）时两个程序直接返回 0，不输出任何内容。
- 样例见 `samples/`；期望输出：P1007 `31`，P1017 进阶样例 `22`。

## P1007 最短路

给定无向正权图和起点 `s`，把任意一条边的权值改成 `1..M` 的整数，统计有多少种改法会改变 `s` 到所有点的距离向量。

做法：

1. `Dijkstra` 求 `d[]`；
2. 把每条边按 `d` 值定向，统计最短路 DAG 每个点的入边数；
3. 改小贡献 `max(0, d[v]-d[u]-1)`；改大时只有“唯一入边”贡献 `M-w`。

复杂度 `O((n+m) log n)`，答案用 `long long`。

样例（`samples/p1007_sample.in`）：

```text
4 4 1 10
1 2 2
2 3 3
1 3 10
1 4 1
```

输出 `31`。

## P1017 最短路的变化

P1007 的加强版：输入末尾可选的 `t` 表示只统计 `d(s,t)` 的变化。

做法：

1. 两遍 `Dijkstra`：`d[]` 从 `s`，`dt[]` 从 `t`；
2. 基础题与 P1007 相同；
3. 进阶题改大：只保留满足 `d[u]+w+dt[v]=d(s,t)` 的紧边，构成子图 `H`，用 `Bridges` 求 `H` 中分离 `s,t` 的桥；
4. 进阶题改小：`T = max(d(s,t)-d[u]-dt[v], d(s,t)-d[v]-dt[u])`，贡献 `min(M, T-1)`（`T>=2` 时）。

复杂度 `O((n+m) log n)`。

样例（`samples/p1017_advanced_sample.in`，末尾 `3` 表示 `t=3`）：

```text
4 4 1 10
1 2 2
2 3 3
1 3 10
1 4 1
3
```

输出 `22`。

## 运行

```bash
# Linux / macOS
./build/graphlib_oj_p1007 < examples/oj/samples/p1007_sample.in
./build/graphlib_oj_p1017 < examples/oj/samples/p1017_advanced_sample.in
```

Windows PowerShell（Windows PowerShell 5.1 在部分宿主下用管道向原生命令写标准输入不可靠，统一改用 `Start-Process` 重定向标准输入；PowerShell 7 也可用）：

```powershell
Start-Process -FilePath .\build\Release\graphlib_oj_p1007.exe `
  -RedirectStandardInput examples\oj\samples\p1007_sample.in -NoNewWindow -Wait
Start-Process -FilePath .\build\Release\graphlib_oj_p1017.exe `
  -RedirectStandardInput examples\oj\samples\p1017_advanced_sample.in -NoNewWindow -Wait
```

也可以直接运行 `scripts/run_examples.sh` / `scripts/run_examples.ps1` 自动核对（Windows 脚本内部同样使用 `Start-Process -RedirectStandardInput`）：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run_examples.ps1
```

## 说明

样例是自建小数据，期望输出用暴力枚举所有 `(边, 新权值)` 方案验证过，不是 OJ 官方样例。

仓库附带差分测试脚本 `oj_diff_check.py`（只依赖 Python 3 标准库）：对随机生成的无向正权连通小图（`n = 2..6`，允许重边，`M` 可能小于原边权），独立用暴力枚举所有 `(边, 新权值)` 方案并重跑 Dijkstra 计算期望答案，再与两个程序的输出比对；同时覆盖 P1017 基础/进阶两种模式及空输入行为。默认 120 组（360 次程序运行），`--cases` 可调整组数，`--seed` 可指定随机种子（默认 777）；开发期已用 400 组验证通过。

```bash
# Linux / macOS（需先按 README 完成构建）
python3 examples/oj/oj_diff_check.py --cases 120

# Windows（需先构建 Release）
python examples/oj/oj_diff_check.py --cases 120
```

脚本会自动在 `build/`、`build/Release/`、`build/gpp/` 中查找 `graphlib_oj_p1007` 与 `graphlib_oj_p1017`，也可用 `--build-dir` 指定构建目录。CI 的 `linux-scripts` job 会运行默认 120 组。