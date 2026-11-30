# First physical run: Raspberry Pi 4 and DDJ-400

> Source-only publication: no image or binary download is provided here. Artifact paths below describe local development outputs or outputs you must build and verify yourself. Binary redistribution and physical validation remain separate gates.

**This image has not yet been validated on physical Pi/controller hardware.** Its recorded successes are emulator and helper results. This guide is for your first manual attempt, not a statement that the hardware works. Start with a short boot/audio/control check; leave the six-hour endurance session for a later pass.

Keep the [result template](validation/hardware-result-template.md) open on another device. The [detailed procedure](hardware-validation.md) covers measurements and the full acceptance gates. No command below flashes a disk.

## 1. Prepare a spare card and identify the image

Use a backed-up **16 GB or larger microSD card**, whose actual capacity exceeds the 8 GiB raw image. Keep your working card untouched. You also need a Pi 4 with suitable power/cooling, an 800×480 display and its touch connection, DDJ-400 with a USB data cable, headphones, and initially quiet or disconnected speakers. Bring a USB keyboard for first-run administration; the current image is not a complete touch-only setup/recovery workflow.

From the delivered bundle, retain `SHA256SUMS`, `SOURCE-COMMIT.txt`, `ARTIFACTS.json`, release notes and the image. Verify the compressed file before opening Imager. From a **complete bundle directory**, use either:

```sh
# Linux
sha256sum -c SHA256SUMS
```

```sh
# macOS
shasum -a 256 -c SHA256SUMS
```

Both commands are read-only. A missing bundle file is not a passing verification. If you have only the image, calculate its hash and compare the entire value with that image's entry in the supplied `SHA256SUMS`:

```sh
shasum -a 256 deck-os.img.xz
```

On Windows, `Get-FileHash .\deck-os.img.xz -Algorithm SHA256` provides the same comparison value. Do not flash a mismatching image. Confirm that the manifest itself came with the intended trusted bundle; a hash alone does not authenticate its publisher.

Use the corrected N2 bundle (`0.0.1-dev.20261130.2`), embedded source `17f611650525ac87d75a7b4f2ad7a18c24c8e7d1`. The [image report](validation/2026-11-30-candidate-n2-boot.md) and [package report](validation/2026-11-30-candidate-n2-package.md) identify its exact hashes. N2 masks the vendor EEPROM auto-updater; earlier images retain it and are emulator-only historical artifacts. Record the values from **your** bundle rather than assuming a newer repository checkout is inside the image.

## 2. Flash manually

1. Back up the spare card's contents. Writing the image erases the selected destination.
2. In Raspberry Pi Imager, choose the custom-image option and select `deck-os.img.xz`, or the extracted raw `.img`.
3. Select the spare microSD by name and capacity. Confirm it is not another drive, then write and allow verification to finish.
4. Leave OS customization disabled for this baseline. Do not inject a shared password, Wi-Fi credentials or SSH access.
5. Safely eject the card from the computer. Insert it into the Pi only while the Pi is powered off.

See [image instructions](image-build.md) for packaging and recovery details. Automatic use of all remaining card space is not promised.

## 3. Connect a minimal setup

Connect the display and its touch interface according to the actual display model. HDMI and USB touch may be separate cables; a DSI display has different requirements. Record the model and connections. Do not assume an unknown panel's driver or calibration is already supported.

Connect the DDJ-400's USB-B port to a Pi USB host port using a known data cable. Connect headphones to the controller and its Main RCA outputs to your speakers/amplifier when ready. Set controller Main and headphone levels low. Keep any powered hub's power arrangement within its manufacturer's requirements, and record whether one is used. Leave source USB storage disconnected until the internal fixtures work. No fixed Pi USB-port numbering is required by this test.

## 4. First boot and touchscreen

Power on and note the time. Record boot messages, when the UI appears and any dialog or recovery terminal. The expected software behavior is an automatic local OwOS appliance session with two synthetic tracks loaded and playback stopped. The approximately four-minute emulator boot is **not** an expected physical-Pi boot time.

Check that all 800×480 content fits, text is legible, touch reaches the intended controls and navigation returns to Performance. Test Browse and Utility without starting loud playback. Record rotation, calibration, clipping, missed touches and any blocked screen separately. If the display remains blank, photograph the state and collect available logs; do not mark boot successful from LEDs alone or change firmware to hide the problem.

## 5. Select the controller and audio outputs manually

Select **DECK 1/2**. With a keyboard, the pinned Linux Mixxx default **Ctrl+P** opens upstream Preferences. The current Utility screen is not the hardware-routing editor. If Preferences cannot be reached or its controls cannot be used on the panel, record that setup blocker; do not claim automatic configuration or launch a second Mixxx against the live profile.

In Preferences → Controllers, select the bundled **Pioneer DDJ-400** mapping and enable the device. In Sound Hardware, select the actual enumerated DDJ-400 interface:

