# Bootable image and emulator research

Date: 2026-11-30. This follow-up responds to the request for an actual flashable Pi image and an emulator run. It records investigated inputs, not completed image validation. See the progress log for build/run outcomes.

## Base image pin

The selected base is **Raspberry Pi OS Lite 64-bit Bookworm, 2025-05-13**. It is an older reproducible input, not the latest OS release. Official compressed image:

- [2025-05-13-raspios-bookworm-arm64-lite.img.xz](https://downloads.raspberrypi.com/raspios_lite_arm64/images/raspios_lite_arm64-2025-05-13/2025-05-13-raspios-bookworm-arm64-lite.img.xz)
- [Official SHA256](https://downloads.raspberrypi.com/raspios_lite_arm64/images/raspios_lite_arm64-2025-05-13/2025-05-13-raspios-bookworm-arm64-lite.img.xz.sha256): `62d025b9bc7ca0e1facfec74ae56ac13978b6745c58177f081d39fbb8041ed45`
- [Package manifest](https://downloads.raspberrypi.com/raspios_lite_arm64/images/raspios_lite_arm64-2025-05-13/2025-05-13-raspios-bookworm-arm64-lite.info): pi-gen commit `5dabc7dc940059dfbc46af5d97b60a1e812523dd`, stage2; kernel packages `linux-image-6.12.25+rpt-rpi-v8` and `linux-image-6.12.25+rpt-rpi-2712`, version `1:6.12.25-1+rpt1`; `raspi-firmware` `1:1.20250430-1`.

The upstream directory reports approximately 423 MiB compressed. Inspect the extracted image's actual partition table and boot files; do not assume offsets or root device numbering. The Pi 4 uses the v8 kernel, not the Pi 5's 2712 kernel. A final image needs its own checksum, provenance, package manifest and capacity requirement after customization. Source code pinning alone does not freeze apt repositories.

For comparison, the official current directory contains [2026-11-30 Trixie Lite ARM64](https://downloads.raspberrypi.com/raspios_lite_arm64/images/raspios_lite_arm64-2026-11-30/2026-11-30-raspios-trixie-arm64-lite.img.xz), SHA256 `a1237f5d966949f753d3aa645f3470beeabe7a392e647e6479b50aae33ed809d`. This was not selected for the initial compatibility experiment.

## QEMU 11.1.3 capabilities and limits

The installed executable reports QEMU **11.1.3**, with `raspi4b` and `virt` machines. Use documentation for this tag: [raspi.rst at v11.1.3](https://github.com/qemu/qemu/blob/v11.1.3/docs/system/arm/raspi.rst). The moving master documentation lists additional devices absent from this release.

Verified in versioned source and local machine introspection:

- `raspi4b` models Cortex-A72, four cores and 2 GiB RAM. The board has an emulated framebuffer, SD host and DWC2 USB2 bus.
- PCIe root and GENET Ethernet are missing in this release. [DTB modification code](https://github.com/qemu/qemu/blob/v11.1.3/hw/arm/raspi4b.c#L61) removes PCIe, GENET, RNG200 and thermal nodes.
- Local `info qtree` reports `bcm2835-v3d` as an unimplemented device. A framebuffer is not the real Pi graphics accelerator. Software-rendered UI success cannot prove waveform performance.
- Local construction with `-netdev user,id=net0 -device usb-net,netdev=net0 -device usb-kbd -device usb-mouse` succeeds while the CPU is paused. This proves device creation only, not Linux driver enumeration, working network or input. Guest USB configuration may need a QEMU-specific DTB. Do not modify the physical-Pi DTB to make an emulator work.

The tagged [functional test](https://github.com/qemu/qemu/blob/v11.1.3/tests/functional/aarch64/test_raspi4.py) loads `kernel8.img` and `bcm2711-rpi-4-b.dtb` directly from an older Raspberry Pi kernel package. It uses `earlycon=pl011,mmio32,0xfe201000 console=ttyAMA0,115200 dwc_otg.fiq_fsm_enable=0`. Its disk-root test only waits for a root device; another test boots an initrd. Therefore that test does not certify a current complete Raspberry Pi OS SD image. The selected 6.12.25 kernel must be tested independently. Pass a matching initramfs when required by that kernel's storage drivers; derive `root=` from actual image/boot observations.

A `virt` machine with HVF acceleration is a useful ARM64 Linux build helper on this macOS ARM64 host. It can mount an image as a secondary data disk and build within its Bookworm root filesystem. This is distinct from `raspi4b` emulation. Preserve Pi firmware, partition layout, kernel/modules and boot configuration when modifying the image; install packages into the image's matching userspace rather than copying helper-VM executables with unrelated ABI dependencies.

## Mixxx binary availability

The official Mixxx PPA publishes ARM64 `2.5.6-1~jammy` and `2.5.6-1~noble` packages. The inspected [Jammy package index](https://ppa.launchpadcontent.net/mixxx/mixxx/ubuntu/dists/jammy/main/binary-arm64/Packages.gz) requires FFmpeg 4.4-era libraries (`libavcodec58`, `libavformat58`, `libavutil56`), `libflac8`, and `libprotobuf-lite23`. The [Noble index](https://ppa.launchpadcontent.net/mixxx/mixxx/ubuntu/dists/noble/main/binary-arm64/Packages.gz) requires glibc ≥2.39, t64 packages and FFmpeg 6 libraries. These are Ubuntu distributions, not drop-in Bookworm packages. Do not add either PPA to Raspberry Pi OS or force-install with ignored dependencies.

[Debian's package inventory](https://packages.debian.org/search?keywords=mixxx&searchon=names&suite=all&section=all) has Bookworm 2.3.3 and Trixie 2.5.0; neither equals the project's pin. Sid's 2.5.6 ARM64 package requires newer glibc/Qt ABI packages. Installing it would pull a distribution transition rather than supply a safe isolated executable.

**Recommendation:** build pinned upstream Mixxx 2.5.6 natively inside the Bookworm image userspace using a hardware-accelerated ARM64 helper VM/chroot. Retain matching runtime packages and install only the resulting application/resources into the final image. Measure disk use during build; the host initially has roughly 28 GiB free. Avoid keeping multiple full image copies and full compiler caches concurrently. No prebuilt package compatibility was tested by this research.

## Acceptance split

1. **Image artifact:** real partitioned image with Pi boot files, offline application/runtime, startup configuration, checksum and reproducible recipe.
2. **Emulator:** boot logs and actual rendered application screenshot from the produced filesystem; identify machine, kernel and any emulator-only overrides. Never call a host screenshot an emulator result.
3. **Physical hardware:** remains untested until flashed by the owner and validated with [the hardware procedure](hardware-validation.md). Emulator sound, USB input and software rendering do not establish DDJ-400, touch, latency or GPU performance.
