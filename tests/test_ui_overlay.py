"""Exercise overlay ownership against real, disposable Git checkouts."""
import importlib.util
import io
from contextlib import redirect_stdout
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch


SCRIPT = Path(__file__).resolve().parents[1] / 'scripts/apply-mixxx-ui.py'
spec = importlib.util.spec_from_file_location('apply_mixxx_ui', SCRIPT)
overlay = importlib.util.module_from_spec(spec)
spec.loader.exec_module(overlay)


class OverlaySafetyTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name).resolve()
        self.source = self.root / 'upstream'
        self.source.mkdir()
        self.git('init', '--quiet')
        self.git('config', 'user.email', 'fixture@example.invalid')
        self.git('config', 'user.name', 'Overlay fixture')
        self.git('remote', 'add', 'origin', 'https://github.com/mixxxdj/mixxx.git')
        (self.source / 'engine.txt').write_text('upstream\n')
        (self.source / 'unrelated.txt').write_text('preserve this\n')
        self.git('add', '.')
        self.git('commit', '--quiet', '-m', 'fixture baseline')
        self.overlay_root = self.root / 'deck-os'
        self.integration = self.overlay_root / 'integration/mixxx'
        (self.integration / 'src').mkdir(parents=True)
        self.write_version('one')
        self.addCleanup(patch.stopall)
        patch.object(overlay, 'ROOT', self.overlay_root).start()
        patch.object(overlay, 'PIN', self.git('rev-parse', 'HEAD').strip()).start()

    def git(self, *args):
        return subprocess.check_output(
            ['git', '-C', str(self.source), *args], text=True)

    def write_version(self, version):
        (self.integration / 'ui.patch').write_text(
            'diff --git a/engine.txt b/engine.txt\n'
            '--- a/engine.txt\n+++ b/engine.txt\n@@ -1 +1 @@\n'
            f'-upstream\n+overlay {version}\n')
        (self.integration / 'src/widget.cpp').write_text(f'widget {version}\n')

    def apply(self):
        with redirect_stdout(io.StringIO()):
            overlay.apply(self.source)

    def snapshot(self):
        # Includes the ownership marker so refusal must preserve that too.
        return {
            str(path.relative_to(self.source)): path.read_bytes()
            for path in self.source.rglob('*') if path.is_file()
        }

    def test_initial_idempotent_and_versioned_application_preserve_upstream(self):
        self.apply()
        self.assertEqual((self.source / 'engine.txt').read_text(), 'overlay one\n')
        self.assertEqual((self.source / 'src/widget.cpp').read_text(), 'widget one\n')
        before = self.snapshot()
        self.apply()
        self.assertEqual(self.snapshot(), before)
        self.write_version('two')
        self.apply()
        self.assertEqual((self.source / 'engine.txt').read_text(), 'overlay two\n')
        self.assertEqual((self.source / 'src/widget.cpp').read_text(), 'widget two\n')
        self.assertEqual((self.source / 'unrelated.txt').read_text(), 'preserve this\n')
        self.assertEqual(self.git('diff', '--', 'unrelated.txt'), '')

    def test_unrelated_dirty_file_refuses_entire_update_before_mutation(self):
        self.apply()
        self.write_version('two')
        (self.source / 'unrelated.txt').write_text('local work\n')
        before = self.snapshot()
        with self.assertRaisesRegex(ValueError, 'unrelated checkout changes'):
            self.apply()
        self.assertEqual(self.snapshot(), before)

    def test_manual_edit_to_managed_file_refuses_entire_update_before_mutation(self):
        self.apply()
        self.write_version('two')
        (self.source / 'src/widget.cpp').write_text('manual edit\n')
        before = self.snapshot()
        with self.assertRaisesRegex(ValueError, 'edited source file'):
            self.apply()
        self.assertEqual(self.snapshot(), before)


if __name__ == '__main__':
    unittest.main()
