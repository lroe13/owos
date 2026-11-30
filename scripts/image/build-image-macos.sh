#!/usr/bin/env bash
# Build a Pi SD image inside a disposable native ARM64 Linux VM. Never opens host block devices.
set -euo pipefail
if [[ ${1:-} == --help ]]; then
    echo 'Usage: scripts/image/build-image-macos.sh [NEW_OUTPUT_DIRECTORY]'
    echo 'Requires Apple Silicon macOS, QEMU, Python3.11+, curl, xz, SSH, and ~20GiB free.'
    echo 'Builds Mixxx from pinned source; system packages are resolved from Pi OS repositories.'
    exit 0
fi
[[ $# -le 1 && $(uname -s) == Darwin && $(uname -m) == arm64 ]] || {
    echo 'This builder requires Apple Silicon macOS.' >&2; exit 2;
}
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
cd "$root"
for tool in qemu-system-aarch64 qemu-img python3 curl xz ssh scp hdiutil ssh-keygen git gzip; do
    command -v "$tool" >/dev/null || { echo "Missing prerequisite: $tool" >&2; exit 1; }
done
[[ -z $(git status --porcelain --untracked-files=normal) ]] || {
    echo 'Commit source changes before building a release image with an exact source archive.' >&2; exit 1;
}
output=${1:-"$root/build/release-v0.0.1"}
[[ ! -e "$output" ]] || { echo "Refusing existing output: $output" >&2; exit 1; }
mkdir -p "$output" "$root/.cache/images"
output=$(cd "$output" && pwd)
git rev-parse HEAD > "$output/SOURCE-COMMIT"
git archive --format=tar HEAD | gzip > "$output/deck-os-source.tar.gz"
work=$(mktemp -d "$root/.cache/image-builder.XXXXXX")
port=${DECK_BUILDER_PORT:-22223}
[[ "$port" =~ ^[0-9]+$ ]] || exit 2
firmware=${QEMU_EFI_FIRMWARE:-/opt/homebrew/share/qemu/edk2-aarch64-code.fd}
[[ -f "$firmware" ]] || { echo 'Set QEMU_EFI_FIRMWARE to edk2-aarch64-code.fd' >&2; exit 1; }
printf 'Builder state: %s\nOutput: %s\n' "$work" "$output"
printf '%s\n' "$work" > "$output/builder-state-path.txt"
# Checksum failures stop before any image is booted. Downloads are cached, never trusted by name alone.
fetch() {
    local url=$1 file=$2 algorithm=$3 digest=$4
    if [[ ! -f "$file" ]]; then
        curl -fL --retry 2 -o "$file.partial" "$url"
        mv "$file.partial" "$file"
    fi
    python3 - "$file" "$algorithm" "$digest" <<'PY'
import hashlib, sys
with open(sys.argv[1], 'rb') as stream:
    value = hashlib.file_digest(stream, sys.argv[2]).hexdigest()
if value != sys.argv[3]:
    raise SystemExit('Checksum mismatch: ' + sys.argv[1])
print('Verified ' + sys.argv[1])
PY
}
base="$root/.cache/images/2025-05-13-raspios-bookworm-arm64-lite.img.xz"
helper="$root/.cache/images/debian-13-genericcloud-arm64-20261123.qcow2"
fetch https://downloads.raspberrypi.com/raspios_lite_arm64/images/raspios_lite_arm64-2025-05-13/2025-05-13-raspios-bookworm-arm64-lite.img.xz "$base" sha256 62d025b9bc7ca0e1facfec74ae56ac13978b6745c58177f081d39fbb8041ed45
fetch https://cloud.debian.org/images/cloud/trixie/20261123-2671/debian-13-genericcloud-arm64.qcow2 "$helper" sha512 3942cc527cb142f1cd8f5382b6411e9fe5e8f06b8f33cc2800faef9dff658fbdec4f0ac395a4eae02e8e1706f9dd71224ebbee8d5c5f763773d39e75a1321d81
image="$output/deck-os-v0.0.1-arm64.img"
xz -dc "$base" > "$image"
python3 - "$image" <<'PY'
import sys
with open(sys.argv[1], 'r+b') as stream:
    stream.truncate(8 * 1024**3)
PY
qemu-img create -f qcow2 -F qcow2 -b "$helper" "$work/helper.qcow2" 16G
ssh-keygen -q -t ed25519 -N '' -f "$work/key"
mkdir "$work/seed"
python3 - "$work" <<'PY'
from pathlib import Path
import sys
p = Path(sys.argv[1])
key = (p/'key.pub').read_text().strip()
(p/'seed/user-data').write_text('#cloud-config\nusers:\n  - name: builder\n    sudo: ALL=(ALL) NOPASSWD:ALL\n    shell: /bin/bash\n    lock_passwd: true\n    ssh_authorized_keys:\n      - '+key+'\nssh_pwauth: false\ndisable_root: true\n')
(p/'seed/meta-data').write_text('instance-id: deck-os-builder\nlocal-hostname: deck-builder\n')
PY
hdiutil makehybrid -o "$work/seed.iso" -hfs -joliet -iso -default-volume-name cidata "$work/seed"
qemu-system-aarch64 -machine virt,accel=hvf -cpu host -smp 4 -m 6144 -bios "$firmware" \
    -drive "if=none,id=os,file=$work/helper.qcow2,format=qcow2" -device virtio-blk-pci,drive=os \
    -drive "if=none,id=target,file=$image,format=raw" -device virtio-blk-pci,drive=target,serial=deck-os-image \
    -drive "if=none,id=seed,file=$work/seed.iso,format=raw,readonly=on" -device virtio-blk-pci,drive=seed \
    -netdev "user,id=net,hostfwd=tcp:127.0.0.1:$port-:22" -device virtio-net-pci,netdev=net \
    -display none -serial "file:$work/console.log" -pidfile "$work/qemu.pid" -daemonize
ssh_args=(-i "$work/key" -o IdentitiesOnly=yes -o StrictHostKeyChecking=accept-new -o "UserKnownHostsFile=$work/known_hosts" -o ConnectTimeout=5)
guest() { ssh "${ssh_args[@]}" -p "$port" builder@127.0.0.1 "$@"; }
ready=0
for attempt in $(seq 1 36); do
    if guest true 2>/dev/null; then ready=1; break; fi
    sleep 5
done
[[ $ready == 1 ]] || { echo "Builder SSH unavailable; inspect $work/console.log. VM left for inspection." >&2; exit 1; }
COPYFILE_DISABLE=1 tar --no-xattrs -czf "$work/repo.tar.gz" --exclude=.DS_Store --exclude=__pycache__ README.md AGENTS.md wiki scripts image appliance profiles upstream tests ui integration
scp "${ssh_args[@]}" -P "$port" "$work/repo.tar.gz" builder@127.0.0.1:/tmp/deck-repo.tar.gz
guest 'bash -s' <<'REMOTE'
set -euo pipefail
[[ $(readlink -f /dev/disk/by-id/virtio-deck-os-image) == /dev/vdb ]] || {
    echo 'Target disk identity mismatch; refusing partition changes' >&2; exit 1;
}
sudo growpart /dev/vdb 2
check_status=0
sudo e2fsck -f -p /dev/vdb2 || check_status=$?
[[ $check_status -le 1 ]] || exit "$check_status"
sudo resize2fs /dev/vdb2
sudo mkdir -p /mnt/deck /work/deck-os
sudo mount /dev/vdb2 /mnt/deck
sudo mount /dev/vdb1 /mnt/deck/boot/firmware
sudo tar -xzf /tmp/deck-repo.tar.gz -C /work/deck-os
REMOTE
# A failed build deliberately leaves the VM and image for diagnosis; no hidden retries or deletion.
guest 'sudo env BUILD_JOBS=2 bash /work/deck-os/scripts/image/provision-rootfs.sh /mnt/deck /work' 2>&1 | tee "$output/build.log"
guest 'sudo bash /work/deck-os/scripts/image/install-appliance.sh /mnt/deck /work/deck-os' 2>&1 | tee "$output/appliance.log"
scp "${ssh_args[@]}" -P "$port" "$output/deck-os-source.tar.gz" "$output/SOURCE-COMMIT" builder@127.0.0.1:/tmp/
guest 'sudo install -m 644 /tmp/deck-os-source.tar.gz /tmp/SOURCE-COMMIT /mnt/deck/usr/share/doc/deck-os/'
guest 'sudo apt-get update && sudo apt-get install -y --no-install-recommends device-tree-compiler && sudo bash /work/deck-os/scripts/image/prepare-emulator-boot.sh /mnt/deck/boot/firmware /tmp/deck-emulator-boot'
mkdir "$output/emulator-boot"
for name in kernel8.img initramfs8 bcm2711-rpi-4-b.dtb bcm2711-rpi-4-b-emulator.dtb; do
    scp "${ssh_args[@]}" -P "$port" "builder@127.0.0.1:/tmp/deck-emulator-boot/$name" "$output/emulator-boot/"
done
builder_pid=$(cat "$work/qemu.pid")
guest 'sudo sync && sudo umount /mnt/deck/boot/firmware && sudo umount /mnt/deck && sudo poweroff' || true
for attempt in $(seq 1 30); do
    if ! kill -0 "$builder_pid" 2>/dev/null; then break; fi
    sleep 2
done
if kill -0 "$builder_pid" 2>/dev/null; then
    echo 'Builder still running; do not package a disk that may be open.' >&2; exit 1
fi
xz -T2 -3 -k "$image"
(cd "$output" && shasum -a 256 deck-os-v0.0.1-arm64.img deck-os-v0.0.1-arm64.img.xz emulator-boot/* deck-os-source.tar.gz SOURCE-COMMIT > SHA256SUMS)
printf 'Image built: %s.xz\nEmulator and physical hardware validation remain separate.\n' "$image"
