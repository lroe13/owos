# Pi emulator: run and evidence

> Source-only publication: no image or binary download is provided here. Artifact paths below describe local development outputs or outputs you must build and verify yourself. Binary redistribution and physical validation remain separate gates.

The emulator is a software boot check. It is not a DDJ-400, Raspberry Pi GPU, touch, audio-latency or reliability certification. Use the completed flashable image as a read-only backing file; never point the emulator at an SD card or an image still mounted by the builder.

## Current OwOS candidate — N2

Candidate `0.0.1-dev.20261130.2` embeds source `17f611650525ac87d75a7b4f2ad7a18c24c8e7d1`. Fresh session `.cache/emulator/run.zDkwNX` reached the native 800×480 UI unattended, exercised touch search and passed both fixture-signal checks over 75.75–88.5 seconds. Raw SHA256: `50f82742dd29a3ef6ce1486a36408d904dc3813b75f78db69bbebf31be29f69e`. See the [N2 boot/audio report](validation/2026-11-30-candidate-n2-boot.md) and [verified package](validation/2026-11-30-candidate-n2-package.md).

N2 masks the vendor EEPROM auto-updater; the running guest confirmed it inactive. Earlier `b925991` and N1 images remain historical emulator-only artifacts, not the current physical-flash candidate. OwOS retains their `deck-os` filenames and recorded source identities. The [capture omission notice](media/README.md) have separate conditions; none establish physical Pi/controller acceptance or measured latency.

## Historical performance-only image result — 2026-11-30

The intermediate performance-only image booted unattended into the **DeckOS 800×480 performance UI** using the installed launcher and unmodified ARM64 Mixxx 2.5.6. This was a fresh overlay of `build/images/deck-os-v0.0.1-arm64.img`, run `.cache/emulator/run.p9gqET`, not the earlier diagnostic process or a native macOS preview.

- Xorg, Openbox and Mixxx started automatically; no manual launch or profile modification was needed. No first-run dialog blocked startup.
- The engine loaded `/usr/local/share/mixxx/skins/DeckOS`, initialized Mesa llvmpipe OpenGL 4.5 and opened QEMU USB Audio at 48 kHz. Its 21.33 ms reported buffer value is a configuration observation, not measured latency.
- The complete two-deck screen fit the framebuffer. Both on-screen Play buttons started playback; both changed to Pause, both times advanced, and scrolling/overview playheads moved.
- The actual captured output contained both fixture tones simultaneously with no clipping in the checked interval. See the [historical image audio evidence](validation/2026-11-30-final-image-audio.md).
- Cold TCG boot takes several minutes on this host. Missing emulated hardware causes device waits and EEPROM-service errors; these did not prevent the observed session. No CPU, FPS, dropout, latency or endurance acceptance is inferred.

Browse and Utility were visibly pending in that historical revision. They have since been implemented through the bounded native UI overlay, and performance touch Play buttons have been removed. The original approved mockups remain unchanged. Physical Pi boot, DDJ-400 routing and controls, touchscreen use and real Rekordbox media remain untested. This session and the experiments below are development history, not evidence for acceptance of the current candidate.

## Run the completed image

Install QEMU with `qemu-system-aarch64` and `qemu-img`, plus Python 3. The tested QEMU version is 11.1.3 on macOS ARM64. Extract the final `.img.xz` first; the script accepts only an uncompressed raw image with a power-of-two virtual SD capacity. The release's `emulator-boot/` directory must contain the matching `kernel8.img`, `initramfs8`, the original `bcm2711-rpi-4-b.dtb`, and a separate `bcm2711-rpi-4-b-emulator.dtb` prepared from that exact image. The launcher uses only the emulator DTB.

From the repository root:

```sh
scripts/image/run-emulator.sh build/images/deck-os-v0.0.1-dev.20261130.2-arm64.img \
    --boot-dir build/release-0.0.1-dev.20261130.2/emulator-boot
```

For automation without a host window:

```sh
scripts/image/run-emulator.sh build/images/deck-os-v0.0.1-dev.20261130.2-arm64.img \
    --boot-dir build/release-0.0.1-dev.20261130.2/emulator-boot --headless
```

The launcher creates a fresh `.cache/emulator/run.XXXXXX/` with `session.qcow2`, `console.log`, base-image reference and PID. QEMU writes the overlay, not the base. The directory path is printed. QMP and monitor Unix sockets are in a short `/tmp/deck-qemu.XXXXXX` directory, also printed and recorded in `socket-directory.txt`. Headless mode returns after starting QEMU; normal mode runs in the foreground with an explicit Cocoa display on macOS and serial output. The emulator-only kernel command line includes `deckos.emulator=1`, allowing the appliance session to select software rendering without changing the flashable image. There is no SSH service or host port automatically exposed by the launcher. Use `--serial-socket` for diagnostics; it creates a local Unix `serial.sock` beside the control sockets. It is independent of `--headless`, so GUI interaction and serial diagnostics can run together. No TCP serial listener is created. Serial input was verified with the corrected DTB.

