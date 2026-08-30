#!/usr/bin/env bash
# Rebuilds BytePong from typed source and byte-compares it with the tracked ROM.
set -euo pipefail

project_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build_dir="${1:-${project_root}/build/rom-reproduction}"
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

"${cmake_bin}" -S "${project_root}" -B "${build_dir}" \
  -DCHIP8_BUILD_APP=OFF -DBUILD_TESTING=OFF -DCMAKE_BUILD_TYPE=Release
"${cmake_bin}" --build "${build_dir}" --target bytepong_rom --parallel
cmp "${build_dir}/generated/bytepong.ch8" "${project_root}/roms/bytepong.ch8"
echo "BytePong reproduction: byte-for-byte match"
