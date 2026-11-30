# ADR 0005: Complete software workflows inside the native interface

> Publication context: this text is retained from the private development record. Referenced source commits may belong to the original development history, which is not included here. Images, recordings, local logs, test profiles and binary artifacts are not supplied in this source preview. Reported observations remain scoped to the stated revision/environment and are not new public or physical-hardware verification.

Status: implementation in progress, 30 November 2026. The owner explicitly requested continued execution of software TODOs while reserving physical tests for later.

## Touch search

Keep the existing native `WSearchLineEdit`, debounce, search history and library model. Add a compact QWidget touch keyboard scoped to the Deck OS search field. Editing the line edit directly avoids sending DJ transport shortcuts when a letter key is touched. A temporary bottom panel leaves the search row and upper results visible; Done closes it, and Cancel restores the opening query. Ordinary controller/keyboard focus does not have to open the touch panel. Preserve the Sources palette and the normal browser geometry when the keyboard is hidden.

The pinned application has no reusable on-screen keyboard widget. Qt Virtual Keyboard would introduce a platform input plugin and a Qt Quick/QML deployment dependency. A small GUI-thread widget fits the existing native overlay without changing the audio or frontend architecture. This is an engineering choice under the owner's authorization for reversible software work; physical touch usability remains a later test.

## Settings

Apply only settings the operator actually changed. An overview or marker change must not overwrite a zoom/renderer value changed elsewhere after Utility was opened. Leaving without Apply cancels staged values. Reconstructing the skin must not unexpectedly reset live mixer levels. Use upstream factory/configuration APIs and test persistence through temporary settings files.

## Verification boundary

Add an optional native UI test executable linked to the actual pinned application library and Qt, separate from the fast Python orchestration suite. Tests use isolated settings and the offscreen Qt platform. Build and exercise the integrated application in the ARM64 helper, then boot a new candidate in QEMU where applicable. These checks establish software behavior only.

The accepted `b925991` image remains immutable. Development builds use fresh qcow2 overlays over both the image and cached helper; a new release candidate must identify its own source and artifact hashes. Hardware gates, public asset rights and independent-user acceptance stay open until evidence exists.
