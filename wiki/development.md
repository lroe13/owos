# Development environment: milestone 0.0.1

## Scope and reproducibility

This repository orchestrates the unmodified Mixxx application. It does not embed an unsupported engine API. `upstream/mixxx.env` pins release **2.5.6** to commit **3ebac449e7e5fe2a0186596657696e87ce8b0e56**; the annotated tag object is `94ccc34f91d37dec62d0d70c16fac38dc8af677f`. The bootstrap verifies the commit, origin and clean worktree on every run. Existing mismatched or dirty directories are rejected without reset, deletion or checkout.

The source revision and CMake options are repeatable. A bit-for-bit reproducible appliance image is **not** delivered: distribution packages, compiler, graphics stack and base image are not locked yet. Record their versions before comparing performance. The first ARM64 target is Raspberry Pi OS Bookworm 64-bit (Debian 12), selected as a development candidate, not a tested supported image. Do not substitute a 32-bit userspace.

## Layout

- `upstream/mixxx.env`: reviewed upstream source lock; no vendored upstream source.
- `scripts/bootstrap-mixxx.sh`: fetch or verify a source checkout.
- `scripts/build-mixxx.sh`: configure, compile and install into a local prefix.
- `.cache/mixxx/`: disposable upstream checkout, excluded from OwOS history.
- `build/mixxx/`: generated native build, excluded from history.
- `build/install/`: local executable, resources and license material.
- `tests/test_upstream.py`: checkout safety checks using local Git fixtures.
- `wiki/ui/README.md`: explains why original approved references are omitted from this source preview.

## Linux ARM64 setup

Run as an ordinary user from the OwOS root. First confirm the target and fetch the source:

```sh
uname -m
getconf LONG_BIT
cat /etc/os-release
./scripts/bootstrap-mixxx.sh
```

Expected architecture is `aarch64` and userspace width `64`. Git and Bash are prerequisites. The pinned [upstream README](https://github.com/mixxxdj/mixxx/blob/3ebac449e7e5fe2a0186596657696e87ce8b0e56/README.md) documents dependency setup and CMake builds. Review the pinned dependency installer before running it manually:

```sh
less .cache/mixxx/tools/debian_buildenv.sh
# This explicitly installs system packages using sudo; the Deck OS scripts never run it.
.cache/mixxx/tools/debian_buildenv.sh setup
```

The installer is an upstream convenience script, not a locked dependency environment. It invokes `apt-get update/install`, handles distro-specific shader-tool package names, and can prompt about Ubuntu fonts in Debian's non-free component. Review the proposed package changes; do not automatically change repository components. If the script fails because of unavailable fonts or packages, resolve that package issue explicitly and record the outcome, rather than claiming setup succeeded.

Verified requirements in the pinned source include CMake ≥3.21, a C++20 compiler, Qt6 ≥6.2, Qt SVG/OpenGL/SQL and SQLite driver, PortAudio, PortMidi, libsndfile, FLAC/Ogg/Vorbis/Opus, Rubber Band/SoundTouch, FFTW, tag libraries, protobuf, HIDAPI/libusb, and Linux udev integration. The full authoritative package list is [tools/debian_buildenv.sh](https://github.com/mixxxdj/mixxx/blob/3ebac449e7e5fe2a0186596657696e87ce8b0e56/tools/debian_buildenv.sh), not this abbreviated list. ARM64 package availability and successful linking still require a target build. Optional key analysis can download libkeyfinder 2.2.8 with an upstream SHA256 if a suitable system version is absent; initial builds therefore require network access. Offline playback is a separate runtime test.

Build with conservative parallelism on Pi 4:

```sh
BUILD_JOBS=2 ./scripts/build-mixxx.sh
./build/install/bin/mixxx --version
```

Use `BUILD_JOBS=1` if memory is constrained. No swap, kernel, scheduler, udev or audio service settings are modified by these scripts. CMake uses its default generator; GNU Make or the selected generator's tool must be installed. The build installs locally without sudo. Preserve the complete build log when validating hardware.

The build explicitly chooses Release, Qt6, `OPTIMIZE=portable`, and `BUILD_LOW_MEMORY=ON`. Experimental QML, upstream test/benchmark binaries and Denon Engine Prime export are disabled for this stock-engine proof. DDJ-400 MIDI support remains enabled. USB HID udev rule installation is disabled to prevent system writes; permissions for future HID controllers require separate review. This does not disable USB MIDI or controller audio. No audio engine sources are changed.

For an existing verified checkout, use absolute paths:

```sh
MIXXX_SOURCE_DIR=/absolute/path/to/mixxx \
MIXXX_BUILD_DIR=/absolute/path/to/deck-build \
MIXXX_INSTALL_DIR=/absolute/path/to/deck-install \
BUILD_JOBS=2 ./scripts/build-mixxx.sh
```

The Linux build executable is `build/mixxx/mixxx`; the installed executable is `build/install/bin/mixxx`, with resources in `build/install/share/mixxx`. Use the installed resource tree when launching. If changing the compiler, Qt installation or operating system, choose a new build directory instead of reusing an incompatible CMake cache.

Capture an environment record on the target:

```sh
mkdir -p build/evidence
uname -a > build/evidence/uname.txt
cat /etc/os-release > build/evidence/os-release.txt
dpkg-query -W > build/evidence/packages.txt
cmake --version > build/evidence/cmake-version.txt
c++ --version > build/evidence/compiler-version.txt
git -C .cache/mixxx rev-parse HEAD > build/evidence/mixxx-commit.txt
cp build/mixxx/CMakeCache.txt build/evidence/CMakeCache.txt
```

Review evidence for private paths before sharing. Future image work must pin the base image checksum and package snapshot, retain corresponding source and notices, then verify a clean rebuild.

## macOS ARM64 development host

The inspection host is macOS ARM64, not the Pi. The pinned `tools/macos_buildenv.sh` supports an Intel host and rejects a native ARM64 host. Native Apple Silicon builds require the separately documented [macOS ARM64 dependency environment](https://github.com/mixxxdj/mixxx/wiki/Compiling-dependencies-for-macOS-arm64), including the supported vcpkg toolchain/triplet. Do not assume Homebrew CMake alone supplies Mixxx dependencies. A native macOS build cannot validate Linux ALSA, Pi graphics or DDJ-400 USB endpoints.

Actual attempt on 2026-11-30:

```sh
MIXXX_SOURCE_DIR=/tmp/deck-os-mixxx-2.5.6 scripts/build-mixxx.sh
```

Result: **configuration failed; no executable built**. CMake 4.2.3 identified AppleClang 21.0.0.21000101, warned `VCPKG_TARGET_TRIPLET` was unset, could not find `Qt6Config.cmake`/`qt6-config.cmake`, then stopped at upstream `CMakeLists.txt:60` requesting the macOS ARM64 dependency environment. No system packages were installed. This blocker is not an audio-engine failure or hardware test.

## Local checks

```sh
bash -n scripts/bootstrap-mixxx.sh scripts/build-mixxx.sh
python3 -m unittest discover -s tests -p test_upstream.py -v
./scripts/bootstrap-mixxx.sh /tmp/deck-os-mixxx-2.5.6
```

Actual results on 2026-11-30: shell syntax passed; five checkout safety tests passed; real upstream clone passed origin/commit/cleanliness verification. Tests cover spaces in paths and refusal of dirty, wrong-origin, wrong-commit, non-Git and symlink checkouts. These are development-tool checks, not Mixxx runtime or Pi hardware results.
