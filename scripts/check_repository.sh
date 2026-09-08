#!/usr/bin/env bash
# Checks public-repository invariants that are easy to regress outside the C++ build.
set -euo pipefail

project_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

required_files=(
  ".github/ISSUE_TEMPLATE/bug_report.yml"
  ".github/ISSUE_TEMPLATE/config.yml"
  ".github/ISSUE_TEMPLATE/feature_request.yml"
  ".github/PULL_REQUEST_TEMPLATE.md"
  ".github/dependabot.yml"
  ".github/workflows/ci.yml"
  ".github/workflows/release.yml"
  "CHANGELOG.md"
  "CONTRIBUTING.md"
  "docs/GITHUB.md"
  "LICENSE"
  "README.md"
  "SECURITY.md"
)

for path in "${required_files[@]}"; do
  if [[ ! -s "${project_root}/${path}" ]]; then
    echo "error: required public repository file is missing or empty: ${path}" >&2
    exit 1
  fi
done

project_version="$(
  sed -nE 's/^project\(ByteChip8 VERSION ([0-9]+\.[0-9]+\.[0-9]+) LANGUAGES CXX\)$/\1/p' \
    "${project_root}/CMakeLists.txt"
)"
if [[ -z "${project_version}" ]]; then
  echo "error: could not read the semantic version from CMakeLists.txt" >&2
  exit 1
fi
if ! grep -Fq "## [${project_version}]" "${project_root}/CHANGELOG.md"; then
  echo "error: CHANGELOG.md has no entry for project version ${project_version}" >&2
  exit 1
fi

# Mutable action tags can silently change release inputs. Every external action must use a
# full commit SHA; a trailing version comment keeps the dependency readable to humans.
unpinned_actions="$(
  find "${project_root}/.github/workflows" -type f \
    \( -name '*.yml' -o -name '*.yaml' \) \
    -exec sed -nE 's/^[[:space:]]*-[[:space:]]*uses:[[:space:]]*([^[:space:]#]+).*$/\1/p' {} + |
    grep -Ev '^\./' |
    grep -Ev '@[0-9a-fA-F]{40}$' || true
)"
if [[ -n "${unpinned_actions}" ]]; then
  echo "error: external GitHub Actions must be pinned to full commit SHAs:" >&2
  echo "${unpinned_actions}" >&2
  exit 1
fi

echo "repository metadata check: passed (ByteChip8 ${project_version})"
