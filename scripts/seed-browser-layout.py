#!/usr/bin/env python3
"""Seed compact Mixxx columns in an offline Deck OS profile, preserving user layouts."""
import argparse
import base64
from contextlib import closing
from pathlib import Path
import sqlite3

# Generated from profiles/browser-layout.textproto with the pinned Mixxx schema:
# protoc --proto_path=MIXXX/src/proto --encode=mixxx.library.HeaderViewState \
#   headers.proto < profiles/browser-layout.textproto | base64
# Named columns: title 236px, artist 150px, bpm 72px, key 54px, duration 84px.
HEADER_STATE = ('CgwIABDsASoFdGl0bGUKDQgAEJYBKgZhcnRpc3QKCQgAEEgqA2JwbQoJCAAQNioD'
                'a2V5Cg4IABBUKghkdXJhdGlvbhAA')
MODELS = ('library', 'playlist', 'crate', 'setlog')


def seed(state: Path) -> int:
    if state.is_symlink() or not state.is_dir():
        raise ValueError('Require an existing, non-symlink Deck OS profile')
    marker = state / '.deck-os-poc'
    database = state / 'mixxxdb.sqlite'
    if marker.is_symlink() or not marker.is_file():
        raise ValueError('Refusing a profile without the Deck OS marker')
    if database.is_symlink() or not database.is_file():
        raise ValueError('Require an existing, non-symlink Mixxx database')
    base64.b64decode(HEADER_STATE, validate=True)
    with closing(sqlite3.connect(database.resolve().as_uri() + '?mode=rw', uri=True)) as connection:
        with connection:
            # Matches Mixxx res/schema.xml revision 1; first boot may not have
            # created settings yet. Never assign a Mixxx schema version here.
            connection.execute('CREATE TABLE IF NOT EXISTS settings ('
                               'name TEXT UNIQUE NOT NULL, value TEXT, '
                               'locked INTEGER DEFAULT 0, hidden INTEGER DEFAULT 0)')
            before = connection.total_changes
            for model in MODELS:
                connection.execute('INSERT OR IGNORE INTO settings (name, value) VALUES (?, ?)',
                                   (f'mixxx.db.model.{model}.header_state_pb', HEADER_STATE))
            return connection.total_changes - before


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('state_dir', type=Path, help='Isolated profile; Mixxx must be stopped')
    args = parser.parse_args()
    try:
        added = seed(args.state_dir)
    except (OSError, ValueError, sqlite3.Error) as error:
        parser.exit(1, f'Browser layout seed refused: {error}\n')
    print(f'Seeded {added} compact browser layouts; existing layouts preserved.')


if __name__ == '__main__':
    main()
