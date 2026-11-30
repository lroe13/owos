# ADR 0002: Deliver a Pi-format bootable proof image with an emulator adapter

> Publication context: this text is retained from the private development record. Referenced source commits may belong to the original development history, which is not included here. Images, recordings, local logs, test profiles and binary artifacts are not supplied in this source preview. Reported observations remain scoped to the stated revision/environment and are not new public or physical-hardware verification.

Date: 2026-11-30. Status: accepted engineering implementation; final artifact verification is recorded separately.

## Trigger and scope

The owner explicitly clarified that the outcome of this work is a v0.0.1 bootable image demonstrated in an emulator and suitable for flashing to a Raspberry Pi. A macOS launcher alone does not satisfy that request. This brings development image packaging forward, without claiming completion of hardware gates or the later standalone UI milestone.

## Decision

Start with the official Raspberry Pi OS Bookworm ARM64 Lite image dated 2025-05-13, verified against its published SHA256. Preserve its partition table, Pi firmware and physical board device trees. Expand the image file to 8 GiB; never access a physical host disk during the build.

Compile the pinned unmodified Mixxx 2.5.6 source against Bookworm libraries inside the image root filesystem. Use a disposable Debian ARM64 QEMU `virt` builder with Apple Hypervisor Framework acceleration on the current Apple Silicon host. Its temporary SSH key, cloud-init seed and forwarded localhost port belong only to the builder; they are not installed in the delivered Pi image.

Install Xorg, LightDM and an Openbox session that starts real Mixxx with the two synthetic fixtures. The local `deck` account is password-locked, automatically logged into the appliance session, and has no sudo membership. SSH remains disabled. The proof retains upstream preferences for physical audio routing. This is a diagnostic stock-engine UI, not delivery of the approved custom screen designs.

Boot the same raw Pi image under QEMU `raspi4b` using extracted matching kernel/initramfs files and a separate emulator device tree. QEMU bypasses Pi firmware configuration, so any required USB or Bluetooth device-tree adjustments belong only in that companion tree, never the image's physical board files. Every emulator session uses a new qcow2 write overlay. The published raw/compressed base artifact must not be modified during testing.

## Alternatives and consequences

- An ordinary ARM64 virtual-machine image boots faster but does not directly satisfy SD-card firmware/partition expectations. It is used as a builder, not mislabeled as a Pi image.
- Ubuntu or Debian Sid Mixxx binary packages introduce incompatible dependency versions. Build upstream source against the target distribution instead.
- QEMU `raspi4b` models the CPU, storage, framebuffer and some USB behavior. It does not establish real Pi GPU performance, controller support, latency or thermals. Those remain explicit hardware gates.

Base image, helper image and upstream source are checksum/commit pinned. Apt dependencies still resolve from distribution repositories; installed versions and source provenance are retained, but bit-for-bit rebuilds are not yet guaranteed. The deliverable is a development PoC image, not a certified live-performance release.

## Evidence and operation

See [image research](../image-research.md), [image build and flashing](../image-build.md), [emulator procedure](../emulator.md), and [hardware validation](../hardware-validation.md). The original 800×480 references remain unchanged; any stock-skin minimum-size limitation must be reported rather than treated as approved design acceptance.
