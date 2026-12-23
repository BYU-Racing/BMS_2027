#!/bin/sh
# Usage: bash tests/run_unit_tests.sh [ctest options]
set -eu
cd "$(dirname "$0")"

if [ "${OS:-}" = Windows_NT ]; then
    exec powershell.exe -NoProfile -File ./run_unit_tests.ps1 "$@"
fi

build=../build/HostTests
cmake -S . -B "$build" -DCMAKE_BUILD_TYPE=Debug
cmake --build "$build" --parallel
exec ctest --test-dir "$build" --output-on-failure --no-tests=error "$@"
