# Architecture and current implementation

The current foundation is pinned Mixxx 2.5.6 commit `3ebac449e7e5fe2a0186596657696e87ce8b0e56`, running as one integrated native process. The existing audio engine, library models, controls and waveform renderers remain authoritative. The DeckOS XML skin and bounded C++ UI adapters in `integration/mixxx` implement the requested appliance views; [ADR 0004](decisions/0004-native-ui-adapters.md) is the current UI decision. The complete skin requires this patched build, not an official unmodified binary. There is no new audio engine, external polling bridge, stable embeddable SDK assumption or QML frontend.

The diagram describes intended subsystem boundaries. An edge does not assert tested hardware support: DDJ-400 physical routing and the separate GRV6 compatibility gate remain open. See [feature status](feature-status.md) for implemented subsets and evidence.

```mermaid
flowchart TD
  C[DDJ-400 / GRV6 USB MIDI and audio] --> M[Controller mapping and engine controls]
  T[800x480 touch display] --> U[Standalone UI]
  U <--> M
  M <--> E[Mixxx deck engine DSP and renderer]
  E --> A[Linux audio backend and controller outputs]
  D[Read-only USB media] --> L[Library adapter / upstream import]
  L --> E
  L --> U
  S[Linux device and session services] --> L
  S --> M
  S --> U
```

## Boundaries
- Engine: reuse transport, resampling, time stretch, mixing, effects, analysis and waveform data/rendering; avoid duplicated timing logic.
- UI: native XML templates reuse deck headers, waveform/overview widgets and page state at 800×480. C++ adapters provide staged Utility settings, Sources, category navigation and a track-row delegate. Browser selection/loading remains native; shared category/page controls avoid duplicate registrations. QML is deferred.
- Controller: reuse the upstream DDJ-400 mapping first. Declarative profile notes describe manual audio routing, not automatic hardware validation. Four engine deck views do not imply GRV6 mapping, LEDs or layer compatibility. Automatic capability-based profile selection remains work.
- Library: mount and index off audio thread, import format-specific data, preserve source identity and cue semantics. Prefer upstream import and cached analyzed data. Store app settings/history/cache separately from USB. Handle unplug races, paths, unsupported formats and corrupted media.
- OS: Raspberry Pi OS Bookworm ARM64, Xorg/Openbox and LightDM autologin as locked, unprivileged `deck`; local logs and persistent state. The launcher stops at a recovery terminal after process exit instead of restarting indefinitely. Sources observes mounted storage and requests guarded `udisksctl` unmount; automatic mounting and comprehensive dependency/unplug handling remain incomplete. No root GUI or automatic updates during sets.

## Implementation sequence and acceptance

1. Pin and inspect upstream; build native ARM64 in the image builder. Completed development work; physical Pi benchmark remains open.
2. Package the appliance and verify boot/actual fixture audio in the Pi emulator. Recorded for source freeze `b925991` in [image evidence](validation/2026-11-30-native-ui-image.md).
3. Integrate the owner-requested reference geometry through native skin/adapters. Specific helper/image interactions have evidence; this is not full design or hardware acceptance.
4. Validate DDJ-400 routing/controls and real read-only legacy exports on Pi before closing 0.0.1; then complete the staged library, reliability and GRV6 gates.
5. Maintain minimal versioned patches, corresponding source, dependency notices and fresh-build/release verification. Package reproducibility is not bit-for-bit reproducibility while apt inputs are unsnapshotted.

## State and reliability
Use authoritative engine controls for playback, timing and pitch. UI subscribes to state and renders snapshots; commands validate deck/source state. Required future complete state machines include mount states absent, mounting, scanning, ready, unsupported/error, busy and ejecting, and controller states absent, connecting, ready, degraded and disconnected. The current adapter does not claim all these transitions are implemented. UI must never block audio. On device disconnect, report state; do not assume playback can continue when the audio interface is gone. Decide explicit safe recovery policy. Audio backend and buffer changes require stop/confirmation where needed.

## Decision history

[ADR 0001](decisions/0001-stock-engine-feasibility.md) selects pinned, unmodified Mixxx 2.5.6 with stock QWidget UI for the engine feasibility proof. This narrows the first step only; the approved standalone appliance UI remains the product target. See [verified research](research.md) and [development workflow](development.md).

The owner subsequently requested the visible performance UI in this image. [ADR 0003](decisions/0003-first-performance-ui.md) advances a thin native skin using the same engine and renderer, without a new frontend bridge or audio fork.

[ADR 0002](decisions/0002-bootable-poc-image.md) adds the bootable image and emulator adapter. [ADR 0004](decisions/0004-native-ui-adapters.md) supersedes stock-only UI assumptions with the bounded native application overlay. These authorized scope additions do not remove the original physical acceptance gates.
