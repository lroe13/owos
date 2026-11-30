<div align="center">

# OwOS

**Standalone DJ software. Controller-first by design.**

Built on Mixxx · Targeting Raspberry Pi 4 · 800 × 480 touchscreen

[Source preview](#source-preview) · [Documentation](wiki/README.md) · [Run locally](#run-it-locally) · [Contribute](CONTRIBUTING.md)

</div>


> **Source-only development preview — v0.0.1-source-preview.1.** No bootable image or uncertain visual assets are distributed. Historical local Pi-QEMU checks are documented separately; physical Pi/controller, real USB-export, latency and endurance validation remain pending. [Publication scope](PUBLICATION.md).

## A DJ setup without the laptop

OwOS turns a Raspberry Pi and an existing USB DJ controller into a standalone appliance project. The touchscreen handles waveforms, library browsing and settings; the controller remains central to transport and mixing.

Mixxx supplies the audio engine, decoding, effects, controller infrastructure, track models and waveform renderer. OwOS adds the appliance session, focused native UI adapters, an 800×480 interface and reproducible build/validation tooling.

The name combines **OwO** and **OS**. This is an independent project, with no affiliation or endorsement from Mixxx, Pioneer DJ or AlphaTheta.

## Source preview

This public snapshot contains the application overlay, build tools, tests and documentation. Reference mockups and real-track screenshots/GIFs are excluded because permission to publish those visual assets could not be confirmed. Original materials and the full engineering history remain in the private working repository.

No music, OS image, firmware, private profile or helper key is included. This is a **source-only development prerelease**, not a hardware-certified appliance or binary download. [Publication scope](PUBLICATION.md) explains the snapshot and evidence boundaries.

## What is implemented

| Area | Current software |
|---|---|
| Performance | Two-deck layout, scrolling/overview waveforms, bright beat grids, tempo/key display and native deck controls. No touch Cue/Play buttons. |
| Library | Touch keyboard, search, artist/album/genre groups, native playlists/folders, artwork and selected-track preview. |
| Session | Six countdown choices, staged supported settings, Apply/Cancel/Defaults and a manual recovery terminal. |
| Sources | Asynchronous discovery and guarded read-only FAT/exFAT mount/unmount requests; real-device acceptance remains open. |
| Delivery | Pinned Mixxx source, versioned native overlay, ARM64 build route, Pi-format image, emulator launcher and verified artifact staging. |

The [feature matrix](wiki/feature-status.md) distinguishes implementation, tested subsets and unsupported features. Extra deck views do not establish GRV6 compatibility; plain-file playback does not establish Rekordbox export compatibility.

## Validation at a glance

| Checkpoint | Evidence |
|---|---|
| Pi-format emulator image | Unattended UI boot, touch search and both fixture tones in the checked interval; [N2 boot/audio report](wiki/validation/2026-11-30-candidate-n2-boot.md). |
| Native ARM64 adapters | 69 focused tests passed in the documented helper environment; [native build record](wiki/native-build-tests.md). |
| Fast project checks | 60 Python/installer checks at the latest code checkpoint; [CI scope](wiki/ci.md). Hosted ARM64 workflow results remain pending. |
| Compressed artifact | 26 checksums, 25 artifact records, source provenance and full decompressed/raw identity verified; [package report](wiki/validation/2026-11-30-candidate-n2-package.md). |
| Physical hardware | **Not yet validated.** Pi 4 + DDJ-400 is the first hardware gate; GRV6 has a separate gate. |

No configured buffer value is presented as measured latency. No emulator result certifies physical audio routing, controller behavior or sustained reliability.

## Run it locally

**There is no public image download yet.** Build instructions and the source are provided; public binary distribution still needs its [license/source review](THIRD_PARTY_NOTICES.md). Build hosts, dependencies and disk requirements are documented in the [image guide](wiki/image-build.md).

The documented Apple Silicon build route requires QEMU, Python 3.11+, the other [build prerequisites](wiki/image-build.md), network access and approximately 20 GiB free space. From a clean source checkout, choose a new output directory:

```sh
bash scripts/image/build-image-macos.sh build/local-preview
```

After a successful build, use its own raw image and matching boot resources:

```sh
bash scripts/image/run-emulator.sh build/local-preview/deck-os-v0.0.1-arm64.img \
  --boot-dir build/local-preview/emulator-boot \
  --headless --record-audio --vnc-display 9
```

Start the host viewer in another terminal unless already running:

```sh
bash scripts/image/start-viewer.sh
```

Open [localhost:6080](http://127.0.0.1:6080/vnc.html?autoconnect=1&resize=scale). Native keyboard `d` and `l` toggle decks 1 and 2 while the application has focus. Cold TCG startup can take several minutes. The emulator writes a disposable overlay; captured audio goes to a file rather than host speakers.

This source snapshot has passed the fast checks; a complete fresh image rebuild of the public snapshot has not yet been independently verified. Historical N2 reports describe a separately built local image, not an artifact included here. Package repositories remain floating, so bit-for-bit reproducibility is not claimed. Use the [first hardware run guide](wiki/hardware-first-run.md) only after building and verifying your own corrected candidate.

## Architecture

```mermaid
flowchart LR
    Session[Linux appliance session] --> App
    subgraph App[One integrated Mixxx process]
        UI[OwOS touchscreen UI] <--> Native[Native controls and library models]
        Native <--> Engine[Mixxx audio, decks, FX and rendering]
    end
    Controller[USB DJ controller target] <-.-> Engine
    Media[Read-only source media target] -.-> Native
```

Dashed connections describe the hardware workflow being validated. Audio callbacks and rendering infrastructure remain upstream; the UI integrates inside the application. See the [architecture](wiki/04-architecture.md), [integration decision](wiki/decisions/0004-native-ui-adapters.md) and [foundation research](wiki/research.md).

| Directory | Responsibility |
|---|---|
| `integration/mixxx/` | Bounded native adapters and patches against pinned Mixxx |
| `ui/skins/DeckOS/` | Shared 800×480 skin components |
| `appliance/`, `image/` | Kiosk session, target provisioning and logging policy |
| `scripts/`, `tests/` | Build, emulator, packaging and focused safety checks |
| `profiles/`, `upstream/` | Controller profile information and upstream pin |
| `wiki/` | Documentation, approved designs, decisions and validation evidence |

## Development and contribution

Start with [CONTRIBUTING.md](CONTRIBUTING.md) and the [development guide](wiki/development.md). A stock Mixxx binary cannot render the custom native widgets. The fast local entry point is:

```sh
python3 scripts/check-project.py
```

Native changes also need the [ARM64 build/tests](wiki/native-build-tests.md); image changes need an exact-artifact boot check. Use synthetic fixtures for reproducible tests and keep personal libraries, music, keys and build caches outside Git.

**Next milestones:** physical Pi/DDJ-400 validation, real USB-library acceptance and measured reliability; GRV6 remains a separate compatibility gate. Follow the [roadmap](wiki/06-roadmap.md), [release checklist](wiki/release-todo.md) and [known risks](wiki/07-risks.md).

## Project identity and license

OwOS was previously called **Deck OS**. Existing `deck-os` paths, the `DeckOS` skin/control identifiers and frozen image filenames are retained for compatibility. The verified image bytes and historical reports have not been rewritten. See [versioning](wiki/versioning.md).

Original contributions are **GPL-2.0-or-later**; dependencies and third-party assets retain their own terms. [License](LICENSE) · [Attribution](THIRD_PARTY_NOTICES.md) · [Security](SECURITY.md) · [Changelog](CHANGELOG.md)

The [maintainer publishing checklist](.github/PUBLISHING.md) covers repository metadata, source publication and the separate requirements for binary releases.
