# Source navigation asynchronous fixture investigation

> Publication context: this text is retained from the private development record. Referenced source commits may belong to the original development history, which is not included here. Images, recordings, local logs, test profiles and binary artifacts are not supplied in this source preview. Reported observations remain scoped to the stated revision/environment and are not new public or physical-hardware verification.

The integrated ARM64 suite initially passed 64 of 65 tests. The sole failure was
`DeckOSNavigationTest.SourceListUsesNativeSelectionAndExistingOpenAction`:
`sources.hasListFocus()` was false before the controller navigation commands.

A dedicated offscreen GDB run reproduced the assertion twice. A breakpoint in
`WDeckOSSources::focusList` was reached from the test while the list contained the
internal-library entry; the `finishOperation` breakpoint was not reached before
the assertion. The widget's constructor starts an asynchronous real system-bus
inventory scan. `updateSelection` disables the list while that scan is pending,
so one event-loop flush was not a readiness condition. This fixture depended on
UDisks/system-bus response timing rather than only the navigation behavior under
test. No engine crash or hardware navigation failure was demonstrated.

Commit `8bff649` replaces that test's backend with the existing injectable storage
service boundary. The fixture holds discovery, explicitly completes an empty inventory and verifies the native list is enabled.
The later production policy also keeps navigation enabled while discovery is pending.
The existing real Qt selection, LibraryControl encoder dispatch, focus return and
internal-library Open assertions remain. Mount/unmount calls fail the fixture.
Production widget behavior is unchanged; actual storage discovery is covered
separately and is not validated by this fixture.

A second GDB run with completed discovery established a production defect too:
`focusChanged` first transferred focus to the device list, then transferred it away
through `QTimer::timeout → WDeckOSSources::refresh → updateSelection →
QWidgetPrivate::setEnabled_helper → focusNextPrevChild`. The five-second refresh
disabled the focused list during event processing. The separate production fix
`4b615e3` keeps read-only discovery distinct from mount/unmount mutation and
preserves navigation during inventory refresh. The navigation fixture now checks
that pending discovery leaves the list enabled; its original focus and Open
assertions remain unchanged.

The combined ARM64 build through `546ddba` passed this focused native test under
GDB. At a breakpoint reached through the actual `QTimer::timeout` callback,
`hasListFocus()` returned true both before `refresh()` and after stepping out.
The original focus return and internal-library Open assertions passed, and the
dedicated inferior exited normally. This verifies the corrected runtime state at
the previously failing boundary; the full combined suite is a separate check.
Physical controller and USB tests remain NOT RUN.
