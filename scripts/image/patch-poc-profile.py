#!/usr/bin/env python3
"""Update the known pristine 0.0.1 image seed, launchers and DeckOS skin."""
import argparse
import hashlib
import os
from pathlib import Path
import tempfile
import subprocess
import sys

OLD_CONFIG = ('[Config]\nVersion 2.5.6\n\n[Library]\n'
              'SyncTrackMetadataExport 0\nSeratoMetadataExport 0\nRescanOnStartup 0\n')
MENU_CONFIG = OLD_CONFIG.replace('Version 2.5.6\n',
                                'Version 2.5.6\nshow_menubar_hint 0\nhide_menubar 0\n')
PERFORMANCE_CONFIG = OLD_CONFIG.replace('Version 2.5.6\n',
                               'Version 2.5.6\nshow_menubar_hint 0\nhide_menubar 1\n'
                               'ResizableSkin DeckOS\n')
PRIOR_CONFIG = PERFORMANCE_CONFIG.replace('[Library]\n',
                                        '[Controls]\nLoadWhenDeckPlaying 0\n\n[Library]\n')
NEW_CONFIG = PRIOR_CONFIG.replace('[Library]\n', '[Waveform]\nbeatGridAlpha 100\n\n[Library]\n')
INVALID_ALPHA_CONFIG = NEW_CONFIG.replace("beatGridAlpha 100", "beatGridAlpha 180")
FILES = (
    ('scripts/run-poc.py', 'opt/deck-os/scripts/run-poc.py'),
    ('appliance/deck-os-run', 'usr/local/bin/deck-os-run'),
    ('appliance/deck-os-session', 'usr/local/bin/deck-os-session'),
)


def target_path(root: Path, relative: str) -> Path:
    path = root / relative
    if path.is_symlink() or not path.resolve().is_relative_to(root):
        raise ValueError(f'Refusing symlink or escaping target: {relative}')
    return path


def replace_file(path: Path, data: bytes, mode: int, owner: tuple[int, int]) -> None:
    descriptor, temporary = tempfile.mkstemp(prefix='.deck-patch-', dir=path.parent)
    temporary_path = Path(temporary)
    try:
        with os.fdopen(descriptor, 'wb') as output:
            output.write(data)
            output.flush()
            os.fsync(output.fileno())
        temporary_path.chmod(mode)
        os.chown(temporary_path, *owner)
        os.replace(temporary_path, path)
    finally:
        temporary_path.unlink(missing_ok=True)


def patch(root: Path, repo: Path) -> None:
    if os.geteuid() != 0 or root == Path('/'):
        raise ValueError('Run as root against an offline mounted image, never /')
    release = target_path(root, 'etc/deck-os-release').read_text().splitlines()
    if 'DECK_OS_VERSION=0.0.1' not in release or 'MIXXX_VERSION=2.5.6' not in release:
        raise ValueError('Target is not the known Deck OS 0.0.1 proof image')
    target_path(root, 'var/lib/deck-os/mixxx/.deck-os-poc').read_bytes()
    config = target_path(root, 'var/lib/deck-os/mixxx/mixxx.cfg')
    if config.read_text() not in (OLD_CONFIG, MENU_CONFIG, PERFORMANCE_CONFIG, PRIOR_CONFIG, INVALID_ALPHA_CONFIG, NEW_CONFIG):
        raise ValueError('Profile differs from the pristine seed; refusing to overwrite operator settings')
    sources = []
    for source, destination in FILES:
        path = target_path(root, destination)
        if not path.is_file():
            raise ValueError(f'Missing installed launcher: {destination}')
        sources.append((source, path, (repo / source).read_bytes(), 0o755))
    policy_source = repo / 'appliance/journald.conf'
    if policy_source.is_symlink() or not policy_source.is_file():
        raise ValueError('Require a regular journald policy source')
    policy = target_path(root, 'usr/lib/systemd/journald.conf.d/40-deck-os.conf')
    # Do not traverse even an in-image symlink for this new policy destination.
    # Existing operator overrides in /etc are deliberately left untouched.
    for parent in policy.parents:
        if parent == root:
            break
        if parent.is_symlink() or (parent.exists() and not parent.is_dir()):
            raise ValueError(f'Invalid journald policy directory: {parent}')
    policy_data = policy_source.read_bytes()
    if policy.exists() and (not policy.is_file() or policy.read_bytes() != policy_data):
        raise ValueError('Journald policy differs; refusing to overwrite operator settings')
    sources.append(('appliance/journald.conf', policy, policy_data, 0o644))
    skin = repo / 'ui/skins/DeckOS'
    if skin.is_symlink() or not (skin / 'skin.xml').is_file():
        raise ValueError('Require the self-contained DeckOS skin')
    for source in sorted(skin.rglob('*')):
        if source.is_symlink():
            raise ValueError(f'Refusing skin symlink: {source}')
        destination = target_path(root, str(Path('usr/local/share/mixxx/skins/DeckOS') /
                                            source.relative_to(skin)))
        if source.is_file():
            if destination.exists() and not destination.is_file():
                raise ValueError(f'Invalid skin destination: {destination}')
            sources.append((str(source.relative_to(repo)), destination, source.read_bytes(), 0o644))
    # Complete validation before replacing any target file.
    config_stat = config.stat()
    for source, destination, content, mode in sources:
        destination.parent.mkdir(parents=True, exist_ok=True)
        replace_file(destination, content, mode, (0, 0))
        print(f'{hashlib.sha256(content).hexdigest()}  {source}')
    replace_file(config, NEW_CONFIG.encode(), config_stat.st_mode & 0o777,
                 (config_stat.st_uid, config_stat.st_gid))
    subprocess.run([sys.executable, str(repo / 'scripts/seed-browser-layout.py'),
                    str(root / 'var/lib/deck-os/mixxx')], check=True)
    print('Patched launchers, journal policy, DeckOS skin and pristine profile; firmware and database untouched.')


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('image_root', type=Path)
    parser.add_argument('repository_root', type=Path)
    args = parser.parse_args()
    try:
        patch(args.image_root.resolve(strict=True), args.repository_root.resolve(strict=True))
    except (OSError, ValueError) as error:
        parser.exit(1, f'Image patch refused: {error}\n')


if __name__ == '__main__':
    main()
