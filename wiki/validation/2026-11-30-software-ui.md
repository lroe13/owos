# Software UI completion checks — 30 November 2026

> Publication context: this text is retained from the private development record. Referenced source commits may belong to the original development history, which is not included here. Images, recordings, local logs, test profiles and binary artifacts are not supplied in this source preview. Reported observations remain scoped to the stated revision/environment and are not new public or physical-hardware verification.

Environment: actual patched ARM64 Mixxx 2.5.6 running as UID 1001 in a Linux helper, with an isolated synthetic-only profile and Xvfb at 800×480. Development target and helper use writable overlays; the accepted `b925991` image is unchanged. This is native software evidence, not a physical touchscreen/controller or Pi-emulator boot result.

## Native test executable

The build at `2cc3832` passed 13 native Qt/GTest checks: six Utility tests and seven search keyboard tests. [Build commands and logs](../native-build-tests.md) identify the actual environment. Utility tests exercise Apply/Cancel/Defaults, settings reload, unrelated live settings, mixer-control lifetime and save failure/retry. Keyboard tests exercise editing, numbers/punctuation, query submission/cancellation, long text, category hiding, repeated setup and teardown. No production audio callback is changed by these tests.

## GUI interaction at `da7b25e`

The installed preview identity and hashes are recorded locally at `.cache/native-builder.hn4aoF/preview-identity.txt`. The lead used computer-use interaction through the viewer:

- Selecting Search showed the native field and KEYS button without opening the panel automatically.
- KEYS opened a dark bottom keyboard while the field and upper results stayed visible.
- Tapping 123, then 1, 2 and 8, then DONE closed the keyboard and filtered to the deck 2 fixture. No host typing was used for this query.
- Reopening the panel, tapping CLEAR then CANCEL restored `128` and the deck 2 result.
- Clearing the query, opening Sources and pressing OPEN on Internal library returned to Tracks with both fixture rows.

The keyboard retained the Sources palette and the performance screen retained no touch Cue/Play buttons. Physical touch ergonomics, controller routing, real USB behavior, audio isolation and long-session performance remain outside these observations. Further controller/group-view changes require their own integrated checks.

## Countdown and library views

The later preview uses the production overlay through `14f858a`, with 52 native checks passing before launch. The lead verified these actions through the same 800×480 viewer:

- The top-left Deck OS/four-deck branding is removed. Tapping the top-right clock opens 30, 60, 90, 120, 150 and 180 minute choices.
- Choosing 120 minutes shows `02:00:00` at the top left; choosing 30 minutes shows `00:30:00` and counts down. It remains visible while switching between Playlists and Folders. Stop clears it.
- Playlists shows the actual local `SyntheticSet` playlist with two tracks and its duration. Opening it shows both fixtures; Back returns to the selected playlist.
- Folders shows the native filesystem hierarchy with dark rows instead of the stock white help page. This observation does not establish removable-media discovery or appliance-specific folder roots.
- Artists shows two synthetic artist groups. Opening the first shows only its track; Back returns to the groups. The Genres selector shows the two tracks under their actual unknown genre.
- Beat-grid lines are bright pale gray. The final opacity is 100 **percent**, the unit expected by the upstream renderer. An earlier development value of 180 incorrectly treated opacity as a byte and produced invalid-alpha warnings; that value was corrected before this observation. A native renderer regression test covers the valid range and actual setup/draw path.

The live development preview uses null audio and synthetic local metadata. These checks do not establish real exports, physical touch behavior or controller operation. The accepted image still contains its earlier source freeze; these changes require a new candidate build and boot report.

## Combined native build and restart check

The combined preview was built from `546ddba` and passed **69 native tests** before installation. Binary SHA256: `53481b71e7326d10b48cc7e5b73555fa701e3a500062615efede0c891fba388a`. The lead observed these additional GUI behaviors:

- Scrolling and overview beat colors use the brighter near-white `#f1f5f9`, with valid alpha 100. Both synthetic decks remain stopped on startup.
- Reference deck 1 shows a green badge border and compatible key indicators in the two fixture rows. Selecting empty deck 3 as reference removes those indicators; unknown/unloaded references remain neutral. Native tests separately cover actual KeyControl pitch/rate/keylock calculations.
- Albums shows two actual synthetic groups. Opening Synthetic Album 1 shows only its fixture; Back returns to the groups.
- Leaving Utility without Apply discards the staged zoom. Applying zoom 3→4 changes the performance footer to `ZOOM 4.0`.
- The helper then gracefully stopped and restarted the same isolated profile without editing it. The performance screen still displayed `ZOOM 4.0`; backend evidence reports the saved profile checksum remained unchanged across restart. This is process-restart persistence for waveform zoom, not acceptance of every setting or power-loss recovery.

Runtime PIDs were 11364 before restart and 11484 afterward. Local identity and restart evidence are `.cache/native-builder.hn4aoF/candidate-preview-identity.txt` and `candidate-restart-persistence.txt`. The [native build report](../native-build-tests.md) records the discovered asynchronous Sources focus defect and its regression fix. Null audio, synthetic metadata and the isolated helper remain the conditions; a new Pi-format candidate still needs its own boot/audio result.
