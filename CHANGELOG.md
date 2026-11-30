# Changelog

This records development changes, not a promise of stable support. Artifact-specific acceptance is recorded in the linked validation reports. A source commit newer than an image's embedded revision does not change that image.

## 0.0.1-source-preview.1 — 2026-11-30

- First public source-only OwOS preview, derived from the local engineering snapshot identified in PUBLICATION.md.
- Excludes permission-unconfirmed design references, real-track captures, music and OS images.
- Retains build scripts, native integration sources, tests and clearly scoped engineering evidence.
- Starts separate publication history with the maintainer’s GitHub noreply identity; original local history remains intact.

## Unreleased

- Project renamed **OwOS** (OwO + OS). Current repository/documentation branding uses the new name; legacy paths, native identifiers and immutable images retain their recorded names.
- Reworked the README, documentation landing page, wiki navigation and validation index; added a source-publication handoff and current N2 setup guidance.

- Brighter near-white waveform beat bars, a clock-triggered six-duration countdown, and removal of the performance header branding.
- Touch search keyboard, real artist/album/genre groups, dark native playlist/folder views, reference-deck key indicators and native FX controls.
- Asynchronous read-only source operations with identity/eject guards, controller-focus regression fixes, native tests and reproducible staging/notice tooling.
- Mask the vendor EEPROM auto-update service in appliance installation and provisioning; the first dated candidate is emulator-only and must not be used as the physical-flash candidate.

- Contributor guidance, issue/PR templates, troubleshooting and an evidence-backed project case study.
- Production release gates remain tracked in [release readiness](wiki/release-todo.md).

## 0.0.1-dev.20261130.2 — local emulator-tested candidate

Includes the brighter beat bars, six-duration countdown, touch search keyboard, grouped library views, native hierarchy/key/FX adapters and asynchronous source-operation guards. Masks the vendor automatic EEPROM updater and retains bounded session logging. Source freeze: `17f611650525ac87d75a7b4f2ad7a18c24c8e7d1`.

Fresh emulator boot, actual touch search, dark Playlists/Folders, firmware mask and both synthetic audio signals passed their observed checks. The compressed package was fully verified against the booted raw bytes and source archive. See [artifact acceptance](wiki/validation/2026-11-30-candidate-n2-boot.md). Physical hardware, real USB exports and production reliability remain unvalidated; this is not a public stable release.

## 0.0.1 development candidate — 2026-11-30

### Added

- Pinned Mixxx 2.5.6 foundation, guarded source acquisition and a bounded native UI overlay; upstream decoder, DSP, MIDI and waveform rendering remain in use.
- Pi-format ARM64 development image, matching emulator boot resources, isolated QEMU overlays, synthetic two-deck fixtures and captured-output signal checks.
- 800×480 Deck OS performance, browser, Sources and Utility interfaces. Native adapters provide compact title/artist rows, category navigation, real mounted-storage information and staged settings application.
- Source provenance, build/package instructions and separate physical hardware procedures.

### Corrected

- Emulator startup could exceed the version probe's original 20-second limit. The appliance now allows a bounded 180-second probe in emulator mode while retaining the physical default.
- A first-run menu prompt blocked unattended startup; fresh appliance profiles suppress it.
- Search could cover the table header and remain visible in History because Mixxx skips XML connections directly on `SearchBox`. A parent-group visibility binding, reserved search row and dark native styling correct that integration.
- Performance touch Cue/Play controls were removed in favor of the requested controller-first layout; beatgrid lines use black.

### Verified scope

The earlier local image freezes source `b92599100a1b604f9b8747229ec53b53c4093c9f`. Its fresh emulator boot reached the UI unattended, both deck times/waveforms advanced, search filtered the fixture library and captured PCM contained both fixture frequencies in the checked interval. See the [exact artifact and audio report](wiki/validation/2026-11-30-native-ui-image.md). The [helper preview report](wiki/validation/2026-11-30-native-ui.md) separately records staged zoom application and search/category behavior.

### Open limits

Physical Pi startup/touch, DDJ-400 Main/Cue isolation and mappings, GRV6, real Rekordbox USB workflows, measured latency, sustained reliability, complete button coverage and pixel-perfect reference matching remain unverified. This candidate is not a production-certified DJ appliance. Earlier stock/performance-only results remain historical, not substitutes for current-image acceptance.
