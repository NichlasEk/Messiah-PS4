#!/usr/bin/env bash
set -euo pipefail
project_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$project_dir"
app_dir="${MESSIAH_APP_DIR:-$project_dir/media/extracted/app}"
cmake -S . -B build/viewer-host -DMESSIAH_BUILD_HOST_VIEWER=ON
cmake --build build/viewer-host --target messiah_viewer -j 2
exec build/viewer-host/messiah_viewer "$app_dir/pc/3dxprj/S1R4.3dx" --play "$app_dir" "$@"
