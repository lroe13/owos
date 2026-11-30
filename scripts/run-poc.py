#!/usr/bin/env python3
"""Launch the pinned stock Mixxx engine with isolated proof-of-concept settings."""
import argparse
import os
from pathlib import Path
import re
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
VERSION = '2.5.6'
MARKER = '.deck-os-poc'


def positive_seconds(value: str) -> int:
    seconds = int(value)
    if seconds <= 0:
        raise argparse.ArgumentTypeError('Timeout must be a positive number of seconds')
    return seconds


def validate_state(path: Path) -> None:
    if path.is_symlink():
        raise ValueError('Settings directory must not be a symlink')
    if path.exists() and (not path.is_dir() or not (path / MARKER).is_file()):
        raise ValueError('Refusing an existing settings directory not created by Deck OS')
    config = path / 'mixxx.cfg'
    if config.is_symlink():
        raise ValueError('Settings file must not be a symlink')
    if config.exists():
        group = ''
        for line in config.read_text().splitlines():
            line = line.strip()
            if line.startswith('[') and line.endswith(']'):
                group = line
            parts = line.split(None, 1)
            if (group == '[Library]' and len(parts) == 2
                    and parts[0] in ('SyncTrackMetadataExport', 'SeratoMetadataExport')
                    and parts[1] not in ('0', 'false')):
                raise ValueError('Disable automatic metadata export in the isolated Mixxx settings before launching')


def command(binary: Path, state: Path, tracks: list[Path], resources: Path | None,
            fullscreen: bool) -> list[str]:
    if len(tracks) != 2 or not all(path.is_file() for path in tracks):
        raise ValueError('Provide exactly two existing audio files')
    validate_state(state)
    result = [str(binary), '--settings-path', str(state)]
    if resources:
        if not (resources / 'skins').is_dir() or not (resources / 'controllers').is_dir():
            raise ValueError('Resource path must contain Mixxx skins and controllers')
        result.extend(['--resource-path', str(resources)])
    if fullscreen:
        result.append('--full-screen')
    return result + ['--'] + [str(path.resolve()) for path in tracks]


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mixxx', type=Path, default=ROOT / 'build/mixxx/mixxx')
    parser.add_argument('--state-dir', type=Path, default=ROOT / '.local/poc')
    parser.add_argument('--resource-path', type=Path)
    parser.add_argument('--full-screen', action='store_true')
    parser.add_argument('--version-timeout', type=positive_seconds, default=20,
                        help='Maximum seconds for the version probe (default: 20)')
    parser.add_argument('--dry-run', action='store_true', help='Print command; do not execute or create state')
    parser.add_argument('tracks', nargs=2, type=Path)
    args = parser.parse_args()
    try:
        binary = args.mixxx.resolve()
        state = args.state_dir.absolute()
        invocation = command(binary, state, args.tracks, args.resource_path, args.full_screen)
        if args.dry_run:
            print(shlex.join(invocation))
            print('DRY RUN: engine version, playback, routing and hardware were not tested.')
            return
        if not binary.is_file() or not os.access(binary, os.X_OK):
            raise ValueError(f'Mixxx executable unavailable: {binary}. Build first or pass --mixxx.')
        # A separate version process must not touch the user's normal Mixxx profile.
        with tempfile.TemporaryDirectory(prefix='deck-os-version-') as version_state:
            checked = subprocess.run([str(binary), '--settings-path', version_state, '--version'],
                                     capture_output=True, text=True,
                                     timeout=args.version_timeout, check=True)
        if not re.search(r'(?<![\w.+-])2\.5\.6(?![\w.+-])', checked.stdout + checked.stderr):
            raise ValueError(f'Expected Mixxx {VERSION}; executable reported a different version')
        if not state.exists():
            state.mkdir(parents=True)
            (state / MARKER).write_text('Deck OS stock-engine proof settings\n')
            (state / 'mixxx.cfg').write_text('[Library]\nSyncTrackMetadataExport 0\nSeratoMetadataExport 0\n')
        print('Stock Mixxx proof: configure outputs at low volume, then start each deck manually.', flush=True)
        raise SystemExit(subprocess.call(invocation))
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        parser.exit(1, f'Cannot launch proof: {error}\n')


if __name__ == '__main__':
    main()
