#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
build_dir=$(mktemp -d)
trap 'rm -rf "$build_dir"' EXIT
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -I src/src tests/test_fft.cpp -o "$build_dir/test_fft"
"$build_dir/test_fft"
