"""Offline database contracts; these tests do not validate rendered columns."""
from contextlib import closing
import importlib.util
from pathlib import Path
import sqlite3
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('seed_browser', ROOT / 'scripts/seed-browser-layout.py')
layout = importlib.util.module_from_spec(spec)
spec.loader.exec_module(layout)


class BrowserLayoutTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.state = Path(self.temp.name)
        (self.state / '.deck-os-poc').touch()
        self.database = self.state / 'mixxxdb.sqlite'
        with closing(sqlite3.connect(self.database)) as connection, connection:
            connection.execute('CREATE TABLE directories (directory TEXT UNIQUE)')
            connection.execute('INSERT INTO directories VALUES (?)', ('/media/music',))

    def test_fresh_seed_is_repeatable_and_preserves_tracks_and_operator_layout(self):
        self.assertEqual(layout.seed(self.state), 4)
        with closing(sqlite3.connect(self.database)) as connection, connection:
            self.assertEqual(connection.execute('SELECT directory FROM directories').fetchall(),
                             [('/media/music',)])
            connection.execute('UPDATE settings SET value=? WHERE name=?',
                               ('operator-layout', 'mixxx.db.model.library.header_state_pb'))
        self.assertEqual(layout.seed(self.state), 0)
        with closing(sqlite3.connect(self.database)) as connection, connection:
            self.assertEqual(connection.execute('SELECT value FROM settings WHERE name=?',
                             ('mixxx.db.model.library.header_state_pb',)).fetchone(),
                             ('operator-layout',))
            self.assertEqual(connection.execute('SELECT count(*) FROM settings WHERE name LIKE ?',
                             ('mixxx.schema.%',)).fetchone(), (0,))

    def test_unmarked_profile_and_symlink_database_are_refused(self):
        (self.state / '.deck-os-poc').unlink()
        with self.assertRaises(ValueError):
            layout.seed(self.state)
        (self.state / '.deck-os-poc').touch()
        original = self.state / 'original.sqlite'
        self.database.rename(original)
        self.database.symlink_to(original)
        with self.assertRaises(ValueError):
            layout.seed(self.state)


if __name__ == '__main__':
    unittest.main()
