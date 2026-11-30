# Candidate N2: boot, firmware mask and limited exposure review

> Publication context: this text is retained from the private development record. Referenced source commits may belong to the original development history, which is not included here. Images, recordings, local logs, test profiles and binary artifacts are not supplied in this source preview. Reported observations remain scoped to the stated revision/environment and are not new public or physical-hardware verification.

Read-only observations from the N2 Raspberry Pi QEMU boot on 2026-11-30.
Physical Raspberry Pi, controller, firmware and removable-media tests remain
**NOT RUN**. The serial observations below do not by themselves establish GUI
or audio behavior; the separate lead GUI/audio checks are recorded later in this
report. No part certifies the image for production use.

## Identity

- Version: `0.0.1-dev.20261130.2`, status `development-candidate`,
  `HARDWARE_CERTIFIED=no`.
- Source: `17f611650525ac87d75a7b4f2ad7a18c24c8e7d1`.
- Independently computed raw image SHA-256:
  `50f82742dd29a3ef6ce1486a36408d904dc3813b75f78db69bbebf31be29f69e`.
- Mixxx2.5.6, upstream `3ebac449e7e5fe2a0186596657696e87ce8b0e56`.
- QEMU `raspi4b`/TCG, writable session overlay, host PID57081,
  run `.cache/emulator/run.zDkwNX`. Raw image remained unchanged.

The regular serial-autologin user performed only read-only commands. No sudo,
service changes, GUI input, process termination, fault injection or firmware
operation was performed. Raw transcripts and hash are retained locally under
`build/validation/candidate-n2/`: `identity-mask-serial.txt`,
`journal-policy-serial.txt`, `exposure-serial.txt`, `engine-journal-serial.txt`,
`raw-image.sha256`.

## Automatic EEPROM updater is masked

The live guest returned `/dev/null` for:

```sh
readlink /etc/systemd/system/rpi-eeprom-update.service
```

`systemctl show rpi-eeprom-update.service` with properties `LoadState`,
`ActiveState`, `SubState`, `UnitFileState`, `FragmentPath`, `ExecStart` returned:

```text
LoadState=masked
ActiveState=inactive
SubState=dead
FragmentPath=/etc/systemd/system/rpi-eeprom-update.service
UnitFileState=masked
```

No `ExecStart` was returned for the masked unit. `systemctl cat` reported that
this unit is masked. This verifies the live system manager recognizes N2's
protection against the automatic service found in
[N1](2026-11-30-candidate-n1-boot.md). It does not prevent a privileged operator
from explicitly invoking an updater or changing the mask, and does not establish
any physical EEPROM test result.

## Unattended startup and journals

Default target was `graphical.target`; LightDM was active. Xorg864 ran with
`-nolisten tcp`, session884 and Openbox927 started, and launcher932 progressed
from its isolated version probe to real Mixxx964. The latter used the dedicated
state directory, fullscreen option and both synthetic fixture paths.

The native log recorded `Running Mixxx` at guest17:28:13, DeckOS skin loading at
17:28:15, and successful PortAudio stream start at17:28:18. Software OpenGL was
Mesa llvmpipe4.5. Audio configuration was48kHz/1024frames; the reported21.3333ms
latency is a backend value, **not measured end-to-end latency**. Warnings included
no engine `SCHED_FIFO` and `VisualPlayPosition` transport-offset warnings for both
decks. Logs alone do not prove stopped deck state, correct GUI rendering, or
successful two-deck playback; those checks belong to separate GUI/PCM evidence.

`systemd-analyze cat-config systemd/journald.conf` showed the installed
`40-deck-os.conf` after the base configuration: persistent compressed per-user
journals,32MiB system retention request,4MiB files/eight files,8MiB runtime fallback,
seven-day retention,1000messages/30seconds rate limit and disabled forwarding.
The `deck` user successfully read captured session output with
`journalctl -b -t deck-os-session --no-pager`. Persistent `system.journal` and
`user-1001.journal` were each4194304bytes. User-visible `--disk-usage` reported4.0MiB;
it does not include all root-visible journal data. Sustained rotation, rate-limit
loss, full-disk behavior and crash recovery were not exercised. Mixxx's native
file log remains a separate retention policy.

## Privilege and listening-service snapshot

`id` reported UID/GID1001, with only supplementary audio, video, input and render
groups. `passwd -S deck` reported `L` (locked); no password hash was requested or
printed. Password locking does not disable the deliberately configured local
console/graphical autologin or rule out other authentication mechanisms.

Both `ssh.service` and `ssh.socket` reported masked/inactive. `ss -lntu` showed
no TCP listeners at that instant. UDP listeners were wildcard IPv4/IPv6 port5353
and wildcard ports35232/47650. Avahi reported active. Unprivileged socket output
did not identify process ownership, so the ephemeral ports are not attributed.
This is a guest snapshot, not a host-network inspection, firewall audit, external
reachability test or claim of no network exposure. Physical-network behavior,
remaining service necessity, operator privilege paths and release threat review
remain separate work.

## Lead GUI and captured audio acceptance

The lead used the loopback noVNC viewer for this exact Pi-QEMU run. The image reached the 800×480 Deck OS performance screen unattended, with bright near-white scrolling/overview beat bars, no header branding and no touch Cue/Play controls. Both fixtures initially showed approximately −16 seconds. With application focus, native `d`/`l` transport advanced the two remaining times to −11.42/−11.45 seconds and moved both waveforms.

Browse retained the dark Sources palette and actual native key values/compatibility indicators. Playlists displayed its dark empty state rather than the stock help page. Folders displayed the dark native Quick Links, Removable Devices and filesystem hierarchy. Search→KEYS→123→1/2/8→DONE produced the query `128` and only the deck 2 fixture. The lead returned to Performance afterward. Some rapidly batched viewer clicks did not change the page; a held pointer click did. No cause, physical-touch responsiveness or Pi frame-rate result is inferred from that emulator input observation.

The fixed live-capture snapshot is `build/validation/candidate-n2/audio-snapshot.wav` (41,361,408 bytes). Only its RIFF/data lengths were repaired; the live original and PCM samples were unchanged. The reproducible signal check is:

```sh
python3 scripts/analyze-poc-capture.py build/validation/candidate-n2/audio-snapshot.wav \
  --start 75.75 --end 88.5 --expect both
```

| Check | Result |
|---|---:|
| Format | 48 kHz stereo PCM16 |
| Overall RMS | 0.12344934459182309 |
| 220 Hz projection RMS | 0.035327279474581585 |
| 330 Hz projection RMS | 0.038028058448350666 |
| Presence threshold | 0.02468986891836462 |
| Near-clipping samples | 0 |
| Aggregate fixture signal check | PASS, both decks |
| Repaired snapshot SHA256 | `1b0c40f05996625a41cdc9875e836255905dcb2ad6f1f7b9d443eb77cbc44093` |
| Unmodified PCM SHA256 | `026f194f6f9a7e542a24c21f4c99a275ec23d602994340609565f47f996004e8` |

The full analysis and snapshot audit are `audio-check.json` and `audio-audit.json` alongside the snapshot. This is aggregate tone presence over the selected interval, not continuous dropout-free playback, host-speaker listening, audio quality, latency, headphone isolation or physical hardware acceptance. The emulator remains running on its disposable overlay; the raw backing image is unchanged. This candidate is accepted only for the observed emulator boot, UI, mask and fixture-signal subset.
