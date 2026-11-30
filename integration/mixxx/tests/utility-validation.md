# Native Utility persistence checks

These checks concern the post-release Utility fixes, not the accepted `b925991` image. No physical audio routing, buffer or sample-rate setting is changed. The native test source is `src/test/deckosutilitytest.cpp` in this overlay, with the upstream test main and `MixxxTest::ApplicationScope` providing the single application instance. Build through the optional `DECKOS_BUILD_UI_TESTS` target supplied by the integration CMake patch. It links the real upstream library; it does not mock the waveform factory, controls or UserSettings.

```sh
QT_QPA_PLATFORM=offscreen path/to/build/deckos-ui-test --gtest_filter='DeckOSUtilityTest.*'
```

The tests exercise actual widget clicks and temporary on-disk configuration: staged Cancel/Apply, Defaults, frame-rate/zoom persistence, an unrelated live zoom change while markers are staged, audio control values across skin reconstruction and engine-control recreation, and a real configuration-file write failure with retry. Settings reload/engine-control recreation is a lifecycle test, not a full process restart or sound-device test. The fixture has no loaded tracks or real audio device. The test application exits after the cases; it does not operate the running appliance.

## Full application protocol

Use an isolated fixture profile and the exact candidate binary. Record commit/build identifier and before/after configuration copies on internal writable storage. Do not use the published-image acceptance report as evidence for these new changes.

1. Open Utility → Waveforms. Record the current zoom. Change it once without Apply; return through BACK, then reopen. Verify the live waveform and saved `DefaultZoom` did not change.
2. Change zoom again, Apply, return to Performance and verify the visible zoom. Quit cleanly and relaunch the same isolated profile; verify the applied zoom survives.
3. In Display, stage a frame-rate change, cancel and reopen. Then Apply a chosen value, quit/relaunch and verify `[Waveform] FrameRate` and the Utility value agree. This is not measurement of achieved frame rate.
4. With a nondefault applied frame rate, press Defaults. Confirm the live/saved value does not change until Apply. Cancel the staged default; repeat and Apply, then restart and verify the default.
5. Stage only Beatgrid markers, change zoom through another native control, then Apply. Confirm the unrelated live zoom remains unchanged. Renderer/overview selection must not be rewritten merely because markers changed.
6. With playback stopped and output quiet, stage a software master/headphone value. Cancel and confirm the actual control remains unchanged. Apply, restart and confirm the saved normalized value is restored. Rebuild/reload the skin after changing the live control again; confirm skin reconstruction does not reset it to the older saved value.
7. In a disposable profile only, test an unwritable configuration destination. Apply must show RETRY SAVE. Live settings may already have changed before the disk failure; this is not an atomic rollback. Restore write access and retry, then verify disk contents and restart behavior. Never test disk failure by filling the system or source-media filesystem.

Record PASS/FAIL/NOT RUN per step, exact settings and logs. All full-application steps remain **NOT RUN** until recorded for the new candidate. Native test compilation/results are reported by the build coordinator separately; adding this protocol is not a runtime pass.