Save logs before stopping. For a headless run, send `quit` through its monitor (this stops the disposable overlay abruptly; it does not gracefully shut down Linux):

```sh
python3 - /absolute/path/to/run.XXXXXX <<'PY'
import pathlib, socket, sys
run = pathlib.Path(sys.argv[1])
control = pathlib.Path((run / 'socket-directory.txt').read_text().strip())
with socket.socket(socket.AF_UNIX) as connection:
    connection.connect(str(control / 'monitor.sock'))
    connection.sendall(b'quit\n')
PY
```

Prefer the guest's normal shutdown when it is interactive. Keep a run's overlay for debugging only after QEMU has stopped; every subsequent launcher call creates a new session. Never run `qemu-img` mutation commands against a live overlay or the release image. A QMP/monitor framebuffer capture is emulator evidence; a host Mixxx screenshot is not.

## 2026-11-30 base-image spike

A separate clone of the verified official 2025-05-13 Bookworm Lite ARM64 image was expanded to a 4 GiB virtual disk. It is **not** the final Deck OS image. The active image-builder disk was not opened. Kernel/DTB/initramfs were copied read-only from the matching image's boot partition. QEMU used `raspi4b`, TCG, four emulated cores and 2 GiB RAM.

Observed kernel evidence:

```text
bcm2708_fb soc:fb: Registered framebuffer for display 0, size 800x480
fe201000.serial: ttyAMA1 at MMIO 0xfe201000 ... is a PL011 rev3
mmcblk1: p1 p2
EXT4-fs (mmcblk1p2): mounted filesystem ... r/w with ordered data mode
```

The first attempt used `console=ttyAMA0`, following the older upstream QEMU test. With this kernel/DTB, the serial device is `ttyAMA1`. The wrong console caused `Warning: unable to open an initial console` and the diagnostic shell exited with `Kernel panic - not syncing: Attempted to kill init! exitcode=0x00000100`. Switching the emulator-only command line to `console=ttyAMA1,115200` reached the diagnostic `/bin/sh` prompt. Serial socket input did not produce a response in that diagnostic run. A second test connected the socket before boot with `wait=on`, held the connection through the shell prompt, and sent a command with carriage return; input still did not respond. This was subsequently resolved by the emulator-only Bluetooth DTB fix described below. QEMU v11.1.3 `bcm2835_peripherals.c` connects its first serial backend to the PL011 hardware UART0; the Linux `ttyAMA1` name comes from this DTB, so adding a second serial backend does not correct the observed issue.

The launcher then booted a fresh qcow2 overlay of the spike image through its normal init. It mounted the root filesystem and started systemd 252.36, identifying ARM64 and Debian 12 Bookworm. The base image then waited at `userconfig.service` because it has no configured initial user; this is not a completed appliance boot. The final image must provision its kiosk user and resolve the first-run prompt. The spike process was stopped after capturing evidence. A framebuffer dump was captured at `.cache/emulator/run.PTpYbG/boot.ppm`. Local transient logs remain in that run directory and `.cache/images/spike-console*.log`; these paths are not release artifacts.

Unimplemented firmware GPIO/regulator features emit errors. `rpi-eeprom-update.service` fails in the emulator, and QEMU disables GENET/PCIe nodes. The physical Pi image must not be stripped of required hardware configuration solely to hide emulator failures. The initial spike did not establish guest USB functionality; the corrected-DTB follow-up below did enumerate its devices. No Mixxx rendering or audio was tested by this base-image spike; test the finished Deck OS filesystem separately.

## Launcher checks

- `bash -n scripts/image/run-emulator.sh`: passed.
- `--headless` launched the separate spike through a private qcow2 overlay: passed; root mount and systemd startup observed.
- `/dev/null` as the input image: rejected before launch.
- The initial wrong-console boot failure is retained above rather than counted as a pass.

The full milestone's physical hardware gates remain [unchanged](hardware-validation.md).

## Corrected DTB: USB, serial and audio transfer

Direct QEMU loading does not apply the Raspberry Pi firmware's `config.txt` overlays. The original image DTB disables `/soc/usb@7e980000` and enables the Bluetooth child at `/soc/serial@7e201000/bluetooth`. In a separate emulator copy, setting USB status to `okay` and Bluetooth status to `disabled` enabled USB probing and released serial receive to the console. The physical image's DTB remains unchanged.

Inside the Linux builder, install `device-tree-compiler` in the helper VM, then run:

```sh
bash scripts/image/prepare-emulator-boot.sh \
    /mnt/deck/boot/firmware /tmp/deck-emulator-boot
```

