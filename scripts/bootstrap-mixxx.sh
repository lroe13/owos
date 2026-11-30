#!/usr/bin/env bash
# Fetch upstream source without changing an existing checkout.
set -euo pipefail
project_root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
source "$project_root/upstream/mixxx.env"
if [[ $# -gt 1 ]]; then
    echo "Usage: $0 [checkout-directory]" >&2
    exit 2
fi
checkout=${1:-"$project_root/.cache/mixxx"}
fail() { echo "Error: $*" >&2; exit 1; }
if [[ -L "$checkout" ]]; then
    fail "Refusing symlink checkout: $checkout"
fi
if [[ -e "$checkout" ]]; then
    [[ -d "$checkout/.git" ]] || fail "Existing path is not a standalone Git checkout: $checkout"
else
    mkdir -p "$(dirname "$checkout")"
    git clone --depth 1 --branch "$MIXXX_TAG" -- "$MIXXX_REPOSITORY" "$checkout"
fi
[[ $(git -C "$checkout" remote get-url origin) == "$MIXXX_REPOSITORY" ]] || fail "Checkout origin differs from pinned repository"
[[ $(git -C "$checkout" rev-parse HEAD) == "$MIXXX_COMMIT" ]] || fail "Checkout HEAD differs from pinned commit; use a new directory"
[[ -z $(git -C "$checkout" status --porcelain --untracked-files=all) ]] || fail "Checkout contains local changes; leaving them untouched"
printf 'Verified Mixxx %s at %s\n' "$MIXXX_TAG" "$MIXXX_COMMIT"
