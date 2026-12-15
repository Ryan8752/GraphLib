#!/usr/bin/env python3
"""OJ P1007 / P1017 随机小图差分测试（只依赖 Python 3 标准库）。

对每个随机生成的无向正权连通图，独立暴力枚举所有 (边, 新权值) 方案并重跑
Dijkstra 得到期望答案，再与两个 OJ 示例程序（P1007、P1017 基础/进阶）的输出
比对，同时检查空输入行为。

用法：
    python3 examples/oj/oj_diff_check.py [--cases 120] [--seed 777] [--build-dir build]
"""

import argparse
import heapq
import os
import random
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
INF = 10**18


def resolve_program(name, build_dir):
    if build_dir:
        dirs = [build_dir, os.path.join(build_dir, "Release")]
    else:
        dirs = [
            os.path.join(ROOT, "build"),
            os.path.join(ROOT, "build", "Release"),
            os.path.join(ROOT, "build", "gpp"),
        ]
    suffixes = [".exe", ""] if os.name == "nt" else ["", ".exe"]
    for directory in dirs:
        for suffix in suffixes:
            path = os.path.join(directory, name + suffix)
            if os.path.isfile(path):
                return path
    raise SystemExit(
        "找不到可执行文件 %s，请先按 README 完成构建（cmake --build build --config Release），"
        "或用 --build-dir 指定构建目录。" % name
    )


def dijkstra(n, edges, source):
    adj = [[] for _ in range(n)]
    for u, v, w in edges:
        adj[u].append((v, w))
        adj[v].append((u, w))
    dist = [INF] * n
    dist[source] = 0
    heap = [(0, source)]
    while heap:
        du, u = heapq.heappop(heap)
        if du != dist[u]:
            continue
        for v, w in adj[u]:
            nd = du + w
            if nd < dist[v]:
                dist[v] = nd
                heapq.heappush(heap, (nd, v))
    return dist


def brute(n, edges, source, max_weight, target=None):
    """统计有多少种 (边, 新权值 1..max_weight) 改法会改变距离。"""
    base = dijkstra(n, edges, source)
    base_target = base[target] if target is not None else None
    count = 0
    for i, (u, v, w) in enumerate(edges):
        for x in range(1, max_weight + 1):
            changed = list(edges)
            changed[i] = (u, v, x)
            dist = dijkstra(n, changed, source)
            if target is not None:
                if dist[target] != base_target:
                    count += 1
            elif dist != base:
                count += 1
    return count


def random_case(rng):
    n = rng.randint(2, 6)
    order = list(range(n))
    rng.shuffle(order)
    edges = []
    # 先随机生成一棵生成树保证连通，再追加若干条边（允许重边，不生成自环）。
    for i in range(1, n):
        u = order[i]
        v = order[rng.randrange(i)]
        edges.append((u, v, rng.randint(1, 8)))
    for _ in range(rng.randint(0, 5)):
        u = rng.randrange(n)
        v = rng.randrange(n)
        if u == v:
            continue
        edges.append((u, v, rng.randint(1, 8)))
    source = rng.randrange(n)
    max_weight = rng.randint(1, 9)  # 允许 M 小于原边权
    return n, edges, source, max_weight


def run_program(exe, input_text):
    proc = subprocess.run(
        [exe],
        input=input_text,
        text=True,
        capture_output=True,
        encoding="utf-8",
    )
    if proc.returncode != 0:
        raise RuntimeError(
            "%s 非零退出码 %d: %s" % (exe, proc.returncode, proc.stderr.strip())
        )
    return proc.stdout.strip()


def main():
    parser = argparse.ArgumentParser(description="OJ P1007/P1017 随机小图暴力差分测试")
    parser.add_argument("--cases", type=int, default=120, help="随机图组数（默认 120）")
    parser.add_argument("--seed", type=int, default=777, help="随机种子（默认 777）")
    parser.add_argument("--build-dir", default="", help="构建目录（默认自动探测 build/ 等）")
    args = parser.parse_args()
    if args.cases <= 0:
        parser.error("--cases 必须为正整数")

    p1007 = resolve_program("graphlib_oj_p1007", args.build_dir)
    p1017 = resolve_program("graphlib_oj_p1017", args.build_dir)

    rng = random.Random(args.seed)
    failures = 0
    printed = 0

    def report(label, expected, got, input_text):
        nonlocal failures, printed
        failures += 1
        if printed < 5:
            printed += 1
            print("%s 不一致: expected=%s got=%s" % (label, expected, got))
            print(input_text.rstrip())

    for _ in range(args.cases):
        n, edges, source, max_weight = random_case(rng)
        target = rng.randrange(n)
        header = "%d %d %d %d\n" % (n, len(edges), source + 1, max_weight)
        body = "".join("%d %d %d\n" % (u + 1, v + 1, w) for u, v, w in edges)
        input_base = header + body

        expected = str(brute(n, edges, source, max_weight))
        got = run_program(p1007, input_base)
        if got != expected:
            report("P1007", expected, got, input_base)

        got = run_program(p1017, input_base)
        if got != expected:
            report("P1017 基础", expected, got, input_base)

        input_adv = input_base + "%d\n" % (target + 1)
        expected_adv = str(brute(n, edges, source, max_weight, target=target))
        got = run_program(p1017, input_adv)
        if got != expected_adv:
            report("P1017 进阶", expected_adv, got, input_adv)

    # 空输入：返回码 0，无输出。
    for name, exe in (("P1007", p1007), ("P1017", p1017)):
        proc = subprocess.run(
            [exe], input="", text=True, capture_output=True, encoding="utf-8"
        )
        if proc.returncode != 0 or proc.stdout.strip() != "":
            report(
                "%s 空输入" % name,
                "rc=0, 空输出",
                "rc=%d, out=%r" % (proc.returncode, proc.stdout),
                "",
            )

    total_runs = args.cases * 3
    print(
        "OJ 差分测试: %d 组随机小图（%d 次程序运行）+ 空输入检查, 失败 %d 项"
        % (args.cases, total_runs, failures)
    )
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())