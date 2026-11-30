"""Stage small real Git/XZ fixtures and verify them end to end."""
import hashlib
import importlib.util
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
def module(name, file):
    spec = importlib.util.spec_from_file_location(name, ROOT / 'scripts/image' / file)
    result = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(result)
    return result

staging = module('release_staging', 'stage-release.py')
verification = module('release_verify_for_staging', 'verify-release.py')


class ReleaseStagingTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name).resolve()
        self.repo = self.root / 'repository'
        self.repo.mkdir()
        self.git('init', '-q')
        self.git('config', 'user.name', 'Fixture')
        self.git('config', 'user.email', 'fixture@example.invalid')
        (self.repo / 'upstream').mkdir()
        (self.repo / 'upstream/mixxx.env').write_text('MIXXX_COMMIT=' + 'a' * 40 + '\n')
        (self.repo / 'LICENSE').write_text('fixture license')
        (self.repo / 'THIRD_PARTY_NOTICES.md').write_text('fixture notices')
        self.git('add', '.')
        self.git('commit', '-qm', 'fixture source')
        self.commit = self.git('rev-parse', 'HEAD').strip()
        self.raw = self.root / 'image.raw'
        self.raw.write_bytes(b'tiny synthetic image\0' * 100)
        self.boot = self.root / 'boot'
        self.boot.mkdir()
        for name in staging.BOOT_FILES:
            (self.boot / name).write_bytes(name.encode())
        self.validation = self.root / 'evidence.md'
        self.validation.write_text(f'Source {self.commit}\nRaw {hashlib.sha256(self.raw.read_bytes()).hexdigest()}\n')
        self.packages = self.root / 'packages.tsv'
        self.packages.write_text('synthetic fixture package\t0\n')
        self.log = self.root / 'build.log'
        self.log.write_text('fixture build record, not a real build\n')
        self.output = self.root / 'release'

    def git(self, *args):
        return subprocess.check_output(['git', '-C', str(self.repo), *args], text=True)

    def stage(self, **kwargs):
        return staging.stage(self.raw, self.boot, self.repo, self.commit, self.validation,
                             self.packages, self.log, self.output, **kwargs)

    def test_candidate_roundtrip_preserves_inputs_and_contains_exact_git_commit(self):
        before = self.raw.read_bytes()
        result = self.stage(version='0.0.1-dev.20261130.1')
        self.assertEqual(result['version'], '0.0.1-dev.20261130.1')
        self.assertEqual((self.output / 'LICENSE').read_text(), 'fixture license')
        self.assertEqual(result['status'], 'development-candidate')
        verification.verify(self.output, self.raw)
        self.assertEqual(self.raw.read_bytes(), before)
        self.assertFalse((self.output / 'INCOMPLETE').exists())
        self.assertFalse(any(p.suffix == '.raw' for p in self.output.rglob('*')))

    def test_quoted_key_header_test_source_is_not_key_material(self):
        (self.repo / 'fixture.py').write_text("HEADER = '-----BEGIN OPENSSH PRIVATE KEY-----'\n")
        self.git('add', 'fixture.py')
        self.git('commit', '-qm', 'quoted fixture')
        self.commit = self.git('rev-parse', 'HEAD').strip()
        self.stage()
        verification.verify(self.output)

    def test_validated_requires_both_full_identifiers(self):
        self.validation.write_text(self.commit + '\n')
        with self.assertRaisesRegex(ValueError, 'full source commit and raw SHA256'):
            self.stage(validated=True)
        self.assertTrue((self.output / 'INCOMPLETE').exists())
        self.assertFalse((self.output / 'ARTIFACTS.json').exists())

    def test_validated_roundtrip_with_license_inventory(self):
        licenses = self.root / 'licenses'
        licenses.mkdir()
        (licenses / 'NOTICE.txt').write_text('fixture notice')
        result = self.stage(validated=True, license_inventory=licenses)
        self.assertEqual(result['status'], 'emulator-tested-development-poc')
        verification.verify(self.output)
        self.assertEqual((self.output / 'license-inventory/NOTICE.txt').read_text(), 'fixture notice')

    def test_existing_output_and_symlink_input_refuse_before_writes(self):
        self.output.mkdir()
        (self.output / 'preserve').write_text('operator data')
        with self.assertRaisesRegex(ValueError, 'new output'):
            self.stage()
        self.assertEqual((self.output / 'preserve').read_text(), 'operator data')
        self.output = self.root / 'other-output'
        link = self.root / 'raw-link'
        link.symlink_to(self.raw)
        self.raw = link
        with self.assertRaisesRegex(ValueError, 'symlink'):
            self.stage()
        self.assertFalse(self.output.exists())

    def test_dirty_head_refuses_but_explicit_older_commit_archives_only_that_commit(self):
        (self.repo / 'README.md').write_text('new work')
        with self.assertRaisesRegex(ValueError, 'clean worktree'):
            self.stage()
        self.git('add', '.')
        self.git('commit', '-qm', 'later source')
        (self.repo / 'README.md').write_text('uncommitted later changes')
        self.stage()
        verification.verify(self.output)

    def test_compressed_input_is_not_mislabeled_as_raw(self):
        self.raw.write_bytes(b"\xfd7zXZ\x00compressed fixture")
        with self.assertRaisesRegex(ValueError, "must not be compressed"):
            self.stage()
        self.assertFalse(self.output.exists())

    def test_embedded_header_with_real_base64_line_is_refused(self):
        content = 'KEY = """-----BEGIN OPENSSH PRIVATE KEY-----\n' + 'A' * 64 + '\n"""\n'
        (self.repo / 'embedded.py').write_text(content)
        self.git('add', '.')
        self.git('commit', '-qm', 'embedded synthetic key')
        self.commit = self.git('rev-parse', 'HEAD').strip()
        with self.assertRaisesRegex(ValueError, 'private-key header'):
            self.stage()
        self.assertFalse(self.output.exists())

    def test_tracked_private_key_is_refused(self):
        (self.repo / 'secret.txt').write_text('-----BEGIN OPENSSH PRIVATE KEY-----\nfixture\n')
        self.git('add', '.')
        self.git('commit', '-qm', 'unsafe fixture')
        self.commit = self.git('rev-parse', 'HEAD').strip()
        with self.assertRaisesRegex(ValueError, 'private-key header'):
            self.stage()
        self.assertFalse(self.output.exists())


if __name__ == '__main__':
    unittest.main()
