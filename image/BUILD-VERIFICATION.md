# ARM64 source build verification, 2026-11-30

The pinned, unmodified Mixxx 2.5.6 source compiled and installed successfully into a mounted Raspberry Pi OS Bookworm ARM64 image. Compilation ran natively in an ARM64 Debian helper VM on macOS HVF, with the target filesystem used as a chroot. This is an actual Linux source build; it is not a Raspberry Pi hardware or real-time performance result.

## Original unmodified build

```sh
sudo env BUILD_JOBS=4 bash /work/deck-os/scripts/image/provision-rootfs.sh /mnt/deck /work
```

Result: exit status 0. The source commit was `3ebac449e7e5fe2a0186596657696e87ce8b0e56`; upstream reported a clean worktree. The build used Qt6, the stock widget interface, portable optimization, Release mode and four compilation jobs. Build files remained on the helper's `/work` filesystem. The executable and resources were installed under `/usr/local` in the target image.

The provisioner records package versions, CMake configuration and the upstream source archive under `/usr/share/doc/deck-os/` in the image. These records do not establish bit-for-bit reproducibility or complete a release license audit.

## Failures resolved

1. The first compilation failed at `src/util/fileinfo.h` because `gtest/gtest_prod.h` was missing. Production sources include this header even with `BUILD_TESTING=OFF`. Commit `7a8e608` adds `libgtest-dev` before configuration.
2. Retrying the earlier build directory exposed stale Qt moc output generated while that header was absent. It incorrectly treated `FRIEND_TEST` as a Qt slot. The generated `mixxx-lib_autogen` directory was preserved as `mixxx-lib_autogen.pre-gtest`, then regenerated. Fresh builds with the corrected package list do not reuse those stale outputs. No upstream source patch was applied.
3. The build was cleanly interrupted once to raise parallelism from two to four jobs. Incremental compilation resumed successfully. Observed memory availability remained above 4 GiB during sampled compilation checks; this is a builder observation, not a Pi memory target.

The helper retained `/tmp/deck-provision-attempt1.log`, `/tmp/deck-provision-attempt2-jobs2.log`, `/tmp/deck-provision-attempt3-stale-moc.log`, and the successful `/tmp/deck-provision.log` for collection by the image build orchestrator.

## Post-install checks

```sh
sudo chroot /mnt/deck /usr/bin/env QT_QPA_PLATFORM=offscreen /usr/local/bin/mixxx --version
sudo chroot /mnt/deck ldd /usr/local/bin/mixxx
sudo chroot /mnt/deck passwd -S deck
sudo chroot /mnt/deck id deck
```

The executable reported `Mixxx 2.5.6`; the dynamic library check reported no missing libraries. The `deck` account was locked and belonged to `audio`, `video`, `input`, and `render`. The inherited `pi` account and `root` were also locked. This version check did not start playback or validate output routing.

The target filesystem used approximately 2.5 GiB after installation; build dependencies remain present in this development proof image. The appliance overlay, identity reset, standalone boot, emulator display and playback verification are separate subsequent checks. An 8 GiB raw disk image requires media larger than a nominal 8 GB card; use at least 16 GB for physical deployment.

## Native Deck OS UI extension build

A subsequent incremental build applied the versioned overlay from `integration/mixxx/` to the same pinned upstream checkout, using `scripts/apply-mixxx-ui.py`. The overlay adds native source-storage, utility and browser table widgets plus narrow library/parser adapters. This later executable is a modified Mixxx build; the original unmodified result above is historical.

The same four-job provisioning command completed with exit status 0. All native widgets, library adapters and the skin parser compiled and linked, and installation into the image succeeded. The helper had four ARM64 virtual CPUs and 6 GiB RAM. Its full build log was copied to `.cache/image-ui-build/build.log` on the host. The image contains the upstream source archive, overlay, apply script and managed-file manifest under `/usr/share/doc/deck-os/`.

The installed binary reported `Mixxx 2.5.6` with `QT_QPA_PLATFORM=offscreen`, and `ldd` reported no missing libraries. A first version invocation without this environment variable aborted because the headless helper has no X display; the offscreen retry passed. This build check does not validate widget interaction, media unmount authorization, audio playback or physical hardware. Those require separate runtime evidence.
