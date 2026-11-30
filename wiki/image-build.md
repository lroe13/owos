# Build, run and flash the OwOS proof image

> Source-only publication: no image or binary download is provided here. Artifact paths below describe local development outputs or outputs you must build and verify yourself. Binary redistribution and physical validation remain separate gates.

This image targets a **Raspberry Pi 4 with a 64-bit userspace**. It packages the real Mixxx 2.5.6 engine, a fullscreen local session and two clearly labeled synthetic tracks. It is a milestone 0.0.1 feasibility appliance, not a production release. It includes the reference-shaped performance, browser, sources and utility views through native UI adapters. The 800×480 target remains unchanged. The OwOS skin uses native scale 1 with shared headers, waveforms, overviews and navigation; physical readability and touchscreen usability still require validation.

## Current artifact and validation status

The current local candidate is `0.0.1-dev.20261130.2`, embedded source `17f611650525ac87d75a7b4f2ad7a18c24c8e7d1`. It booted unattended in fresh Pi-QEMU run `zDkwNX`; both synthetic deck signals, touch search and the brighter UI were checked. Raw SHA256: `50f82742dd29a3ef6ce1486a36408d904dc3813b75f78db69bbebf31be29f69e`. See the [artifact-specific acceptance report](validation/2026-11-30-candidate-n2-boot.md).

This candidate masks the vendor EEPROM auto-update service; its masked/inactive state was verified in the running emulator. Earlier local `0.0.1` and dated N1 images retain that updater and are **emulator-only historical artifacts**, not the physical-flash candidate. No EEPROM update or physical Pi test has been performed.
Compressed-package publication and checksum verification are separate delivery steps: use the completed release manifest and matching source/boot resources, not an older compressed intermediate. The paths below identify local deliverables; presence alone does not establish their revision or integrity. These emulator checks do not satisfy physical hardware gates.

| Path from the repository root | Purpose |
|---|---|
| `build/images/deck-os-v0.0.1-dev.20261130.2-arm64.img` | Raw partitioned SD image, 8 GiB virtual capacity |
| `build/release-0.0.1-dev.20261130.2/deck-os.img.xz` | Compressed image for storage and flashing |
| `build/release-0.0.1-dev.20261130.2/SHA256SUMS` | Checksums for the packaged image and matching boot resources |
| `build/release-0.0.1-dev.20261130.2/emulator-boot/kernel8.img` | Matching Pi 4 kernel for emulator direct boot |
| `build/release-0.0.1-dev.20261130.2/emulator-boot/initramfs8` | Matching initial RAM filesystem |
| `build/release-0.0.1-dev.20261130.2/emulator-boot/bcm2711-rpi-4-b.dtb` | Original matching board description |
| `build/release-0.0.1-dev.20261130.2/emulator-boot/bcm2711-rpi-4-b-emulator.dtb` | Separate USB/UART adapter for direct QEMU boot |

Physical Pi boot, DDJ-400 MIDI/audio, headphone isolation, touchscreen behavior, USB import, latency and sustained performance remain hardware-only gates. A successful emulator framebuffer or startup log does not satisfy them. No GRV6 compatibility is implied.

## Rebuild on Apple Silicon macOS

The build host needs Apple Silicon macOS, QEMU (`qemu-system-aarch64` and `qemu-img`), **Python 3.11 or newer**, `curl`, `xz`, OpenSSH tools and `hdiutil`. Python 3.11 is required by the builder's `hashlib.file_digest` checksum check. QEMU **11.1.3** is the version exercised on this host. Allow at least 20 GiB of free disk for the image, helper disk, source/build files and compressed output; more space may be needed depending on package changes. The builder expects Homebrew's EDK2 firmware path by default; set `QEMU_EFI_FIRMWARE` to a valid `edk2-aarch64-code.fd` if QEMU is installed elsewhere.

Commit the intended source changes first: the release builder requires a clean Git checkout so its source archive names the exact code. From the repository root, choose a **new** output directory:

```sh
bash scripts/image/build-image-macos.sh build/rebuild-v0.0.1
```

The builder refuses an existing output directory. It downloads and verifies pinned Pi OS and Debian helper inputs, starts a disposable ARM64 Linux `virt` VM with HVF acceleration, attaches a regular image file as its secondary disk, and builds Mixxx inside the image's matching Bookworm userspace. It preserves Pi board firmware and installs to `/usr/local`. It never opens a host SD card or other host block device. Partition expansion happens only on the explicitly identified image disk inside the helper.

