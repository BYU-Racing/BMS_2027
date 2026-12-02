#!/usr/bin/env bash
set -euo pipefail

script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
repo_root="$(cd -- "$script_dir/.." && pwd)"

python3 -m cantools generate_c_source \
    --database-name byu_racing_can \
    -o "$repo_root/app/can/generated" \
    "$script_dir/BYU_Racing_CAN.dbc"