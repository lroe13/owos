# Product definition
## Vision
Turn commodity DJ controllers into a standalone player with club-style workflows, using existing Pi hardware and a 7-inch 800×480 display. Main use case: manually beatmatch techno tracks, browse prepared Rekordbox USB libraries and play entire sets without a laptop, mouse or keyboard. Secondary goal: a credible open-source portfolio product with reproducible builds, documentation and real users.

## User experience principles
- Readability and waveform quality before decoration; full-width stacked waveforms, no virtual jog wheels, EQ knobs or faders duplicating hardware.
- Fullscreen browser separate from performance view; physical encoder and controller buttons first, touch second. Return to performance without interrupting playback.
- Shared navigation/list/detail/action components across browser and settings. Source selection is a browser tab, not a separate screen.
- Offline and controller-aware; automatic device detection, persistent settings, safe source handling.
- Start with DDJ-400 and existing Pi 4; GRV6 four-deck support is the intended advanced target. Pi 5 may be a fallback if measured performance demands it.

## Release scope
P0 proof: existing engine on ARM64, two decks, DDJ-400 mapping, USB library, master/cue output, readable waveforms. P1 alpha: approved UI, standalone boot, settings, browser, reliable playback. V1 public release: tested DDJ-400 and GRV6 profiles (four decks), core DJ features and release image; if GRV6 blocks release, label a DDJ-400-only release explicitly. V1.1 improvements and V2 stretch features are listed separately. No promise of perfect Pioneer feature parity.
