# Raspberry Pi 4 / DDJ-400 validation

Status: **NOT RUN**. This procedure is a manual hardware gate for 0.0.1. Synthetic WAVs exercise loading and audio paths but are not Rekordbox exports. Neither a native helper preview nor the successful Pi-emulator run is a physical Pi result. The current image evidence is [separately scoped](validation/2026-11-30-native-ui-image.md). Keep the original acceptance criteria in [the roadmap](06-roadmap.md).

## 1. Capture the test environment

Use the actual Pi 4, its final power supply/cooling, 800×480 touchscreen, DDJ-400 and a backed-up USB export. Start with speakers disconnected or volume low. Do not flash firmware, reformat storage or change system tuning during this baseline. Note installed diagnostic commands that are unavailable; install needed packages separately through the device's normal administration process.

Run from the OwOS checkout as a normal user when available. On the installed image, record `/etc/deck-os-release` and the packaged source manifest instead of assuming a Git checkout or `.cache/mixxx` exists; note unavailable commands instead of fabricating output. The installed `deck` account has no sudo entitlement. Mount-preparation commands below require a separately operator-provisioned administrative account; do not unlock shared accounts or enable remote access as part of the test. Store evidence on internal writable storage, never on the source USB:

```sh
report="$HOME/deck-os-results/$(date -u +%Y%m%dT%H%M%SZ)"
mkdir -p "$report"
uname -a > "$report/kernel.txt"
cat /etc/os-release > "$report/os.txt"
lscpu > "$report/cpu.txt"
free -h > "$report/memory.txt"
lsusb > "$report/usb.txt"
lsusb -t > "$report/usb-tree.txt"
lsblk -o NAME,PATH,SIZE,FSTYPE,LABEL,UUID,MOUNTPOINTS > "$report/storage.txt"
aplay -l > "$report/alsa-hardware.txt"
aplay -L > "$report/alsa-pcms.txt"
amidi -l > "$report/midi.txt"
cat /proc/asound/cards > "$report/asound-cards.txt"
git rev-parse HEAD > "$report/deck-os-commit.txt"
git -C .cache/mixxx rev-parse HEAD > "$report/mixxx-commit.txt"
dpkg-query -W > "$report/packages.txt"
```

Record Pi RAM, PSU rating, hub topology, display/touch model and connection, controller firmware version, storage model, exported Rekordbox version and formats manually in `notes.md`. Capture `glxinfo -B` for X11 or the equivalent compositor/driver information for Wayland; record renderer, session type, resolution and refresh rate. Save the build log and `build/mixxx/CMakeCache.txt` if present. Confirm `uname -m` is `aarch64`; a 64-bit CPU alone does not confirm a 64-bit userspace (`dpkg --print-architecture` should report `arm64`).

## 2. Mount one known export read-only

Close Mixxx before mount preparation. Inspect `lsblk` and select the USB **partition** by UUID. Do not guess `/dev/sda1`. If desktop automount already mounted it, inspect the mount with `findmnt`, close users of it and unmount using the desktop's safe-removal workflow before continuing. Never unmount a live deck's source. No formatting or filesystem repair is part of this procedure.

Replace only `REPLACE_WITH_VERIFIED_UUID` below. The guards refuse an existing mount and an occupied mount directory. A dedicated empty path under `/media` is used because upstream discovers legacy libraries there.

```sh
source_device=/dev/disk/by-uuid/REPLACE_WITH_VERIFIED_UUID
source_mount=/media/deck-os-validation
[ -b "$source_device" ] || { echo 'Select the verified USB partition'; exit 1; }
if findmnt --source "$source_device" >/dev/null; then
    echo 'Partition already mounted; stop and inspect it first'
    exit 1
fi
sudo mkdir -p "$source_mount"
[ -z "$(ls -A "$source_mount")" ] || { echo 'Mount directory is not empty'; exit 1; }
sudo mount -o ro,nosuid,nodev,noexec "$source_device" "$source_mount"
findmnt -no SOURCE,FSTYPE,OPTIONS --target "$source_mount"
findmnt -no OPTIONS --target "$source_mount" | tr ',' '\n' | grep -qx ro || exit 1
sha256sum "$source_mount/PIONEER/rekordbox/export.pdb" > "$report/export-before.sha256"
```

Use FAT32 first, then a separate exFAT export if available. Record the actual filesystem; this does not test every filesystem. A missing `export.pdb` means this is not the expected legacy fixture. A Plus-only export is an explicit unsupported case; plain file loading must not be reported as database import. Keep `PIONEER`, audio and analysis files in their original relative locations.

## 3. Launch and configure the current appliance

