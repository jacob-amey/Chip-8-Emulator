#!/usr/bin/env bash
# Checks or applies the repository's pinned clang-format policy.
set -euo pipefail

project_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
if [[ -n "${CLANG_FORMAT:-}" ]]; then
  formatter="${CLANG_FORMAT}"
elif [[ -x "${project_root}/.tools/clang-format-py/clang_format/data/bin/clang-format" ]]; then
  formatter="${project_root}/.tools/clang-format-py/clang_format/data/bin/clang-format"
elif command -v clang-format >/dev/null 2>&1; then
  formatter="$(command -v clang-format)"
else
  echo "error: clang-format is required (verified version: 21.1.8)" >&2
  exit 1
fi

mode="${1:---check}"
if [[ "${mode}" == "--write" ]]; then
  find "${project_root}/include" "${project_root}/src" "${project_root}/tests" \
    "${project_root}/tools" -type f \( -name '*.cpp' -o -name '*.hpp' \) \
    -exec "${formatter}" -i {} +
elif [[ "${mode}" == "--check" ]]; then
  find "${project_root}/include" "${project_root}/src" "${project_root}/tests" \
    "${project_root}/tools" -type f \( -name '*.cpp' -o -name '*.hpp' \) \
    -exec "${formatter}" --dry-run --Werror {} +
else
  echo "usage: scripts/check_format.sh [--check|--write]" >&2
  exit 2
fi

echo "format ${mode#--}: passed"
