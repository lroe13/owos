# Candidate N1: read-only Raspberry Pi QEMU boot observations

> Publication context: this text is retained from the private development record. Referenced source commits may belong to the original development history, which is not included here. Images, recordings, local logs, test profiles and binary artifacts are not supplied in this source preview. Reported observations remain scoped to the stated revision/environment and are not new public or physical-hardware verification.

This report covers the **superseded N1 candidate only**, not physical hardware or
approval to flash it. A stock automatic firmware-update service was found enabled;
N2 must correct that policy and receive its own identity and boot checks.

## Identity and environment

- Deck OS `0.0.1-dev.20261130.1`, source
  `422c807658b3b090735e173489c07ca963820414`.
- Raw SHA-256 independently computed on the host:
  `f39e1325d2af475ba2f027cf96386349d52e56496c061d8f79b81e8dfb2f8851`.
- Mixxx `2.5.6`, pinned upstream
  `3ebac449e7e5fe2a0186596657696e87ce8b0e56`.
- QEMU `raspi4b`, TCG, four virtual cores, 2 GiB; writable qcow2 session overlay.
  Boot run `.cache/emulator/run.mMGpMK`, host PID 55792. QEMU USB audio,
  keyboard and tablet; no physical DDJ or USB export device.
- Guest `6.12.25+rpt-rpi-v8`, Debian 12 ARM64. Serial autologin was unprivileged
  `deck` (UID 1001, audio/video/input/render groups); no sudo, policy changes,
  application launch, kill or fault injection was performed by this investigation.

Raw command/output transcripts are retained locally in
`build/validation/newcandidate/`: `startup-serial.txt`,
`journal-policy-serial.txt`, `firmware-journal-config-serial.txt`,
`runtime-and-firmware-serial.txt`, `boot-processes-serial.txt`,
`engine-journal-serial.txt`, `audio-engine-serial.txt`, and `raw-image.sha256`.
They are build evidence, not committed binary artifacts.

## Firmware policy finding: N1 rejected for physical-flash acceptance

Read-only `systemctl cat rpi-eeprom-update.service` returned:

```ini
[Unit]
Description=Check for Raspberry Pi EEPROM updates
After=boot-firmware.mount
[Service]
Type=oneshot
RemainAfterExit=true
ExecStart=/usr/bin/rpi-eeprom-update -s -a
[Install]
WantedBy=multi-user.target
```

`/etc/default/rpi-eeprom-update` contained
`FIRMWARE_RELEASE_STATUS="default"`. The installed updater's help text at line565
states that `-a` automatically installs bootloader and USB/VLI EEPROM updates.
Its `-s` option only skips certain default-release updates based on the current
bootloader version. It does not disable updates. The script contains an
`applyRecoveryUpdate` path which stages boot files and reports a reboot is needed
to apply the update. The service failed in this emulator; that failure does not
establish safety on a real Raspberry Pi. No EEPROM update was deliberately run
and no physical firmware behavior was tested. N2 must prevent automatic firmware
updates and verify that protection independently.

## Unattended application startup

The early boot waited for absent `dev-dri-renderD128`/`dev-dri-card0` devices.
Later `systemctl list-jobs` reported no pending jobs. LightDM PID871, Xorg877,
Deck OS session893 and Openbox941 started without serial intervention. Launcher946
started real Mixxx PID965 with the dedicated state path, fullscreen flag and both
synthetic WAV fixtures. The installed release identity matched the source above.

The readable native engine log recorded:

- `Running Mixxx` at guest time17:16:35.
- Software OpenGL4.5, Mesa llvmpipe; DeckOS skin loaded from
  `/usr/local/share/mixxx/skins/DeckOS` at17:16:38, four waveform widgets created.
- QEMU USB audio `hw:0,0` opened; PortAudio stream started at17:16:41 with48kHz
  and1024frames. Its reported21.3333ms buffer/latency value is **not measured
  end-to-end audio latency** or a physical performance result.

Warnings included unavailable JACK/ALSA enumeration endpoints, a skipped duplicate
synthetic-track insertion during initial scanning, and no real-time `SCHED_FIFO`
policy for the engine thread. This report does not classify those warnings as
hardware passes. Logs alone do not prove stopped deck state, visual correctness
or audible two-deck mixing; GUI and PCM acceptance are separate observations.

## Journal policy and readability

`SYSTEMD_PAGER=cat SYSTEMD_COLORS=0 systemd-analyze cat-config systemd/journald.conf`
showed the base `Storage=volatile` followed by the installed vendor drop-in
`/usr/lib/systemd/journald.conf.d/40-deck-os.conf`, which requests:

- Persistent, compressed, per-user journals;32MiB system use,4MiB files,eight files.
- Runtime fallback8MiB,1MiB files,eight files; seven-day retention.
- Rate limit1000messages/30seconds and no syslog/kernel/console/wall forwarding.

The journal daemon was active. After Mixxx started,
`journalctl -b -t deck-os-session --no-pager -n 18` returned its captured startup
warnings as the regular `deck` user. A permissions notice correctly limited
access to other users/system logs. `/var/log/journal` contained `system.journal`
and `user-1001.journal`, each4194304bytes. `journalctl --disk-usage` reported4.0MiB
in the caller's visible journal scope; that is not the combined root-visible
footprint. The native Mixxx log was also readable and owned by `deck`.

This confirms deployment, daemon activity, persistent journal files and user
readability. It does not test retention under sustained load, disk exhaustion,
rate-limit loss, crash recovery, audio blocking behavior, or an exact storage cap.
The separate upstream Mixxx file log remains outside the journal's limits.

## Lead GUI and captured output

The lead observed the updated 800×480 interface in this exact Pi-QEMU run, including bright near-white beat bars and no touch Cue/Play buttons. Native keyboard `d` and `l` started both synthetic decks; their remaining times advanced from approximately −16 to −11.25/−11.28 seconds, with moving waveforms. The clock menu showed all six durations, and choosing 30 minutes displayed a ticking countdown at the top left (`00:29:56` observed).

A fixed copy of the live WAV was stored at `build/validation/newcandidate/audio-snapshot.wav`; only the copy's RIFF/data lengths were repaired. The original capture was not changed. The analyzer passed the 337.75–352.25 second interval at 48 kHz stereo PCM16: RMS 0.1226835581, 220 Hz projection 0.0740639766, 330 Hz projection 0.0511628459, presence threshold 0.0245367116, zero near-clipping samples. Both fixture signals were detected. Audit and full window results are `audio-audit.json` and `audio-check.json` alongside the snapshot. This aggregate signal check does not establish dropout-free output, audible quality, measured latency or hardware routing.

After these observations the lead stopped only the disposable N1 emulator through QMP. Its raw image remains unchanged. N1 is retained as emulator evidence; it is not the physical-flash candidate because of the enabled vendor EEPROM updater described above. A new candidate must mask that service and receive separate boot verification.
