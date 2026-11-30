#!/usr/bin/env bash
# Reuse an existing ARM64 build cache through disposable overlays only.
set -euo pipefail
if [[ ${1:-} == --help || $# -ne 2 ]]; then
    echo 'Usage: start-native-builder.sh ACCEPTED_IMAGE.img EXISTING_BUILDER_STATE'
    echo 'Apple Silicon only. Creates new overlays; never modifies either backing disk.'
    echo 'Builder state must contain work.qcow2, seed.iso, id_ed25519 and known_hosts.'
    [[ ${1:-} == --help ]] && exit 0
    exit 2
fi
[[ $(uname -s) == Darwin && $(uname -m) == arm64 ]] || { echo 'Requires Apple Silicon macOS' >&2; exit 2; }
for tool in qemu-system-aarch64 qemu-img python3 ssh; do
    command -v "$tool" >/dev/null || { echo "Missing: $tool" >&2; exit 1; }
done
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
image=$(python3 -c 'from pathlib import Path; import sys; p=Path(sys.argv[1]); assert p.is_file() and not p.is_symlink(); print(p.resolve())' "$1")
state=$(cd "$2" && pwd)
for file in work.qcow2 seed.iso id_ed25519 known_hosts; do
    [[ -f "$state/$file" && ! -L "$state/$file" ]] || { echo "Missing or symlinked builder file: $file" >&2; exit 1; }
done
firmware=${QEMU_EFI_FIRMWARE:-/opt/homebrew/share/qemu/edk2-aarch64-code.fd}
[[ -f "$firmware" ]] || { echo 'Missing QEMU EFI firmware' >&2; exit 1; }
port=${DECK_BUILDER_PORT:-22222}
python3 - "$port" "$image" "$state" <<'PY'
import socket, sys
port = int(sys.argv[1])
if not 1024 <= port <= 65535 or any(',' in p for p in sys.argv[2:]):
    raise SystemExit('Require an unprivileged port and comma-free QEMU paths')
with socket.socket() as sock:
    sock.bind(('127.0.0.1', port))
PY
qemu-img info --output=json "$image" | python3 -c 'import json,sys; assert json.load(sys.stdin)["format"] == "raw"'
qemu-img info --output=json "$state/work.qcow2" | python3 -c 'import json,sys; assert json.load(sys.stdin)["format"] == "qcow2"'
mkdir -p "$root/.cache"
work=$(mktemp -d "$root/.cache/native-builder.XXXXXX")
printf '%s\n' "$image" > "$work/base-image.txt"
printf '%s\n' "$state" > "$work/base-builder-state.txt"
printf '%s\n' "$port" > "$work/ssh-port.txt"
# qcow2 backing layers are opened read-only; never commit these overlays to their bases.
qemu-img create -q -f qcow2 -F raw -b "$image" "$work/target.qcow2"
qemu-img create -q -f qcow2 -F qcow2 -b "$state/work.qcow2" "$work/helper.qcow2"
qemu-system-aarch64 -machine virt,accel=hvf -cpu host -smp 4 -m 6144 -bios "$firmware" \
    -drive "if=none,id=os,file=$work/helper.qcow2,format=qcow2" -device virtio-blk-pci,drive=os \
    -drive "if=none,id=target,file=$work/target.qcow2,format=qcow2" -device virtio-blk-pci,drive=target,serial=deck-os-image \
    -drive "if=none,id=seed,file=$state/seed.iso,format=raw,readonly=on" -device virtio-blk-pci,drive=seed \
    -netdev "user,id=net,hostfwd=tcp:127.0.0.1:$port-:22" -device virtio-net-pci,netdev=net \
    -display none -serial "file:$work/console.log" -pidfile "$work/qemu.pid" -daemonize
printf 'Native builder overlay state: %s\n' "$work"
printf 'SSH: ssh -p %s -i %q -o UserKnownHostsFile=%q builder@127.0.0.1\n' "$port" "$state/id_ed25519" "$state/known_hosts"
printf 'Keep state for inspection. Shut down with sudo poweroff inside the helper.\n'
