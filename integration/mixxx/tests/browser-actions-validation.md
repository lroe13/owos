# Browser action availability: native software validation

This check covers selection-derived Preview/Load button availability in the native
Qt adapter. It does not test audio playback, hardware controls, removable media,
file readability, or the complete application service graph.

## Environment and reproduction

On 2026-11-30 the ARM64 Linux helper ran the native `deckos-ui-test` target against
Mixxx 2.5.6 and Qt 6.4.2. Tests use `QT_QPA_PLATFORM=offscreen`, UID 1001, and an
isolated HOME/XDG profile under `/work/deck-native-test-state`. The test fixture
uses upstream `LibraryTest`, a real `BrowseTableModel`, native Qt row selection,
and real `ControlObject` values. Metadata rows and paths are synthetic; they are
not audio fixtures and are never decoded by these checks.

Reproduce from `/work/mixxx-build` with the prepared test environment:

```sh
./deckos-ui-test --gtest_filter='DeckOSBrowserActionsTest.*'
```

The existing guest GDB 13.1 was used interactively with a dedicated test process.
The host DAP CLI was available, but the ARM64 guest had no LLDB DAP adapter; the
existing guest debugger avoided installing an additional toolchain. The release
binary retained function symbols but lacked source-level debug information, so
call stacks, ARM64 disassembly and register/memory reads established each fault.
No application preview or other worker's process was attached to or stopped.

## Fixture failures and evidence

The first run failed during `SetUp`, before the action-readiness adapter ran:

```text
WTrackTableView::selectionChanged
QAbstractItemView::setSelectionModel
QTableView::setSelectionModel
QAbstractItemView::setModel
DeckOSBrowserActionsTest::SetUp
```

At the fault, register `x7` was zero. The instruction read `[x7 + 188]`, after
loading the table's null application `Library` pointer. Pinned upstream
`src/widget/wtracktableview.cpp:133` calls `m_pLibrary->selectedClickEnabled()`
unconditionally for its Qt 6 editor-click workaround. Passing a null Library
was therefore invalid for this callback, regardless of whether missing-control
warnings appeared earlier in the log.

Commit `91a2ffc` added a test-only native-table subclass whose selection callback
forwards directly to `QTableView::selectionChanged`. It omits only that unrelated
editor workaround. The fixture still uses actual native models, selection
signals and production readiness logic. A breakpoint in the new callback showed
the same `setModel` call chain and a direct branch to Qt's implementation; the
first two tests subsequently passed.

The third test then exposed a second fixture mistake:

```text
BrowseTableModel::getTrackByRef
BrowseTableModel::getTrack
BrowseTableModel::setData
DeckOSBrowserActionsTest_InvalidTrackUrlRemovalAndModelReplacementDisableActions_Test::TestBody
```

The recording-manager member at `[x21 + 48]` was zero. The test had used the
editable model's `setData()` API, which intentionally opens/imports a real Track
and consults the application recording manager. Commit `41007b7` instead updates
the synthetic `QStandardItem`, as model population does, while retaining the
real `dataChanged` notification. No production loader or engine behavior was
changed to accommodate either fixture.

The remaining teardown assertion incorrectly expected the creator
`ControlObject::valueChanged` signal to echo its own `forceSet(0)`. A breakpoint
in `ControlObject::privateValueChanged` observed equal `x0`/`x1` pointers (receiver
and sender) with `d0 = 0`, reached from the readiness helper destructor through
`ControlDoublePrivate::setInner`. Upstream deliberately suppresses this echo.
Commit `ab31963` retains a real consumer `ControlProxy` and checks its underlying
value changes from 1 to 0 after owner destruction instead.

## Acceptance and limits

The four regression scenarios cover:

- Empty, unselected and group views disabling actions, and restoring a selected
  native track view.
- Active deck-pair changes and each destination's playing guard.
- Missing track URLs, removed rows, model replacement and subsequent selection.
- Idempotent configuration and clearing readiness during widget teardown.

The enabled state means that a native selected row exposes a track URL and the
relevant model capability. It is not a promise that the file still exists or can
be decoded: native loading remains responsible for those checks. UI updates do
not deserialize tracks or probe the filesystem. The native playing-deck load
policy remains unchanged.

Post-fix native debugger run at source revision `ab31963`: **4/4 browser action
regressions passed**, and the inferior exited normally. The final helper-local
log is `/mnt/deck/tmp/deck-browser-actions-final-gdb.log` (outside the chroot).
All debugger sessions and their test inferiors were closed. Expected warnings
about application controls absent from this bounded fixture remain; they are not
hardware or full-application validation results.

The combined native suite is checked separately by the integration lead.
