#!/bin/bash
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
source_tree="$(cd "${1:?Specify the qBittorrent source directory}" && pwd)"
out="${2:-$here/out}"
cmake -S "$here" -B "$out" -G Ninja "-DQBT_SOURCE=$source_tree" -DCMAKE_BUILD_TYPE=Release
cmake --build "$out" --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-2}"
ctest --test-dir "$out" --output-on-failure
