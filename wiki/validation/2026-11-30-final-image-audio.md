# Historical performance-only image: real two-deck emulator audio

> Publication context: this text is retained from the private development record. Referenced source commits may belong to the original development history, which is not included here. Images, recordings, local logs, test profiles and binary artifacts are not supplied in this source preview. Reported observations remain scoped to the stated revision/environment and are not new public or physical-hardware verification.

Date: 2026-11-30. Emulator run: `.cache/emulator/run.p9gqET`.

This image was called “final” when this report was first written, before the requested Browser, Sources, Utility and native navigation extensions. It is now an **intermediate historical artifact**. Filenames and measured evidence below are retained unchanged for traceability. This report does not validate the later source freeze `b925991` or its new Pi-emulator run `iPrm9w`, whose acceptance is pending. The later [native helper UI evidence](2026-11-30-native-ui.md) is separate from image/audio acceptance.

**Historical PASS: both synthetic deck signals were captured from actual Mixxx in the intermediate performance-only image.** This run booted the installed application unattended. The lead clicked both PLAY buttons through the emulator GUI; both changed to PAUSE, playback times advanced to approximately −0:07.54 and −0:07.57, and waveform playheads progressed. This is separate from the earlier patched-launcher diagnostic run `Y18uUH`.

## Captured signal

The live QEMU capture `.cache/emulator/run.p9gqET/audio.wav` was read without modification. A fixed **17,571,840-byte** snapshot was saved to `build/validation/qemu-p9gqET-final-audio.wav`. The original live WAV had zero RIFF/data lengths before closure. Only those two four-byte length fields, at offsets 4 and 40, were repaired in the copy. PCM samples were unchanged. The snapshot contains **91.5197708333 seconds of PCM16, 48 kHz stereo**.

A 0.5-second RMS scan identified non-silent audio at **60.0–76.5 seconds**. The stable analysis interval was **60.5–76.0 seconds**:

```sh
python3 scripts/analyze-poc-capture.py \
  build/validation/qemu-p9gqET-final-audio.wav \
  --start 60.5 --end 76.0 --expect both
```

| Signal check | Result |
|---|---:|
| Overall RMS | 0.1224060605 |
| Deck 1 fixture, 220 Hz projection RMS | 0.0617809251 |
| Deck 2 fixture, 330 Hz projection RMS | 0.0581118049 |
| Tone-presence threshold | 0.0244812121 |
| Detected signals | **Deck 1 and deck 2** |
| Samples at or near PCM16 clipping | **0** |
| Analyzer result | **PASS**, exit 0 |

## Evidence integrity

| Evidence | SHA256 |
|---|---|
| Original snapshot before header repair | `bcab771402102236daf85ba3f8fcb7ab0823a3301ae07d94320118e7170c5dc9` |
| Header-repaired snapshot | `dbeda2cf592acf7f69a0a95f2bde466bbfcf03bf227517447a43d82b17823020` |
| Unmodified PCM payload | `dd117ddc72cf8656f04ee9741797dc5b2b34ea2803deea6c6a4444d5097e2739` |

Local audit: `build/validation/qemu-p9gqET-final-audio-audit.json`. Detailed per-window signal report: `build/validation/qemu-p9gqET-final-audio-check-0.json`. These paths contain ignored local verification evidence; the hashes describe this fixed snapshot rather than the still-growing capture.

This verifies both fixture frequencies in the emulator's captured output while the installed native Mixxx UI was playing both decks. It does not establish physical Pi audio, DDJ-400 operation, master/headphone isolation, host-speaker listening, end-to-end latency, dropout-free playback, waveform frame rate or long-session reliability. Those hardware and performance gates remain open.
