# ADR 0001: Pin Mixxx and prove the stock engine before appliance UI work

> Publication context: this text is retained from the private development record. Referenced source commits may belong to the original development history, which is not included here. Images, recordings, local logs, test profiles and binary artifacts are not supplied in this source preview. Reported observations remain scoped to the stated revision/environment and are not new public or physical-hardware verification.

Date: 2026-11-30. Status: accepted engineering decision for milestone 0.0.1; target hardware acceptance remains open.

## Context

Deck OS must eventually be a controller-first appliance at 800×480, with the four approved UI references preserved. The existing roadmap explicitly makes 0.0.1 a stock-engine feasibility proof and assigns the performance prototype to 0.1.0. No application code or Git repository existed at kickoff. The available development machine is macOS ARM64, not a Raspberry Pi. No controller or exported Rekordbox library has been validated in this session.

## Decision

Use unmodified Mixxx 2.5.6, commit `3ebac449e7e5fe2a0186596657696e87ce8b0e56`, as the process hosting the engine, library, mapping system and waveform renderer. The official download page identifies this as the stable release on the research date. Pin the peeled commit, not the moving 2.5 branch. Keep the upstream checkout and generated files outside tracked project source.

Provide a source acquisition/build workflow, a launcher with isolated settings, and two clearly labeled synthetic audio fixtures. The proof opens real Mixxx; it does not implement a replacement engine, simulated playback UI, headless SDK or network control service. Configure DDJ-400 audio and MIDI through upstream preferences, with an explicit hardware checklist. Do not silently auto-select potentially incorrect audio channels.

Use the existing QWidget UI for 0.0.1. Build with Qt6 and experimental QML disabled. Stock UI is a diagnostic baseline, not fulfillment of the approved appliance design. Keep every approved PNG and SVG unchanged. The next milestone must investigate a native, reusable performance view with actual engine state at 800×480, keeping the audio thread untouched.

## Alternatives

1. **Stock integrated process (selected):** preserves proven engine/control/library boundaries and minimizes maintenance. Its desktop interface is unsuitable as the finished appliance and does not establish touchscreen readability.
2. **Custom XML skin immediately:** can reuse existing widget/control bindings, but adds UI work before Pi rendering and audio feasibility are known. Evaluate in 0.1.0 against the approved references; do not assume every browser/source interaction is exposed.
3. **Experimental QML or an external frontend now:** QML is explicitly labeled experimental in the pinned CLI. An external frontend would require an unsupported embedding/control contract or new IPC and timing behavior. Neither is justified for the first proof. Reconsider through a separate ADR with a working integration spike.

## Component ownership

Reuse upstream decoding, deck transport, mixing, EQ, effects, time stretching, analysis, waveform generation/rendering, MIDI/LED infrastructure and legacy Rekordbox import wherever verified. Deck OS initially owns only reproducible orchestration, safe local fixture generation, validation procedures and evidence. Later custom work includes approved appliance presentation, source lifecycle/load/eject guards, controller-aware navigation and boot/recovery packaging. GRV6 compatibility remains a separate gate; a mapping file alone is not support certification.

## Consequences and gates

No upstream fork or audio callback changes. No automatic mounting, USB formatting, Rekordbox writes, root GUI, system service installation or release image in this step. Source media must be mounted read-only for validation; isolated Mixxx settings alone do not enforce filesystem protection.

A pinned source tree and build commands make the source workflow repeatable, but do not establish bit-for-bit reproducible binaries: distribution packages/toolchains still need a captured or immutable build environment. macOS startup does not prove Linux ARM64 dependencies, GPU support, latency, channel routing or controller behavior. Milestone 0.0.1 remains open until the existing hardware exit gates pass. See [research](../research.md), [development](../development.md), [proof](../poc.md), and [hardware validation](../hardware-validation.md).

## Evidence

- [Official stable download and beta distinction](https://mixxx.org/download/).
- [Pinned source](https://github.com/mixxxdj/mixxx/tree/3ebac449e7e5fe2a0186596657696e87ce8b0e56).
- [Experimental QML CLI declaration](https://github.com/mixxxdj/mixxx/blob/3ebac449e7e5fe2a0186596657696e87ce8b0e56/src/util/cmdlineargs.cpp#L276).
- [Upstream license](https://github.com/mixxxdj/mixxx/blob/3ebac449e7e5fe2a0186596657696e87ce8b0e56/LICENSE).
