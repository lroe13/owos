"""Release corruption, provenance and traversal checks using tiny real archives."""
import hashlib
import importlib.util
import io
import json
import lzma
from pathlib import Path
import tarfile
import tempfile
import unittest

spec = importlib.util.spec_from_file_location('release_verify',
        Path(__file__).resolve().parents[1] / 'scripts/image/verify-release.py')
verify = importlib.util.module_from_spec(spec)
spec.loader.exec_module(verify)


class ReleaseVerificationTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.commit = 'a' * 40
        self.raw = b'synthetic raw image\0' * 20
        (self.root / 'test.img.xz').write_bytes(lzma.compress(self.raw))
        (self.root / 'SOURCE-COMMIT.txt').write_text(self.commit + '\n')
        with tarfile.open(self.root / 'test-source.tar.gz', 'w:gz',
                          format=tarfile.PAX_FORMAT, pax_headers={'comment': self.commit}) as archive:
            data = b'fixture source\n'
            info = tarfile.TarInfo('source/README.md')
            info.size = len(data)
            archive.addfile(info, io.BytesIO(data))
        (self.root / 'emulator-boot').mkdir()
        for name in ('kernel8.img', 'initramfs8', 'bcm2711-rpi-4-b.dtb', 'bcm2711-rpi-4-b-emulator.dtb'):
            (self.root / 'emulator-boot' / name).write_bytes(b'boot fixture')
        self.manifest = {'source_commit': self.commit, 'raw_image': self.record(self.raw),
                         'artifacts': [dict(path=str(p.relative_to(self.root)), **self.record(p.read_bytes()))
                                       for p in sorted(self.root.rglob('*')) if p.is_file()]}
        self.save()

    @staticmethod
    def record(data):
        return {'bytes': len(data), 'sha256': hashlib.sha256(data).hexdigest()}

    def save(self):
        (self.root / 'ARTIFACTS.json').write_text(json.dumps(self.manifest))
        files = sorted(p for p in self.root.rglob('*') if p.is_file() and p.name != 'SHA256SUMS')
        (self.root / 'SHA256SUMS').write_text(''.join(
            f'{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.relative_to(self.root)}\n' for p in files))

    def test_complete_release_and_optional_raw_are_verified_without_mutation(self):
        before = {p: p.read_bytes() for p in self.root.rglob('*') if p.is_file()}
        self.assertIn('XZ integrity', '\n'.join(verify.verify(self.root)))
        raw = self.root / 'raw.img'
        raw.write_bytes(self.raw)
        verify.verify(self.root, raw)
        self.assertTrue(all(p.read_bytes() == data for p, data in before.items()))

    def test_corrupt_artifact_fails_checksum(self):
        (self.root / 'test.img.xz').write_bytes(b'corrupt')
        with self.assertRaisesRegex(ValueError, 'Checksum mismatch'):
            verify.verify(self.root)

    def test_self_consistent_compressed_hash_still_checks_raw_payload(self):
        self.manifest['raw_image']['sha256'] = '0' * 64
        self.save()
        with self.assertRaisesRegex(ValueError, 'Decompressed image'):
            verify.verify(self.root)

    def test_archive_commit_mismatch_is_rejected(self):
        self.manifest['source_commit'] = 'b' * 40
        (self.root / 'SOURCE-COMMIT.txt').write_text('b' * 40 + '\n')
        for item in self.manifest['artifacts']:
            if item['path'] == 'SOURCE-COMMIT.txt':
                item.update(self.record((self.root / item['path']).read_bytes()))
        self.save()
        with self.assertRaisesRegex(ValueError, 'archive Git commit'):
            verify.verify(self.root)

    def test_traversal_and_symlink_are_refused(self):
        with self.assertRaisesRegex(ValueError, 'Unsafe release path'):
            verify.release_file(self.root, '../outside')
        (self.root / 'link').symlink_to(self.root / 'SOURCE-COMMIT.txt')
        with self.assertRaisesRegex(ValueError, 'symlink'):
            verify.release_file(self.root, 'link')

    def test_manifest_size_is_checked_separately_from_checksum_list(self):
        self.manifest['artifacts'][0]['bytes'] += 1
        self.save()
        with self.assertRaisesRegex(ValueError, 'size/hash mismatch'):
            verify.verify(self.root)


if __name__ == '__main__':
    unittest.main()
