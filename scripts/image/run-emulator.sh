#!/usr/bin/env bash
# Boot a completed Pi image through a private writable overlay; never write its base.
set -euo pipefail
usage() {
    echo "Usage: $0 IMAGE.img --boot-dir DIR [--headless] [--serial-socket] [--record-audio] [--vnc-display N]" >&2
    echo 'Boot directory must contain kernel8.img, initramfs8 and bcm2711-rpi-4-b-emulator.dtb.' >&2
}
[[ $# -ge 3 ]] || { usage; exit 2; }
image=$1
shift
boot_dir=
headless=false
serial_socket=false
record_audio=false
vnc_display=
while [[ $# -gt 0 ]]; do
    case "$1" in
        --boot-dir)
            [[ $# -ge 2 ]] || { usage; exit 2; }
            boot_dir=$2
            shift 2
            ;;
        --headless) headless=true; shift ;;
        --serial-socket) serial_socket=true; shift ;;
        --record-audio) record_audio=true; shift ;;
        --vnc-display)
            [[ $# -ge 2 && "$2" =~ ^[0-9]+$ && ${#2} -le 5 ]] || { usage; exit 2; }
            vnc_display=$((10#$2))
            [[ $vnc_display -le 59635 ]] || { echo 'VNC display must be 0–59635.' >&2; exit 2; }
            shift 2
            ;;
        *) usage; exit 2 ;;
    esac
done
[[ -n "$boot_dir" && -f "$image" && ! -b "$image" ]] || {
    echo 'Provide a completed regular image file and boot directory, never a device.' >&2
    exit 1
}
for command in qemu-system-aarch64 qemu-img python3; do
    command -v "$command" >/dev/null || { echo "Missing command: $command" >&2; exit 1; }
done
image=$(python3 -c 'import os,sys; print(os.path.realpath(sys.argv[1]))' "$image")
boot_dir=$(python3 -c 'import os,sys; print(os.path.realpath(sys.argv[1]))' "$boot_dir")
[[ "$image" != *,* && "$boot_dir" != *,* ]] || {
    echo 'QEMU image and boot paths must not contain commas.' >&2; exit 1;
}
for file in kernel8.img initramfs8 bcm2711-rpi-4-b-emulator.dtb; do
    [[ -f "$boot_dir/$file" ]] || { echo "Missing boot resource: $file" >&2; exit 1; }
done
# Refuse compressed images and require a power-of-two virtual SD card size.
qemu-img info --output=json "$image" | python3 -c '
import json, sys
info = json.load(sys.stdin)
size = info["virtual-size"]
if info["format"] != "raw" or size < 1024**3 or size & (size - 1):
    sys.exit("Use an extracted raw image with a power-of-two SD size (for example 8 GiB).")
'
project_root=$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)
mkdir -p "$project_root/.cache/emulator"
run_dir=$(mktemp -d "$project_root/.cache/emulator/run.XXXXXX")
# macOS Unix sockets have short path limits; use /tmp only for control sockets.
socket_dir=$(mktemp -d "/tmp/deck-qemu.XXXXXX")
qemu-img create -q -f qcow2 -F raw -b "$image" "$run_dir/session.qcow2"
printf '%s\n' "$socket_dir" > "$run_dir/socket-directory.txt"
printf '%s\n' "$image" > "$run_dir/base-image.txt"
args=(
    -machine raspi4b -accel tcg -m 2G -smp 4
    -kernel "$boot_dir/kernel8.img"
    -dtb "$boot_dir/bcm2711-rpi-4-b-emulator.dtb"
    -initrd "$boot_dir/initramfs8"
    -append 'earlycon=pl011,mmio32,0xfe201000 console=ttyAMA1,115200 root=/dev/mmcblk1p2 rootfstype=ext4 rootwait rw dwc_otg.fiq_fsm_enable=0 deckos.emulator=1'
    -drive "file=$run_dir/session.qcow2,if=sd,format=qcow2"
    -netdev user,id=net0 -device usb-net,netdev=net0
    -device usb-kbd -device usb-tablet
    -monitor "unix:$socket_dir/monitor.sock,server=on,wait=off"
    -qmp "unix:$socket_dir/qmp.sock,server=on,wait=off"
    -pidfile "$run_dir/qemu.pid"
)
if $record_audio; then
    args+=(-audiodev "wav,id=audio,path=$run_dir/audio.wav,out.frequency=48000,out.channels=2,out.format=s16"
        -device usb-audio,id=deck-audio,audiodev=audio)
fi
if $serial_socket; then
    args+=(-chardev "socket,id=console,path=$socket_dir/serial.sock,server=on,wait=off,logfile=$run_dir/console.log" -serial chardev:console)
elif $headless; then
    args+=(-serial "file:$run_dir/console.log")
else
    args+=(-chardev "stdio,id=console,logfile=$run_dir/console.log" -serial chardev:console)
fi
if [[ -n "$vnc_display" ]]; then
    args+=(-vnc "127.0.0.1:$vnc_display")
fi
if $headless; then
    args+=(-display none -daemonize)
elif [[ $(uname -s) == Darwin ]]; then
    args+=(-display cocoa)
fi
printf 'Run evidence and writable overlay: %s\nControl sockets: %s\n' "$run_dir" "$socket_dir"
if [[ -n "$vnc_display" ]]; then
    printf 'Local VNC viewer: vnc://127.0.0.1:%s (no remote listener)\n' "$((5900 + vnc_display))"
fi
printf 'Base image stays read-only. Stop QEMU before removing the session overlay.\n'
qemu-system-aarch64 "${args[@]}"
if $headless; then
    printf 'Headless QEMU PID: %s\n' "$(cat "$run_dir/qemu.pid")"
fi
