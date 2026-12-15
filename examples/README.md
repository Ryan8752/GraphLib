# Examples

四个可直接运行的示例程序，覆盖不同使用层次：

| 程序 | 内容 | 运行方式 |
| --- | --- | --- |
| `quickstart.cpp` | `Graph` / `Digraph` / `DSU` 的基本操作与异常 | `./build/graphlib_demo` |
| `gallery.cpp` | 通过抽象接口调用 BFS、Dijkstra、Prim、Hopcroft–Karp、DCEC、DMP | `./build/graphlib_gallery` |
| `oj/p1007_shortest_path.cpp` | OJ P1007 完整程序：Dijkstra + 最短路 DAG 计数 | `./build/graphlib_oj_p1007 < input` |
| `oj/p1017_shortest_path_changes.cpp` | OJ P1017 完整程序：两遍 Dijkstra + 最短路子图桥 | `./build/graphlib_oj_p1017 < input` |

`gallery` 和两个 OJ 示例的样例核对可以一次完成：

```bash
./scripts/run_examples.sh
```

Windows PowerShell：

```powershell
# ExecutionPolicy 为 Restricted 时，用 -ExecutionPolicy Bypass 仅对本次进程放开
powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\run_examples.ps1

# 或只对当前 PowerShell 进程临时放开后直接运行
Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass
.\scripts\run_examples.ps1
```

OJ 示例的题目说明、做法和样例见 [`oj/README.md`](oj/README.md)；随机小图暴力差分测试脚本为 `oj/oj_diff_check.py`（`python3 examples/oj/oj_diff_check.py`，Windows 用 `python`）。