#!/usr/bin/env bash
# Builds and runs the hardware-independent unit tests on the host (needs g++).
set -euo pipefail
cd "$(dirname "$0")/.."
OUT="${TMPDIR:-/tmp}/morsekey_tests"
mkdir -p "$OUT"
g++ -std=c++17 -O1 -Wall -Wextra -Ilib/morsecore/src \
    lib/morsecore/src/*.cpp test/host/test_core.cpp -o "$OUT/test_core"
"$OUT/test_core"