The output directory must be new. Copy its four files into the release `emulator-boot/` directory. `fdtget` assertions verify the two edits; `cmp` verifies that the original DTB copy still matches the image. This helper was run successfully.

The corrected spike verified a serial command response (`DECK_SERIAL_OK`), QEMU USB keyboard registration, `cdc_ether` creating `usb0`, and `snd_usb_audio` exposing card 0 as QEMU USB Audio. Network traffic and physical controller support were not tested.

A synthetic `speaker-test -D hw:0,0 -r 48000 -c 2 -t sine -l 1` completed through QEMU's USB audio device and WAV backend. Captured PCM contained 1,057,516 bytes, 264,259 nonzero 16-bit samples and absolute peak 24,671. QEMU's default WAV backend resampled output to 44.1 kHz. Monitor `quit` left the WAV length fields zero; a separately named recovered copy repaired only those header lengths. The original capture is retained at `.cache/images/usb-audio-spike.wav`; the recovered copy is `usb-audio-spike-recovered.wav`. This proves a synthetic guest ALSA-to-emulated-USB audio path, **not Mixxx engine playback**, controller routing or latency. Audio capture requires the explicit `--record-audio` flag described below.

## Record actual engine output in the emulator

To display the GUI while recording its emulated USB output and retaining serial diagnostics:

```sh
scripts/image/run-emulator.sh build/images/deck-os-v0.0.1-dev.20261130.2-arm64.img \
    --boot-dir build/release-0.0.1-dev.20261130.2/emulator-boot --serial-socket --record-audio
```

`--record-audio` creates QEMU USB stereo audio device `deck-audio` and writes `audio.wav` in the printed run directory. The WAV backend is explicitly configured for 48,000 Hz, two channels and signed 16-bit samples. This records to a file; it does not play sound through the host speakers. Select the emulated USB audio card in Mixxx and verify nonzero engine output after actual playback. The flag alone does not prove successful routing or mixing. No emulated audio card is added by default.

After stopping playback, try `device_del deck-audio` through the QEMU monitor before `quit`, and wait until the device is gone. Device removal may allow the WAV backend to finalize its header; inspect the resulting file instead of assuming success. Do not remove the device during playback validation.

If QEMU has stopped but its WAV still has zero RIFF/data lengths, preserve the original. The following metadata-only recovery makes a **new** file, validates the expected simple PCM header, and updates only its two length fields from the existing payload size. It refuses misaligned or unfamiliar formats and never generates or replaces audio samples:

```sh
python3 - /absolute/run/audio.wav /absolute/run/audio-recovered.wav <<'PYRECOVER'
import pathlib, struct, sys
source, output = map(pathlib.Path, sys.argv[1:])
data = bytearray(source.read_bytes())
if (len(data) < 44 or data[:4] != b'RIFF' or data[8:12] != b'WAVE'
        or data[12:16] != b'fmt ' or data[36:40] != b'data'
        or struct.unpack_from('<I', data, 16)[0] != 16
        or struct.unpack_from('<H', data, 20)[0] != 1
        or struct.unpack_from('<H', data, 22)[0] != 2
        or struct.unpack_from('<H', data, 32)[0] != 4
        or struct.unpack_from('<H', data, 34)[0] != 16
        or (len(data) - 44) % 4):
    raise SystemExit('Unexpected WAV layout; preserve and inspect the original')
struct.pack_into('<I', data, 4, len(data) - 8)
struct.pack_into('<I', data, 40, len(data) - 44)
with output.open('xb') as stream:
    stream.write(data)
print('Recovered lengths only:', output)
PYRECOVER
```

Label recovered files in evidence. A nonempty file may contain silence; calculate nonzero samples or RMS and compare the expected played material before reporting audio success. Synthetic `speaker-test` output remains separate from actual Mixxx output.

## Native viewer through loopback VNC

If native QEMU windows are unavailable to the desktop viewer, expose the emulator framebuffer on a loopback-only VNC endpoint:

```sh
scripts/image/run-emulator.sh build/images/deck-os-v0.0.1-dev.20261130.2-arm64.img \
    --boot-dir build/release-0.0.1-dev.20261130.2/emulator-boot --headless --serial-socket \
    --record-audio --vnc-display 9
```

Connect the native Screen Sharing/VNC viewer to `vnc://127.0.0.1:5909`. The display number is added to 5900; it is not itself the TCP port. The launcher binds only `127.0.0.1`, never all interfaces. No VNC listener exists unless the flag is supplied. Local applications can access this unauthenticated diagnostic endpoint while the emulator runs; stop the emulator when finished. VNC display, serial socket and headless flags are independent. A VNC framebuffer is still software-emulated output, not physical Pi rendering performance.
