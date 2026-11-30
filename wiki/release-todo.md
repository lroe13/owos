# GitHub, portfolio and product release TODO

Baseline: 30 November 2026. This checklist reflects the current repository and [image evidence](validation/2026-11-30-candidate-n2-boot.md). Check tasks only with linked acceptance evidence. Implementation, emulator results and physical hardware results are separate statuses.

## Release gates

| Gate | What may be claimed | Requirements |
|---|---|---|
| Public development preview | Engineering project with a working emulator demo and explicit hardware limitations | Sections 1–3, 8 and 9; disclose unfinished product work |
| DDJ-400 standalone alpha | Tested Pi 4 appliance for specifically listed DDJ-400 workflows | Preview gate plus relevant tasks in 4–7 and an alpha report |
| Stable / 1.0 | Supported hardware and promised V1 workflows pass the release matrix | All applicable sections, including GRV6 under the current V1 specification |

A portfolio case study can accompany the development preview. It must not describe the current image as club-ready or hardware-certified. A DDJ-400-first alpha does not silently remove GRV6 or other V1 requirements from the stable release scope.

## Already established

- [x] Pinned Mixxx foundation and documented architecture decisions; existing DSP, track models, MIDI and waveform infrastructure reused.
- [x] Actual ARM64 build with a versioned native UI overlay and an 800×480 interface.
- [x] Pi-format image booted unattended in QEMU; updated image produced both synthetic deck signals.
- [x] Browse search and Sources-style colors exercised; helper preview verified staged waveform zoom application.
- [x] Image checksums, archive integrity, source snapshot and manual hardware procedures recorded.
- [x] Small engineering steps committed to Git; approved UI reference assets preserved.

These results do not establish all-button coverage, hardware compatibility, audio quality, latency or endurance.

## 1. P0 — Scope and accurate documentation

- [x] Define the public preview's feature list and supported / experimental / unsupported matrix. Distinguish implemented-but-untested from tested.
- [x] Reconcile the roadmap, architecture, risk register and hardware guide with ADR 0004 and the patched application. Remove stale stock-only instructions from current guidance.
- [x] Map every requirement in [02-features.md](02-features.md) to status, milestone and acceptance evidence. Decide conditional Device Library Plus and optional recording scope explicitly.
- [x] State current limitations prominently: physical hardware unvalidated, GRV6 mapping incomplete, Plus-only exports unsupported, memory-cue semantics incomplete and performance unmeasured.
- [x] Choose the public name and versioning policy: **OwOS** (OwO + OS). Preserve existing source freezes and legacy filenames; never replace image bytes under the same version.

**Done when:** README, feature matrix, roadmap and release notes describe the same product and evidence.

## 2. P0 — Licensing, provenance and repository hygiene

- [ ] Choose and add an appropriate license for original code/documentation. Original contributions now use the top-level GPL-2.0-or-later LICENSE; whole-image compatibility and redistribution clearance remain open before public binaries.
- [ ] Audit redistribution requirements for Mixxx, dependencies, OS packages, firmware, fonts, icons, mockups and controller mappings. Record versions, origins and required notices.
- [ ] Prepare the corresponding source, patches and build instructions required for binary distribution. Check the whole image, not only the OwOS archive.
- [ ] Confirm rights to publish all demo audio, artwork, screenshots and video assets. Retain original synthetic fixtures for reproducible demonstrations.
- [ ] Review full Git history and release assets for credentials, helper keys, private music/databases and personal information. Obtain approval before any necessary destructive history rewrite.
- [ ] Keep disk images and build caches outside normal Git history; distribute immutable release assets with checksums and provenance.
- [x] Explain independence from Mixxx, Pioneer DJ and AlphaTheta; credit upstream accurately and avoid implying endorsement.

**Done when:** every public artifact has reviewed licensing, source availability, provenance and private-data exposure.

## 3. P0 — Clean builds, CI and release packaging

- [ ] Rebuild from a clean checkout and fresh builder using only documented commands. Verify the full fresh path, not just the current incremental build.
- [ ] Pin/snapshot base images, package sources and toolchain inputs sufficiently to reproduce the environment. Distinguish repeatable builds from bit-for-bit reproducibility and verify any stronger claim.
- [x] Add CI for existing Python/installer tests, shell syntax, XML parsing, overlay applicability/ownership guards and documentation links.
- [ ] Add ARM64 compilation and an emulator smoke job on suitable infrastructure; separate expensive hardware/endurance checks from fast pull-request checks.
- [x] Add focused native integration coverage for navigation/search, settings Apply/Cancel/persistence, load protection and eject dependencies. The [69-test ARM64 run](native-build-tests.md) covers the adapters with native models/controls and isolated device fixtures; physical acceptance remains separate.
- [x] Automate release staging: source/upstream commits, logs, package inventory, image, supplied matching emulator boot resources, checksums, evidence and release notes. Staging/verification fixtures pass; the tool does not independently certify boot compatibility or distribution rights.
- [ ] Extract and boot the exact published compressed artifact through a fresh emulator overlay. Have another person follow the installation instructions on another machine.
- [ ] Document supported build hosts and a reproducible builder route; clearly identify current macOS-specific orchestration requirements.

