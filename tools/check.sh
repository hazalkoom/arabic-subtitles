#!/usr/bin/env bash
# Local Linux checks. Hosted jobs also cover Windows, release, coverage and PR metadata.
# Usage: tools/check.sh          local checks plus static analysis and sanitizers
#        tools/check.sh --fast   skip clang-tidy and the sanitizer build
set -euo pipefail
cd "$(dirname "$0")/.."

fast=0
[[ "${1:-}" == "--fast" ]] && fast=1

step() { printf '\n== %s\n' "$1"; }

cpp_files() { find src tests fuzz \( -name '*.cpp' -o -name '*.hpp' -o -name '*.h' \) -print0; }

step "format (clang-format)"
cpp_files | xargs -0 clang-format --dry-run --Werror

step "function size and complexity (lizard)"
lizard src -L 20 -C 8 -a 4 -w
lizard tests/unit -L 40 -C 8 -a 6 -w

step "module boundaries"
python3 tools/check_layers.py .
python3 tools/check_file_size.py .
python3 -m pytest -q tools tests/test_calibration_harness.py

step "build + unit tests (dev preset)"
python_exe="$(python3 -c 'import sys; print(sys.executable)')"
cmake --preset dev "-DPython3_EXECUTABLE=$python_exe"
cmake --build --preset dev
ctest --preset dev --no-tests=error -R '^abi_python

if [[ "$fast" -eq 0 ]]; then
  step "static analysis (clang-tidy)"
  clang-tidy -p build/dev --quiet src/core/*.cpp

  step "sanitizers (address + undefined)"
  cmake --preset asan
  cmake --build --preset asan
  ctest --preset asan --no-tests=error
fi

printf '\nAll checks passed.\n'

ctest --preset dev --no-tests=error -E '^abi_python

if [[ "$fast" -eq 0 ]]; then
  step "static analysis (clang-tidy)"
  clang-tidy -p build/dev --quiet src/core/*.cpp

  step "sanitizers (address + undefined)"
  cmake --preset asan > /dev/null
  cmake --build --preset asan
  ctest --preset asan
fi

printf '\nAll checks passed.\n'


if [[ "$fast" -eq 0 ]]; then
  step "static analysis (clang-tidy)"
  clang-tidy -p build/dev --quiet src/core/*.cpp

  step "sanitizers (address + undefined)"
  cmake --preset asan > /dev/null
  cmake --build --preset asan
  ctest --preset asan
fi

printf '\nAll checks passed.\n'
