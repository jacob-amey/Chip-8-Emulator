#!/usr/bin/env bash
# Idempotent clean verification gate used before any release or commit series.
set -euo pipefail

project_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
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

verify_configuration() {
  local name="$1"
  local build_type="$2"
  shift 2
  local build_dir="${project_root}/build/verification-${name}"
  "${cmake_bin}" -E remove_directory "${build_dir}"
  "${cmake_bin}" -S "${project_root}" -B "${build_dir}" \
    -DCMAKE_BUILD_TYPE="${build_type}" \
    "${configure_arguments[@]}" "$@"
  "${cmake_bin}" --build "${build_dir}" --parallel
  "${cmake_bin}" --build "${build_dir}" --target bytepong_rom
  "${ctest_bin}" --test-dir "${build_dir}" --output-on-failure
  cmp "${build_dir}/generated/bytepong.ch8" "${project_root}/roms/bytepong.ch8"
}

"${project_root}/scripts/check_format.sh" --check
"${project_root}/scripts/check_repository.sh"
"${project_root}/scripts/static_analysis.sh"
verify_configuration debug Debug
verify_configuration release Release
if [[ "${CHIP8_SKIP_SANITIZERS:-0}" != "1" ]]; then
  verify_configuration sanitize Debug -DCHIP8_ENABLE_SANITIZERS=ON
fi
if [[ "${CHIP8_SKIP_COVERAGE:-0}" != "1" ]]; then
  "${project_root}/scripts/coverage.sh"
fi
if [[ "${CHIP8_SKIP_FUZZING:-0}" != "1" ]]; then
  "${project_root}/scripts/fuzz.sh"
fi
git -C "${project_root}" diff --check

echo "verification gate: all requested checks passed"
