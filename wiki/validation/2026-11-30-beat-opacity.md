# Beat-grid opacity uses percentages

> Publication context: this text is retained from the private development record. Referenced source commits may belong to the original development history, which is not included here. Images, recordings, local logs, test profiles and binary artifacts are not supplied in this source preview. Reported observations remain scoped to the stated revision/environment and are not new public or physical-hardware verification.

A native preview emitted `QColor::setAlphaF` warnings for a value of `1.8`.
Deck OS had incorrectly seeded `beatGridAlpha 180`, treating the setting as a
byte alpha. The upstream renderer expects a percentage.

Pinned Mixxx 2.5.6 source establishes the contract:

- `src/waveform/renderers/allshader/waveformrenderbeat.cpp:54` passes
  `alpha / 100.0f` to `QColor::setAlphaF`.
- `src/waveform/renderers/waveformrenderbeat.cpp:47` uses `alpha / 100.0`
  in its transparent raster path. Its QOpenGL painter workaround uses opaque
  lines independently of this percentage.
- `src/preferences/dialog/dlgprefwaveformdlg.ui` limits both
  `beatGridAlphaSlider` and `beatGridAlphaSpinBox` to 100; the spinbox suffix is `%`.
- `WaveformWidgetFactory::setDisplayBeatGridAlpha` stores and forwards its input
  without validating the range. Checking its getter alone therefore did not
  detect the wrong unit.

Commit `fb04a75` changes the generated image/preview defaults and Utility's On /
Defaults actions to **100%**. The image patcher accepts the exact previously
generated pristine 180 profile and upgrades it to 100. It still refuses to
replace customized profiles, including a deliberate operator setting of 42.
Existing databases and source media are not changed.

The native regression checks staged Utility results against the 0–100 contract,
validates normalized values through real `QColor`, and exercises upstream raster
beat renderer setup/draw with synthetic beat metadata. With no transport sample
window, that draw exits before waveform geometry; this is a settings-contract
check, not a screenshot or OpenGL rendering acceptance test. A separate case
preserves operator42 through an unrelated Apply, then checks Off=0.

`python3 appliance/test-install.py` passed all 11 checks. After the pinned beat
assignment API correction in `14f858a`, the ARM64 native rebuild passed and the
combined suite passed 52/52 tests, including the renderer contract regression.
The restarted native preview used alpha 100 and its new renderer log contained
no invalid 1.8 warnings. Screenshot brightness acceptance is separate; no
hardware result is implied.
