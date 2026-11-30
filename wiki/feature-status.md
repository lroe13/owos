# Feature status and acceptance coverage

Checkpoint: candidate `0.0.1-dev.20261130.2`, embedded source `17f611650525ac87d75a7b4f2ad7a18c24c8e7d1`. This matrix covers every ID in [feature requirements](02-features.md). Requirement priorities remain unchanged. A milestone column identifies the intended acceptance stage, not a completion claim.

**Tested subset** means the linked report records the stated behavior in its named environment; it does not mark the full requirement accepted. **Experimental** means implementation or upstream capability exists but integration/acceptance is incomplete. **Unsupported** means the current appliance does not provide the requirement; some rows are deliberately deferred. No complete hardware feature bundle is currently certified as supported. “Upstream” establishes source availability only.

Evidence keys: [Image](validation/2026-11-30-candidate-n2-boot.md) is the current Pi-emulator boot/UI/audio report; [Helper](validation/2026-11-30-software-ui.md) is the isolated native ARM64 UI preview; [Research](research.md) records pinned upstream findings; [UI](../ui/skins/DeckOS/README.md) describes bindings/adapters; [Hardware](hardware-validation.md) is a **not-run** procedure, never pass evidence. [ADR 0004](decisions/0004-native-ui-adapters.md) defines the current native integration.

## Audio and performance

| ID | Status | Acceptance milestone | Evidence, current subset and remaining gap |
|---|---|---|---|
| A01 | Tested subset | 0.0.1 | Image: two fixtures loaded, independent native keyboard playback/time/waveforms and both output tones. Full cue/seek/load workflow and DDJ-400 transport remain Hardware gates. |
| A02 | Experimental | 0.4.0 | UI has four native slots and selectable pairs. GRV6 independent layers, mapping and four-deck Pi performance are unverified; not a supported GRV6 mode. |
| A03 | Experimental | 0.0.1 | Research: upstream DDJ-400 mapping/engine provides jog and tempo controls. Physical nudge/scratch/takeover and beatmatching remain untested. |
| A04 | Experimental | 0.1.0–0.5.0 | UI reads current BPM, pitch offset and actual range. All requested ranges, original BPM presentation and controller behavior need acceptance. |
| A05 | Experimental | 0.1.0–0.5.0 | Native keylock/effective-key bindings exist; upstream notation available. Original/effective key semantics, Camelot display and loaded-track behavior need validation. |
| A06 | Experimental | 0.0.1 | Existing Mixxx mixing path produced Image output. Individual EQ/filter/gain/fader/crossfader/meter and physical control tests are incomplete. |
| A07 | Experimental | 0.0.1 / 0.2.0 | Preview deck and software gain/headphone controls exist. Emulator stereo output does not establish separate Main/Cue buses or preview isolation. |
| A08 | Experimental | 0.5.0 | Native effect selection/routing/status and eligible beat parameters have focused native tests. Audible effect behavior and controller operation remain unvalidated. |
| A09 | Experimental | 0.2.0–0.5.0 | Native loop-4 command and cue/loop markers reused. Full pads/beat jump/loop workflows untested; Research identifies unresolved memory-cue semantic conversion. |
| A10 | Experimental | 0.1.0–0.5.0 | Quantize/slip/sync buttons bind native controls. Timing correctness, master-deck status and controller interaction need validation. |
| A11 | Tested subset | 0.1.0–0.5.0 | Image shows advancing playback time. Beat/bar position and end-warning requirements are not fully implemented/accepted. |
| A12 | Tested subset | 0.1.0 | Image shows real scrolling/overview movement; Helper observes staged zoom Apply. Full renderer/color-mode/downbeat/marker correctness and physical FPS remain open. |
| A13 | Tested subset | 0.1.0–0.2.0 | Image shows fixture metadata/overviews; UI delegates reuse native artwork cache and pairs. Real-cover fixtures, long/missing metadata and complete layer interactions need validation. |
| A14 | Unsupported as a bundle | after 1.0.0, V1.1 | Some engine components exist upstream; crossfader-curve/Sound Color FX/grid-edit/phrase-analysis appliance workflows are not delivered or accepted. |
| A15 | Unsupported / deferred | V2+ | Samplers are disabled in this skin; stems and expanded-effects scope is excluded from this milestone. |

## Library and sources

| ID | Status | Acceptance milestone | Evidence, current subset and remaining gap |
|---|---|---|---|
| L01 | Tested subset | 0.0.1 / 0.2.0 | Image loads plain WAV fixtures. The asynchronous Sources adapter has private-bus and identity/operation tests; real mounts, automatic mounting and multi-USB acceptance remain open. |
| L02 | Experimental | 0.0.1 | Explicit source routing reuses the native legacy importer; path-containment and malformed-input tests pass. No successful real-export/nested-playlist acceptance; plain fixture loading is not Rekordbox import. |
| L03 | Unsupported | V1 conditional; no committed implementation milestone | Research found no Plus importer in the pin. Plus-only exports are not supported; require separate format/upstream decision. |
| L04 | Experimental | 0.2.0–0.5.0 | Research identifies imported fields and memory-cue/MainCue/hotcue conversion. Preservation of the requested cue/loop distinctions is not implemented or validated. |
| L05 | Tested subset | 0.2.0 | Image touch keyboard enters `128` and filters to deck 2. Actual database group views have native tests and Helper artist/album/genre observations. Physical navigation and realistic library-scale acceptance remain open. |
| L06 | Tested subset | 0.2.0–0.5.0 | Selected-reference compatibility uses native effective-key controls and upstream KeyUtils. Native tests cover rate/pitch/keylock; Helper verifies a loaded reference and neutral empty deck. Physical/controller and real-library acceptance remain open. |
| L07 | Experimental | 0.2.0 | Native preview/seekable overview exists. Labeled imported hotcue/memory/loop semantics and headphone isolation are unverified/incomplete. |
| L08 | Tested subset | 0.2.0–0.5.0 | Image LOAD D1/D2 disabled while playing; History navigation observed. History persistence, played indicators and controller-load bypass protection need broader validation. |
| L09 | Experimental | 0.2.0 | Native adapter requests guarded unmount, checks loaded players and protects system/state volumes. Actual media removal, all outstanding-read dependencies and unplug races remain Hardware gates. |
| L10 | Tested subset | 0.2.0–0.3.0 | Internal synthetic fixtures and native local database used in Image. Real local library/offline cache scale, persistence and disconnected-network behavior need validation. |
| L11 | Unsupported / deferred | after 1.0.0, V1.1 | No validated tag/history-export appliance workflow; no Rekordbox-compatible write claim. |
| L12 | Unsupported / deferred | V2 | Source writes remain disabled by default. No cue-writeback implementation or media-safety acceptance. |

