# Incremental native ARM64 builder

> Publication context: this text is retained from the private development record. Referenced source commits may belong to the original development history, which is not included here. Images, recordings, local logs, test profiles and binary artifacts are not supplied in this source preview. Reported observations remain scoped to the stated revision/environment and are not new public or physical-hardware verification.

The accepted raw release image must remain immutable. On Apple Silicon, reuse an existing stopped builder cache through two disposable qcow2 overlays:

```sh
bash scripts/image/start-native-builder.sh \
  build/images/deck-os-v0.0.1-arm64.img .cache/image-builder
```

The script prints a unique `.cache/native-builder.*` state directory and SSH command. It creates separate overlays for the image and the cached helper disk; QEMU opens their backing disks read-only. It does not copy the 8 GiB image, reset the build cache, commit overlays back into their bases or delete older artifacts. Keep the underlying paths unchanged. `DECK_BUILDER_PORT` selects a free localhost SSH port (default 22222). The existing state must provide `work.qcow2`, its backing chain, `seed.iso`, `id_ed25519` and `known_hosts`; credentials are local build assets and must not be distributed.

Inside the helper, verify the disk serial before mounting:

```sh
test "$(readlink -f /dev/disk/by-id/virtio-deck-os-image)" = /dev/vdb
sudo mount /dev/vdb2 /mnt/deck
sudo mount -o ro /dev/vdb1 /mnt/deck/boot/firmware
sudo mount --bind /dev /mnt/deck/dev
sudo mount --bind /proc /mnt/deck/proc
sudo mount --bind /sys /mnt/deck/sys
sudo mount --bind /work /mnt/deck/work
```

Copy the desired committed repository snapshot to `/work/deck-os` before rebuilding. Apply only the managed native UI overlay, then reuse the existing ARM64 build directory:

```sh
sudo chroot /mnt/deck python3 /work/deck-os/scripts/apply-mixxx-ui.py /work/mixxx-source
sudo chroot /mnt/deck cmake --build /work/mixxx-build --parallel 4
sudo chroot /mnt/deck cmake --install /work/mixxx-build
```

This is an incremental development route, not a clean rebuild or a bit-for-bit reproducibility claim. New image/runtime changes land in the target overlay; build-cache changes land in the helper overlay. Stop all preview/build processes and unmount any additional display bindings before shutdown, then unmount `/mnt/deck/work`, `sys`, `proc`, `dev`, `boot/firmware` and `/mnt/deck`. Run `sudo e2fsck -f -p /dev/vdb2`, record its status, and use `sudo poweroff`. Do not package a disk while the helper still has it open.

On 2026-11-30, this route successfully started `.cache/native-builder.hn4aoF`, mounted the overlay target and recovered the existing `/work` build cache. The host had approximately 12 GiB free, below the documented 20 GiB fresh-build budget; no fresh-image rebuild is claimed. The target toolchain reports GCC 12.2.0 (Debian 12.2.0-14), CMake 3.25.1, Ninja 1.11.1 and Qt 6.4.2. Further native test/build results must be recorded separately.

## Installed-package licensing inventory

Run as root inside the Linux helper, with a mounted target and a new output directory outside it:

```sh
sudo bash /work/deck-os/scripts/image/collect-license-inventory.sh \
  /mnt/deck /work/license-inventory-20261130
```

The collector refuses the helper's root filesystem, unmounted targets, symlink path components, existing outputs and output paths inside the target. It records installed binary/source package versions, package metadata, apt repository definitions and signed index records, installed copyright files, and build metadata. It does not collect apt authentication files, download source packages or decide licensing compliance. Dpkg does not inventory `/usr/local` builds: Mixxx, the OwOS patch, their dependencies and firmware still require explicit source/notice review.

Actual collection on 2026-11-30 recorded 990 installed packages, 990 copyright files and 6 repository metadata files. It is retained locally at `build/license-inventory/license-inventory-20261130/`, with a matching copy under the helper's `/work`. All 10 entries in its `SHA256SUMS` passed after transfer. Root-filesystem and existing-output refusal checks passed. The full inventory is an ignored build artifact, not Git source. Review exact installed source versions, source archive availability, non-dpkg software, redistribution requirements and notice completeness before publishing; counts alone establish none of those gates.

## Actual native Qt test checkpoint, 2026-11-30

Committed integration `2cc3832` compiled both `mixxx` and `deckos-ui-test` in the existing ARM64 build directory with `-DDECKOS_BUILD_UI_TESTS=ON` and four jobs. All 13 tests passed: 6 utility cases and 7 search-keyboard cases. The test process ran as UID 1001 with `QT_QPA_PLATFORM=offscreen` and isolated HOME/XDG directories under `/work/deck-native-test-state`; GTest XML records zero failures and errors. The keyboard test emitted a deprecated Qt mouse-event constructor warning; compilation still succeeded.

