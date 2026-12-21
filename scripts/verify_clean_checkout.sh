#!/usr/bin/env bash
# Proves the committed repository builds, tests, reproduces, and packages without untracked files.
set -euo pipefail

project_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
checkout_root="${project_root}/build/clean-checkout"
checkout_dir="${checkout_root}/source"
build_dir="${checkout_root}/build"

if [[ -n "$(git -C "${project_root}" status --porcelain)" ]]; then
  echo "error: clean-checkout verification requires a committed, clean working tree" >&2
  exit 1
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
ctest_bin="$(dirname "${cmake_bin}")/ctest"
if [[ ! -x "${ctest_bin}" ]]; then
  ctest_bin="$(command -v ctest)"
fi

# Bash 3.2 with nounset rejects an empty array when SDL is fetched.
configure_arguments=(-DCHIP8_WARNINGS_AS_ERRORS=ON)
if command -v brew >/dev/null 2>&1 && brew --prefix sdl2 >/dev/null 2>&1; then
  configure_arguments+=("-DCMAKE_PREFIX_PATH=$(brew --prefix sdl2)")
fi

"${cmake_bin}" -E remove_directory "${checkout_root}"
git clone --quiet --no-hardlinks "${project_root}" "${checkout_dir}"
"${cmake_bin}" -S "${checkout_dir}" -B "${build_dir}" \
  -DCMAKE_BUILD_TYPE=Release "${configure_arguments[@]}"
"${cmake_bin}" --build "${build_dir}" --parallel
"${ctest_bin}" --test-dir "${build_dir}" --output-on-failure
cmp "${build_dir}/generated/bytepong.ch8" "${checkout_dir}/roms/bytepong.ch8"
"${cmake_bin}" --build "${build_dir}" --target package

echo "clean-checkout verification: passed at $(git -C "${checkout_dir}" rev-parse --short HEAD)"
