# ADR 0004: Small native UI adapters for the approved screens

> Publication context: this text is retained from the private development record. Referenced source commits may belong to the original development history, which is not included here. Images, recordings, local logs, test profiles and binary artifacts are not supplied in this source preview. Reported observations remain scoped to the stated revision/environment and are not new public or physical-hardware verification.

Date: 2026-11-30. Status: implemented engineering integration; runtime validation pending.

## Evidence and decision

The owner requested the approved screenshots' layout, removal of touch transport buttons and instructional captions, black beat grids, and functional visible controls. The stock XML skin API can implement performance geometry and engine controls, but it does not expose mounted-device cards, safe filesystem unmount, two-line title/artist rows, or staged waveform preference application. The source inspection and first native preview exposed these concrete gaps; substituting unrelated controls or fake Apply/USB states does not satisfy the request.

Keep the existing integrated Mixxx/Qt architecture and add a narrow, versioned UI overlay under `integration/mixxx`. It registers native widgets for Sources, Utility and category navigation, and a presentation delegate over Mixxx's existing track table. The original track models, selection, sorting, decoder, DSP, waveform rendering, MIDI and audio backend remain upstream. There is no external web frontend, polling bridge or replacement audio engine.

This supersedes the earlier **unmodified application binary** claim. The engine remains upstream, while the application now contains explicitly tracked UI patches against commit `3ebac449e7e5fe2a0186596657696e87ce8b0e56`. `scripts/apply-mixxx-ui.py` checks that commit and origin, rejects unrelated edits and validates managed file contents before applying the overlay. The base source archive, overlay and manifest are retained with the image.

## Boundaries

- Source information comes from mounted storage, never reference-image fixture labels or invented capacity/counts. Source opening reuses the native file browser without importing or modifying source media.
- Eject uses an asynchronous unmount request for a revalidated eligible removable filesystem. Root/home/appliance storage and sources referenced by loaded players are refused. No formatting, mounting or database write is performed by the Sources widget. Actual removable-media and privilege behavior still require hardware validation.
- Utility edits are staged. Apply uses existing Mixxx preference/control APIs and saves configuration. Back/Perform discard unapplied edits. Unsupported capabilities are shown as unavailable, never as fabricated working settings.
- The browser delegate changes presentation only and retains the native library model and load protection. Device-specific controller focus/navigation remains an explicit hardware check.
- Four native engine deck slots permit the approved 1/2 and 3/4 layer buttons to select real views. This is not GRV6 mapping validation or a Pi four-deck performance claim.

## Alternatives

A stock-skin-only implementation was faster but could not implement the requested semantics. A new QML or web frontend would introduce a broader integration boundary and duplicate existing functionality. Native adapters keep the change reviewable and localized; future upstream updates must revalidate the small patches and their tests.

## Verification

The first integrated ARM64 build compiled and linked successfully in the existing Bookworm image builder. `Mixxx 2.5.6` and library resolution checks passed. Actual Sources/Utility/delegate runtime and refreshed image acceptance are recorded separately; earlier performance-only image evidence does not validate these additions.
