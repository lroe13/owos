# Stage a development release

> Source-only publication: no image or binary download is provided here. Artifact paths below describe local development outputs or outputs you must build and verify yourself. Binary redistribution and physical validation remain separate gates.

`stage-release.py` creates a new output directory from explicit existing inputs. It never overwrites an earlier release, modifies the raw image, mounts a filesystem, flashes media or publishes files. It compresses and hashes the input in bounded chunks; no second uncompressed image is created.

```sh
python3 scripts/image/stage-release.py \
  --raw-image build/images/deck-os-v0.0.1-arm64.img \
  --boot-dir build/release/emulator-boot \
  --repository . \
  --source-commit b92599100a1b604f9b8747229ec53b53c4093c9f \
  --validation wiki/validation/2026-11-30-native-ui-image.md \
  --packages /path/to/captured/packages.tsv \
  --build-log /path/to/captured/build.log \
  --license-inventory build/license-inventory/license-inventory-20261130 \
  --output build/new-development-candidate
python3 scripts/image/verify-release.py build/new-development-candidate \
  --raw-image build/images/deck-os-v0.0.1-arm64.img
```

Replace illustrative package/build-log paths with real captured records. The boot directory must contain the matching kernel, initramfs, physical Pi DTB and emulator DTB. Staging checks that these files exist and records their bytes; it cannot establish their compatibility with the raw image without runtime evidence. Inputs must be regular files and paths must have no symlink components; on hosts with symlinked temporary roots, use canonical paths.

The default status is `development-candidate`. Explicit `--validated` requests `emulator-tested-development-poc`, but is refused unless the supplied report contains both the full resolved source commit and the full raw SHA256 computed during compression. This checks report identity, not the truth or completeness of its assertions: the operator must supply actual acceptance evidence. Physical hardware, latency, licensing and public distribution remain separate gates.

The exact requested Git commit is archived with its embedded Git provenance. If it resolves to HEAD, the worktree must be clean. An explicit older commit may be archived while newer work exists; only that committed tree is included. Source paths under `.git`, `.cache` or `build`, common private-key filenames and private-key headers are refused. Source archive links are also refused. This is a targeted safeguard, not a comprehensive secrets audit. The source snapshot's `upstream/mixxx.env` must provide a full Mixxx commit pin.

Output contains the compressed image, matching source archive, `SOURCE-COMMIT.txt`, `UPSTREAM-PIN.env`, four boot resources, evidence, package/build records, optional license inventory, release notes, `ARTIFACTS.json` and `SHA256SUMS`. The schema is compatible with [the release verifier](ci.md#verify-a-prepared-image-release). The stager records raw size/hash while compressing and refuses detected input changes. Stop any writer to the raw image before staging. Verify the completed package with the separate verifier, which streams decompression and compares its actual raw payload against the manifest.

An `INCOMPLETE` marker remains if staging fails after creating its new directory. Such output is not a release and must be inspected; reruns require a different new directory. Existing inputs and earlier artifacts are retained. Compression needs space for the compressed output, source and records; it does not remove older packages to make room.

Local validation uses tiny synthetic raw/boot records and real disposable Git repositories. End-to-end fixtures stage and then run the release verifier, testing default/validated status, copied license records, exact archive commit, dirty HEAD refusal, explicit old-commit handling, existing-output preservation, symlink refusal, private-key refusal and rejection of compressed input mislabeled as raw. These tests do not imply a new full-image package or boot. The accepted multi-gigabyte release was not restaged during implementation.

Candidate versions use `--version 0.0.1-dev.20261130.1`; the manifest and release
notes retain that label independently of the source commit. Staging requires and
copies `LICENSE` and `THIRD_PARTY_NOTICES.md` from the exact archived Git commit,
never from a later working tree. Older commits without these files cannot be
staged by this updated tool. Preserve previous release directories.

The image provisioner runs `scripts/image/install-notices.py` with its frozen
repository snapshot and pinned upstream checkout. It copies the project notices
and upstream `LICENSE`/`COPYING` into `/usr/share/doc/deck-os/notices`, with a
SHA256 manifest. For incremental candidate preparation, run the same command
against the mounted target's documentation directory before finalizing source
archives. Symlinks and an upstream commit different from the snapshot's pin are
refused. These copies do not replace the package copyright inventory or establish
whole-image redistribution clearance.