```sh
sudo chroot /mnt/deck cmake -S /work/mixxx-source -B /work/mixxx-build \
  -DDECKOS_BUILD_UI_TESTS=ON
sudo chroot /mnt/deck cmake --build /work/mixxx-build \
  --target mixxx deckos-ui-test --parallel 4
sudo chroot --userspec=1001:1001 /mnt/deck /usr/bin/env \
  QT_QPA_PLATFORM=offscreen HOME=/work/deck-native-test-state/home \
  XDG_RUNTIME_DIR=/work/deck-native-test-state/runtime \
  XDG_CONFIG_HOME=/work/deck-native-test-state/config \
  XDG_CACHE_HOME=/work/deck-native-test-state/cache \
  /bin/bash -c 'cd /work/mixxx-build && ./deckos-ui-test --gtest_output=xml:/work/deck-native-test-state/results.xml'
```

Create these isolated directories with ownership UID/GID 1001 before the test; the runtime directory must have mode 0700. Logs and XML are preserved under `.cache/native-builder.hn4aoF/`. A subsequent parser routing change (`da7b25e`) also compiled and was installed only into the writable target overlay for an isolated Xvfb preview. Neither result replaces the accepted release image or establishes physical Pi/controller behavior. This opt-in native test target is distinct from the fast Python fixture checks and is not yet a remotely observed CI run.

## Clean software build checkpoint

Frozen OwOS commit `1d182850fa386eb7f7d572113a62b0b8fbeb2644` was independently built on 2026-11-30 in new helper directories `/work/deck-clean-1d18285/source` and `/work/deck-clean-1d18285/build`. The source checkout was cloned from cached Git objects with `--no-hardlinks`, its origin set to the official Mixxx repository and HEAD verified as `3ebac449e7e5fe2a0186596657696e87ce8b0e56`, then the frozen repository overlay was applied. Neither the active source/build tree nor the accepted raw image was modified.

Configuration used Release, `/usr/local` install prefix, Qt6, QML off, portable optimization, low-memory build mode, upstream tests/benchmarks/EnginePrime off, user udev installation off, and `DECKOS_BUILD_UI_TESTS=ON`. A four-job build of `mixxx` and `deckos-ui-test` completed all 811 steps with exit status 0. The freshly linked test executable then passed all 27 tests in four suites as UID 1001 with new isolated HOME/XDG directories; no fresh binary was installed over the active preview.

The build reused the installed target OS/toolchain, so this is a clean **software** build, not a clean OS provisioning, full image rebuild, hosted CI run or bit-for-bit reproducibility result. Mixxx source came from local cached Git objects. CMake's upstream ExternalProject downloaded and verified the 117 KiB `libkeyfinder-2.2.8.zip` from the official Mixxx GitHub repository; an earlier progress message incorrectly described the build as requiring no downloads. No new OS image or toolchain packages were downloaded for this check.

Evidence resides in `.cache/native-builder.hn4aoF/deck-native-clean-build.log`, `deck-native-clean-results.log`, `results.xml` and `clean-build-identity.txt`. The latter records source identity, directory sizes and binary/dependency checksums. Host free space after the build was approximately 9.6 GiB, still below the fresh-image budget.

Before this freeze, two actual incremental compiler failures were corrected: Qt 6.4's ambiguous mixed-type `qBound` call in the grouped-library widget, and a stale removed-variable reference in the track-cache patch. Both fixes were included in this successful clean build. Later countdown/browser-action/hierarchy changes are outside this frozen 27-test result and require their own evidence.

## Expanded native UI checkpoint

At code revision `14f858a`, the incremental ARM64 build and all 52 native Qt tests across nine suites passed. This includes utility persistence and native raster beat rendering, touch search, controller navigation, group filtering, hierarchy, countdown, effect controls, browser readiness and asynchronous storage fixtures. The five storage cases use an injected fake backend; they do not mount, unmount or validate a physical USB device.

Real debugger investigation corrected the hierarchy's handling of Mixxx's valid hidden root. Separate browser-action and effect test crashes were traced to incomplete fixture setup, then verified under GDB before the complete suite passed. The opacity regression exposed an actual units mistake in the new default: upstream raster and shader beat renderers divide alpha by 100, so 180 produced `QColor::setAlphaF` warnings. The corrected default is 100; native rendering tests passed, custom valid opacity is preserved, and the restarted helper preview's startup log contained no invalid-alpha warnings.

The preview executable SHA256 is `0e94b2c730e6fbba6d62da88c652cc1dbeac1c2d7638aacbb1c8ddb19d086418`. It runs as UID 1001 with `/work/deck-native-ui-preview/profile`, outside the target image. Only this isolated synthetic library was seeded with `SyntheticSet`, containing the two fixture track IDs; source WAVs were not changed. Its profile explicitly uses `beatGridAlpha 100`. Logs, XML and installed hashes are retained under `.cache/native-builder.hn4aoF/` as `deck-native-storage-alpha-results.log`, `storage-alpha-results.xml` and `storage-alpha-preview-identity.txt`.

