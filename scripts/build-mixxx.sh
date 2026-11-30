#!/usr/bin/env bash
# Native Mixxx build with the versioned Deck OS UI overlay.
set -euo pipefail
project_root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
source_dir=${MIXXX_SOURCE_DIR:-"$project_root/.cache/mixxx"}
build_dir=${MIXXX_BUILD_DIR:-"$project_root/build/mixxx"}
install_dir=${MIXXX_INSTALL_DIR:-"$project_root/build/install"}
jobs=${BUILD_JOBS:-2}
if [[ $# -ne 0 || ! "$jobs" =~ ^[1-9][0-9]*$ ]]; then
    echo 'Usage: BUILD_JOBS=2 scripts/build-mixxx.sh (no arguments)' >&2
    exit 2
fi
command -v cmake >/dev/null || { echo 'CMake >=3.21 is required.' >&2; exit 1; }
if [[ ! -e "$source_dir/.git" ]]; then
    "$project_root/scripts/bootstrap-mixxx.sh" "$source_dir"
fi
python3 "$project_root/scripts/apply-mixxx-ui.py" "$source_dir"
cmake -S "$source_dir" -B "$build_dir" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$install_dir" \
    -DQT6=ON -DQML=OFF -DOPTIMIZE=portable \
    -DBUILD_LOW_MEMORY=ON -DBUILD_TESTING=OFF -DBUILD_BENCH=OFF \
    -DENGINEPRIME=OFF -DINSTALL_USER_UDEV_RULES=OFF
cmake --build "$build_dir" --parallel "$jobs"
cmake --install "$build_dir"
printf 'Installed Mixxx with Deck OS UI to %s\n' "$install_dir"
