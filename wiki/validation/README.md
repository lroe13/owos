# Validation evidence

Start with the report for the exact artifact you intend to use. Reports preserve their original dates, revisions and limitations; a later repository checkout does not change what an earlier image contains. A filename containing “final” is not evidence that its artifact is current.

## Current development candidate: N2

`0.0.1-dev.20261130.2` embeds source `17f611650525ac87d75a7b4f2ad7a18c24c8e7d1`. These reports describe the current local candidate, not a published stable release or physical hardware certification.

| Report | What it establishes |
| --- | --- |
| [N2 boot and audio observations](2026-11-30-candidate-n2-boot.md) | Artifact identity, unattended Pi-QEMU boot, recorded UI/fixture-audio observations, firmware-update mask and limited exposure checks |
| [N2 package verification](2026-11-30-candidate-n2-package.md) | Local bundle checksums, source provenance and compressed-payload identity against the tested raw image |

Use the [image guide](../image-build.md) for commands and the [feature matrix](../feature-status.md) for remaining gates. Package integrity and emulator behavior do not establish physical controller support, headphone isolation, removable-media compatibility or measured latency.

## Native software, helper and host evidence

The [native build and test history](../native-build-tests.md) identifies successive build inputs and test runs, including the application build used by N2. Individual reports below cover narrower checkpoints; they are not interchangeable with image acceptance.

| Report | Scope |
| --- | --- |
| [Software UI checks](2026-11-30-software-ui.md) | Native ARM64 helper tests and observed interaction at its recorded revisions |
| [Hierarchy and FX regression](2026-11-30-hierarchy-fx.md) | Native Qt behavior and fixture/debugging evidence |
| [Beat-grid opacity](2026-11-30-beat-opacity.md) | Renderer units correction and its verification |
| [Source navigation investigation](2026-11-30-source-navigation-fixture.md) | Asynchronous fixture investigation and controller-focus regression evidence |
| [Rekordbox bridge audit](2026-11-30-rekordbox-bridge.md) | Source/lifetime review, with pending checks stated at that checkpoint; not a successful real-export import |
| [Session recovery](2026-11-30-session-recovery.md) | Host shell checks; Linux fault injection and physical checks remain explicitly unperformed |
| [Early native UI helper](2026-11-30-native-ui.md) | Earlier isolated helper rendering and interaction observations |
| [Host verification](2026-11-30-host.md) | Earlier macOS engineering and official-binary checks |

The original [runtime captures are omitted](../media/README.md) from this publication. Their historical descriptions are not public visual evidence. Silent GIF sampling was not an FPS measurement or audio acceptance test.

## Superseded images and diagnostic history

These records remain useful for traceability. Do not use their hashes, package paths or successful checks as acceptance of N2.

- [Candidate N1](2026-11-30-candidate-n1-boot.md): superseded candidate; the automatic firmware updater remained enabled.
- [Earlier native UI image](2026-11-30-native-ui-image.md): source freeze `b925991`, Pi-QEMU run `iPrm9w`.
- [Historical performance-only image audio](2026-11-30-final-image-audio.md): run `p9gqET`, before the later native browser/navigation work.
- [Diagnostic QEMU audio](qemu-diagnostic-audio.md): run `Y18uUH`, with diagnostic launcher adjustments.

## Physical validation: not yet established

The [hardware result template](hardware-result-template.md) starts at **NOT RUN**. It is a blank form, not a passing report. Follow the [first-run guide](../hardware-first-run.md) and [detailed hardware procedure](../hardware-validation.md), then create a new dated report with the exact artifact, equipment, commands, observations and failures.

Keep simulated fixtures, host checks, native helper runs, Pi emulation and physical measurements separately identified. Report an unperformed check as NOT RUN; do not infer it from another environment's result.

[Back to documentation](../README.md)
