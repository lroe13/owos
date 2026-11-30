# Physical hardware result — fill in test date and identifier

**Initial status: NOT RUN.** This is a blank reporting template, not evidence of a successful test. Copy it to a dated report; keep unperformed gates marked NOT RUN. Use PASS only for an observed result meeting the stated expectation, FAIL for a performed check that did not, and NOT RUN for omitted or blocked checks. Explain partial outcomes rather than passing a whole group.

## Artifact and equipment

| Field | Recorded value |
|---|---|
| Test date/time and tester | Not recorded |
| Environment: physical / emulator / helper | Not recorded |
| Image filename and compressed SHA256 | Not recorded |
| Raw SHA256, if verified | Not recorded |
| Embedded OwOS source revision | Not recorded |
| Repository revision used for procedure | Not recorded |
| Mixxx version/upstream commit/overlay revision | Not recorded |
| Pi model, RAM and board revision | Not recorded |
| Power supply, cooling and enclosure | Not recorded |
| microSD model and actual capacity | Not recorded |
| Display/touch model, connections, resolution/rotation | Not recorded |
| DDJ-400 firmware and USB cable/hub/port topology | Not recorded |
| Headphones, speaker/amplifier connections | Not recorded |
| Kernel, OS, architecture and renderer | Not recorded |
| Audio backend/device, Main/Cue channel assignments | Not recorded |
| Requested and accepted sample rate/buffer | Not recorded |
| Source drive/filesystem/export version | Not recorded |
| Deviations from the first-run procedure | Not recorded |

## Quick baseline

Link or attach the evidence for each row. A photograph, log or measurement should identify the tested setup; emulator captures must not be presented as physical photos/results.

| Check | Status | Actual observation / evidence |
|---|---|---|
| Image checksum and Imager verification | NOT RUN | |
| Unattended physical cold boot to OwOS | NOT RUN | |
| Full 800×480 layout and readable waveforms | NOT RUN | |
| Touch alignment, navigation and return to Performance | NOT RUN | |
| Preferences accessible; mapping manually enabled | NOT RUN | |
| DDJ-400 MIDI and four-channel audio enumeration | NOT RUN | |
| Deck 1 physical play/pause/cue | NOT RUN | |
| Deck 2 physical play/pause/cue | NOT RUN | |
| Main contains intended deck; no unintended output | NOT RUN | |
| Deck 2 Cue in headphones, absent from Main | NOT RUN | |
| Reverse-deck Cue/Main isolation | NOT RUN | |
| Left/right stereo orientation | NOT RUN | |
| Simultaneous two-deck playback | NOT RUN | |
| Pitch, jog nudge and scratch — each separately | NOT RUN | |
| Gain/EQ/filter/channel faders/crossfader — each separately | NOT RUN | |
| Headphone mix and level | NOT RUN | |
| Browse encoder/focus/load and LEDs | NOT RUN | |
| Playing-deck load protection | NOT RUN | |
| Library preview headphone-only routing | NOT RUN | |
| Approximately ten-minute baseline | NOT RUN | |
| Normal shutdown and next boot | NOT RUN | |

## Read-only USB/export checks

| Check | Status | Actual observation / evidence |
|---|---|---|
| Verified source partition identity and `ro` mount options | NOT RUN | |
| Plain-file browse/load/play | NOT RUN | |
| Legacy `export.pdb` discovery and playlist import | NOT RUN | |
| Known titles/BPM/key/grids/artwork compared with export | NOT RUN | |
| Hotcue/memory-cue/loop semantics compared separately | NOT RUN | |
| Source unchanged evidence retained | NOT RUN | |
| Safe removal after stopping all source users | NOT RUN | |

Record missing prerequisites, unsupported Plus-only export cases and any difference between a stock-browser diagnostic and the OwOS workflow. Do not pass the appliance workflow from a separate baseline.

## Measurements and later gates

| Measurement/test | Value or status | Method, duration and evidence |
|---|---|---|
| Cold boot duration | Not measured | |
| Track load times, cold/warm | Not measured | |
| CPU/memory/temperature/power warnings | Not measured | |
| Audio interruptions/underruns | Not measured | |
| Measured end-to-end latency | Not measured | |
| ≥6-hour reliability run | NOT RUN | |
| Controller disconnect/reconnect recovery | NOT RUN | |
| Unexpected media removal/error recovery | NOT RUN | |
| GRV6 compatibility (separate gate) | NOT RUN | |

Configured buffer latency is not measured end-to-end latency. A short successful baseline is not six-hour reliability acceptance. The first report may legitimately leave every later gate NOT RUN.

## Failures and reproduction

For each failure, record the initial state, exact actions, expected result, observed result, frequency, whether playback continued and any recovery attempted. Preserve the original failure before describing a workaround. Note anything changed after the baseline, including mapping, firmware, routing, package or display settings.

## Evidence inventory

List log/capture filenames, collection commands, timestamps and hashes for fixed artifacts where useful. Redact credentials and personal media paths. Keep original evidence locally; do not record to source USB media. Note missing evidence explicitly.

## Conclusion

- Gates demonstrated by this report: none yet.
- Failed or blocked gates: not recorded.
- Remaining NOT RUN gates: all until updated.
- Next smallest follow-up: not recorded.

Procedures: [first physical run](../hardware-first-run.md), [detailed hardware validation](../hardware-validation.md). Software-only comparison: [current emulator image evidence](2026-11-30-native-ui-image.md).
