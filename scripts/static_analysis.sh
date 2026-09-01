#!/usr/bin/env bash
# Runs the locally available Apple/LLVM path-sensitive analyzer on first-party sources.
set -euo pipefail

project_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
if [[ -n "${CXX_ANALYZER:-}" ]]; then
  analyzer="${CXX_ANALYZER}"
elif command -v clang++ >/dev/null 2>&1; then
  analyzer="$(command -v clang++)"
else
  echo "error: clang++ is required for static analysis" >&2
  exit 1
fi

sdl_flags=()
if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists sdl2; then
  while IFS= read -r token; do
    sdl_flags+=("${token}")
  done < <(pkg-config --cflags sdl2 | tr ' ' '\n' | sed '/^$/d')
fi

common_flags=(--analyze -Xanalyzer -analyzer-output=text -o /dev/null -std=c++20
  '-DBYTECHIP8_VERSION="analysis"' -I"${project_root}/include" -I"${project_root}/src")
sources=(
  "${project_root}/src/core/chip8.cpp"
  "${project_root}/src/core/compatibility.cpp"
  "${project_root}/src/core/disassembler.cpp"
  "${project_root}/src/core/rom_loader.cpp"
  "${project_root}/src/core/scheduler.cpp"
  "${project_root}/src/bytepong/rom_builder.cpp"
  "${project_root}/src/bytepong/bytepong_program.cpp"
  "${project_root}/src/app/cli.cpp"
  "${project_root}/tests/fuzz/chip8_fuzz.cpp"
  "${project_root}/tests/fuzz/fuzz_standalone_main.cpp"
  "${project_root}/tools/bytepong_main.cpp"
)

for source in "${sources[@]}"; do
  "${analyzer}" "${common_flags[@]}" "${source}"
done

if [[ ${#sdl_flags[@]} -gt 0 ]]; then
  "${analyzer}" "${common_flags[@]}" "${sdl_flags[@]}" \
    "${project_root}/src/platform/sdl_platform.cpp"
  "${analyzer}" "${common_flags[@]}" "${sdl_flags[@]}" \
    '-DBYTEPONG_ROM_PATH="bytepong.ch8"' "${project_root}/src/app/main.cpp"
else
  echo "note: SDL platform analysis skipped because SDL2 headers were not discoverable" >&2
fi

echo "static analysis: passed"
