#!/usr/bin/env bash
# =============================================================================
# 运行 gallery 与 OJ 示例，并核对样例输出。
# 用法：./scripts/run_examples.sh [build-dir]
# 前置：先按 README 完成构建（脚本不重复编译）。
# =============================================================================
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD="${1:-$ROOT/build}"
EXE_DIR="$BUILD"
if [[ -d "$BUILD/Release" ]]; then
    EXE_DIR="$BUILD/Release"
fi

need() {
    if [[ ! -x "$1" ]]; then
        echo "找不到可执行文件 $1，请先构建（cmake --build $BUILD --config Release）。" >&2
        exit 1
    fi
}

GALLERY="$EXE_DIR/graphlib_gallery"
P1007="$EXE_DIR/graphlib_oj_p1007"
P1017="$EXE_DIR/graphlib_oj_p1017"
need "$GALLERY"
need "$P1007"
need "$P1017"

echo "== gallery =="
"$GALLERY"

check() {
    local name="$1" exe="$2" input="$3" expected="$4"
    local actual
    actual="$("$exe" < "$input")"
    if [[ "$actual" != "$(cat "$expected")" ]]; then
        echo "$name 样例不符：actual='$actual' expected='$(cat "$expected")'" >&2
        exit 1
    fi
    echo "== $name sample: OK ($actual) =="
}

check "P1007" "$P1007" "$ROOT/examples/oj/samples/p1007_sample.in" "$ROOT/examples/oj/samples/p1007_sample.out"
check "P1017 (advanced)" "$P1017" "$ROOT/examples/oj/samples/p1017_advanced_sample.in" "$ROOT/examples/oj/samples/p1017_advanced_sample.out"

echo "All examples passed."