**Done when:** another developer can build, run and verify the release without undocumented local state.

## 4. P1 — Complete the appliance UI and workflows

- [ ] Compare Performance, Browse, Sources and Utility against approved references at native 800×480. Track spacing, typography, alignment and color differences; pixel-perfect matching is not yet established.
- [ ] Audit every visible button/control against its engine binding. Test enabled, disabled, active, empty and error states; remove misleading controls and keep unsupported capabilities clear without instructional clutter.
- [ ] Complete controller-first navigation: encoder movement, focus, nested folders/playlists, Back, preview and deck loading without a laptop or mouse.
- [x] Add the touchscreen search keyboard; test focus, clear, cancellation, long queries and return to performance. Touch-keyboard editing and cancellation have native and GUI evidence.
- [x] Implement required artist/album/genre group views using the actual local library database. Native group tests and [synthetic GUI navigation](validation/2026-11-30-software-ui.md) pass; physical navigation and real-library scale remain open.
- [ ] Verify waveform readability, grids/downbeats, cue/loop markers, playheads, zoom and overview on the physical screen. Use the owner-requested brighter beat bars (superseding the earlier black style) and preserve the absence of touch Cue/Play buttons.
- [ ] Complete required deck information and controls: effective key, pitch ranges, master state, loop/hotcue/memory-cue distinctions, end warnings and real FX selection/routing/beat division.
- [ ] Finish release-required settings and verify restart persistence, Apply/Cancel/Defaults and safe handling of audio-device/buffer changes during playback.
- [ ] Test long/Unicode titles, missing artwork/key/BPM, empty and large libraries, unsupported media, errors and physical touch-target usability.

**Done when:** agreed workflows operate through the approved interface with real engine state, no fake values and no unexplained dead controls.

## 5. P1 — Physical Pi 4 and DDJ-400 validation

- [ ] Flash a candidate to a backed-up spare card; record exact Pi, PSU, cooling, display/touchscreen, storage and controller firmware.
- [ ] Verify cold boot, touch calibration, native resolution, offline operation and usable shutdown/reboot without desktop interaction.
- [ ] Implement/test automatic DDJ-400 identification, mapping selection and stable audio routing across reboots and USB port changes.
- [ ] Test transport, jog nudge/scratch, pitch/takeover, EQ/filter/gain/faders, cue mix/level, loops, pads, FX, browse/load and LEDs against a mapping checklist.
- [ ] Physically verify Main 1–2 / Headphones 3–4 isolation, stereo orientation and headphone-only library preview while both decks play. Meters/emulator captures do not prove routing.
- [ ] Verify playing-deck load protection from both controller and touchscreen.
- [ ] Test missing controller, disconnect/reconnect and audio-device loss/recovery without unexpected output rerouting.

**Done when:** every claimed workflow has a dated hardware report following [hardware-validation.md](hardware-validation.md).

## 6. P1 — Real USB libraries and source safety

- [ ] Implement/test removable-media discovery and mounting with least privilege and read-only source media by default. Displaying mounted volumes alone is not a complete USB workflow.
- [ ] Test real legacy Rekordbox exports, nested playlists and plain files on declared filesystems/codecs, including multiple devices, duplicate names and reinsertion.
- [ ] Compare BPM, key, grids, artwork, hotcue colors/comments, memory cues and loops against the export. Resolve or explicitly delimit semantic differences before claiming compatibility.
- [ ] Verify imported-track preview, markers and seeking; keep analysis, settings and caches on internal storage.
- [ ] Validate eject authorization and guards for decks, preview, imports and outstanding reads. Test busy volumes, failed unmount, races and changed device identity.
- [ ] Test unexpected removal, corrupt exports, missing audio, permission errors and full internal storage using backed-up fixtures; errors must not freeze audio/UI.
- [ ] Measure realistic import, browse/search and cold/warm load behavior; validate the proposed 50k-track target before advertising it.
- [ ] Verify source media remain unchanged. Keep unsupported Plus-only database import distinct from successful plain-file playback.

**Done when:** a supported export can be inserted, browsed, previewed, mixed and safely removed without source writes or misleading compatibility claims.

## 7. P1 — Performance, recovery and reliability

- [ ] Benchmark stock Mixxx versus OwOS on the actual Pi: CPU/GPU/RAM, thermals/throttling, frame times, load p50/p95 and cold boot.
- [ ] Validate provisional roadmap targets with measurements. Separate configured buffer latency from end-to-end latency; explicitly approve any acceptance-target changes.
- [ ] Complete at least six hours of mixing with browsing, loads, preview, key lock, FX and source changes; retain underrun, thermal, memory and audible observations.
- [ ] Bound logs/caches/recording storage and add useful diagnostics; verify background work does not block audio callbacks.
- [ ] Implement safe startup/crash recovery and a bounded watchdog policy; prevent endless restart loops or unexpected playback after recovery.
- [ ] Test abrupt power loss/restart, database/config recovery and incomplete imports on disposable backed-up media.
- [ ] Review privileges, services, dependencies and opt-in diagnostics; preserve locked accounts and avoid default exposed credentials/unneeded services.
- [ ] Document and test upgrade/reflash, settings backup and rollback. Automatic updates/network configuration may remain later milestones under the current roadmap.
- [ ] Run an external alpha; resolve release-blocking crashes, audio failures, data-safety bugs and broken core workflows.
- [ ] Complete GRV6's separate gate before claiming support: Linux audio/routing, mapping, jogs, LEDs, layers, four-deck performance and reconnect. Additional deck views alone are not compatibility.

