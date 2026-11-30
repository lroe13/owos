# Roadmap and acceptance
No fixed delivery dates; prior 9–12 week estimate was speculative. Progress depends on upstream and hardware validation.

| Milestone | Deliverable | Exit gate |
|---|---|---|
| 0.0.1 | Feasibility report, upstream engine proof and requested native UI/image development slice | DDJ-400 two decks, master/cue, real USB import, benchmark on Pi |
| 0.1.0 | Performance prototype | approved layout at 800×480, live engine state, jog and pitch response, waveform benchmark |
| 0.2.0 | Library integration | sources, playlists, track list, cue preview, load lock and safe eject |
| 0.3.0 | Standalone alpha | boots to UI, touch/encoder navigation, settings persist, safe recovery |
| 0.4.0 | GRV6 integration | tested four decks, layer controls, audio, LEDs, profile switching |
| 0.5.0 | Feature complete beta | effects, history, recording if ready, reliability and external testers |
| 1.0.0 | Public release | reproducible image, license/source, docs, supported hardware matrix and release tests |

## Quantitative targets (provisional)
| Metric | Goal | Measurement |
|---|---|---|
| Boot | <30 s | power-on to interactive ready, 5 cold boots |
| Waveforms | 60 FPS | actual presented frames/frame times during mixing, 2 and 4 decks |
| Audio buffer latency | <10 ms | configured buffer/sample rate; measure end-to-end separately |
| Track load | <1 s | analyzed tracks on specified USB, report p50/p95 |
| Continuous playback | ≥6 h | mixing, browsing, preview, FX and source changes; record thermal/load |
| Audio underruns | zero in test | engine/backend counters and audible checks |
| Library | 50k tracks | import/index, browsing/search latency, memory consumption |
| Offline | no network required | boot, browse, mix, preview and settings with network disabled |

## Test matrix
- Unit: key notation/compatibility, time/pitch display, cue/loop positions, navigation and state transitions, malformed metadata, load/eject guards.
- Integration: upstream control bindings, MIDI fixture events, LED outputs, source scanning and read-only import, persistence, hotplug and audio routing.
- Visual: screenshot comparison at 800×480 using fixed fixtures, long titles, missing artwork/metadata, all state variants and touch targets. Synthetic waveforms clearly labeled.
- Hardware: actual controller jog/pitch/scratch/FX/loop/pads, master/cue isolation, preview while playing, deck layers, disconnect/reconnect, USB unplug while loaded, unsupported/malformed library, restart and power recovery.
- Performance: baseline stock engine vs customized UI, CPU/GPU/RAM, temperature/throttling, frame timing, audio underruns with 2/4 decks and key lock/FX. Record environment and raw results. No simulated test passes count as hardware validation.
- Release: clean build, fresh SD install, offline session, docs and licensing review, known issues and rollback procedure.

## Current checkpoint — 2026-11-30

0.0.1 is **in progress, physical hardware gate open**. The pinned ARM64 application builds; the source-`b925991` image boots unattended in Pi QEMU and produces actual two-fixture output. Native performance/browser/Sources/Utility work was advanced at the owner's request through [ADR 0004](decisions/0004-native-ui-adapters.md). [Current image evidence](validation/2026-11-30-native-ui-image.md) records exact observed interactions, not all feature acceptance.

These slices cross future milestone boundaries without declaring those milestones complete. Next physical gates remain DDJ-400 two-deck operation and Main/Cue isolation, real read-only legacy export import, and Pi measurements. Source/library completeness, touch/encoder navigation, persistence/recovery and GRV6 still require their own exit gates. The [feature-status matrix](feature-status.md) maps all 34 requirement IDs to status, evidence and acceptance stage. No numerical target above has been accepted from the emulator's approximately four-minute cold startup, a configured buffer value or synthetic tests.
