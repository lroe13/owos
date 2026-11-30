# OwOS native interface

OwOS targets an 800×480 touchscreen with its requirements documented in `wiki/03-ui.md` (original reference images are omitted from this public snapshot). It uses the pinned Mixxx 2.5.6 audio engine, native waveforms and library models. The complete interface requires the versioned application overlay in `integration/mixxx`; an official unmodified Mixxx binary cannot load its custom navigation, Sources and Utility widgets. Apply it with `scripts/apply-mixxx-ui.py` before building. ADR 0004 records the bounded native UI integration.

The skin identifier remains `DeckOS` for compatibility; the public project name is OwOS.

## Installation and resources

Install this directory as `skins/DeckOS` under the application's complete resource directory and select it with:

```text
[Config]
ResizableSkin DeckOS
```

Use scale 1 with the application menu hidden. Keep all XML templates and `theme.qss` together. The search dropdown references the upstream Deere chevron at `skins/Deere/icon/ic_chevron_down_48px.svg`; its clear button uses compiled Mixxx resources. This skin therefore requires the normal installed Mixxx resources and is not a self-contained asset package. Do not pass this skin directory itself as `--resource-path`. The configured font is DejaVu Sans.

## Performance and navigation

The fixed canvas follows the approved performance geometry: two 390×115 headers at (6,34) and (404,34), 788×89 scrolling waveforms at y=156 and 251, 788×25 overviews at y=347 and 376, and five 154×44 navigation buttons at y=430. The buttons are SOURCE, BROWSE, DECK 1/2, DECK 3/4 and SETTINGS. Touch CUE/PLAY buttons are intentionally absent; transport is controller-first, with existing Mixxx keyboard controls available during development.

Four native decks are presented through reusable pairs 1/2 and 3/4. This is an engine/display capability, not evidence of GRV6 controller support. Metadata, tempo, key, time, pitch, effect name and routing indicators come from native controls. Empty or unknown values are not replaced with mock data. MT, Q, SLIP, SYNC and LOOP 4 issue native commands and display their actual states. Scrolling waveforms, overview seeking, cue/loop markers and black beat grids use upstream rendering and analysis. No audio callbacks or processing are replaced.

`[DeckOS],page` selects performance (0), browser (1), Utility (2) or Sources (3). `[DeckOS],deck_pair` selects 1/2 (0) or 3/4 (1). Changing pages or pairs does not stop audio. `[DeckOS],category` selects Sources, Playlists, Artists, Albums, Tracks, Folders, History or Search (0–7). Category routing remains in the native library integration.

## Browser, Sources and Utility

The browser retains one native library, its models, selection, sorting and loading paths. The upstream sidebar remains bound but hidden; the eight-item touch navigation supplies the reference layout. A presentation delegate draws actual cached cover art, bold title and artist beneath it, alongside native BPM, key and duration columns. Rows are 44px, headers 32px. The dark Sources palette and blue selection extend across the complete row. Search uses the native input and query behavior, with a separate 36px row above the table while its category is selected. Preview uses the real preview deck and overview. LOAD targets the active deck pair and is disabled while the destination is playing.

Sources lists mounted storage and actual filesystem capacity/status. OPEN routes into the native library. EJECT requests unmount through `udisksctl`, without formatting or powering off a device. Guards reject the system/state filesystem, nonremovable volumes and sources containing tracks loaded in engine players. A request or displayed status is not proof of successful physical safe removal; device and authorization behavior still require hardware validation. No Rekordbox database writing is added.

Utility stages supported waveform, frame-rate and software audio changes. APPLY updates the native factory/controls and saves configuration; DEFAULTS stages defaults for the selected supported section. Leaving discards unapplied edits. Error states remain visible if application or saving fails. Software master/headphone settings do not configure the physical DDJ-400 Main/Cue channel assignment. Informational sections do not fabricate device support.

## Evidence and limitations

Earlier native and packaged-image revisions demonstrated real two-deck fixture playback; the dated emulator audio report is `wiki/validation/2026-11-30-final-image-audio.md`. Subsequent patched helper builds have rendered the native interface, and native search filtering was observed. Those observations do not certify every later visual revision or establish physical Pi, DDJ-400, GRV6, USB eject, touchscreen calibration, latency or sustained-load results. Current verification and remaining gates belong in the wiki validation/progress records.

## Licensing

The new layout, theme, templates and native adapters are GPL-2.0-or-later project work. Integration targets Mixxx commit `3ebac449e7e5fe2a0186596657696e87ce8b0e56`, retaining upstream notices and license obligations. The skin references an installed upstream Deere icon rather than bundling or relicensing it. Mixxx's engine, widgets, cover cache and resources retain their upstream ownership and licenses.
