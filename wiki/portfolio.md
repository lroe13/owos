# OwOS: engineering case study

OwOS explores a standalone DJ appliance for Raspberry Pi 4, an 800×480 touchscreen and existing DJ controllers. This publication is a source development preview: it contains no image download, design mockups or runtime gallery. [Design references](ui/README.md) and [captures](media/README.md) are omitted because publication permissions are unconfirmed.

## Reuse a mature audio foundation

The project pins Mixxx 2.5.6 at `3ebac449e7e5fe2a0186596657696e87ce8b0e56`. Mixxx supplies decoding, mixing, transport, effects, analysis, waveform rendering, MIDI infrastructure and library models. OwOS adds a compact native XML/Qt interface, scoped UI adapters, appliance startup and development-image tooling. It does not introduce another audio engine. [ADR 0004](decisions/0004-native-ui-adapters.md) records that boundary.

The small display makes waveform readability and controller navigation central constraints. Reusable headers, waveforms, overviews and browser components share native controls. Library navigation reuses existing models; Utility stages settings through existing APIs. The [architecture](04-architecture.md) and [skin contract](../ui/skins/DeckOS/README.md) describe the implementation.

## Evidence and its limits

The retained [native test history](native-build-tests.md) and [N2 emulator report](validation/2026-11-30-candidate-n2-boot.md) document private development results. The N2 source identity is `17f611650525ac87d75a7b4f2ad7a18c24c8e7d1`; that original development commit is not a commit in this separate publication history. Reports preserve their exact artifact identities, environments and limitations. Binary images, original logs, private recordings and captures are not included here.

The recorded work includes native ARM64 builds/tests, an unattended emulator boot and synthetic-signal checks of actual engine output. It does not establish physical Pi/controller compatibility, headphone isolation, real Rekordbox export acceptance, measured latency or endurance. See the [evidence index](validation/README.md) and [feature matrix](feature-status.md) rather than treating every requirement as supported.

A concrete integration lesson came from search visibility: upstream parsing bypassed direct XML connections for the search widget. The correction placed visibility on its parent group while preserving the native search behavior. Another regression came from treating beat-grid opacity as a byte instead of a percentage; the [renderer report](validation/2026-11-30-beat-opacity.md) records the correction and verification. These are specific engineering findings, not product certification.

## Reproduce and contribute

Start with the [development guide](development.md), [two-deck harness](poc.md) and [native test workflow](native-build-tests.md). Generate synthetic fixtures or use media you are authorized to use. Record your own build identity and results; private historical evidence is not a substitute for running the checks.

Original contributions use [GPL-2.0-or-later](../LICENSE), subject to existing third-party notices. The [binary distribution review](../THIRD_PARTY_NOTICES.md) remains separate from this source preview. OwOS is independent of Mixxx, Pioneer DJ and AlphaTheta and does not imply their endorsement. The [hardware procedure](hardware-validation.md) and [release tasks](release-todo.md) identify outstanding work.
