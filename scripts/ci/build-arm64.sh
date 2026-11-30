#!/usr/bin/env bash
# Destructive to its disposable container root; never run on a host or mounted release.
set -euo pipefail
[[ ${DECK_OS_CI_CONTAINER:-} == 1 && ${CI:-} == true && -f /.dockerenv && \
   $(uname -s) == Linux && $(uname -m) == aarch64 && $EUID -eq 0 ]] || {
    echo 'Run only in the disposable ARM64 CI container with DECK_OS_CI_CONTAINER=1.' >&2; exit 2;
}
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
output="$root/build/arm64-ci"
[[ ! -e "$output" && ! -e /work/deck-os ]] || {
    echo 'Require fresh CI output and /work/deck-os paths.' >&2; exit 1;
}
mkdir -p "$output" /work
ln -s "$root" /work/deck-os
collect() {
    status=$?
    trap - EXIT
    printf '%s\n' "$status" > "$output/exit-status.txt"
    git -C "$root" rev-parse HEAD > "$output/source-commit.txt"
    cp "$root/upstream/mixxx.env" "$output/upstream.env"
    for item in /work/mixxx-build/CMakeCache.txt /work/mixxx-source/.git/deck-os-ui.json; do
        if [[ -f "$item" ]]; then cp "$item" "$output/"; fi
    done
    if [[ -f /work/deck-native-tests/results.xml ]]; then
        cp /work/deck-native-tests/results.xml "$output/results.xml"
    fi
    dpkg-query -W > "$output/packages.tsv"
    exit "$status"
}
trap collect EXIT
DECK_OS_IMAGE_PROVISION=1 BUILD_JOBS=2 bash "$root/image/provision-target.sh" 2>&1 | tee "$output/build.log"
cmake -S /work/mixxx-source -B /work/mixxx-build -DDECKOS_BUILD_UI_TESTS=ON \
    2>&1 | tee "$output/test-configure.log"
cmake --build /work/mixxx-build --target deckos-ui-test --parallel 2 \
    2>&1 | tee "$output/test-build.log"
mkdir -p /work/deck-native-tests/{home,runtime,config,cache}
chown -R deck:deck /work/deck-native-tests
chmod 700 /work/deck-native-tests/runtime
runuser -u deck -- env QT_QPA_PLATFORM=offscreen \
    HOME=/work/deck-native-tests/home XDG_RUNTIME_DIR=/work/deck-native-tests/runtime \
    XDG_CONFIG_HOME=/work/deck-native-tests/config XDG_CACHE_HOME=/work/deck-native-tests/cache \
    bash -c 'cd /work/mixxx-build && ./deckos-ui-test --gtest_output=xml:/work/deck-native-tests/results.xml' \
    2>&1 | tee "$output/tests.log"