The reusable recipe places the raw image, compressed image, checksums, boot resources and build logs together in the chosen output directory; this differs from the initial local `build/images` and `build/release` split above. `builder-state-path.txt` points at diagnostic helper state. A failed build deliberately preserves its VM and files for investigation. Do not package or boot a target image while the helper still has it mounted. The build helper uses a generated private SSH key and a loopback-only forwarded port; that key and builder account are not installed into the OwOS target image.

The Pi OS base and Mixxx commit are pinned; apt repositories are not snapshotted. This is a repeatable build recipe, **not a bit-for-bit reproducibility claim**. Record the final package manifest and checksums for each build. Network access is required during provisioning; ordinary playback should later be tested with networking disconnected.

## Verify and run in the emulator

After packaging completes, verify the manifest from its directory:

```sh
cd build/release-0.0.1-dev.20261130.2
shasum -a 256 -c SHA256SUMS
cd ../..
```

For a rebuild, substitute its output directory. Every listed file must be present and every checksum must pass. Do not use an incomplete or mismatched release set.

Use the current candidate raw image:

```sh
bash scripts/image/run-emulator.sh build/images/deck-os-v0.0.1-dev.20261130.2-arm64.img \
  --boot-dir build/release-0.0.1-dev.20261130.2/emulator-boot
```

If only the compressed artifact is available, `xz -dk path/to/deck-os.img.xz` creates its raw neighbor and retains the compressed file; the extraction refuses an existing output. Pass that extracted `.img` and its matching `emulator-boot` directory to the launcher. For an automated boot without a visible window:

```sh
bash scripts/image/run-emulator.sh build/images/deck-os-v0.0.1-dev.20261130.2-arm64.img \
  --boot-dir build/release-0.0.1-dev.20261130.2/emulator-boot --headless
```

The launcher uses QEMU `raspi4b` with software CPU emulation, a private writable overlay and emulator-only kernel arguments. The original image remains unchanged. It prints the evidence directory, serial log, process ID and control-socket locations. A new invocation creates a fresh overlay, so emulator settings do not persist across runs unless that run's overlay is deliberately retained. See [emulator instructions](emulator.md) for stopping a headless run and reading its evidence. Do not treat helper-VM boot success as Raspberry Pi emulator success.

QEMU does not reproduce the Pi GPU, controller endpoints or physical touch response. Software OpenGL is requested only when the emulator's `deckos.emulator=1` kernel argument is present. No host SSH port is opened by the emulator launcher. Audio fallback or an absent emulated audio device must be recorded honestly; it is not proof of the DDJ-400 route.

## Optional browser viewer on the build host

The browser viewer is a host convenience, not part of the Pi image. Start an emulator with its VNC display explicitly enabled on loopback display 9 (TCP port 5909):

```sh
bash scripts/image/run-emulator.sh build/images/deck-os-v0.0.1-dev.20261130.2-arm64.img \
  --boot-dir build/release-0.0.1-dev.20261130.2/emulator-boot --headless --record-audio --vnc-display 9
```

In a second terminal, run:

```sh
bash scripts/image/start-viewer.sh
```

