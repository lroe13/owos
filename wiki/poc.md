# Milestone 0.0.1: stock-engine two-deck proof

This harness launches unmodified Mixxx 2.5.6. It is an engine feasibility proof, not the OwOS appliance interface or a completed milestone. The four approved 800×480 designs remain unchanged. No external audio engine, transport simulation, waveform renderer, or controller mapping is implemented here.

## Run

Use Python 3.10 or newer. Build Mixxx using [development instructions](development.md), or supply an official 2.5.6 executable. For a macOS app bundle, pass its `Contents/MacOS/mixxx` executable. The default Linux build executable is `build/mixxx/mixxx`.

From the repository root:

```sh
python3 scripts/generate-fixtures.py
python3 scripts/run-poc.py --dry-run \
  .local/fixtures/SYNTHETIC-deck-1-120bpm.wav \
  .local/fixtures/SYNTHETIC-deck-2-128bpm.wav
python3 scripts/run-poc.py --resource-path .cache/mixxx/res \
  .local/fixtures/SYNTHETIC-deck-1-120bpm.wav \
  .local/fixtures/SYNTHETIC-deck-2-128bpm.wav
```

For an installed or bundled Mixxx, replace the last command with:

```sh
python3 scripts/run-poc.py --mixxx /absolute/path/to/mixxx \
  .local/fixtures/SYNTHETIC-deck-1-120bpm.wav \
  .local/fixtures/SYNTHETIC-deck-2-128bpm.wav
```

`--full-screen` is optional. Stock skins may exceed 800×480; this is a known proof limitation, not acceptance of a desktop UI for the appliance. Select a two-deck stock layout and horizontal waveforms for baseline measurements. Do not compare synthetic waveform appearance to the approved mockups as a visual acceptance test.

The generator creates two 16-second, stereo, 44.1 kHz, signed 16-bit PCM beat tracks, nominally 120 and 128 BPM. Their distinct tones aid channel identification. They are synthetic test signals, not Rekordbox export fixtures or evidence of BPM-analysis accuracy. Peak amplitude is below -22 dBFS. Start physical output levels low. The generator refuses an existing output directory, never replaces files, and marks generated WAVs read-only. To generate another set, pass a new `--output` directory.

The launcher verifies the executable reports version 2.5.6 before launch; version text alone is not a cryptographic binary provenance check. Use the pinned build or verified official release. Each positional file is loaded into the next deck by upstream `CoreServices`; playback is started manually. The launcher does not use Auto DJ. `--dry-run` creates no state and cannot prove runtime behavior.

Settings, library database and analysis cache use `.local/poc`, separate from normal Mixxx settings. `--state-dir` accepts a new directory or one previously created by this harness. Existing unmarked directories and a symlinked settings file are refused. Automatic metadata export is disabled in initial settings; later launches reject an enabled setting rather than silently changing it. Do not launch two Mixxx instances against the same profile.

## DDJ-400 baseline setup

The [declarative profile](../profiles/ddj-400.json) records upstream evidence; the launcher does not apply or detect devices automatically. In Mixxx Preferences, enable the DDJ-400 and select the bundled **Pioneer DDJ-400** mapping. In Sound Hardware, choose the enumerated DDJ-400 for Main channels 1–2 and Headphones channels 3–4. This routing is documented by the [upstream controller manual](https://manual.mixxx.org/2.5/en/hardware/controllers/pioneer_ddj_400); verify actual channel isolation on hardware.

Begin with stopped decks and low hardware levels. Play each fixture separately, verify each channel fader and crossfader, then verify headphone cue while that deck is absent from Main. Test both decks together and jog/pitch response. Save actual sample rate, buffer, renderer, firmware and output-device details in the hardware report. Hardware master gain and headphone mixing are not software UI indicators. The physical microphone is not available for recording via USB according to upstream documentation.

The stock mapping's encoder moves selection, while press changes library focus. Its behavior is a baseline; it is not the final OwOS enter/back workflow. GRV6 is a separate milestone and has no profile here.

## Real USB source handling

Mount source USB media read-only using the [hardware procedure](hardware-validation.md) before importing it. The launcher does not mount media or enforce filesystem read-only access. File permission bits alone are not equivalent to a read-only mount. Keep the proof state on local writable storage. Do not enable automatic metadata export, use tag-writing actions, export a library, or record to source media. No script here writes a Rekordbox database.

For legacy exports, use Mixxx's built-in Rekordbox library and compare playlists, paths and cue semantics against a known export. For plain audio, browse the mounted filesystem or pass two absolute track paths. A successful synthetic WAV load does not establish USB format or Rekordbox compatibility. Keep Device Library Plus, real USB import and safe-eject acceptance pending until validated.

## Checks and evidence

```sh
python3 -m unittest discover -s tests -p test_poc.py -v
```

Harness tests check WAV format and amplitude, refusal to overwrite, command construction, settings isolation, metadata-export refusal (including malformed section headers), and invalid inputs. They do not start Mixxx, decode audio, test MIDI, render waveforms or measure latency. Local dry-run and six harness tests passed on macOS ARM64 during implementation. The initial test assumed macOS `/var` paths were canonical; its assertion was corrected to account for `/private/var` resolution, then the suite passed. Consult the progress log for subsequent real-runtime checks and hardware evidence.

Source contracts were inspected at commit `3ebac449e7e5fe2a0186596657696e87ce8b0e56`: [CLI parsing](https://github.com/mixxxdj/mixxx/blob/3ebac449e7e5fe2a0186596657696e87ce8b0e56/src/util/cmdlineargs.cpp), [startup deck loading](https://github.com/mixxxdj/mixxx/blob/3ebac449e7e5fe2a0186596657696e87ce8b0e56/src/coreservices.cpp), [configuration serialization](https://github.com/mixxxdj/mixxx/blob/3ebac449e7e5fe2a0186596657696e87ce8b0e56/src/preferences/configobject.cpp), and [metadata preference keys](https://github.com/mixxxdj/mixxx/blob/3ebac449e7e5fe2a0186596657696e87ce8b0e56/src/library/library_prefs.cpp).