These are incremental build, Qt-test and helper-preview results. The earlier clean 27-test build remains scoped to `1d18285`; no later full clean build, refreshed image acceptance, physical controller, USB or latency result is implied. The accepted release image remains immutable beneath the development overlay.

## Private D-Bus serialization checkpoint

The next incremental run passed 55 native tests after storage registration fix `f03c0e2`. Three added cases use a private `dbus-daemon` and a fake object-manager service to serialize the actual nested object/interface/property shapes, configuration values and mountpoint byte arrays. The initial run aborted because `QByteArrayList` was not registered with Qt D-Bus; adding its registration in the shared backend boundary resolved the real wire-format failure. All three cases then passed within the complete suite. They do not contact the system bus, mount media or establish physical USB compatibility.

Evidence: `.cache/native-builder.hn4aoF/deck-native-dbus-results.log` and `dbus-results.xml`. This build was tested without installing or restarting the 52-test preview, and the later asynchronous navigation-race change was not part of this particular run.

The subsequent candidate build at `546ddba4f455e7b7e941c3db85ceae2f36d788e7`
passed all **69 native tests across 12 suites** (333 ms) in the same ARM64 helper.
This includes native harmonic-key display, isolated Rekordbox parser fixtures,
async storage races and hierarchy cancellation tests; it does not establish
compatibility with a real Rekordbox USB export or physical controllers. The
initial frozen 65-test run passed 64 and exposed Sources list focus loss during
its periodic inventory refresh. A focused GDB run proved that refresh disabled
the native list; the corrected implementation keeps navigation enabled during
read-only inventory and the focused debugger run plus full suite passed.

The installed isolated preview uses binary SHA256
`53481b71e7326d10b48cc7e5b73555fa701e3a500062615efede0c891fba388a`,
skin XML SHA256
`36861369e6cd67c5f77bae644381ae2a2ecd9e60758706458d8e11cc4ee67aa4`,
and the existing synthetic profile under `/work/deck-native-ui-preview/profile`.
`beatGridAlpha` remains 100 and the requested brighter beat-line color is included.
Logs and JUnit XML are retained under `.cache/native-builder.hn4aoF/` as
`deck-native-candidate-results.log`, `candidate-results.xml`, and
`candidate-preview-identity.txt`. This runtime is a helper preview, not a new
Pi-emulator image acceptance run. The previously accepted raw image remains
unchanged beneath the disposable qcow2 overlay.

Candidate export checkpoint: `0.0.1-dev.20261130.1` embeds exact source freeze
`422c807658b3b090735e173489c07ca963820414`. The helper preview was stopped,
owned debugger logs were collected outside the image, all target mounts were
unmounted, and `e2fsck -f -n /dev/vdb2` returned **0**:
`89963/477120 files (0.1% non-contiguous), 710440/1964027 blocks`.
The helper process exited before sparse conversion from its qcow2 overlay.

The new raw image is
`build/images/deck-os-v0.0.1-dev.20261130.1-arm64.img` (8 GiB logical, approximately
3.3 GiB allocated), SHA256
`f39e1325d2af475ba2f027cf96386349d52e56496c061d8f79b81e8dfb2f8851`.
Its package/build records, pristine config, boot resources, source archive and
filesystem check are retained in `build/candidate-0.0.1-dev.20261130.1/`.
The image seed does not contain the helper's synthetic library edits or applied
zoom4 setting: it retains the pristine profile and native default zoom3. The
older accepted raw/XZ artifacts were not replaced. At this checkpoint the new
Pi-emulator boot/audio acceptance and compressed distribution remain pending.

Candidate2 supersedes candidate1 for prospective physical validation. The stock
Pi OS `rpi-eeprom-update.service` runs `rpi-eeprom-update -s -a`, which can apply
EEPROM updates. Provisioning now masks that unit after package installation and
the appliance installer repeats the mask. Twelve installer fixture tests passed,
including preservation of the vendor unit and repeatable `/dev/null` masking.
No firmware command was run. Candidate1 remains an emulator-only artifact.

Candidate2 source freeze is `17f611650525ac87d75a7b4f2ad7a18c24c8e7d1`; its new
raw image `build/images/deck-os-v0.0.1-dev.20261130.2-arm64.img` has SHA256
`50f82742dd29a3ef6ce1486a36408d904dc3813b75f78db69bbebf31be29f69e`.
Offline `systemctl is-enabled rpi-eeprom-update.service` reported `masked`.
After clean unmount, filesystem check returned 0 with
`89964/477120 files (0.1% non-contiguous), 710441/1964027 blocks`.
The helper exited before conversion. Needed test profiles, XML, build identities,
license inventory and logs were archived into
`.cache/native-builder.hn4aoF/deck-helper-evidence-final.tar.gz` and its checksum
verified. Only the disposable `helper.qcow2` overlay was removed; its original
backing image, target overlay, accepted release and candidate1 raw remain intact.
Candidate2 boot/audio verification is a separate pending gate at this checkpoint.
