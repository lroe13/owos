# Versioning and artifact identity

The project is named **OwOS**, combining OwO and OS. It was previously called Deck OS. Existing `deck-os` paths, the `DeckOS` skin/control identifiers and immutable artifact filenames remain for compatibility. A repository destination is not yet configured; naming the project does not create or publish a repository.

## Development candidates

Use `0.0.1-dev.YYYYMMDD.N` for new, separately staged development candidates while milestone 0.0.1 is under validation. Increment `N` when the image bytes or source freeze change on the same date. The current locally verified candidate is `0.0.1-dev.20261130.2`, source `17f611650525ac87d75a7b4f2ad7a18c24c8e7d1`; see the [exact package evidence](validation/2026-11-30-candidate-n2-package.md). Its earlier filenames remain unchanged. A reserved label alone is not build or acceptance evidence.

The earlier local image embeds source `b92599100a1b604f9b8747229ec53b53c4093c9f`. Later documentation does not retroactively become part of that image. Git tags and GitHub Releases identify reviewed, accurately labeled snapshots.

The existing local `deck-os-v0.0.1-arm64.img` and its compressed artifact retain their recorded hashes and source freeze. They are historical accepted emulator artifacts, not stable product releases. Do not replace their bytes with a later UI build under the same filename.

Each candidate records the full OwOS source commit, upstream Mixxx commit, base-image checksum, package inventory, build conditions and raw/compressed hashes. Boot resources belong to that exact image. Tests identify the artifact they exercise; a source-only or helper test does not validate a different image.

## Public release labels

A public development preview must satisfy the preview gate in [release TODO](release-todo.md) and disclose unsupported hardware and workflows. Use a prerelease label until its declared acceptance scope passes. A DDJ-400 alpha and a stable release have separate gates; extra deck views alone never imply GRV6 compatibility.

Release numbers describe compatibility and scope, not elapsed work. Keep the current `0.x` series for development. Use patch increments for compatible fixes, minor increments for new appliance workflows and `1.0.0` only after the applicable stable acceptance matrix passes. Update release notes and checksums together. Retain published artifacts unchanged; withdraw a defective artifact explicitly and issue a new version rather than silently replacing it.

## Updates and rollback

Current delivery is an offline image and reflash procedure. There is no automatic update agent or in-place migration guarantee. Back up internal settings and the local library database before installing another candidate. Never include music, controller credentials or private profiles in shared backups. Keep the previously validated image and its matching boot resources for rollback. Physical reflash and restoration remain owner validation tasks.
