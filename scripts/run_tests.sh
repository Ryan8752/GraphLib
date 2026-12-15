#!/usr/bin/env bash
# 构建并运行 graphlib 的全部测试（Linux / macOS）。
# 用法：
#   ./scripts/run_tests.sh
#   BUILD_DIR=build-debug BUILD_TYPE=Debug ./scripts/run_tests.sh
#   ./scripts/run_tests.sh -R core        # 额外参数传给 ctest
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
root_dir="$(cd "${script_dir}/.." && pwd)"
build_dir="${BUILD_DIR:-${root_dir}/build}"
build_type="${BUILD_TYPE:-Release}"
jobs="${JOBS:-}"

cd "${root_dir}"

echo "== configure (${build_type}) =="
cmake -S . -B "${build_dir}" -DCMAKE_BUILD_TYPE="${build_type}"

echo "== build =="
if [[ -n "${jobs}" ]]; then
  cmake --build "${build_dir}" --config "${build_type}" --parallel "${jobs}"
else
  cmake --build "${build_dir}" --config "${build_type}" --parallel
fi

echo "== test =="
cd "${build_dir}"
# bash 3.2（macOS 自带）在 set -u 下对空 "$@" 会报 unbound variable，用 ${1+"$@"} 兼容。
ctest --output-on-failure -C "${build_type}" ${1+"$@"}
