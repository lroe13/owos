#!/usr/bin/env python3
"""Check a PCM16 capture for the two synthetic Deck OS test tones.

Example: python3 scripts/analyze-poc-capture.py capture.wav --start 2 --end 6 --expect both
Select steady playback away from transitions, with pitch at zero and effects off.
Output is JSON; exit 0 means the selected signal check passed, not hardware validation.
"""
import argparse
import array
import json
import math
from pathlib import Path
import sys
import wave

TONES = {'deck1': 220, 'deck2': 330}
SILENCE_RMS = 0.0001  # -80 dBFS; well below the quiet synthetic fixtures.
PRESENCE_RATIO = 0.20


def tone_rms(samples: list[float], rate: int, frequency: int) -> float:
    """Hann-windowed Goertzel projection, expressed as sinusoid RMS."""
    count = len(samples)
    omega = 2 * math.pi * frequency / rate
    coefficient = 2 * math.cos(omega)
    previous = before_previous = weight_sum = 0.0
    for index, sample in enumerate(samples):
        weight = 0.5 - 0.5 * math.cos(2 * math.pi * index / (count - 1))
        current = sample * weight + coefficient * previous - before_previous
        before_previous, previous = previous, current
        weight_sum += weight
    power = max(0.0, previous * previous + before_previous * before_previous
                - coefficient * previous * before_previous)
    return math.sqrt(2 * power) / weight_sum


def analyze(path: Path, start: float, end: float, expected: str,
            window_seconds: float = 0.25) -> dict:
    if not all(math.isfinite(value) for value in (start, end, window_seconds)):
        raise ValueError('Times must be finite')
    if start < 0 or end - start < 0.5 or not 0.05 <= window_seconds <= 1:
        raise ValueError('Use start >= 0, at least 0.5 seconds of audio and windows from 0.05 to 1 second')
    if expected not in ('deck1', 'deck2', 'both'):
        raise ValueError('Expected signal must be deck1, deck2 or both')
    windows = []
    with wave.open(str(path), 'rb') as wav:
        channels, width, rate, frames, compression, _ = wav.getparams()
        if width != 2 or compression != 'NONE' or channels not in (1, 2):
            raise ValueError('Capture must be uncompressed PCM16 mono or stereo WAV')
        if rate < 8000 or end > frames / rate:
            raise ValueError('Capture sample rate is too low or selected interval exceeds the file')
        first, last = round(start * rate), round(end * rate)
        wav.setpos(first)
        window_frames = max(2, round(window_seconds * rate))
        for offset in range(first, last, window_frames):
            count = min(window_frames, last - offset)
            raw = wav.readframes(count)
            if len(raw) != count * channels * width:
                raise ValueError('Truncated WAV payload')
            values = array.array('h', raw)
            if sys.byteorder != 'little':
                values.byteswap()
            # A tiny final fragment contributes to RMS and clipping, but not projection.
            rms = math.sqrt(sum((value / 32768) ** 2 for value in values) / len(values))
            projected = {}
            for deck, frequency in TONES.items():
                channel_rms = [tone_rms([value / 32768 for value in values[channel::channels]], rate, frequency)
                               if count >= rate * 0.05 else 0.0 for channel in range(channels)]
                projected[deck] = math.sqrt(sum(value * value for value in channel_rms) / channels)
            windows.append({'start_seconds': offset / rate, 'frames': count,
                            'rms': rms, 'tone_rms': projected,
                            'clipped_samples': sum(abs(value) >= 32760 for value in values)})
    total_frames = sum(window['frames'] for window in windows)
    overall_rms = math.sqrt(sum(window['rms'] ** 2 * window['frames'] for window in windows) / total_frames)
    overall_tones = {deck: math.sqrt(sum(window['tone_rms'][deck] ** 2 * window['frames']
                                        for window in windows) / total_frames) for deck in TONES}
    threshold = max(SILENCE_RMS, overall_rms * PRESENCE_RATIO)
    present = [deck for deck, value in overall_tones.items() if value >= threshold]
    required = list(TONES) if expected == 'both' else [expected]
    clipping = sum(window['clipped_samples'] for window in windows)
    reasons = []
    if overall_rms < SILENCE_RMS:
        reasons.append('Selected capture is silent or below the signal floor')
    if set(present) != set(required):
        reasons.append(f'Expected {required}; detected {present}')
    if clipping:
        reasons.append('Capture contains samples at or near PCM16 clipping')
    return {'capture': str(path), 'start_seconds': start, 'end_seconds': end,
            'sample_rate': rate, 'channels': channels, 'expected': expected,
            'rms': overall_rms, 'tone_rms': overall_tones, 'presence_threshold': threshold,
            'present': present, 'clipped_samples': clipping, 'passed': not reasons,
            'failures': reasons, 'windows': windows,
            'scope': 'Synthetic tone presence only; no hardware, latency, BPM, or audio-quality guarantee'}


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('capture', type=Path)
    parser.add_argument('--start', required=True, type=float, help='Interval start in seconds')
    parser.add_argument('--end', required=True, type=float, help='Interval end in seconds; select at least 0.5 s')
    parser.add_argument('--expect', required=True, choices=('deck1', 'deck2', 'both'))
    parser.add_argument('--window', type=float, default=0.25, help='Analysis window seconds (default 0.25)')
    args = parser.parse_args()
    try:
        result = analyze(args.capture, args.start, args.end, args.expect, args.window)
    except (OSError, ValueError, wave.Error, EOFError) as error:
        parser.exit(2, f'Cannot analyze capture: {error}\n')
    print(json.dumps(result, indent=2))
    raise SystemExit(0 if result['passed'] else 1)


if __name__ == '__main__':
    main()
