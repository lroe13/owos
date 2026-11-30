# Updated native UI image: emulator boot and audio — 2026-11-30

> Publication context: this text is retained from the private development record. Referenced source commits may belong to the original development history, which is not included here. Images, recordings, local logs, test profiles and binary artifacts are not supplied in this source preview. Reported observations remain scoped to the stated revision/environment and are not new public or physical-hardware verification.

**PASS for the observed boot, UI and fixture-signal checks below.** This is software-emulator evidence, not physical hardware acceptance.

- Embedded source freeze: `b92599100a1b604f9b8747229ec53b53c4093c9f`.
- Raw image SHA256: `2c664311c6b8cc820f3d783e01a09d219e383bcd3c570857e6f703646e8ee1b6`.
- Fresh Pi QEMU run: `.cache/emulator/run.iPrm9w`, recorded host PID `41168`.

The image booted unattended into the updated 800×480 Deck OS interface. No first-run dialog or manual profile change was required. Through computer-use UI interaction, the lead pressed the native `d`/`l` keyboard transport shortcuts. Both deck times advanced from −16 seconds to approximately −13.36/−13.39, with waveform movement. Touch CUE/PLAY buttons were absent. Browse rendered dark rows and the gray Sources footer; LOAD D1/D2 were disabled while the corresponding decks were playing. This report does not claim every button or pixel-perfect reference matching. Search was also exercised in this Pi-emulator session: its dark row appeared above the table headers, and typing `128` left only the deck 2 fixture. The lead cleared the query and selected Tracks afterward. The earlier [helper observations](2026-11-30-native-ui.md) remain separately scoped. Cold UI startup took approximately four minutes under this emulator; this is not a performance acceptance measurement.

## Captured engine output

The live `.cache/emulator/run.iPrm9w/audio.wav` was read without alteration. A fixed 13,123,584-byte copy was stored at `build/validation/qemu-iPrm9w-ui-audio.wav`. Only the copy's RIFF/data length fields at offsets 4 and 40 were repaired because the live capture had not yet finalized them. PCM samples were unchanged. The analyzer read 48 kHz stereo PCM16 and checked **43.5–58.5 seconds**:

```sh
python3 scripts/analyze-poc-capture.py \
  build/validation/qemu-iPrm9w-ui-audio.wav \
  --start 43.5 --end 58.5 --expect both
```

| Signal check | Result |
|---|---:|
| Overall RMS | 0.12174178037938374 |
| Deck 1 fixture, 220 Hz projection RMS | 0.02909009573711252 |
| Deck 2 fixture, 330 Hz projection RMS | 0.05818209869983339 |
| Presence threshold | 0.02434835607587675 |
| Samples at or near clipping | 0 |
| Detected signals | Deck 1 and deck 2 |
| Analyzer result | PASS |

The aggregate interval detects both known fixture frequencies. It does not establish continuous clean output in every subwindow, dropout-free playback or end-to-end latency.

## Evidence integrity

| Evidence | SHA256 |
|---|---|
| Original fixed snapshot | `c9d4b5a268ba27aad372e2e0ea3817fb79fec767c0a2b6d47e896f3f69b53332` |
| Header-repaired snapshot | `78393f195f5ea16644b7e5644da579267a11ec8ca9fb59a37bb9256a1f89de59` |
| Unmodified PCM payload | `becd0a476be33fcff5349d5ddbbbd121547d2266ee2da235fed77f220ba2959b` |

Audit: `build/validation/qemu-iPrm9w-ui-audio-audit.json`. Signal/window details: `build/validation/qemu-iPrm9w-ui-audio-check.json`. These ignored local files identify the fixed snapshot, not the continuing live capture.

The earlier automated run passed 22 Python and 8 installer/patch tests; no new automated suite is implied by this report. The [older performance-only audio report](2026-11-30-final-image-audio.md) remains historical rather than being substituted for this run.

Physical Raspberry Pi startup/display/touch behavior, DDJ-400 MIDI and Main/Cue isolation, GRV6 compatibility, actual Rekordbox USB behavior and safe removal, host-speaker listening, measured latency, frame rate and sustained reliability remain unverified. The image is a development proof of concept, not a production-certified appliance.
