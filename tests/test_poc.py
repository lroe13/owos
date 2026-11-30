"""Harness contracts only: these tests do not run a DJ engine or hardware."""
import array
import argparse
import importlib.util
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
import subprocess
import wave

ROOT = Path(__file__).resolve().parents[1]


def load(name):
    spec = importlib.util.spec_from_file_location(name, ROOT / 'scripts' / f'{name}.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


launcher = load('run-poc')
fixtures = load('generate-fixtures')


class ProofTests(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory()
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name)

    def test_version_timeout_must_be_positive(self):
        for value in ('0', '-1'):
            with self.subTest(value=value), self.assertRaises(argparse.ArgumentTypeError):
                launcher.positive_seconds(value)
        self.assertEqual(launcher.positive_seconds('180'), 180)

    def test_version_probe_uses_timeout_and_still_rejects_wrong_engine(self):
        binary = self.root / 'mixxx'
        binary.touch()
        binary.chmod(0o700)
        track = self.root / 'track.wav'
        track.touch()
        for options, timeout in (([], 20), (['--version-timeout', '180'], 180)):
            with self.subTest(timeout=timeout):
                state = self.root / 'state'
                argv = ['run-poc', '--mixxx', str(binary), '--state-dir', str(state),
                        *options, str(track), str(track)]
                with patch('sys.argv', argv), patch.object(launcher.subprocess, 'run') as probe, \
                        patch.object(launcher.subprocess, 'call') as start, \
                        patch('sys.stderr'), self.assertRaises(SystemExit) as failure:
                    probe.return_value = subprocess.CompletedProcess([], 0, 'Mixxx 2.5.5', '')
                    launcher.main()
                self.assertEqual(failure.exception.code, 1)
                self.assertEqual(probe.call_args.kwargs['timeout'], timeout)
                self.assertTrue(probe.call_args.kwargs['check'])
                start.assert_not_called()
                self.assertFalse(state.exists())

    def test_fixture_audio_is_quiet_stereo_and_overwrite_is_refused(self):
        directory = self.root / 'fixtures'
        paths = fixtures.generate(directory)
        self.assertEqual(len(paths), 2)
        for path in paths:
            with wave.open(str(path)) as wav:
                self.assertEqual((wav.getnchannels(), wav.getsampwidth(), wav.getframerate()), (2, 2, 44100))
                self.assertEqual(wav.getnframes(), 44100 * 16)
                data = array.array('h', wav.readframes(wav.getnframes()))
                self.assertGreater(max(data), 0)
                self.assertLessEqual(max(abs(value) for value in data), fixtures.PEAK)
        with self.assertRaises(FileExistsError):
            fixtures.generate(directory)

    def test_command_loads_two_decks_without_playing_or_writing_state(self):
        tracks = [self.root / '-left track.wav', self.root / 'right.wav']
        for track in tracks:
            track.touch()
        state = self.root / 'new-state'
        result = launcher.command(Path('/mixxx'), state, tracks, None, False)
        self.assertEqual(result, ['/mixxx', '--settings-path', str(state), '--', *[str(track.resolve()) for track in tracks]])
        self.assertFalse(state.exists())
        self.assertNotIn('--start-autodj', result)

    def test_existing_unmarked_state_and_symlink_are_refused(self):
        with self.assertRaises(ValueError):
            launcher.validate_state(self.root)
        link = self.root / 'link'
        link.symlink_to(self.root, target_is_directory=True)
        with self.assertRaises(ValueError):
            launcher.validate_state(link)

    def test_metadata_export_enabled_in_reused_state_is_refused(self):
        (self.root / launcher.MARKER).touch()
        config = self.root / 'mixxx.cfg'
        config.write_text('[Library]\nSyncTrackMetadataExport 1\n')
        with self.assertRaises(ValueError):
            launcher.validate_state(self.root)
        config.write_text('[Library]\nSyncTrackMetadataExport 0\nSeratoMetadataExport 0\n')
        launcher.validate_state(self.root)

    def test_malformed_section_does_not_hide_enabled_metadata_export(self):
        (self.root / launcher.MARKER).touch()
        config = self.root / 'mixxx.cfg'
        for key in ('SyncTrackMetadataExport', 'SeratoMetadataExport'):
            with self.subTest(key=key):
                config.write_text(f'[Library]\n[not-a-section\n{key} 1\n')
                with self.assertRaises(ValueError):
                    launcher.validate_state(self.root)

    def test_missing_track_and_wrong_resource_directory_are_refused(self):
        track = self.root / 'test.wav'
        track.touch()
        with self.assertRaises(ValueError):
            launcher.command(Path('/mixxx'), self.root / 'state', [track, self.root / 'missing'], None, False)
        with self.assertRaises(ValueError):
            launcher.command(Path('/mixxx'), self.root / 'state', [track, track], self.root, False)


if __name__ == '__main__':
    unittest.main()
