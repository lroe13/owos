"""Notice copies use the pinned checkout and reject redirected output paths."""
import importlib.util
from pathlib import Path
import subprocess
import tempfile
import unittest

SPEC = importlib.util.spec_from_file_location('notices', Path(__file__).resolve().parents[1] / 'scripts/image/install-notices.py')
notices = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(notices)


class NoticeTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name).resolve()
        self.repo = self.root / 'repo'
        self.source = self.root / 'upstream'
        self.repo.mkdir()
        self.source.mkdir()
        def git(*args):
            return subprocess.check_output(['git', '-C', str(self.source), *args], text=True)
        git('init', '-q')
        git('config', 'user.name', 'Fixture')
        git('config', 'user.email', 'fixture@example.invalid')
        for name in ('LICENSE', 'COPYING'):
            (self.source / name).write_text('fixture upstream ' + name)
        git('add', '.')
        git('commit', '-qm', 'fixture')
        (self.repo / 'upstream').mkdir()
        (self.repo / 'upstream/mixxx.env').write_text('MIXXX_COMMIT=' + git('rev-parse', 'HEAD'))
        for name in ('LICENSE', 'THIRD_PARTY_NOTICES.md'):
            (self.repo / name).write_text('fixture project ' + name)
        self.output = self.root / 'notices'

    def test_copies_four_notices_and_is_repeatable(self):
        first = notices.install(self.repo, self.source, self.output)
        self.assertEqual(len(first), 4)
        self.assertEqual(first, notices.install(self.repo, self.source, self.output))
        self.assertEqual((self.output / 'MIXXX-COPYING').read_bytes(), (self.source / 'COPYING').read_bytes())

    def test_upstream_notice_comes_from_pinned_commit_not_worktree(self):
        expected = (self.source / 'LICENSE').read_bytes()
        (self.source / 'LICENSE').write_text('local modification')
        notices.install(self.repo, self.source, self.output)
        self.assertEqual((self.output / 'MIXXX-LICENSE').read_bytes(), expected)

    def test_wrong_pin_refuses_without_output(self):
        (self.repo / 'upstream/mixxx.env').write_text('MIXXX_COMMIT=' + '0' * 40)
        with self.assertRaisesRegex(ValueError, 'pin'):
            notices.install(self.repo, self.source, self.output)
        self.assertFalse(self.output.exists())

    def test_redirected_notice_refuses_before_replacing_any_file(self):
        self.output.mkdir()
        victim = self.root / 'preserved'
        victim.write_text('preserve')
        (self.output / 'LICENSE').symlink_to(victim)
        with self.assertRaisesRegex(ValueError, 'symlink'):
            notices.install(self.repo, self.source, self.output)
        self.assertEqual(victim.read_text(), 'preserve')
        self.assertEqual(len(list(self.output.iterdir())), 1)
