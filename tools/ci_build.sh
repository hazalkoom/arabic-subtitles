#!/usr/bin/env bash
# Use the same Python for configuration and for the ABI suite, including on Windows under Git Bash.
set -euo pipefail
cd "$(dirname "$0")/.."
preset="${1:?expected a CMake preset}"
python_exe="$(python -c 'import pathlib, sys; print(pathlib.Path(sys.executable).as_posix())')"
cmake --preset "$preset" "-DPython3_EXECUTABLE=$python_exe"
cmake --build --preset "$preset" --parallel 2
ctest --preset "$preset" --no-tests=error -E '^abi_python$'
if [[ "$preset" != asan && "$preset" != tsan ]]; then
  ctest --preset "$preset" --no-tests=error -R '^abi_python$'
fi
