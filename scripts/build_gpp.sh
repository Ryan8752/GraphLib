#!/usr/bin/env bash
# 无 CMake 时的 g++ 兜底构建（Linux / macOS）。
# 用法：./scripts/build_gpp.sh [测试程序参数]
# 环境变量：CXX（默认 g++）、OUT_DIR（默认 build/gpp）。
set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
root_dir="$(cd "${script_dir}/.." && pwd)"
out_dir="${OUT_DIR:-${root_dir}/build/gpp}"
cxx="${CXX:-g++}"

mkdir -p "${out_dir}"

# 用 here-string 读取 find 结果，避免依赖 /dev/fd 进程替换（精简容器/受限环境可能没有）。
sources=()
while IFS= read -r file; do
  if [[ -n "${file}" ]]; then
    sources+=("${file}")
  fi
done <<< "$(find "${root_dir}/src" -name '*.cpp' -print | sort)"

test_sources=()
while IFS= read -r file; do
  if [[ -n "${file}" ]]; then
    test_sources+=("${file}")
  fi
done <<< "$(find "${root_dir}/tests" -name '*.cpp' -print | sort)"

if [[ ${#sources[@]} -eq 0 || ${#test_sources[@]} -eq 0 ]]; then
  echo "build_gpp.sh: no source or test files found" >&2
  exit 1
fi

echo "== compile with ${cxx} =="
"${cxx}" -std=c++17 -O2 -Wall -Wextra -Wpedantic \
  -I"${root_dir}/include" -I"${root_dir}/tests" \
  "${sources[@]}" "${test_sources[@]}" \
  -o "${out_dir}/graphlib_tests"

echo "== run =="
# 兼容 macOS bash 3.2：set -u 下空 "$@" 会报 unbound variable。
"${out_dir}/graphlib_tests" ${1+"$@"}
