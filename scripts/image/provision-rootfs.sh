#!/usr/bin/env bash
# Run only inside the disposable ARM64 Linux builder VM, against its mounted Pi image.
set -euo pipefail
[[ $# -eq 2 ]] || { echo "Usage: $0 MOUNTED_IMAGE_ROOT EXTERNAL_BUILD_DIRECTORY" >&2; exit 2; }
[[ $(uname -s) == Linux && $(uname -m) == aarch64 && $EUID -eq 0 ]] || {
    echo 'Run as root inside the ARM64 Linux builder VM, never on the host.' >&2; exit 1;
}
target=$(realpath "$1")
mkdir -p "$2"
work=$(realpath "$2")
[[ "$target" != / && -f "$target/etc/os-release" ]] || { echo 'Invalid target root' >&2; exit 1; }
findmnt --mountpoint "$target" >/dev/null || { echo 'Target must be an explicitly mounted image filesystem' >&2; exit 1; }
[[ "$work" != "$target" && "$work" != "$target/"* ]] || { echo 'Build directory must be outside target image' >&2; exit 1; }
project_root=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
mounts=()
backup=$(mktemp -d "$work/deck-provision-backup.XXXXXX")
if [[ -e "$target/etc/resolv.conf" || -L "$target/etc/resolv.conf" ]]; then
    cp -a "$target/etc/resolv.conf" "$backup/resolv.conf"
fi
cleanup() {
    local index
    for (( index=${#mounts[@]}-1; index>=0; index-- )); do
        umount "${mounts[index]}" || echo "Inspect remaining mount: ${mounts[index]}" >&2
    done
    rm -f "$target/etc/resolv.conf"
    if [[ -e "$backup/resolv.conf" || -L "$backup/resolv.conf" ]]; then
        cp -a "$backup/resolv.conf" "$target/etc/resolv.conf"
    fi
}
trap cleanup EXIT
# Replace only the image's resolver path, preserving even an absolute symlink for restoration.
rm -f "$target/etc/resolv.conf"
cp -L /etc/resolv.conf "$target/etc/resolv.conf"
for entry in dev proc sys; do
    mkdir -p "$target/$entry"
    mount --bind "/$entry" "$target/$entry"
    mounts+=("$target/$entry")
done
mkdir -p "$target/work"
mount --bind "$work" "$target/work"
mounts+=("$target/work")
cp "$project_root/image/provision-target.sh" "$work/provision-target.sh"
chroot "$target" /usr/bin/env DECK_OS_IMAGE_PROVISION=1 BUILD_JOBS="${BUILD_JOBS:-2}" \
    /bin/bash /work/provision-target.sh
