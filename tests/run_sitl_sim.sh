#!/bin/sh
# Usage: bash tests/run_sitl_sim.sh [scenario|all] [--live]
set -eu
cd "$(dirname "$0")"

if [ "${OS:-}" = Windows_NT ]; then
    exec powershell.exe -NoProfile -File ./run_sitl_sim.ps1 "$@"
fi

cd sitl_sim
build=build/host
cmake -S . -B "$build" -DCMAKE_BUILD_TYPE=Release
cmake --build "$build" --config Release --parallel
printf 'SITL dashboard: file://%s/index.html\n' "$(pwd | sed 's/ /%20/g')"
exec "$build/sitl" "$@"
