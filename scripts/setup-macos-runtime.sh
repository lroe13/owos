#!/usr/bin/env bash
# Stage the official binary for local proof execution, without system installation.
set -euo pipefail
project_root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
version=2.5.6
expected_sha256=f724cd8b0048a60963f11694acbffb2438a89c1cf732117559ac3031f8486e27
download_dir="$project_root/.cache/downloads"
image_path="$download_dir/mixxx-$version-macosarm.dmg"
runtime_dir="$project_root/.cache/runtime/mixxx-$version-arm64"
fail() { echo "Error: $*" >&2; exit 1; }
[[ $# -eq 0 ]] || fail "Usage: $0 (no arguments)"
[[ $(uname -s) == Darwin && $(uname -m) == arm64 ]] || fail 'This runtime requires native macOS ARM64'
[[ ! -e "$runtime_dir" && ! -L "$runtime_dir" ]] || fail "Runtime already exists; refusing overwrite: $runtime_dir"
for tool in curl shasum hdiutil codesign ditto python3; do
    command -v "$tool" >/dev/null || fail "Required tool unavailable: $tool"
done
mkdir -p "$download_dir" "$(dirname "$runtime_dir")"
if [[ ! -e "$image_path" ]]; then
    downloaded=$(mktemp "$download_dir/mixxx-download.XXXXXX")
    curl --fail --location --proto '=https' --tlsv1.2 \
        --output "$downloaded" \
        "https://downloads.mixxx.org/releases/$version/mixxx-$version-macosarm.dmg"
    actual_sha256=$(shasum -a 256 "$downloaded" | awk '{print $1}')
    [[ "$actual_sha256" == "$expected_sha256" ]] || fail "Checksum mismatch; download retained at $downloaded"
    # Link fails rather than overwriting an image created by another invocation.
    ln "$downloaded" "$image_path"
    rm "$downloaded"
fi
actual_sha256=$(shasum -a 256 "$image_path" | awk '{print $1}')
[[ "$actual_sha256" == "$expected_sha256" ]] || fail 'Cached disk image does not match the pinned checksum'

# Reuse only a read-only mount of this exact verified image. Never detach it.
mounted_path=$(hdiutil info -plist | python3 -c '
import pathlib, plistlib, sys
wanted = pathlib.Path(sys.argv[1]).resolve()
for image in plistlib.loads(sys.stdin.buffer.read()).get("images", []):
    if pathlib.Path(image.get("image-path", "")).resolve() != wanted or image.get("writeable", True):
        continue
    for entity in image.get("system-entities", []):
        mount = entity.get("mount-point")
        if mount and (pathlib.Path(mount) / "Mixxx.app").is_dir():
            print(mount)
            sys.exit(0)
' "$image_path")
owned_mount=''
cleanup() {
    if [[ -n "$owned_mount" ]]; then
        if hdiutil detach "$owned_mount"; then
            rmdir "$owned_mount"
        else
            echo "Could not detach temporary mount; inspect $owned_mount" >&2
        fi
    fi
}
trap cleanup EXIT
if [[ -z "$mounted_path" ]]; then
    owned_mount=$(mktemp -d "${TMPDIR:-/tmp}/deck-os-mixxx-mount.XXXXXX")
    echo 'Mounting verified image read-only. Review any upstream license prompt.'
    hdiutil attach -readonly -nobrowse -mountpoint "$owned_mount" "$image_path"
    mounted_path=$owned_mount
fi
codesign --verify --deep --strict "$mounted_path/Mixxx.app"
mkdir "$runtime_dir"
ditto "$mounted_path/Mixxx.app" "$runtime_dir/Mixxx.app"
codesign --verify --deep --strict "$runtime_dir/Mixxx.app"
printf 'Official Mixxx %s macOS ARM64\nDMG SHA256 %s\n' "$version" "$expected_sha256" > "$runtime_dir/PROVENANCE.txt"
printf 'Staged verified runtime: %s/Mixxx.app/Contents/MacOS/mixxx\n' "$runtime_dir"