Use the current [image](image-build.md) and [appliance session](../appliance/README.md), or the isolated [proof harness](poc.md) for a clearly labeled baseline. The complete DeckOS UI requires the [ADR 0004](decisions/0004-native-ui-adapters.md) native overlay. Record image checksum, embedded source and upstream pin; preserve the initial profile before testing. Never launch a second process against the running appliance profile. Close the appliance before using a separate internal test profile. Do not run the GUI with `sudo`.

Select DECK 1/2 in the DeckOS skin. For administrative audio/controller setup, use upstream Preferences from a controlled local session; the current Utility is not a hardware-routing editor. Enable the bundled **Pioneer DDJ-400** mapping in Preferences → Controllers. Select the actual DDJ-400 ALSA audio device; assign Main to channels **1–2**, Headphones to **3–4**, per the [upstream device manual](https://manual.mixxx.org/2.5/en/hardware/controllers/pioneer_ddj_400.html). Do not route both buses to the same stereo pair. Start at an offered sample rate and conservative buffer (for example 44.1 kHz and 512 frames when available); record actual accepted values. Close other applications using this audio interface without disabling system services globally.

Keep tag export disabled. The read-only mount is the enforced safety boundary. Settings, SQLite database, analysis cache and recordings must remain on internal storage. Decline unrelated library scanning if the first-run prompt offers personal folders.

## 4. Two-deck and routing checks

Use two clearly different tracks or the labeled synthetic fixtures. With gains low:

1. Load each deck separately. Confirm title, duration and waveform correspond to its file. Test independent play/pause, cue and seek.
2. With deck 1 playing, channel 1 fader raised and deck 2 fader down, hear only deck 1 at Main.
3. Play deck 2, leave its channel fader down, enable its headphone cue and set headphone mix toward cue. Hear deck 2 on headphones without deck 2 leaking into Main.
4. Disable deck 2 cue; check headphone behavior. Repeat with decks reversed. Check left/right stereo channels with a known channel-identification recording at a safe level.
5. Test both tempo sliders, jog rim nudge, jog-top scratch, EQ, filter, gain, both channel faders, crossfader, cue mix and cue level. Record direction, range, takeover behavior, latency observations and failures separately.
6. Test browse encoder movement, focus changes and both LOAD buttons. Do not assume press means enter-folder: the upstream mapping changes focus. Test playing-deck load protection explicitly before relying on it.
7. Check corresponding LEDs and any stuck state after stop/reload. Confirm no spontaneous tempo changes while sliders remain untouched; record firmware version.
8. If testing library preview, confirm the preview deck reaches headphones without leaking into Main while both normal decks continue. This is a separate result from deck cue.

A moving meter proves neither correct wiring nor audible output. Record the actual output isolation result. Do not claim round-trip latency from a buffer setting.

## 5. Real legacy export acceptance

Open the native Rekordbox library feature through the available library/source path. If the current appliance navigation does not expose the importer, record that product integration gap and perform a separately labeled stock-browser baseline; do not pass the appliance requirement from the baseline alone. Record discovery method and whether refreshing is necessary. Compare the original prepared export against Mixxx:

- Device, nested playlist and track counts; titles with non-ASCII characters and long names.
- Audio paths, BPM, key, beatgrid alignment, hotcue positions/colors/comments and stored loop boundaries.
- Memory cues: explicitly record the upstream conversion to MainCue/hotcue slots; do not mark distinct memory-cue semantics as implemented.
- Artwork and supported/unsupported audio codecs, with at least one known track of each tested format.
- Cold versus already-analyzed loading. Measure at least 20 loads and retain individual times before calculating p50/p95. Record file size, codec and USB model.

Stop playback and exit Mixxx, then verify source database unchanged:

```sh
sha256sum -c "$report/export-before.sha256"
findmnt -no SOURCE,FSTYPE,OPTIONS --target "$source_mount" > "$report/source-mount.txt"
```

Read-only mount evidence covers source write protection; a database hash alone does not prove no other source file changed. No hash comparison proves semantic fidelity of an import.

## 6. Pi performance baseline

Use the final 800×480 resolution. Record the exact DeckOS skin/overlay revision, waveform type, zoom, antialiasing, frame limit, Qt platform and graphics driver. A separately labeled stock-skin comparison may diagnose overhead but does not replace current appliance measurements. Test two decks first, then two decks with key lock and common EQ/filter/FX. Four-deck/GRV6 performance is not a 0.0.1 substitute.

Capture load for a short 10-minute baseline, followed by the roadmap's ≥6-hour reliability session. In a second terminal, with `report` set to the same internal directory:

```sh
mixxx_pid=$(pgrep -n -x mixxx)
[ -n "$mixxx_pid" ] || { echo 'Find the actual Mixxx PID'; exit 1; }
pidstat -u -r -p "$mixxx_pid" 1 600 > "$report/process-10min.txt"
```

For thermal readings, run this alongside that measurement:

```sh
for sample in $(seq 1 600); do
    date -u +%FT%TZ
    vcgencmd measure_temp
    vcgencmd get_throttled
    sleep 1
done > "$report/thermal-10min.txt"
```

Record counters before and after each test, including audio underruns reported by the active engine/backend, plus audible dropouts. Save the Mixxx log from the isolated settings directory. Debug logging can change timing; measure normal logging first and label diagnostic runs. If no reliable underrun counter is exposed, state that instrumentation is missing rather than reporting zero.

Use actual presented-frame timestamps from suitable compositor/GPU instrumentation for frame-time p50/p95/p99 and missed frames. An application FPS counter or camera observation is only a weaker observation and must be labeled accordingly. Leave the 60 FPS gate unverified until measured. Configured buffer latency is `1000 × frames / sample_rate` ms (256/44100 ≈ 5.80 ms); driver buffering and conversion add delay. End-to-end latency needs a documented physical loopback/input-event measurement and its raw capture.

The ≥6-hour session must include browsing, repeated loads, cue/preview, FX and source changes, with thermal, underrun and memory observations. Use long owned tracks or controlled loops; short fixture files do not constitute a full endurance set automatically. Record offline behavior with networking unavailable, without changing permanent network configuration.

## 7. Stop, disconnect and recovery

First test controller disconnect while stopped. Capture whether audio device removal is visible, whether controls recover on reconnect, and whether routing changes unexpectedly. Repeat during playback only in a controlled low-volume test; document actual behavior, never promise uninterrupted sound after audio-interface removal.

The Sources adapter implements guarded unmount requests, but no physical safe-eject acceptance is claimed. With a backed-up read-only fixture, verify EJECT is unavailable for system/state storage and while any normal or preview deck retains a track from the selected source, including a stopped loaded deck. Check busy/error handling and authorization failure without forced unmount. After unloading dependencies, request normal unmount and verify disappearance from the mount table before removing media. Record unsupported or blocked cases rather than bypassing the guard.

Test unexpected removal while loaded only with a disposable backed-up fixture, in a separate failure-injection run. This is not the normal workflow. If the UI unmount route is unavailable, stop/unload all tracks, close Mixxx and use the separately authorized administrative baseline:


```sh
sudo umount "$source_mount"
findmnt --target "$source_mount"
```

Check `umount` succeeded; if busy, stop and locate the remaining user instead of forcing it. Never use forced/lazy unmount to pass a test.

## Result record

Copy this table into a dated report with links to raw logs and recordings. Use PASS / FAIL / BLOCKED / NOT RUN, plus measured values. A failure blocks the relevant gate.

| Check | Status | Evidence / values |
|---|---|---|
| Pi ARM64 build and launch, exact source | NOT RUN | |
| Two independent decks and readable waveforms | NOT RUN | |
| DDJ-400 transport/jog/pitch/mixer/LEDs | NOT RUN | |
| Main 1–2 / headphone 3–4 isolation | NOT RUN | |
| Read-only real legacy USB import | NOT RUN | |
| Export semantic differences recorded | NOT RUN | |
| Cold/warm load p50/p95 | NOT RUN | |
| Render frame times at 800×480 | NOT RUN | |
| Buffer setting and measured end-to-end latency | NOT RUN | |
| ≥6 hours, underruns, thermals, memory | NOT RUN | |
| Offline operation and reconnect behavior | NOT RUN | |
| Source unchanged, guarded eject and clean unmount | NOT RUN | |
| Browser category/search touch and controller focus | NOT RUN | |
| Utility Apply/Defaults/cancel and restart persistence | NOT RUN | |

Keep Plus-only media and GRV6 as separate unsupported/unvalidated entries. A synthetic or desktop result must never replace a row above.

## Additional native UI checks

At 800×480, verify all five navigation buttons, both deck pairs, waveform readability, long/missing metadata and real artwork. The performance page intentionally has no touch CUE/PLAY controls. Test controller-only transport and browsing separately from touch/keyboard paths, particularly focus behavior with the native sidebar hidden behind the custom category navigation. Search currently uses a native text input; do not assume an on-screen keyboard exists. Validate settings cancellation and persisted Apply values across a clean restart, not only the immediate label change. Record unsupported controls and incomplete feature bundles against the [feature matrix](feature-status.md).
