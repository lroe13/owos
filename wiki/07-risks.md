# Risks and decisions
| Risk / decision | Status | Mitigation / gate |
|---|---|---|
| Mixxx integration and UI API | 0.0.1 decision recorded | [ADR 0001](decisions/0001-stock-engine-feasibility.md): integrated 2.5.6 process; [ADR 0004](decisions/0004-native-ui-adapters.md) adds versioned native UI adapters after the performance skin; QML deferred; upstream upgrades require overlay/build/retest |
| Pi 4 four-deck DSP + waveforms | untested | benchmark stock engine and UI; reduce rendering cost before considering Pi 5 |
| GRV6 Linux audio and mapping | no mapping in selected pin; hardware unverified | separate compatibility gate; DDJ-400 first |
| Device Library Plus | no importer found in selected pin | Plus-only media unsupported in proof; test future parser separately |
| Memory cue/loop distinctions | conversion verified in source | first memory cue becomes MainCue; other memory cues/loops become hotcues; preserve source semantics before claiming L04/L07 completion |
| Preview routing | open | verify dedicated preview deck/channel and headphone isolation |
| USB unplug/eject | open | read-only default; active source dependencies and failure tests |
| License/distribution | open | audit GPL and dependencies, notices, corresponding source and redistribution rights |
| Scope creep | ongoing | phase gates, no new audio engine or V2 extras before core usability |
| Four-deck views and settings | native views/staged supported settings implemented; acceptance partial | Reference pair navigation is authorized; validate actual controller capabilities and each settings lifecycle, never infer GRV6 support |

## Decisions already established by owner
800×480 display; readable Rekordbox-like waveforms are essential; show key and pitch range; fullscreen browser; preview includes cues; source selection shares browser shell and reusable components. Four visual references accepted. Controller-first club workflow using USB and both controller models.

## Decisions versus remaining questions

The implemented foundation is Mixxx 2.5.6 with native XML/C++ adapters on Raspberry Pi OS Bookworm ARM64 and Xorg/Openbox/LightDM. Those choices are recorded in ADRs 0001–0004; QML is not the current frontend. The approved references and owner-requested navigation/settings work are implemented in development form, not evidence that every feature is complete. Release dates and quantitative targets remain provisional. Full library semantics, hardware capability profiles, all waveform-mode behavior and reliable system lifecycle still need acceptance. See [feature status](feature-status.md).

See [research](research.md) for immutable source evidence. The pinned Linux ARM64 source build succeeded in the image builder. The updated native UI image also passed the explicitly recorded [Pi-emulator boot/UI/audio checks](validation/2026-11-30-native-ui-image.md); separate helper interactions have their own report. Neither establishes physical hardware behavior, latency or reliability. A fully locked Linux build environment, OwOS release licensing and bundled dependency audit remain release work, not completed claims.

## Current release blockers

No physical Pi/controller/real-export results exist. Automatic USB mounting, complete in-flight-read eject protection, unplug races, touch keyboard and device audio setup require further integration/validation. A guarded unmount button and a hidden native sidebar do not establish safe media removal or controller-first category focus. Manual Main/Cue routing remains necessary. The remaining accepted requirements must be tracked against evidence rather than inferred from upstream availability. Apt inputs are not snapshotted, so repeatable provisioning is not bit-for-bit reproducibility. License/source packaging and final artifact identity must be checked for each distributed revision.
