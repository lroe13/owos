# Licensing and attribution

Original OwOS contributions use GPL-2.0-or-later, as stated in [LICENSE](LICENSE). Existing third-party notices and licenses remain authoritative for their respective files. This choice does not relicense dependencies, OS packages, firmware or trademarks.

OwOS is an independent project. It is not an official Mixxx, Pioneer DJ or AlphaTheta product. Those names identify reused software and target hardware; they do not imply endorsement.

| Component | Provenance | Status |
|---|---|---|
| Mixxx 2.5.6 | `upstream/mixxx.env`, commit `3ebac449e7e5fe2a0186596657696e87ce8b0e56` | Upstream LICENSE states GPL-2.0-or-later and contains separate dependency notices. Preserve the complete upstream LICENSE/COPYING and file-level notices. |
| Native UI modifications | `integration/mixxx/`, `ui/skins/DeckOS/` | OwOS contributions; engine, models, renderer and MIDI infrastructure remain upstream. |
| Rekordbox metadata schemas | Pinned Mixxx `lib/rekordbox-metadata/` | Source research identifies EPL-1.0 declarations. Compatibility and generated-code distribution require review; not cleared by the project license. |
| Upstream icons and skin resources | Installed Mixxx resources, including Deere references | File/skin-specific terms must be inventoried before public image distribution. |
| Raspberry Pi OS, firmware and Linux packages | Verified base image plus installed packages | Multiple licenses; complete inventory and redistribution review remain open. No top-level GPL declaration overrides them. |
| Fonts and Qt/audio libraries | Target package inventory and CMake configuration | Collect package copyright files and corresponding source obligations for the actual artifact. |
| Original synthetic demo tracks | `scripts/generate-fixtures.py` | Generated tones; no third-party music required. |
| UI mockups and runtime captures | Omitted from this source preview | No original `wiki/ui/` mockup assets or `wiki/media/` captures are distributed here; asset publication permissions were not established. |
| noVNC/websockify | Pins in `scripts/image/start-viewer.sh` | Development host tools, downloaded separately; preserve their own notices if redistributed. |

## Source-preview scope

This snapshot contains source, text documentation and build recipes. It omits
original mockup assets, runtime screenshots/GIFs, track files and appliance
images. Generated synthetic tones remain available through the fixture script.
Omitting assets does not establish clearance for later image or media releases.

## Binary/image distribution gate

The development image has not completed its whole-image license audit. Before public binary distribution:

1. Collect the exact installed package list, package copyright notices, linked libraries and bundled resource licenses.
2. Resolve flagged compatibility and redistribution questions, including firmware and generated parser code.
3. Supply the applicable corresponding source and build scripts for distributed components. The OwOS Git archive alone does not cover the entire OS image.
4. Verify the OwOS source commit, pristine Mixxx archive, overlay, apply script, managed manifest and build configuration reconstruct the modified application.
5. Publish reviewed notices and source alongside immutable binary checksums.

See [release TODO](wiki/release-todo.md). This inventory records known inputs and open work; it is not a completed legal clearance.
