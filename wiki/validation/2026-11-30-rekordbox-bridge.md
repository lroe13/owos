# Legacy Rekordbox source bridge audit — 2026-11-30

> Publication context: this text is retained from the private development record. Referenced source commits may belong to the original development history, which is not included here. Images, recordings, local logs, test profiles and binary artifacts are not supplied in this source preview. Reported observations remain scoped to the stated revision/environment and are not new public or physical-hardware verification.

This is a source/lifetime review of the native bridge through `fa29e99`, against Mixxx 2.5.6 commit `3ebac449e7e5fe2a0186596657696e87ce8b0e56`. It is not a successful Rekordbox USB import or hardware acceptance result. The bridge build and its new tests are pending at this checkpoint.

## Source access and database writes

`WDeckOSSources` permits removable-source Open only after an asynchronous inventory reports the selected identity and effective `ro,nosuid,nodev,noexec` mount flags. Its explicit new mounts are limited to FAT/exFAT. The internal library remains a separate writable local source. `Library::deckOsOpenSource` relies on that caller contract; the library method itself is not a privileged mount service or independent mount verifier.

The bridge requires a readable regular `PIONEER/rekordbox/export.pdb` whose canonical path remains within the canonical source root. It repeats this presence/containment check on completion. File presence does not establish format compatibility. Every explicit open reparses the selected root; it does not reuse an import solely because another disk has the same mount path.

Pinned upstream `parseDeviceDB` opens the PDB with `std::ifstream`, reads it through the existing generated Kaitai parser, and uses the application's `DbConnectionPool` for its `rekordbox_library`, `rekordbox_playlists`, and `rekordbox_playlist_tracks` tables. The bridge uses upstream `clearDeviceTables` for replacement of the prior device entry. These are writes to Mixxx's local database, not to the export. The upstream ANLZ path also uses input streams. No new export parser, USB write, metadata exporter, formatting, repair, or firmware operation was added.

The existing image metadata-export settings and read-only mount enforcement remain necessary. The bridge does not independently prove that external processes cannot remount media, or that a disconnected/replaced device cannot change between individual reads.

## Worker and UI lifetime

The existing worker future and parser remain in use. A DeckOS import prevents feature discovery and further child activation from mutating the native device tree until completion. Pending flags also cover the interval between a worker finishing and its GUI completion slot executing. The active root remains busy until the queued completion callback clears it immediately before emitting the result. `Library::deckOsSourceBusy` participates in the Sources eject guard alongside loaded-track checks.

The hierarchy is detached from the importing feature model and disabled while the native worker builds its TreeItems. Completion uses a persistent device index and scopes the view to that device's children. An invalidated scope cannot fall back to displaying another device. Ordinary category selection clears the scope and restores enabled state.

The native feature destructor waits for discovery/import futures before its model members are destroyed. Queued completion uses the feature as its QObject context; destruction removes that callback. Library connections likewise use a receiver context. No forced cancellation of a parser or device operation was introduced. Consequently, shutdown can still wait for slow or stuck source I/O: bounded shutdown and removal stress testing remain outstanding.

Native `onTracksFound` catches `std::exception` from the future. The DeckOS branch reports failure through its queued result, and suppresses the stock help/track-view switch during import. Library request generations, current page/category, root, and mode checks reject stale completion after navigation or another source request. No completion changes the page control.

## Verification boundary

Earlier ARM64 native execution passed 55 tests, including eight storage tests and actual QtDBus serialization on a private fixture bus: `.cache/native-builder.hn4aoF/deck-native-dbus-results.log`. That run did **not** include the later mount-navigation race test, this Library bridge, or the three new hierarchy scope tests.

Three new Rekordbox tests cover regular-file/containment validation, an escaping symlink, and rejection of truncated synthetic bytes by the actual upstream generated PDB parser. They do not exercise a successful import or the complete Library/SQL/UI bridge. Native execution of those tests and the new scope tests is pending at this checkpoint; fixture bytes are not a real exported Rekordbox library.

Still required: a legitimate legacy export on read-only media; full native import/error/retry and playlist loading; navigation during import; eject refusal while import is active; device removal and clean shutdown during source reads; and physical Raspberry Pi/controller validation. Newer export formats are not implied to work. Upstream cleanup derives playlist deletion from track associations, so repeated empty exports also need local temporary-table cleanup verification before claiming repeated-import reliability. No hardware, latency, or production-reliability result follows from this review.
