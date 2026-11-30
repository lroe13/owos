"""Safety tests use local Git fixtures, not a Mixxx engine or hardware."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class BootstrapTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        (self.root / "scripts").mkdir()
        (self.root / "upstream").mkdir()
        shutil.copy(ROOT / "scripts/bootstrap-mixxx.sh", self.root / "scripts")
        self.repo = self.root / "checkout with spaces"
        self.repo.mkdir()
        self.git("init")
        self.git("-c", "user.name=Fixture", "-c", "user.email=fixture@example.invalid",
                 "commit", "--allow-empty", "-m", "fixture")
        self.commit = self.git("rev-parse", "HEAD").stdout.strip()
        self.git("remote", "add", "origin", "https://example.invalid/upstream.git")
        (self.root / "upstream/mixxx.env").write_text(
            "MIXXX_REPOSITORY=https://example.invalid/upstream.git\n"
            f"MIXXX_COMMIT={self.commit}\nMIXXX_TAG=fixture\n")

    def git(self, *args):
        return subprocess.run(["git", "-C", str(self.repo), *args], check=True,
                              text=True, capture_output=True)

    def run_bootstrap(self, path=None):
        return subprocess.run(["bash", str(self.root / "scripts/bootstrap-mixxx.sh"),
                               str(path or self.repo)], text=True, capture_output=True)

    def test_accepts_exact_clean_checkout_with_spaces(self):
        self.assertEqual(self.run_bootstrap().returncode, 0)

    def test_refuses_untracked_files_without_removing_them(self):
        sentinel = self.repo / "local work"
        sentinel.write_text("keep me")
        self.assertNotEqual(self.run_bootstrap().returncode, 0)
        self.assertEqual(sentinel.read_text(), "keep me")

    def test_refuses_different_origin(self):
        self.git("remote", "set-url", "origin", "https://example.invalid/other.git")
        self.assertNotEqual(self.run_bootstrap().returncode, 0)

    def test_refuses_different_commit_without_resetting_it(self):
        self.git("-c", "user.name=Fixture", "-c", "user.email=fixture@example.invalid",
                 "commit", "--allow-empty", "-m", "local work")
        head = self.git("rev-parse", "HEAD").stdout
        self.assertNotEqual(self.run_bootstrap().returncode, 0)
        self.assertEqual(self.git("rev-parse", "HEAD").stdout, head)

    def test_refuses_non_git_directory_and_symlink(self):
        directory = self.root / "not git"
        directory.mkdir()
        self.assertNotEqual(self.run_bootstrap(directory).returncode, 0)
        link = self.root / "link"
        link.symlink_to(self.repo)
        self.assertNotEqual(self.run_bootstrap(link).returncode, 0)


if __name__ == "__main__":
    unittest.main()
