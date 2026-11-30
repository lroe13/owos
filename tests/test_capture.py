"""Synthetic signal checks; these are not recorded Mixxx or hardware tests."""
import importlib.util
import math
from pathlib import Path
import struct
import tempfile
import unittest
import wave

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('capture', ROOT / 'scripts/analyze-poc-capture.py')
capture = importlib.util.module_from_spec(spec)
spec.loader.exec_module(capture)


class CaptureTests(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.addCleanup(self.directory.cleanup)
        self.path = Path(self.directory.name) / 'capture.wav'

    def write_signal(self, frequencies=(), clipped=False):
        rate = 8000
        with wave.open(str(self.path), 'wb') as wav:
            wav.setparams((2, 2, rate, 0, 'NONE', 'not compressed'))
            frames = bytearray()
            for frame in range(rate * 2):
                value = 32767 if clipped else round(sum(1500 * math.sin(2 * math.pi * frequency * frame / rate)
                                                       for frequency in frequencies))
                frames.extend(struct.pack('<hh', value, value))
            wav.writeframes(frames)

    def test_detects_each_deck_and_both(self):
        for expected, frequencies in [('deck1', [220]), ('deck2', [330]), ('both', [220, 330])]:
            with self.subTest(expected=expected):
                self.write_signal(frequencies)
                result = capture.analyze(self.path, 0, 2, expected)
                self.assertTrue(result['passed'], result['failures'])
                self.assertEqual(len(result['windows']), 8)

    def test_rejects_silence_and_wrong_expected_deck(self):
        self.write_signal()
        self.assertFalse(capture.analyze(self.path, 0, 2, 'both')['passed'])
        self.write_signal([220])
        self.assertFalse(capture.analyze(self.path, 0, 2, 'deck2')['passed'])
        self.assertFalse(capture.analyze(self.path, 0, 2, 'both')['passed'])

    def test_rejects_clipping(self):
        self.write_signal(clipped=True)
        result = capture.analyze(self.path, 0, 2, 'deck1')
        self.assertFalse(result['passed'])
        self.assertGreater(result['clipped_samples'], 0)

    def test_rejects_invalid_ranges_and_malformed_wav(self):
        self.write_signal([220])
        for start, end in [(-1, 1), (0, 3), (0, 0.1), (float('nan'), 1)]:
            with self.subTest(start=start, end=end), self.assertRaises(ValueError):
                capture.analyze(self.path, start, end, 'deck1')
        self.path.write_bytes(b'not a WAV')
        with self.assertRaises((wave.Error, EOFError)):
            capture.analyze(self.path, 0, 1, 'deck1')


if __name__ == '__main__':
    unittest.main()
