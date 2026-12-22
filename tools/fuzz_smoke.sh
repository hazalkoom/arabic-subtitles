#!/usr/bin/env bash
# Write newly discovered inputs to the build tree. Keep the tracked seeds unchanged.
set -euo pipefail
cd "$(dirname "$0")/.."
seconds="${1:-20}"
cmake -S . -B build/fuzz -G Ninja -DCMAKE_CXX_COMPILER=clang++ \
  -DSUBS_SANITIZE=address,undefined -DSUBS_BUILD_FUZZ=ON -DSUBS_BUILD_TESTS=OFF
cmake --build build/fuzz --target fuzz_core_c --parallel 2
mkdir -p build/fuzz/corpus
./build/fuzz/fuzz/fuzz_core_c -max_total_time="$seconds" -timeout=10 build/fuzz/corpus fuzz/corpus
