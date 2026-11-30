# ADR 0003: Add the first engine-backed Deck OS performance screen

> Publication context: this text is retained from the private development record. Referenced source commits may belong to the original development history, which is not included here. Images, recordings, local logs, test profiles and binary artifacts are not supplied in this source preview. Reported observations remain scoped to the stated revision/environment and are not new public or physical-hardware verification.

Date: 2026-11-30. Status: accepted reversible implementation following the owner's explicit request to bring the UI into v0.0.1.

## Scope

The owner requested visible Deck OS UI progress rather than further stock-skin checks. The bootable image therefore includes a thin implementation of the approved 800×480 performance direction: two deck headers, stacked scrolling waveforms, overview waveforms and working transport controls. The approved reference files remain unchanged.

This supersedes the stock-interface-only scope of ADR 0001 for the shipped screen, but retains its unmodified Mixxx 2.5.6 engine. Full source browsing, safe device ejection, settings workflows, four-deck layers and GRV6 support remain separate work. Unsupported functions must not display fabricated readiness or track state.

## Approach

Use Mixxx's existing XML QWidget skin loader and native engine-connected widgets. Keep Deck OS layout, shared templates and theme in `ui/skins/DeckOS/`. Install the skin alongside upstream skins and select it through `[Config] ResizableSkin`. The engine, controller mapping loader, audio callbacks, track analysis and waveform renderer remain upstream implementations.

The alternatives are a scaled stock skin (quick proof, but not the requested visual direction) and a new QML/frontend bridge (larger integration risk and unnecessary for this slice). A native skin is reversible, runs in the already built engine and requires no audio engine fork. It is a first implementation, not a claim that the legacy skin system can satisfy every later appliance requirement.

## Verification and limits

Verify XML loading and visible rendering in the actual application, then boot the same screen from the packaged ARM64 image. Use generated fixtures and real engine transport/output for the emulator proof. Do not represent native macOS rendering as ARM64 Linux emulator evidence. Physical readability, touch interaction, DDJ-400 mapping, master/cue isolation, Pi latency and endurance remain hardware gates.

## Follow-up: functional controls and concise interface

Before the next test, the owner requested that every visible button work and that instructional captions be removed. The slice therefore expands to native library browsing/loading/preview, immediate engine-backed utility controls, working MT/quantize/slip/sync/loop buttons, and page navigation. No button is retained as a pending placeholder. Short field labels and values remain; tutorial-like captions are removed.

The browser reuses Mixxx's library and selected-track commands. Fresh image/preview profiles explicitly set `[Controls] LoadWhenDeckPlaying 0`, preserving the upstream refusal to replace a playing deck. Utility controls change existing engine controls immediately; they do not imply that a full OS/device setup workflow, safe USB ejection, or staged Apply/Defaults system exists. The earlier performance-only image remains an intermediate checkpoint until this revision is integrated and tested.
