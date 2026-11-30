#!/usr/bin/env bash
# Executed by provision-rootfs.sh inside the mounted Pi OS image chroot.
set -euo pipefail
[[ ${DECK_OS_IMAGE_PROVISION:-} == 1 && $EUID -eq 0 && $(uname -m) == aarch64 ]] || {
    echo 'Use scripts/image/provision-rootfs.sh inside the disposable builder VM.' >&2; exit 1;
}
export DEBIAN_FRONTEND=noninteractive
jobs=${BUILD_JOBS:-2}
[[ "$jobs" =~ ^[1-9][0-9]*$ ]] || { echo 'BUILD_JOBS must be positive' >&2; exit 1; }
commit=3ebac449e7e5fe2a0186596657696e87ce8b0e56
source_dir=/work/mixxx-source
build_dir=/work/mixxx-build
policy_backup=$(mktemp -d /work/deck-policy.XXXXXX)
if [[ -e /usr/sbin/policy-rc.d || -L /usr/sbin/policy-rc.d ]]; then
    cp -a /usr/sbin/policy-rc.d "$policy_backup/original"
fi
restore_policy() {
    rm -f /usr/sbin/policy-rc.d
    if [[ -e "$policy_backup/original" || -L "$policy_backup/original" ]]; then
        cp -a "$policy_backup/original" /usr/sbin/policy-rc.d
    fi
}
trap restore_policy EXIT
rm -f /usr/sbin/policy-rc.d
printf '#!/bin/sh\nexit 101\n' > /usr/sbin/policy-rc.d
chmod 755 /usr/sbin/policy-rc.d
apt-get update
# Derived from the pinned upstream Debian buildenv; omit packaging and QML-only tools.
# Production headers include gtest/gtest_prod.h even when test binaries are disabled.
apt-get install -y --no-install-recommends \
    ca-certificates git build-essential cmake ninja-build pkg-config \
    libavformat-dev libchromaprint-dev libebur128-dev libfaad-dev libfftw3-dev \
    libflac-dev libgl1-mesa-dev libgtest-dev libhidapi-dev libid3tag0-dev liblilv-dev libmad0-dev \
    libmodplug-dev libmp3lame-dev libmsgsl-dev libopus-dev libopusfile-dev \
    libportmidi-dev libprotobuf-dev libqt6core5compat6-dev libqt6opengl6-dev \
    libqt6sql6-sqlite libqt6svg6-dev librubberband-dev libshout-idjc-dev \
    libsndfile1-dev libsoundtouch-dev libsqlite3-dev libssl-dev libtag1-dev \
    libudev-dev libupower-glib-dev libusb-1.0-0-dev libwavpack-dev lv2-dev \
    portaudio19-dev protobuf-compiler qtkeychain-qt6-dev qt6-base-dev \
    qt6-declarative-dev qt6-shadertools-dev qt6-qpa-plugins \
    fonts-open-sans fonts-dejavu-core \
    lightdm openbox xserver-xorg x11-xserver-utils xterm python3 \
    pulseaudio pulseaudio-utils alsa-utils dbus-x11 libgl1-mesa-dri udisks2
# The stock service invokes rpi-eeprom-update -a and may flash physical EEPROM.
# Mask after package installation; appliance installation repeats this safeguard.
mkdir -p /etc/systemd/system
ln -sfn /dev/null /etc/systemd/system/rpi-eeprom-update.service
if [[ ! -e "$source_dir" ]]; then
    git clone --depth 1 --branch 2.5.6 https://github.com/mixxxdj/mixxx.git "$source_dir"
fi
[[ $(git -C "$source_dir" remote get-url origin) == https://github.com/mixxxdj/mixxx.git ]]
[[ $(git -C "$source_dir" rev-parse HEAD) == "$commit" ]]
python3 /work/deck-os/scripts/apply-mixxx-ui.py "$source_dir"
cmake -S "$source_dir" -B "$build_dir" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr/local \
    -DQT6=ON -DQML=OFF -DOPTIMIZE=portable -DBUILD_LOW_MEMORY=ON \
    -DBUILD_TESTING=OFF -DBUILD_BENCH=OFF -DENGINEPRIME=OFF -DINSTALL_USER_UDEV_RULES=OFF
cmake --build "$build_dir" --parallel "$jobs"
cmake --install "$build_dir"
ldconfig
for group in audio video input render; do
    getent group "$group" >/dev/null || groupadd --system "$group"
done
if ! id deck >/dev/null 2>&1; then
    useradd --create-home --shell /bin/bash --groups audio,video,input,render deck
fi
usermod --lock deck
mkdir -p /usr/share/doc/deck-os /opt/deck-os
printf 'Mixxx 2.5.6\nUpstream commit %s\n' "$commit" > /usr/share/doc/deck-os/mixxx-build.txt
mkdir -p /usr/share/doc/deck-os/mixxx-ui-overlay
cp -a /work/deck-os/integration/mixxx/. /usr/share/doc/deck-os/mixxx-ui-overlay/
cp /work/deck-os/scripts/apply-mixxx-ui.py /usr/share/doc/deck-os/apply-mixxx-ui.py
cp "$source_dir/.git/deck-os-ui.json" /usr/share/doc/deck-os/mixxx-ui-manifest.json
printf 'Deck OS UI overlay applied; DSP and controller engine remain upstream.\n' >> /usr/share/doc/deck-os/mixxx-build.txt
dpkg-query -W > /usr/share/doc/deck-os/packages.txt
cp "$build_dir/CMakeCache.txt" /usr/share/doc/deck-os/CMakeCache.txt
git -C "$source_dir" archive --format=tar --prefix=mixxx-2.5.6/ HEAD | gzip -n > /usr/share/doc/deck-os/mixxx-2.5.6-source.tar.gz
python3 /work/deck-os/scripts/image/install-notices.py --repository /work/deck-os \
    --upstream "$source_dir" --output /usr/share/doc/deck-os/notices
apt-get clean
printf 'Mixxx build and runtime packages installed. Appliance session installation remains a separate step.\n'