Open [the local emulator viewer](http://127.0.0.1:6080/vnc.html?autoconnect=true&resize=scale). It displays the emulator framebuffer and forwards keyboard/pointer input. This example adds the emulated USB sound card and records audio to the printed run directory; it does not play through host speakers. Allow several minutes for a cold TCG boot and software-rendered skin initialization. Keep the viewer terminal open; Ctrl+C stops the viewer without stopping QEMU. If a viewer already occupies port 6080, the script refuses to start another process and leaves the existing viewer untouched. A browser connection cannot establish physical controller or audio compatibility.

The script serves only `127.0.0.1:6080` and proxies only `127.0.0.1:5909`. It downloads source into `.cache/novnc` only when missing, pins [noVNC](https://github.com/novnc/noVNC/tree/e8b5024d4603587b29ffede4fbd28b1fa2939829) at `e8b5024d4603587b29ffede4fbd28b1fa2939829` and its nested [websockify runner](https://github.com/novnc/websockify/tree/1e284ea2c825377ec09b40164b64f6e0778e31fc) at `1e284ea2c825377ec09b40164b64f6e0778e31fc`. Existing wrong-origin, wrong-revision, dirty or symlink checkouts are refused. It does not install global Python packages, restart an existing server or copy these host dependencies into the delivered image.

Check the pinned sources and Python entry point without starting a server:

```sh
bash scripts/image/start-viewer.sh --check
```

On the implementation host this check passed. An attempted second viewer correctly refused the occupied port, and the existing viewer still returned HTTP 200 afterward. This verifies the wrapper's non-interference with the running viewer; framebuffer and playback observations belong in the emulator evidence record.

## Flash manually to a Raspberry Pi 4

Use a spare **16 GB or larger microSD card** as a practical starting point for the 8 GiB image. Confirm the actual card capacity exceeds the raw image size. The recipe does not promise automatic expansion to use the card's remaining space.

1. Verify the packaged checksum and back up anything needed from the destination card. Flashing erases the selected card.
2. Open [Raspberry Pi Imager](https://www.raspberrypi.com/software/) on your computer. Choose the custom-image option and select the verified N2 `deck-os.img.xz` (or the extracted `.img`).
3. Select the intended microSD card by its name and capacity. Carefully confirm it is the spare destination, then write and let Imager verify it. No flashing command is run by this repository.
4. Keep OS customization disabled for the baseline test: the image already defines its local session, and this test should not add a shared password, Wi-Fi credentials or SSH access.
5. With the Pi powered off, insert the card and connect the display, touch interface and DDJ-400 using the actual hardware's required power/USB arrangement. Start with main and headphone volume low, then power on.
6. Record the first boot outcome, exact Pi/display/controller details and any errors using the [hardware validation procedure](hardware-validation.md). Do not mark this image supported on hardware until those checks pass.

Board firmware, kernel, device trees and the root partition identifier are retained from the selected Pi OS image. The completed provisioning removes the known initial-user wizard entry point and disables its service because the `deck` account already exists. Emulator overrides do not replace physical-Pi boot configuration.

## First session, audio setup and recovery

LightDM automatically starts the local `deck` session, which has a locked password and no sudo entitlement. Openbox provides a black background and no desktop panel. Mixxx loads two synthetic tracks and leaves playback stopped. There is no default network password, SSH key or enabled SSH service. Root's password is locked too.

In Mixxx Preferences, enable the bundled **Pioneer DDJ-400** mapping. In Sound Hardware, select the actual DDJ-400 interface for **Main channels 1–2** and **Headphones channels 3–4**. Select a sample rate and buffer supported by the real device, record them, and verify routing at low volume before mixing. PulseAudio's startup fallback is not automatic DDJ-400 configuration. Use the [proof instructions](poc.md) and [controller profile](../profiles/ddj-400.json); do not infer successful audio from moving meters alone.

The source library initially contains only generated fixtures. Mount real source USB media read-only using the hardware procedure. Settings, analysis cache and logs remain on local image storage under `/var/lib/deck-os`; no source-device formatting or Rekordbox database writing is part of this image.

Press **Ctrl+Alt+T** for the local unprivileged recovery terminal. Read session output with `journalctl -b -t deck-os-session`; Mixxx's profile and rotating engine log are under `/var/lib/deck-os/mixxx`. Run `systemd-cat -t deck-os-session deck-os-run` to restart a stopped application with journal capture. See [logging policy](../appliance/logging.md) for retention limits. If Mixxx exits, the session opens a recovery terminal instead of repeatedly restarting a failing engine. **Alt+Tab** switches windows and **Alt+F4** closes the focused window. Use a normal shutdown before removing power where the guest permits it.

There is deliberately no shared privileged recovery login. Administrative changes require rebuilding the image with an operator-owned account or mounting it offline on a trusted machine. These are engineering-image constraints, not the final touch-only recovery workflow.

## Provenance and redistribution records

The [image research](image-research.md) records the Pi OS base URL, checksum and firmware/kernel provenance. `upstream/mixxx.env` pins Mixxx 2.5.6 to commit `3ebac449e7e5fe2a0186596657696e87ce8b0e56`. The target image retains:

- `/usr/share/doc/deck-os/mixxx-build.txt`: upstream version and commit.
- `/usr/share/doc/deck-os/packages.txt`: installed package versions.
- `/usr/share/doc/deck-os/CMakeCache.txt`: actual build configuration.
- `/usr/share/doc/deck-os/mixxx-2.5.6-source.tar.gz`: archived pinned Mixxx source.
- `/usr/share/doc/deck-os/deck-os-source.tar.gz` and `SOURCE-COMMIT`: corresponding OwOS project source snapshot and its exact Git commit.
- `/usr/share/doc/deck-os/mixxx-ui-overlay` and `mixxx-ui-manifest.json`: versioned application UI changes accompanying the clean upstream source archive.
- Installed upstream license notices and distribution package copyright files under `/usr/share/doc`.

Preserve these records, the OwOS build recipe and corresponding source when copying an image. The Mixxx source archive does not by itself document every distribution, firmware or downloaded dependency's redistribution requirements; complete the existing license/release gate before public distribution. No proprietary controller firmware, music or credentials are intentionally added by this project. Build logs and package/source records support provenance; a checksum alone establishes neither provenance nor functionality.
