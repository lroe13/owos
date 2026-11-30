#!/usr/bin/env bash
# Prepare a separate QEMU DTB without changing the flashable Pi boot files.
set -euo pipefail
[[ $# -eq 2 ]] || { echo "Usage: $0 IMAGE_BOOT_FIRMWARE_DIR NEW_OUTPUT_DIR" >&2; exit 2; }
[[ $(uname -s) == Linux ]] || { echo 'Run this inside the Linux image builder.' >&2; exit 1; }
for tool in fdtput fdtget; do
    command -v "$tool" >/dev/null || { echo 'Install device-tree-compiler in the helper VM first.' >&2; exit 1; }
done
source_dir=$(realpath "$1")
output=$2
[[ -d "$source_dir" && ! -e "$output" ]] || {
    echo 'Provide an existing image boot directory and a new output directory.' >&2; exit 1;
}
for file in kernel8.img initramfs8 bcm2711-rpi-4-b.dtb; do
    [[ -f "$source_dir/$file" ]] || { echo "Missing boot resource: $file" >&2; exit 1; }
done
mkdir -p "$output"
for file in kernel8.img initramfs8 bcm2711-rpi-4-b.dtb; do
    cp "$source_dir/$file" "$output/$file"
done
emulator_dtb="$output/bcm2711-rpi-4-b-emulator.dtb"
cp "$output/bcm2711-rpi-4-b.dtb" "$emulator_dtb"
# Direct QEMU kernel loading does not apply config.txt firmware overlays.
# Enable the modeled USB2 controller and release UART RX from the Bluetooth serdev.
fdtput -t s "$emulator_dtb" /soc/usb@7e980000 status okay
fdtput -t s "$emulator_dtb" /soc/serial@7e201000/bluetooth status disabled
[[ $(fdtget "$emulator_dtb" /soc/usb@7e980000 status) == okay ]]
[[ $(fdtget "$emulator_dtb" /soc/serial@7e201000/bluetooth status) == disabled ]]
cmp "$source_dir/bcm2711-rpi-4-b.dtb" "$output/bcm2711-rpi-4-b.dtb"
printf 'Prepared kernel, initramfs, original DTB and emulator-only DTB in %s\n' "$output"
