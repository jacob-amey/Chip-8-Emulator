#!/usr/bin/env bash
# Produces a reproducible LLVM coverage report for the portable first-party code.
set -euo pipefail

project_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build_dir="${project_root}/build/coverage"
minimum_coverage="${CHIP8_COVERAGE_MINIMUM:-90}"

if [[ $# -gt 1 || ( $# -eq 1 && "$1" != "--html" ) ]]; then
  echo "usage: scripts/coverage.sh [--html]" >&2
  exit 2
fi

if [[ -n "${CMAKE_BIN:-}" ]]; then
  cmake_bin="${CMAKE_BIN}"
elif command -v cmake >/dev/null 2>&1; then
  cmake_bin="$(command -v cmake)"
elif [[ -x "${project_root}/.tools/cmake-4.3.4-macos-universal/CMake.app/Contents/bin/cmake" ]]; then
  cmake_bin="${project_root}/.tools/cmake-4.3.4-macos-universal/CMake.app/Contents/bin/cmake"
else
  echo "error: CMake 3.25 or newer is required" >&2
  exit 1
fi

find_llvm_tool() {
  local tool_name="$1"
  if command -v "${tool_name}" >/dev/null 2>&1; then
    command -v "${tool_name}"
  elif command -v xcrun >/dev/null 2>&1; then
    xcrun --find "${tool_name}"
  else
    return 1
  fi
}

if ! llvm_profdata="$(find_llvm_tool llvm-profdata)"; then
  echo "error: llvm-profdata is required for source coverage" >&2
  exit 1
fi
if ! llvm_cov="$(find_llvm_tool llvm-cov)"; then
  echo "error: llvm-cov is required for source coverage" >&2
  exit 1
fi
if ! command -v python3 >/dev/null 2>&1; then
  echo "error: Python 3 is required to read LLVM's coverage summary" >&2
  exit 1
fi
if [[ -n "${CXX:-}" ]]; then
  coverage_compiler="${CXX}"
elif command -v clang++ >/dev/null 2>&1; then
  coverage_compiler="$(command -v clang++)"
else
  echo "error: clang++ is required for LLVM source coverage" >&2
  exit 1
fi

"${cmake_bin}" -E remove_directory "${build_dir}"
"${cmake_bin}" -S "${project_root}" -B "${build_dir}" \
  -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER="${coverage_compiler}" \
  -DCHIP8_BUILD_APP=OFF -DCHIP8_WARNINGS_AS_ERRORS=ON -DCHIP8_ENABLE_COVERAGE=ON
"${cmake_bin}" --build "${build_dir}" --target chip8_tests --parallel

LLVM_PROFILE_FILE="${build_dir}/bytechip8-%p.profraw" "${build_dir}/chip8_tests"
"${llvm_profdata}" merge -sparse "${build_dir}"/*.profraw -o "${build_dir}/coverage.profdata"

ignore_regex='(/tests/|/usr/|/Library/|/_deps/|/tools/)'
coverage_arguments=("${build_dir}/chip8_tests"
  -instr-profile="${build_dir}/coverage.profdata"
  -ignore-filename-regex="${ignore_regex}")
"${llvm_cov}" report "${coverage_arguments[@]}"

line_coverage="$(${llvm_cov} export --summary-only "${coverage_arguments[@]}" | python3 -c '
import json
import sys

payload = json.load(sys.stdin)
lines = payload["data"][0]["totals"]["lines"]
print("{:.2f}".format(100.0 * lines["covered"] / lines["count"]))
')"

if ! awk -v actual="${line_coverage}" -v minimum="${minimum_coverage}" \
  'BEGIN { exit !(actual + 0 >= minimum + 0) }'; then
  echo "error: line coverage ${line_coverage}% is below ${minimum_coverage}%" >&2
  exit 1
fi

if [[ "${1:-}" == "--html" ]]; then
  "${llvm_cov}" show "${coverage_arguments[@]}" -format=html \
    -output-dir="${build_dir}/html" -show-instantiations=false
  echo "HTML report: ${build_dir}/html/index.html"
fi

echo "coverage threshold: passed (${line_coverage}% lines; minimum ${minimum_coverage}%)"
