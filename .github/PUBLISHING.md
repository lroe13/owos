# Publication status and maintainer checklist

The source repository is **https://github.com/lroe13/owos**, owned by `lroe13`.
Its source-only development preview omits uncertain visual assets and all music,
OS images, firmware, private profiles and caches. GitHub private vulnerability
reporting is enabled. See [publication scope](../PUBLICATION.md).

The checklist below remains applicable to later updates and binary releases.

## Source repository

Before the owner publishes a source preview:

1. Confirm the repository slug, visibility and canonical URL. Update links only
   after that destination exists; do not invent download or build-status links.
2. Review the complete Git history and staged source for credentials, personal
   paths, logs, databases, media and third-party material. `.gitignore` does not
   remove previously tracked files or establish licensing clearance.
3. Run `python3 scripts/check-project.py` and `git diff --check`. Review the
   documented native and image evidence separately; do not present fast fixture
   tests as controller or physical Pi acceptance.
4. Review [LICENSE](../LICENSE), [third-party notices](../THIRD_PARTY_NOTICES.md),
   [security reporting](../SECURITY.md) and the
   [code of conduct](../CODE_OF_CONDUCT.md). Verify GitHub private vulnerability reporting remains enabled before inviting reports.
5. Review GitHub permissions, issue forms and Actions settings. The fast workflow
   needs no secrets. The manual ARM64 workflow consumes runner resources and has
   not yet produced an observed hosted result. Keep publishing permissions out
   of these test workflows.
6. Publish only the reviewed source snapshot. Record the actual destination and
   published commit in the project wiki.

Keep `build/`, `.cache/`, `.local/`, raw/compressed images, VM disks, helper SSH
keys, personal Mixxx libraries and track files outside the source repository.
Original mockup images and runtime screenshots/GIFs are omitted from this
source preview because publication permissions were not established. Track
files are also excluded. Do not restore those assets or attach local demo tracks
without separately established redistribution permission.

## Binary releases are a separate gate

The current locally verified package is `0.0.1-dev.20261130.2`; it masks automatic
EEPROM updates. Earlier images are historical emulator-only artifacts. The
[package report](../wiki/validation/2026-11-30-candidate-n2-package.md) records
exact source/image identities and verification, without granting binary
redistribution clearance or physical hardware certification.

Before uploading an image, close the applicable
[release gates](../wiki/release-todo.md), review complete corresponding-source
and notice obligations for all included packages/firmware, and verify the exact
staged bundle. Preserve the source commit, build provenance, checksums,
validation report and limitations. Do not reuse a version for changed image
bytes. Publishing source does not imply permission to publish an appliance image.

## Repository metadata draft

- **Display name:** OwOS
- **Repository slug:** `owos` (source preview; destination not yet configured)
- **Description:** Controller-first DJ appliance for Raspberry Pi 4, built on Mixxx with an 800×480 interface. Emulator-tested development prototype.
- **Suggested topics:** `dj`, `mixxx`, `raspberry-pi`, `arm64`, `qt`, `midi`, `touchscreen`, `open-source`
- **Homepage:** the repository documentation at `https://github.com/lroe13/owos/tree/main/wiki`.
- **Social preview:** leave unset. No screenshot, GIF or mockup assets are included
  or authorized for this publication.

Apply the metadata when creating the repository, then replace this draft with
the actual destination and settings.
