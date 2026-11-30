#!/usr/bin/env python3
"""Generate deterministic, quiet synthetic WAVs; no music or Rekordbox data."""
import argparse
import math
from pathlib import Path
import struct
import wave

ROOT = Path(__file__).resolve().parents[1]
RATE = 44100
SECONDS = 16
PEAK = 2600  # Below -22 dBFS; output hardware gain is still the operator's responsibility.


def generate(directory: Path) -> list[Path]:
    # A new directory makes refusing overwrite atomic, including dangling symlinks.
    directory.mkdir(parents=True, exist_ok=False)
    paths = []
    for deck, bpm, frequency in ((1, 120, 220), (2, 128, 330)):
        path = directory / f'SYNTHETIC-deck-{deck}-{bpm}bpm.wav'
        with path.open('xb') as output, wave.open(output, 'wb') as wav:
            wav.setparams((2, 2, RATE, 0, 'NONE', 'not compressed'))
            for start in range(0, RATE * SECONDS, RATE):
                samples = bytearray()
                for frame in range(start, start + RATE):
                    time = frame / RATE
                    phase = time % (60 / bpm)
                    envelope = math.exp(-phase * 22) * min(1, phase * 1000)
                    value = round(PEAK * envelope * math.sin(2 * math.pi * frequency * time))
                    samples.extend(struct.pack('<hh', value, value))
                wav.writeframes(samples)
        path.chmod(0o444)
        paths.append(path)
    return paths


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, default=ROOT / '.local/fixtures')
    args = parser.parse_args()
    try:
        for path in generate(args.output):
            print(path)
    except OSError as error:
        parser.exit(1, f'Fixture generation failed: {error}\nUse a new output directory; existing files are never replaced.\n')


if __name__ == '__main__':
    main()
