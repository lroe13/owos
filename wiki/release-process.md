# Release preparation and publication

## Candidate preparation

1. Choose a new version under [versioning](versioning.md); list exact supported workflows and open issues. Do not reuse a published version for changed image bytes.
2. Run `python3 scripts/check-project.py` on a clean checkout. Review changes and the feature matrix against the release scope.
3. Build from the documented environment; preserve the source commit, upstream pin, toolchain configuration, package inventory and logs.
4. Collect applicable source archives and license notices under the [distribution gate](../THIRD_PARTY_NOTICES.md). Confirm rights to all public demo assets.
5. Package the image and matching emulator kernel/initramfs/DTBs. Calculate streaming SHA256 checksums and run XZ integrity checks.
6. Extract the packaged image into a new path, boot a fresh emulator overlay and record its exact checksum, boot/UI/audio evidence and failures. Keep physical acceptance separate.
7. Run the release's applicable physical controller, USB, routing and reliability matrix. A development pre-release may leave these untested if prominently declared; a stable release may not claim them as supported without evidence.
8. Ask an independent tester to follow the quick start. Resolve broken instructions and release blockers.

## GitHub draft metadata

Repository description: **Controller-first Raspberry Pi DJ appliance built on Mixxx, with an 800×480 native interface and reproducible development-image tooling.**

Suggested topics: `dj`, `mixxx`, `raspberry-pi`, `arm64`, `qt`, `midi`, `embedded-linux`, `open-source`.

For the current image, use a title such as **OwOS 0.0.1 — emulator-tested development preview**, mark it as a pre-release, and include:

- The exact embedded source commit and upstream pin, distinguishing later repository documentation from image contents.
- The compressed image, source snapshot, matching emulator boot files, checksums, build provenance, notices and acceptance evidence.
- A brief list of observed workflows, followed by untested physical hardware and unsupported USB-format limitations.
- Host requirements, cold-emulator startup expectations, disk/card sizes, extraction/run instructions and troubleshooting links.
- Attribution to the upstream engine and a clear statement of the project's own contribution.

No public repository URL is assumed until the owner supplies its destination. Avoid broken download buttons or placeholder links in public documentation.

## Publication verification

After creating a reviewed GitHub release, download its assets from a signed-out session, verify checksums and test the download instructions. Check README images, documentation links, issue forms, private vulnerability reporting availability and source/license availability. Record the published URL and immutable hashes in the progress log. Publish the portfolio card only with working repository/demo/download links.

## Rollback and corrections

Keep the previous known artifact available with its evidence. For a defective release, add a prominent warning and publish a corrected version rather than overwriting the image. Hardware recovery currently uses a backed-up settings directory and reflashing a verified image to a spare card; a production upgrade/rollback mechanism remains open. Never advise formatting or repairing a user's music USB as a recovery shortcut.
