# Feature requirements
P0 = feasibility milestone; V1 = intended public release; V1.1 = follow-up; V2 = future. Upstream availability does not imply integration is complete.

## Audio and performance
| ID | Requirement | Priority |
|---|---|---|
| A01 | Two independent decks; play, pause, cue, seek, load | P0 |
| A02 | Four decks and independent layers for GRV6 | V1 |
| A03 | Manual beatmatching, jog nudge/scratch, pitch fader and takeover | P0 |
| A04 | Pitch range ±6/10/16% and wide where supported; original/current BPM, pitch offset, effective range | V1 |
| A05 | Master tempo/key lock; original and effective musical key, Camelot notation | V1 |
| A06 | Three-band EQ, filter, gain, channel faders, crossfader, meters | P0 |
| A07 | Master and headphone cue routing, cue mix/level, independent preview | P0/V1 |
| A08 | Beat FX, target channel, beat division, active status | V1 |
| A09 | Manual/automatic loops, hotcues A–H, memory cues, beat jump | V1 |
| A10 | Quantize, slip, beat sync, master deck status | V1 |
| A11 | Elapsed/remaining time, beat/bar position, end-of-track warning | V1 |
| A12 | Full-width scrolling RGB/3-band/blue waveforms, zoom, beatgrid/downbeats, playhead and cue/loop markers | V1 |
| A13 | Full-track overview, track title/artist/artwork, active deck layers | V1 |
| A14 | Crossfader curve, Sound Color FX, beatgrid editing, phrase analysis | V1.1 |
| A15 | Sampler, stems, expanded effects | V2+ |

## Library and source management
| ID | Requirement | Priority |
|---|---|---|
| L01 | Detect/mount multiple USB devices automatically; support plain audio files | P0/V1 |
| L02 | Legacy Rekordbox Device Library, nested playlists, tracks and folders | P0 |
| L03 | Device Library Plus support, subject to format and upstream verification | V1 conditional |
| L04 | Import BPM, key, beatgrid, artwork, hotcue colors, memory cues and loops; preserve semantic distinctions | V1 |
| L05 | Artist/album/genre views, sortable track list, search and touchscreen keyboard | V1 |
| L06 | Key compatibility indication based on selected reference deck and actual effective key; unknown key neutral | V1 |
| L07 | Selected-track overview with labeled hotcues, memory cues, stored loops and seekable headphone preview | V1 |
| L08 | Playback history, played indicators, load protection on active decks | V1 |
| L09 | Safe eject; block while playback/preview or required reads depend on source; handle unexpected removal | V1 |
| L10 | Optional local music library, offline caches | V1 |
| L11 | Tags and Rekordbox-compatible history export | V1.1 |
| L12 | Write cue edits back to removable media only after explicit design and data safety validation | V2 |

## System and device
| ID | Requirement | Priority |
|---|---|---|
| S01 | ARM64 bootable image, kiosk startup, no visible desktop, native touchscreen | V1 |
| S02 | Automatic controller identification, audio routing and per-device settings | V1 |
| S03 | MIDI input/output, LEDs, jog calibration, layer switching, reconnect | V1 |
| S04 | Offline operation, persistence, safe shutdown/reboot, watchdog, logs | V1 |
| S05 | Wi-Fi/Ethernet configuration, SSH diagnostics (opt-in), updates and rollback | V1.1 |
| S06 | Live set recording, recording management | Beta candidate; verify recording route and storage safety |
| S07 | Pro DJ Link, Ableton Link, DMX/LJ sync, mapping editor, custom hardware, plugins, other controller brands and resolutions | V2+ |

## Settings
General: language, startup behavior, key notation. Display: brightness/theme/timeout. Waveforms: color, zoom, orientation (if useful), beat/phrase markers, overview style. Audio: sample rate, buffer size, latency and outputs. Controller: mapping, jog sensitivity, LED brightness (hardware-dependent). Playback: pitch range, quantize, auto cue, key lock, load lock. Network and System: connectivity, diagnostics, temperatures, updates, restart/shutdown. Persist validated values; avoid unsafe audio reconfiguration during playback; allow cancel/defaults. Options unsupported by hardware must be hidden or disabled with explanation.
