#!/bin/bash
# Install only into a prepared image root; never run target services here.
set -euo pipefail
if [[ $# -lt 1 || $# -gt 2 ]]; then
  echo "Usage: $0 TARGET_ROOT [REPOSITORY_ROOT]" >&2
  exit 2
fi
repo_root=${2:-$(cd "$(dirname "$0")/../.." && pwd)}
python3 - "$1" "$repo_root" <<'PY'
from contextlib import closing
import os
from pathlib import Path
import shutil
import sqlite3
import subprocess
import sys

root = Path(sys.argv[1]).resolve(strict=True)
repo = Path(sys.argv[2]).resolve(strict=True)
if os.geteuid() != 0 or root == Path('/') or not (root / 'etc/os-release').is_file():
    raise SystemExit('Require root privileges and a prepared target root other than /')


def target(relative):
    path = root / relative
    if not path.resolve().is_relative_to(root):
        raise SystemExit(f'Target path escapes image: {relative}')
    return path


accounts = [line.split(':') for line in target('etc/passwd').read_text().splitlines()]
account = next((entry for entry in accounts if entry[0] == 'deck'), None)
shadow = [line.split(':') for line in target('etc/shadow').read_text().splitlines()]
secret = next((entry[1] for entry in shadow if entry[0] == 'deck'), '')
if account is None or not secret.startswith(('!', '*')):
    raise SystemExit('Provision a password-locked deck user before installing the session')
root_secret = next((entry[1] for entry in shadow if entry[0] == 'root'), '')
if not root_secret.startswith(('!', '*')):
    raise SystemExit('The image root account must have a locked password')
uid, gid = int(account[2]), int(account[3])
if uid == 0:
    raise SystemExit('The deck user must be unprivileged')
if not target('usr/local/bin/mixxx').is_file():
    raise SystemExit('Install Mixxx to /usr/local before installing the session')


release = target('etc/deck-os-release')
release_text = ('DECK_OS_VERSION=0.0.1\nMIXXX_VERSION=2.5.6\n'
                'MIXXX_COMMIT=3ebac449e7e5fe2a0186596657696e87ce8b0e56\n'
                'STATUS=development-poc\nHARDWARE_CERTIFIED=no\n')
if release.is_symlink() or (release.exists() and release.read_text() != release_text):
    raise SystemExit('Refusing to replace an unknown image identity marker')
initialize_identity = not release.exists()
if initialize_identity:
    firstboot_token = 'init=/usr/lib/raspberrypi-sys-mods/firstboot'
    fresh_base = any(firstboot_token in target(relative).read_text().split()
                     for relative in ('boot/firmware/cmdline.txt', 'boot/cmdline.txt')
                     if target(relative).is_file())
    if not fresh_base:
        raise SystemExit('Identity initialization requires the untouched base firstboot marker')
    hostname = target('etc/hostname')
    old_hostname = hostname.read_text().strip() if hostname.exists() else ''
    if old_hostname not in ('', 'raspberrypi'):
        raise SystemExit('Refusing to replace an operator-defined hostname on first install')


def install(source, destination, mode=0o644):
    path = target(destination)
    path.parent.mkdir(parents=True, exist_ok=True)
    if path.is_symlink():
        raise SystemExit(f'Refusing to replace symlink: {destination}')
    shutil.copyfile(repo / source, path)
    path.chmod(mode)


for name in ('deck-os-session', 'deck-os-run'):
    install(f'appliance/{name}', f'usr/local/bin/{name}', 0o755)
install('appliance/deck-os.desktop', 'usr/share/xsessions/deck-os.desktop')
install('appliance/lightdm.conf', 'etc/lightdm/lightdm.conf.d/50-deck-os.conf')
install('appliance/openbox.xml', 'etc/deck-os/openbox.xml')
install('appliance/journald.conf', 'usr/lib/systemd/journald.conf.d/40-deck-os.conf')
install('appliance/deck-os-emulator-console', 'usr/lib/systemd/system-generators/deck-os-emulator-console', 0o755)
install('scripts/run-poc.py', 'opt/deck-os/scripts/run-poc.py', 0o755)
skin = repo / 'ui/skins/DeckOS'
if skin.is_symlink() or not (skin / 'skin.xml').is_file():
    raise SystemExit('Require the self-contained DeckOS skin')
skin_files = list(skin.rglob('*'))
for source in skin_files:
    if source.is_symlink():
        raise SystemExit(f'Refusing skin symlink: {source}')
    target('usr/local/share/mixxx/skins/DeckOS' / source.relative_to(skin))
for source in skin_files:
    if source.is_file():
        install(source.relative_to(repo),
                Path('usr/local/share/mixxx/skins/DeckOS') / source.relative_to(skin))
fixtures = target('opt/deck-os/fixtures')
if not fixtures.exists():
    subprocess.run([sys.executable, str(repo / 'scripts/generate-fixtures.py'), '--output', str(fixtures)], check=True)
state = target('var/lib/deck-os/mixxx')
if state.is_symlink():
    raise SystemExit('Refusing symlinked Mixxx state')
state.mkdir(parents=True, exist_ok=True)
marker = target('var/lib/deck-os/mixxx/.deck-os-poc')
if marker.is_symlink():
    raise SystemExit('Refusing symlinked profile marker')
if not marker.exists() and any(state.iterdir()):
    raise SystemExit('Refusing to adopt existing unmarked Mixxx state')
marker.write_text('Deck OS stock-engine proof settings\n')
config = target('var/lib/deck-os/mixxx/mixxx.cfg')
if not config.exists():
    # Mixxx 2.5.6 mixxxmainwindow.cpp: kMenuBarHintConfigKey and
    # kHideMenuBarConfigKey. SkinLoader::getConfiguredSkin uses ResizableSkin.
    config.write_text('[Config]\nVersion 2.5.6\nshow_menubar_hint 0\nhide_menubar 1\n'
                      'ResizableSkin DeckOS\n\n[Controls]\nLoadWhenDeckPlaying 0\n\n'
                      '[Waveform]\nbeatGridAlpha 100\n\n'
                      '[Library]\nSyncTrackMetadataExport 0\nSeratoMetadataExport 0\nRescanOnStartup 0\n')
database = target('var/lib/deck-os/mixxx/mixxxdb.sqlite')
if not database.exists():
    with closing(sqlite3.connect(database)) as connection, connection:
        connection.execute('CREATE TABLE directories (directory TEXT UNIQUE)')
        connection.execute('INSERT INTO directories VALUES (?)', ('/opt/deck-os/fixtures',))
subprocess.run([sys.executable, str(repo / 'scripts/seed-browser-layout.py'), str(state)], check=True)
for path in [target('var/lib/deck-os'), *target('var/lib/deck-os').rglob('*')]:
    if path.is_symlink():
        raise SystemExit(f'Refusing symlink in image state: {path}')
    os.chown(path, uid, gid)

systemd = target('etc/systemd/system')
systemd.mkdir(parents=True, exist_ok=True)
# These links refer to paths inside the booted guest, not the build host.
for name, destination in (('default.target', '/lib/systemd/system/graphical.target'),
                          ('display-manager.service', '/lib/systemd/system/lightdm.service'),
                          ('ssh.service', '/dev/null'), ('sshd.service', '/dev/null'),
                          ('ssh.socket', '/dev/null'), ('userconfig.service', '/dev/null'),
                          ('rpi-eeprom-update.service', '/dev/null')):
    path = systemd / name
    if path.exists() or path.is_symlink():
        if not path.is_symlink():
            raise SystemExit(f'Refusing to replace regular unit file: {path}')
        path.unlink()
    path.symlink_to(destination)
if initialize_identity:
    hosts = target('etc/hosts')
    lines = hosts.read_text().splitlines() if hosts.exists() else ['127.0.0.1 localhost', '::1 localhost ip6-localhost ip6-loopback']
    updated = []
    for line in lines:
        if line.split('#', 1)[0].split()[:1] == ['127.0.1.1']:
            continue
        updated.append(line)
    updated.append('127.0.1.1\tdeck-os')
    hostname.write_text('deck-os\n')
    hosts.write_text('\n'.join(updated) + '\n')
    machine_id = target('etc/machine-id')
    if machine_id.is_symlink():
        raise SystemExit('Refusing symlinked /etc/machine-id')
    machine_id.write_text('')
    # D-Bus must use systemd's newly generated ID, not a copied second identity.
    dbus_id = root / 'var/lib/dbus/machine-id'
    target('var/lib/dbus').mkdir(parents=True, exist_ok=True)
    if dbus_id.is_symlink() or dbus_id.is_file():
        dbus_id.unlink()
    elif dbus_id.exists():
        raise SystemExit('Unexpected D-Bus machine-id path type')
    dbus_id.symlink_to('../../../etc/machine-id')
    # Only known generated host key filenames in the fresh target are removed.
    ssh_dir = target('etc/ssh')
    for key in ssh_dir.glob('ssh_host_*_key*'):
        if key.name.endswith(('_key', '_key.pub')):
            if key.is_dir():
                raise SystemExit(f'Unexpected SSH host key directory: {key}')
            key.unlink()
    release.write_text(release_text)

# Preserve board firmware arguments and PARTUUID; remove only the completed
# provisioning wizard entry point, not unrelated init settings.
for relative in ('boot/firmware/cmdline.txt', 'boot/cmdline.txt'):
    cmdline = target(relative)
    if cmdline.is_file() and not cmdline.is_symlink():
        original = cmdline.read_text()
        tokens = original.split()
        firstboot = 'init=/usr/lib/raspberrypi-sys-mods/firstboot'
        if firstboot in tokens:
            cmdline.write_text(' '.join(token for token in tokens if token != firstboot) + '\n')
print(f'Installed Deck OS session into {root}; no target services started')
PY