## System and devices

| ID | Status | Acceptance milestone | Evidence, current subset and remaining gap |
|---|---|---|---|
| S01 | Tested subset | 0.3.0, release 1.0.0 | Image: ARM64 unattended fullscreen 800×480 boot. Real Pi display/touch calibration, interaction and fresh SD boot are untested. |
| S02 | Experimental | 0.3.0–0.4.0 | Upstream controller discovery exists; image audio fallback is not automatic per-device Main/Cue routing. Manual DDJ-400 setup is required. |
| S03 | Experimental | 0.0.1 / 0.4.0 | Research finds DDJ-400 MIDI mapping. Physical LEDs/jog/reconnect remain untested; no selected-pin GRV6 mapping acceptance. |
| S04 | Experimental | 0.3.0–0.5.0 | Persistent state paths, local logs and recovery terminal exist. Offline end-to-end sessions, safe shutdown/reboot, watchdog and power recovery are not accepted. |
| S05 | Unsupported / deferred | after 1.0.0, V1.1 | Network settings, opt-in target SSH, update/rollback product flows are not delivered. Target SSH is masked; builder SSH is separate tooling. |
| S06 | Unsupported in appliance | 0.5.0 candidate | Upstream recording availability is not integrated recording management or safe storage/routing validation. Remains conditional. |
| S07 | Unsupported / deferred | V2+ | Pro DJ Link, Ableton Link, DMX/LJ, mapping editor, custom hardware, plugins, extra brands/resolutions are outside the accepted milestone. Upstream availability does not change this. |

## Settings without feature IDs

Utility provides staged supported waveform/frame-rate/software-audio settings, Apply, Defaults and cancellation on leaving. Helper evidence covers zoom 3→4, Apply and visible ZOOM 4 after a real process restart with the unchanged saved profile. Native tests cover cancellation/defaults/failure handling; these results do not validate every setting or power-loss persistence. Language, brightness, network, controller calibration, physical device/sample-rate/buffer routing, updates and shutdown remain incomplete product workflows. Retain native administration paths where documented; do not present informational values as configurable capabilities. See [roadmap gates](06-roadmap.md) and [risks](07-risks.md).

## Adapter evidence included in candidate N2

The following adapters are included in N2. Their native/helper tests retain their original environments; the Image report establishes only its observed emulator subset. Earlier `b925991` evidence remains historical and is not retroactively changed:

| Requirements | Development change | Evidence and remaining acceptance |
|---|---|---|
| L05 | Native touch keyboard, actual grouped Artists/Albums/Genres, and dark native playlist/folder hierarchies | [Software UI checks](validation/2026-11-30-software-ui.md) cover touch search, synthetic artists/genres, populated playlists and folder presentation. Physical encoder/touch interaction and large real libraries remain open. |
| A08 | Native effect selector, channel routing, enabled state and eligible beat-unit parameters | [Native FX checks](validation/2026-11-30-hierarchy-fx.md) cover actual effect manifests and controls; controller operation and audible effect behavior remain unvalidated. |
| A12 | Bright gray beat lines at valid 100-percent renderer opacity | Native setup/draw regression and [GUI observation](validation/2026-11-30-software-ui.md); physical screen readability and frame times remain open. |
| L06 | Selected reference-deck badge and compatibility marker based on native effective-key controls | Source integration reuses `KeyUtils` and `KeyControl`. Unknown, unloaded and detuned references remain neutral. The 69-test combined run and GUI reference/neutral checks pass in the native helper; hardware and real-library acceptance remain open. |
| L01, L09 | Asynchronous UDisks2 inventory and guarded read-only FAT/exFAT mount/unmount requests | [Native test evidence](native-build-tests.md) includes private D-Bus wire round trips and simulated identity/race/error cases. No physical device, system-bus authorization or source-write acceptance is claimed. Mounting is explicit through Open; automatic mounting is not implemented. |
| L02 | Explicit source routing into the existing legacy Rekordbox importer and playlist hierarchy | Integration and truncated-input/path-containment tests are in development. No successful real-export import or metadata/cue compatibility claim. Plus-only imports remain unsupported. |
| S04 | Clock-triggered countdown with six durations and a monotonic deadline | [GUI checks](validation/2026-11-30-software-ui.md) cover 30/120 minute selection, ticking across library pages and Stop. This timer never changes playback. |

The N2 Image report now records its own boot, UI, firmware-mask and captured-output checks. Broader hardware, data-safety and release gates remain unchanged.
