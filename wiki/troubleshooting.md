# Troubleshooting the development image

Identify the artifact before changing anything: record the OwOS commit, embedded image revision, raw image checksum, Mixxx version and environment. Keep emulator, native helper and physical hardware reports separate. The [current image report](validation/2026-11-30-native-ui-image.md) is the reference for observed behavior; [older host results](validation/2026-11-30-host.md) describe earlier experiments.

## Known issues and open acceptance gates

| Area | Current limitation | Follow-up |
|---|---|---|
| Touch search | No on-screen keyboard in the documented image; keyboard-input filtering was verified. | Define and validate the pending touchscreen input design. |
| Reference matching | Complete pixel-level and all-button coverage is not established. | Audit all screens and empty/error/disabled states at 800×480. |
| Hardware | Physical Pi/touch, DDJ-400 routing/mapping and GRV6 are unverified. | Follow the hardware procedure; GRV6 remains a separate gate. |
| Media | Real Rekordbox USB workflows, read-only mounting and safe removal are unverified. | Validate backed-up exports and busy/removal cases. |
| Reliability | No measured end-to-end latency, continuous dropout or endurance acceptance. | Instrument and measure the target hardware. |
| Distribution | Whole-image license audit and independent clean rebuild remain open. | Complete the release readiness plan before public binary publication. |

This is the central symptom/known-issue entry point; [release readiness](release-todo.md) holds the detailed backlog and [risks](07-risks.md) holds architectural uncertainty. Resolved defects below are retained to help identify older artifacts.

## Collect evidence safely

For an image session, retain its printed `.cache/emulator/run.XXXXXX` path and `console.log`. In the guest, application output is `/var/lib/deck-os/log/session.log` and Mixxx's log is `/var/lib/deck-os/mixxx/mixxx.log`. For an isolated host/helper preview, inspect `mixxx.log` inside the chosen profile. Collect only the relevant excerpt and redact private paths before posting.

Use the existing serial socket for backend diagnostics when enabled; do not add remote access simply to obtain a log. Avoid simultaneous serial clients. Do not edit a database while Mixxx is running, mutate a live disk overlay, reset an unfamiliar checkout or remove an operator profile to bypass a guard.

## Startup and build symptoms

| Symptom | Check and next action |
|---|---|
| Bootstrap refuses a checkout | Inspect its origin, commit and working tree. The refusal protects unrelated work. Preserve it and choose a new source directory if it is not the pinned clean checkout. |
| Qt or CMake dependencies are missing | Follow the build route's dependency instructions and retain the configure error. Use a fresh build directory when changing compiler/Qt. A failed native macOS configure is not an ARM64 Linux runtime failure. |
| New Sources/Utility widgets do not appear | Confirm the executable was built with the repository's native UI overlay. Installing the XML skin into a stock vendor Mixxx binary is insufficient. See [ADR 0004](decisions/0004-native-ui-adapters.md). |
| Preview refuses the profile directory | `preview-ui.py` intentionally requires a new directory. Choose a new isolated path; do not delete a personal profile. |
| Emulator shows boot logos or a blank screen for minutes | Cold TCG startup took approximately four minutes in the recorded current-image run. Inspect console and session logs for progress before diagnosing a hang. Missing DRM/EEPROM emulation can cause waits or errors without preventing the observed boot. Do not remove physical Pi configuration to conceal these messages. |
| Version check times out | The original cold emulator launch exceeded 20 seconds. The installed launcher uses 180 seconds only in emulator mode. Verify that the image contains this fix and the emulator kernel token is present; investigate repeated timeouts instead of disabling version validation. |
| First-run menu prompt blocks startup | Fresh appliance seeds set `show_menubar_hint 0`. An older/operator profile is intentionally preserved by installers. Compare the profile and source revision; do not overwrite it blindly. |
| Emulator serial output works but input does not | Use the matching emulator DTB produced by `prepare-emulator-boot.sh`; the tested route disables Bluetooth only in that copy and uses `ttyAMA1`. The physical DTB must remain unchanged. See [emulator diagnostics](emulator.md). |

## Browser, search and settings

**Search overlaps the header or appears in History.** This was a real integration defect, not a broken search engine. Mixxx's `parseSearchBox` calls `commonWidgetSetup` with connections disabled. A visibility connection directly on `SearchBox` was therefore ignored. Commit `e580da8` moves that connection to a parent `WidgetGroup`; the native library adapter reserves 36 pixels only in Search mode. The current recorded helper and image runs verified dark search, filtering and category behavior. If an older preview still shows the defect, verify the executable, copied skin and profile revision together.

**Typing does not immediately change results.** Native search uses a 300ms default debounce; emulation may delay visible updates. Return triggers the existing search action. Confirm keyboard focus, use a known fixture query such as `128`, then inspect the active category and logs. A touchscreen keyboard is not yet implemented in this documented revision; typing tests used a keyboard. Do not count text entry alone as a successful filter test.

**Track titles are outside the viewport.** A stock library layout can have many columns. The OwOS native delegate supplies compact title/artist rows and the column layout. Verify the patched binary before altering the database. The offline seed helper preserves existing user layouts; it is not a command to overwrite personal preferences.

**LOAD is disabled.** The corresponding deck is playing. Stop it through the controller or keyboard before replacing its track. The upstream load-protection guard remains active. A loaded synthetic waveform does not prove that a physical controller is connected.

**Utility edits do not affect performance yet.** Editable settings are staged until Apply. Back/Perform discard unapplied changes. Defaults also stages values. The helper report verified zoom application, but restart persistence and every settings path still need focused coverage. Read-only or unavailable rows do not imply implemented OS configuration.

## Audio and removable media

If transport advances without captured output, inspect the selected audio device, main gain, deck gain/faders and routing. Preserve the logs and configuration observation. The emulator opens QEMU USB Audio; it cannot validate DDJ-400 headphone isolation. Test physical Main and Cue outputs using the [hardware procedure](hardware-validation.md), initially at low volume.

A live QEMU WAV may contain zero RIFF/data lengths until capture closure. Never repair the live file. The evidence reports describe taking a fixed read-only snapshot and repairing only the copy's header before analysis. Fixture-frequency detection establishes the checked signal interval, not dropout-free playback, host-speaker audibility or end-to-end latency.

Sources shows mounted storage information. That is not automatic USB discovery/mounting acceptance or a guarantee that eject is authorized and safe. If unmount fails, retain the real error, stop media users and investigate authorization/busy state. Do not force removal, format media or write a Rekordbox database as a workaround. Test only backed-up media; physical USB workflows remain an open gate.

For an unresolved problem, use the [bug report template](../.github/ISSUE_TEMPLATE/bug_report.yml) with exact reproduction steps, artifact identifiers and evidence limits. Security-sensitive details belong in the [private reporting process](../SECURITY.md).
