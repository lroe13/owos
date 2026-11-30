#!/usr/bin/env python3
"""Run the Deck OS skin in real Mixxx with a new, isolated fixture-only profile."""
import argparse
from pathlib import Path
import shutil
import sqlite3
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mixxx', required=True, type=Path)
    parser.add_argument('--state-dir', type=Path, default=ROOT / '.local/ui-preview')
    args = parser.parse_args()
    state = args.state_dir.absolute()
    skin = ROOT / 'ui/skins/DeckOS'
    if state.exists() or state.is_symlink():
        parser.error('Choose a new state directory; existing profiles are never overwritten')
    if not (skin / 'skin.xml').is_file() or not args.mixxx.is_file():
        parser.error('Deck OS skin and a Mixxx 2.5.6 executable are required')
    state.mkdir(parents=True)
    (state / '.deck-os-poc').write_text('Deck OS isolated UI preview\n')
    shutil.copytree(skin, state / 'skins/DeckOS')
    fixtures = state / 'fixtures'
    subprocess.run([sys.executable, str(ROOT / 'scripts/generate-fixtures.py'),
                    '--output', str(fixtures)], check=True)
    (state / 'mixxx.cfg').write_text(
        '[Config]\nVersion 2.5.6\nResizableSkin DeckOS\n'
        'show_menubar_hint 0\nhide_menubar 0\nScaleFactor 1\n\n'
        '[Controls]\nLoadWhenDeckPlaying 0\n\n'
        '[Waveform]\nbeatGridAlpha 100\n\n'
        '[Library]\nSyncTrackMetadataExport 0\nSeratoMetadataExport 0\nRescanOnStartup 0\n')
    with sqlite3.connect(state / 'mixxxdb.sqlite') as database:
        database.execute('CREATE TABLE directories (directory TEXT UNIQUE)')
        database.execute('INSERT INTO directories VALUES (?)', (str(fixtures),))
    subprocess.run([sys.executable, str(ROOT / "scripts/seed-browser-layout.py"), str(state)], check=True)
    result = subprocess.run([
        sys.executable, str(ROOT / 'scripts/run-poc.py'), '--mixxx', str(args.mixxx),
        '--state-dir', str(state),
        str(fixtures / 'SYNTHETIC-deck-1-120bpm.wav'),
        str(fixtures / 'SYNTHETIC-deck-2-128bpm.wav'),
    ], check=False)
    raise SystemExit(result.returncode)


if __name__ == '__main__':
    main()
