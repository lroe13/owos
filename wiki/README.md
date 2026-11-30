# OwOS documentation

OwOS is a controller-first DJ appliance project built on Mixxx, targeting Raspberry Pi 4 and an 800×480 touchscreen. This wiki brings together the product design, engineering decisions, build instructions and evidence behind the current development candidate.

**Historical local image candidate: `0.0.1-dev.20261130.2` (N2).** Its emulator boot, limited UI/audio checks and package verification are recorded. Physical Pi, controller, removable-media, routing and latency gates remain open. See the [feature status](feature-status.md) for the distinction between implemented, tested and unsupported behavior.

OwOS (OwO + OS) is the current project name; it was formerly Deck OS. Verified candidate filenames and the internal `DeckOS`/`deck-os` identifiers keep their existing names for compatibility. Historical reports and approved design references retain their recorded identity.

This publication contains source and text documentation only. It includes no appliance image, design mockups, runtime screenshots, GIFs, music or private test logs. Historical reports retain original source identities, which are not commits in this separate publication repository. Their private artifacts are not available here; follow the build instructions to produce your own results.

## Start here

| What you want to do | Where to go |
| --- | --- |
| Understand the interface | [Written UI requirements](03-ui.md), [native skin source](../ui/skins/DeckOS/README.md) and [omitted captures](media/README.md) |
| Try the development image | [Image instructions](image-build.md) and [Pi emulator guide](emulator.md) |
| Verify the candidate you have | [N2 package verification](validation/2026-11-30-candidate-n2-package.md) and [evidence index](validation/README.md) |
| Build or modify OwOS | [Development setup](development.md), [image build](image-build.md) and [native test workflow](native-build-tests.md) |
| Prepare a first hardware test | [First physical run](hardware-first-run.md), then [hardware validation](hardware-validation.md) |
| Understand the implementation | [Architecture](04-architecture.md), [Mixxx research](research.md) and [decision records](#architecture-and-decisions) |
| Contribute | [Contribution guide](../CONTRIBUTING.md), [roadmap](06-roadmap.md) and [release tasks](release-todo.md) |
| Diagnose a problem | [Troubleshooting](troubleshooting.md) and [known risks](07-risks.md) |

## Product and approved design

[Product scope](01-product.md) defines the intended standalone experience. The [feature specification](02-features.md) describes requirements; the [feature status matrix](feature-status.md) records their current implementation and evidence.

The [UI specification](03-ui.md) preserves the written requirements. Original [design references](ui/README.md) and [runtime captures](media/README.md) are omitted because publication permissions are unconfirmed. The [native skin source](../ui/skins/DeckOS/README.md) remains available to build and inspect. The [hardware targets](05-hardware.md) keep DDJ-400 and GRV6 validation separate.

## Architecture and decisions

Start with the [architecture](04-architecture.md) and [technical research](research.md). The decision records explain how the thin proof of concept developed:

1. [Reuse the stock Mixxx engine](decisions/0001-stock-engine-feasibility.md).
2. [Package a bootable proof image](decisions/0002-bootable-poc-image.md).
3. [Introduce the first native performance interface](decisions/0003-first-performance-ui.md).
4. [Use bounded native UI adapters](decisions/0004-native-ui-adapters.md).
5. [Define software completion and remaining gates](decisions/0005-software-completion.md).

[Image research](image-research.md) covers the boot foundation. The [original two-deck harness](poc.md) remains available as a separate engineering tool. The [portfolio case study](portfolio.md) explains the project and its tradeoffs.

## Validation and delivery

Use the [evidence index](validation/README.md) to find results by artifact and environment. A helper preview, a passing fixture test and an emulator boot establish different things; none certifies physical hardware.

- [N2 boot and audio observations](validation/2026-11-30-candidate-n2-boot.md) and [N2 package verification](validation/2026-11-30-candidate-n2-package.md)
- [CI checks](ci.md), [release preparation](release-process.md), [release staging](release-staging.md) and [versioning](versioning.md)
- [License inventory](license-inventory.md), [third-party notices](../THIRD_PARTY_NOTICES.md) and [security reporting](../SECURITY.md)
- [Progress history](progress.md), [changelog](../CHANGELOG.md), [release tasks](release-todo.md) and [publication audit](publication-audit.md)

## About this wiki

The versioned `wiki/` folder in this repository is the canonical documentation. Links work when browsing the repository on GitHub or a local Markdown viewer. `_Sidebar.md` and `_Footer.md` provide companion navigation; their filenames do not automatically publish or synchronize a separate GitHub Wiki. Keep documentation and evidence tied to their recorded source revisions.
