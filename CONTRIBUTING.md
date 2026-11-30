# Contributing to OwOS

OwOS is a development appliance built on Mixxx, not a replacement DJ engine. Start with [README](README.md), [AGENTS.md](AGENTS.md), the [wiki index](wiki/README.md), and [approved UI references](wiki/03-ui.md). Read the applicable architecture decisions before changing an integration boundary. The first physical target is Pi 4 with an 800×480 screen and DDJ-400; GRV6 has a separate compatibility gate.

## Choose a bounded change

Use an issue to describe a reproducible defect or one milestone-sized improvement. Explain the trigger, expected behavior and acceptance test. Discuss major architecture changes before implementation. Prefer upstream Mixxx features and small UI adapters; keep DSP, decoding, controller mappings and waveform rendering upstream wherever possible.

Original mockup images and runtime captures are omitted from this source preview.
Use the textual UI specifications; do not claim visual parity from absent assets
or add replacement assets without established redistribution permission. Do not add unsupported indicators, fake device states or placeholder actions. Keep controller-first navigation and waveform readability central to UI changes.

## Work locally

Follow [development](wiki/development.md) and [image build](wiki/image-build.md) instructions for the relevant build route. The integrated UI requires the patched executable produced by this repository; a stock vendor executable cannot render the native OwOS extensions. See [ADR 0004](wiki/decisions/0004-native-ui-adapters.md).

Use a new isolated profile and original synthetic fixtures for previews:

```sh
python3 scripts/preview-ui.py --mixxx /absolute/path/to/patched/mixxx \
    --state-dir .local/contributor-preview
```

The profile directory must not already exist. Do not use your personal Mixxx database or proprietary music as test fixtures. Do not run two processes against one profile. Use disposable emulator overlays, not a mounted image or physical SD card, for software boot checks.

Run the fast checks from the repository root with Python 3.11+, Git, Bash and POSIX `sh`:

```sh
python3 scripts/check-project.py
git diff --check
```

The checker validates tracked Python, shell, XML/SVG and local Markdown links,
then runs the Python unit and appliance installer suites. Stage new files before
relying on its static checks; inspect the staged diff before committing. No
engine build, image mount or hardware access is part of this command.

| Change | Additional evidence |
| --- | --- |
| Native widget or Mixxx adapter | Build `mixxx` and `deckos-ui-test`; run focused native tests and relevant UI interactions. |
| Skin or navigation | Show the actual 800×480 interface and exercise changed controls with an isolated profile. |
| Image or session | Boot the resulting immutable image through a disposable emulator overlay; record its source and raw hash. |
| Controller, routing or latency | Follow the physical hardware procedure and record measurements. Emulator checks do not close these gates. |

For an already prepared Linux target/helper, the [native build guide](wiki/native-build-tests.md)
provides exact chroot commands for `-DDECKOS_BUILD_UI_TESTS=ON`, the
`mixxx deckos-ui-test` targets and an unprivileged offscreen test run with isolated
HOME/XDG directories. Do not run image provisioning against your workstation.
The [manual ARM64 workflow](.github/workflows/arm64.yml) is a separate optional
container build; a remote successful run has not yet been recorded. See
[CI coverage](wiki/ci.md) and [hardware validation](wiki/hardware-validation.md).

Keep native changes in `integration/mixxx/` and apply them with
`scripts/apply-mixxx-ui.py` to the pinned checkout. Do not commit an upstream
checkout or silently change the pin. When collaborating, assign one writer per
file and preserve other contributors' edits.

## Keep evidence with the change

Record the source commit, command, environment, outcome and remaining uncertainty. Identify evidence as an automated fixture test, native helper preview, full-image emulator run or physical hardware test. A host screenshot cannot substitute for Pi boot evidence; a configured audio buffer cannot substitute for measured latency. Keep failed attempts when they explain a resolved defect.

Update the relevant wiki page and decision record when behavior or architecture changes. Keep credentials, personal paths, music, databases, build caches and large images out of Git. Redact logs before sharing; retain hashes and reproduction details where appropriate.

## Review and attribution

Make focused commits that explain the intent; do not squash away useful investigation evidence merely to make the history look cleaner. In a pull request, lead with the problem and resulting behavior, then list actual checks and limitations. Request review before merging; opening a pull request is not permission to publish binaries or rewrite history.

Keep upstream notices and identify modified Mixxx files. Do not introduce dependencies or restore omitted assets without a recorded origin and compatible redistribution terms. Original OwOS contributions use [GPL-2.0-or-later](LICENSE). Preserve third-party terms and follow the [attribution inventory](THIRD_PARTY_NOTICES.md) and [release gates](wiki/release-todo.md); the whole-image redistribution audit remains open.

Follow the [code of conduct](CODE_OF_CONDUCT.md). Report exploitable vulnerabilities privately using [SECURITY.md](SECURITY.md).
