# Fast repository checks

Run from a Git checkout with Python 3.11 or newer, Git, Bash and POSIX `sh` available:

```sh
python3 scripts/check-project.py
```

The command checks tracked files only, so add new files to Git before relying on its static checks. It parses Python without executing provisioning scripts, checks shell syntax including extensionless appliance launchers, parses XML/SVG including the skin and approved reference assets, and checks local Markdown link targets. It then runs the Python unit suite and installer/profile fixture suite. Failures print the offending path or test and return a nonzero status; both test suites still run when a static check fails.

Documentation checks cover inline links/images and reference definitions. Fenced/inline code examples, URL schemes, fragment-only links, absolute host paths and variable templates are ignored. URL-encoded relative paths are supported. Heading anchors, remote availability, HTML links and full CommonMark edge cases such as nested parentheses in destinations are outside this lightweight check. A link must resolve within the repository and exist; external symlink targets fail. The link-checker tests exercise missing targets, reference links, code examples and escaping symlinks.

The GitHub Actions workflow at `.github/workflows/checks.yml` runs on pushes, pull requests and manual dispatch using Ubuntu 24.04 and Python 3.11. It uses read-only repository permissions, does not persist checkout credentials, and requires no repository secrets. It does not publish artifacts, install engine dependencies, mount images or flash devices. Actions are pinned to verified commit IDs; updates should check the official [checkout repository](https://github.com/actions/checkout) and [setup-python repository](https://github.com/actions/setup-python), then rerun this command. GitHub's [Python workflow guide](https://docs.github.com/en/actions/tutorials/build-and-test-code/python) documents the runner setup pattern.

Local verification on 2026-11-30 passed 26 Python tests, including real disposable-Git overlay ownership tests, and 8 installer/profile fixture tests. Static parsing also passed. This was a host invocation of the same script; a remote GitHub Actions run has not yet been observed. Fixture tests mock ownership and target roots; they are not actual image installation, DSP, audio routing or hardware results.

ARM64 compilation remains a separate evidence-producing image build described in [image-build.md](image-build.md). The native helper build and emulator checks remain separate from these fast checks. The manual ARM64 container job described below is implemented but has not yet run remotely; it is not a passed acceptance gate.

## Pinned workflow actions

On 2026-11-30, `git ls-remote` against the official repositories resolved `refs/tags/v4` for `https://github.com/actions/checkout.git` to `11d5960a326750d5838078e36cf38b85af677262`, and `refs/tags/v5` for `https://github.com/actions/setup-python.git` to `a26af69be951a213d495a4c3e4e4022e16d87065`. These verified commit IDs are the workflow pins; they are not claims to use the newest major release.

## Verify a prepared image release

```sh
python3 scripts/image/verify-release.py build/release \
  --raw-image build/images/deck-os-v0.0.1-arm64.img
```

This read-only command verifies `SHA256SUMS`, artifact sizes and hashes, required boot resources, the source commit file and the Git archive's embedded commit. It streams XZ decompression in bounded chunks and compares the resulting raw size and SHA256 with `ARTIFACTS.json`. The optional raw-image argument additionally hashes an existing raw file. It creates no extracted image and never mounts or boots one. Paths escaping the release directory and symlinked release files are rejected; the source archive is inspected without extraction. Checksums establish internal consistency, not an authenticated publisher signature.

The fast suite includes tiny release fixtures covering corruption, mismatched source provenance, wrong raw payload hashes, wrong sizes and path/symlink refusal. Large real-image verification is a separate explicit command, so ordinary pull requests do not require multi-gigabyte artifacts. It does not substitute for an independent tester's extracted-image boot or hardware acceptance.

Actual artifact verification on 2026-11-30 completed with exit status 0: 14 checksum entries and 7 manifest artifacts passed; source commit `b92599100a1b604f9b8747229ec53b53c4093c9f` matched the Git archive. The compressed XZ stream decompressed successfully and its raw payload matched the manifest's size (8,589,934,592 bytes) and SHA256 `2c664311c6b8cc820f3d783e01a09d219e383bcd3c570857e6f703646e8ee1b6`. The separately supplied existing raw image matched too. No extracted image copy was created. The observed command output is retained locally at `.cache/release-verification-final.log`.

After integration of the release verifier and later safety fixtures, the lead's final combined run passed 32 unit tests plus 11 installer/profile tests (43 total), with static checks covering 18 Python files, 13 shell scripts, 15 XML/SVG files and 46 Markdown files. This supersedes the earlier 26+8 local checkpoint above; it still does not assert a remote GitHub Actions run.

## Manual ARM64 compile workflow

`.github/workflows/arm64.yml` runs only through `workflow_dispatch`. It requests the official `ubuntu-24.04-arm` hosted runner and an ARM64 Debian Bookworm container, compiles the pinned engine/overlay using the existing provisioning recipe, then builds and runs `deckos-ui-test` offscreen as the unprivileged `deck` user with isolated HOME/XDG directories. The container-only wrapper is `scripts/ci/build-arm64.sh`; it refuses normal host execution. Provisioning changes the disposable container root, not a release image. No emulator image is created or published.

GitHub's [runner reference](https://docs.github.com/en/actions/reference/runners/github-hosted-runners) documents the ARM64 label. The [official Debian image listing](https://hub.docker.com/_/debian) identifies `bookworm-20261123`. Actual Docker Registry manifest retrieval on 2026-11-30 resolved its index to `sha256:1d04200c2ece1d4d75a2a6f8e11ebce7d86a2ae28b34bb2c9cbb3ee9f4953e75` and the Linux ARM64 manifest to `sha256:4184f9eb21de4caff3f5437c44cabdd00732da98610ea65135159cba2d9d31dc`. The manifest bytes were SHA256-checked and its configuration confirmed `linux`/`arm64`; only metadata was fetched locally, not image layers. The latter digest is pinned in the workflow.

`git ls-remote https://github.com/actions/upload-artifact.git refs/tags/v4` resolved to `ea165f8d65b6e75b540449e92b4886f43607fa02`, the pinned evidence-upload action. Checkout uses the previously verified pin. The job has read-only permissions, no repository secrets, two build jobs, a 120-minute timeout and 14-day log retention. It uploads build/test logs, GTest XML, package versions, CMake and source/overlay records only. It does not upload binaries or publish a release. A manual full native build consumes runner time and storage; consider the repository's Actions plan and concurrent work before dispatching.

Local shell syntax and the host-refusal guard passed. The actual ARM64 helper has passed 17 native Qt tests in the incremental target build, but this is not a clean container build. This workflow has not been dispatched or observed remotely, and its first clean hosted build remains a gate. Debian image bytes are pinned; subsequent apt repository package resolution is not snapshotted, so bit-for-bit reproducibility is not claimed.

## Current local fast-check checkpoint

After the notice installer and session-recovery checks were added, `python3 scripts/check-project.py` passed 46 Python tests and 11 installer/profile tests (57 total). Static checks covered 23 Python, 16 shell, 16 XML/SVG and 60 Markdown files. The run used the working source through `6534538`; subsequent documentation changes do not expand its runtime evidence. ARM64 native compilation/tests and remote workflow execution are separate gates.