| Bus | Required manual assignment |
|---|---|
| Main | DDJ-400 channels 1–2 |
| Headphones | The same DDJ-400, channels 3–4 |

Use a sample rate/buffer actually offered by the interface; a conservative starting choice is 44.1 kHz and 512 frames **if available**. Record the accepted values, not only the requested ones. Do not route Main and Headphones to the same pair. If the controller is missing or four output channels are unavailable, record FAIL for enumeration/routing and collect diagnostics. PulseAudio fallback or HDMI sound does not count as DDJ-400 output.

The mapping and routing expectation come from the [existing detailed hardware procedure](hardware-validation.md#3-launch-and-configure-the-current-appliance) and [controller profile](../profiles/ddj-400.json). Do not update controller firmware during this baseline.

## 6. Quick two-deck and isolation check

Use the preloaded original synthetic fixtures. They are test tones, so raise output levels gradually.

1. Use the physical PLAY/CUE controls on deck 1, then deck 2. Confirm the correct deck's time and waveform move and stop. The Performance UI intentionally has no touch Cue/Play buttons. Keyboard `d`/`l` can provide a separately labeled software-transport comparison if mapping fails.
2. Play deck 1 with its channel fader up and deck 2's down. Confirm deck 1 at Main.
3. Start deck 2 with its fader still down. Enable deck 2 headphone cue and turn the headphone mix toward cue. Confirm deck 2 in headphones **without deck 2 leaking into Main**.
4. Disable that cue, then repeat with the decks reversed. Record what you actually hear. Moving meters are insufficient evidence of isolation.
5. Mix both briefly. Test faders/crossfader, gain/EQ/filter, pitch, jog nudge/scratch and cue level/mix at low volume. Then test browse rotation, focus changes, LOAD and playing-deck load protection. Record partial or failed controls individually; an upstream mapping is not proof that every gesture works.
6. If using browser Preview, check its headphone-only routing separately. Do not infer it from normal deck cue.

If output is unexpectedly loud, distorted or routed incorrectly, lower the hardware level and stop playback before changing routing. Preserve the failure in the report.

## 7. One backed-up source export, only after the baseline

Use a known backed-up legacy Rekordbox export on a separate USB drive, preferably FAT32 for the first test. Record the export software/version and filesystem. Do not format, repair or export to it during this procedure.

The current `deck` account has no sudo entitlement. N2 Sources implements explicit guarded read-only FAT/exFAT mount requests through UDisks2, but authorization and real media are still unvalidated. Record Open/mount behavior and confirm the effective mount flags through the [read-only mount procedure](hardware-validation.md#2-mount-one-known-export-read-only). If manual preparation is necessary, use an operator-owned administrative route with Mixxx closed first. If you cannot safely establish and verify that mount, mark the source test **NOT RUN** and continue with internal fixtures; do not unlock shared accounts as a shortcut.

Test plain-file browsing and legacy `export.pdb` import as separate outcomes. Compare a small known playlist and its metadata/cues. A Plus-only export or successful WAV load is not a successful legacy-database import. Keep the original folder structure, disable metadata export and store analysis/settings internally. Record before/after source evidence using the detailed procedure. Safe eject is also a separate test; never pull a device serving a playing track.

## 8. Save a short baseline, then stop

Run approximately ten minutes with two decks at the chosen settings. Note audio interruptions, waveform readability, UI stalls, heat/power warnings and whether navigation disrupts playback. Record actual measurements when available; do not turn a buffer setting into a latency claim.

Press **Ctrl+Alt+T** for the unprivileged recovery terminal if available. Useful read-only evidence:

```sh
cat /etc/deck-os-release
cat /usr/share/doc/deck-os/SOURCE-COMMIT
uname -a
lsusb
aplay -l
amidi -l
journalctl -b -t deck-os-session --no-pager -n 80
tail -n 80 /var/lib/deck-os/mixxx/mixxx.log
```

An optional read-only collector is available in newer source checkouts:

```sh
python3 scripts/collect-hardware-report.py --output "$HOME/deck-os-results/first-run"
```

Run it **on the physical Pi**, from a checkout containing that script, and choose a new directory on internal storage. If the collector is not installed as a standalone file, copy it from the matching source checkout or use the manual commands above. Each diagnostic command has a 15-second timeout, missing tools are recorded as `UNAVAILABLE`, and collection does not require root or award functional PASS results. Running it on a helper or development computer does not collect Pi evidence.

If a command or file is unavailable, record that rather than inventing output. Save evidence on internal storage and redact personal paths before sharing. Do not enable SSH or unlock accounts just to collect this report.

Stop playback and use a normal OS shutdown before removing power where permitted. A blocked shutdown/recovery workflow is a result to report. Keep the card and logs intact for diagnosis. The longer **≥6-hour** reliability run, reconnect/error tests and instrumented latency work come **after** this baseline, following [hardware-validation.md](hardware-validation.md); they are not prerequisites for sending your first useful report.