**Done when:** supported configurations pass the agreed reliability matrix and remaining issues fit the release label.

## 8. P0 — GitHub presentation and contributor experience

- [x] Rewrite README around the problem, real screenshot/demo, current status, supported hardware, quick start, local artifact, architecture and limitations. Public download/publication remains gated separately.
- [x] Add CONTRIBUTING, bug/feature templates, a pull-request checklist, security reporting guidance and proportionate community expectations.
- [x] Document troubleshooting for slow QEMU boot, missing audio/controller, unsupported exports, build failures and recovery; define required bug-report evidence.
- [x] Add a changelog, known-issues list and release checklist. Separate historical experiments from current instructions.
- [ ] Test onboarding from a fresh clone; publish needed validation evidence rather than relying on ignored local paths.
- [ ] Prepare repository description, topics, social preview and release assets; check public links from a signed-out session after publication.
- [ ] Publish a development pre-release once preview gates pass; reserve stable labeling for completed product acceptance.

## 9. P0 — Portfolio case study and demo

- [x] Write the case study: user problem, hardware constraints, architecture, tradeoffs, implementation, evidence and next steps.
- [x] Clearly distinguish your work—appliance integration, UI adapters, workflows, build tooling and validation—from reused Mixxx engine functionality.
- [x] Include an architecture diagram, selected ADRs, reference-versus-implementation comparison and representative commits.
- [x] Capture clean screenshots of Performance, Browse, Sources and Utility plus playlist/folder/keyboard views; add labeled real playback and touch-search GIFs. These captures remain private and are [omitted from this source publication](media/README.md).
- [ ] Complete the full boot/browse/search/playback/settings walkthrough. The current GIFs cover playback/search, not the full sequence. Add separate physical footage when available.
- [ ] Use owned/licensed audio or synthetic fixtures; remove private paths, credentials and personal libraries from recordings.
- [x] Present measurements with test conditions and limitations. Never present emulator boot time as a Pi measurement or claim unmeasured low latency.
- [x] Explain one or two resolved engineering failures with evidence, such as search visibility or emulator boot integration.
- [ ] Add a concise portfolio card linking the case study, repository, demo and verified download; check desktop/mobile readability.
- [ ] Have another developer review quick-start usability, attribution, clarity and unsupported claims.

**Done when:** a visitor can understand the problem, your contribution, proven behavior and remaining work within a few minutes.

## Owner testing and publication inputs

The owner will run physical tests using the available hardware. Physical acceptance remains open until their results are recorded. GitHub owner supplied: `lroe13`; portfolio destination supplied: `lore13.github.io`. These spellings are preserved as supplied and must be verified before publication. The project is named **OwOS**; `owos` is the suggested repository slug, with no remote repository or website created or changed.

## Current software implementation

The touch keyboard task is covered by [native tests and GUI evidence](validation/2026-11-30-software-ui.md). Settings and rendering have native regression coverage; completion of all release-required settings remains open. The [package notice inventory](license-inventory.md) covers 990 installed packages, with explicit gaps for locally built components and source distribution. Development uses [disposable native builder overlays](native-build-tests.md); the accepted image remains immutable.

## Execution evidence — 30 November 2026

Scope and per-requirement status: [feature matrix](feature-status.md). Current architecture and hardware procedures were reconciled with ADR 0004. License, attribution and distribution gaps: [notices](../THIRD_PARTY_NOTICES.md). Fast CI implementation and local results: [CI](ci.md). Contributor/reporting guidance: [CONTRIBUTING](../CONTRIBUTING.md). Publication dependencies and limited history scan: [audit](publication-audit.md). Release steps: [process](release-process.md). Checked tasks reflect these deliverables; broader packaging, hardware and publication gates remain open.

Later implementation details and limits are tracked in the [development overlay status](feature-status.md#adapter-evidence-included-in-candidate-n2). Dated candidate naming and immutable artifacts follow the [version policy](versioning.md). Candidate N2 now has its own boot, touch-search, firmware-mask and audio report; broader hardware and publication gates remain open.

## Recommended order

1. Reconcile scope/docs and resolve licensing/provenance before public distribution.
2. Stabilize clean builds/CI; prepare an honestly labeled emulator preview and portfolio case study.
3. Validate Pi 4 + DDJ-400 audio/control basics before polishing more unsupported workflows.
4. Complete touch/controller browsing, real USB safety and required UI/settings.
5. Measure performance, finish recovery/endurance tests and run an external alpha.
6. Complete remaining V1 requirements, including GRV6; audit and publish the stable release.

Stems, streaming, cloud accounts, Pro DJ Link and a replacement audio engine remain outside this release sequence. Do not expand the current milestones to include them.
