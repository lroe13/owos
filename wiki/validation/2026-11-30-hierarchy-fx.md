# Native hierarchy and FX regression validation

> Publication context: this text is retained from the private development record. Referenced source commits may belong to the original development history, which is not included here. Images, recordings, local logs, test profiles and binary artifacts are not supplied in this source preview. Reported observations remain scoped to the stated revision/environment and are not new public or physical-hardware verification.

Date: 2026-11-30. Environment: ARM64 Linux development helper, native Mixxx
2.5.6/Qt 6.4.2, offscreen Qt platform, isolated test profile. These are software
results, not Raspberry Pi, touchscreen, controller, or audio-latency results.

## Hierarchy navigation

Two native tests initially failed: opening a folder invoked expansion twice,
Back could enter the hidden model root, and a lazy-refresh test selected the
wrong sibling.

Interactive GDB stopped on `QTreeView::expanded`. The first event came from
`DeckOSLibraryHierarchy::onShow` → `QTreeView::scrollTo` during construction,
before activation. Its index referenced the `TreeItemModel` root. A second event
came from explicit folder activation. Upstream `TreeItemModel::parent` gives
first-level items a **valid hidden-root index**, unlike conventional Qt models.
The adapter had left its view root invalid, allowing automatic scrolling to
expand that root and invoke the feature's lazy-population callback on it.

Commit `6932586` anchors the view at `TreeItemModel::getRootIndex()`, selects
children relative to that root, stops Back at its boundary, and restores the
root after model resets. It preserves the original feature model, labels,
palette and callbacks. Existing expectations were retained; a fifth test adds
root-reset coverage.

Post-fix GDB observation: the first expansion originated from explicit activation
and referenced the selected folder, not the hidden root. **All five hierarchy
tests passed**, including the two original failures. The inferior exited normally.

## FX beat selector

The first native FX test initially crashed during fixture setup, before creating
the selector:

```text
EffectsManager::setup
EffectsManager::addOutputEffectChain
OutputEffectChain::OutputEffectChain
EffectChain::registerInputChannel
QString::arg
```

GDB and pinned source established that `OutputEffectChain` requires a registered
`[MasterOutput]` input. The fixture supplied an empty channel registry, leaving
its required channel pointer null. Normal application startup registers this
input through `EngineMixer`; the native release binary's debug-only assertion
did not intercept the invalid fixture.

Commit `f1b1cfb` registers native main input/output channel identities before
`EffectsManager::setup`. No selector or engine production behavior was changed.
GDB verified a valid channel at the original failing call boundary. **All four
FX tests passed**: raw beat-parameter selection within manifest bounds,
nonpreset-value display, remapped parameter slots, and disabled controls for
nonbeat/unloaded effects. The inferior exited normally.

These tests instantiate the real effects manager and native parameter controls;
they do not process audio or verify audible beat intervals.

## Reproduction and integrated outcome

From the prepared helper's `/work/mixxx-build`, with the isolated offscreen test
environment:

```sh
./deckos-ui-test --gtest_filter='DeckOSHierarchyTest.*'
./deckos-ui-test --gtest_filter='DeckOSFXTest.*'
./deckos-ui-test
```

The integration run after both fixes passed **46 of 46 native tests**. This
includes other UI adapters; it does not imply full application or hardware
acceptance. Dedicated GDB processes were closed after verification.

Helper-local debugger logs, outside the chroot:

- `/mnt/deck/tmp/deck-hierarchy-root-gdb.log`
- `/mnt/deck/tmp/deck-hierarchy-fixed-gdb.log`
- `/mnt/deck/tmp/deck-fx-gdb.log`
- `/mnt/deck/tmp/deck-fx-fixed-gdb.log`

Logs are local development evidence, not distributed image contents.
