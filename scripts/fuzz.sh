#!/usr/bin/env bash
# Builds and runs the deterministic libFuzzer smoke session with ASan and UBSan enabled.
set -euo pipefail

project_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build_dir="${project_root}/build/fuzz"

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
ctest_bin="$(dirname "${cmake_bin}")/ctest"
if [[ ! -x "${ctest_bin}" ]]; then
  ctest_bin="$(command -v ctest)"
fi

if [[ -n "${CXX:-}" ]]; then
  fuzz_compiler="${CXX}"
elif command -v clang++ >/dev/null 2>&1; then
  fuzz_compiler="$(command -v clang++)"
else
  echo "error: clang++ with sanitizer support is required" >&2
  exit 1
fi

if [[ -n "${CHIP8_FUZZ_ENGINE:-}" ]]; then
  fuzz_engine="${CHIP8_FUZZ_ENGINE}"
else
  clang_resource_dir="$("${fuzz_compiler}" -print-resource-dir)"
  fuzzer_runtime="$(find "${clang_resource_dir}" -type f -name 'libclang_rt.fuzzer*' -print -quit)"
  if [[ -n "${fuzzer_runtime}" ]]; then
    fuzz_engine="libfuzzer"
  else
    fuzz_engine="standalone"
    echo "note: libFuzzer runtime unavailable; using deterministic mutation driver" >&2
  fi
fi
if [[ "${fuzz_engine}" != "libfuzzer" && "${fuzz_engine}" != "standalone" ]]; then
  echo "error: CHIP8_FUZZ_ENGINE must be libfuzzer or standalone" >&2
  exit 2
fi

"${cmake_bin}" -E remove_directory "${build_dir}"
"${cmake_bin}" -S "${project_root}" -B "${build_dir}" \
  -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER="${fuzz_compiler}" \
  -DCHIP8_BUILD_APP=OFF -DCHIP8_WARNINGS_AS_ERRORS=ON -DCHIP8_BUILD_FUZZERS=ON \
  -DCHIP8_FUZZ_ENGINE="${fuzz_engine}"
"${cmake_bin}" --build "${build_dir}" --target chip8_fuzz --parallel
CHIP8_FUZZ_RUNS="${CHIP8_FUZZ_RUNS:-20000}" \
  "${ctest_bin}" --test-dir "${build_dir}" --output-on-failure -R '^chip8\.fuzz_smoke$'

echo "fuzz verification: passed (${CHIP8_FUZZ_RUNS:-20000} ${fuzz_engine} inputs)"
