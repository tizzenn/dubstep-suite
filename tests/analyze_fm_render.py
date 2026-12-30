#!/usr/bin/env python3
"""Verify that enabling FM produces a measurable, finite change in host audio."""

import math
import sys
import wave
from array import array


def read_samples(path):
    with wave.open(path, "rb") as wav:
        if (wav.getnchannels(), wav.getsampwidth(), wav.getframerate()) != (2, 2, 44100):
            raise SystemExit(f"FAIL: unexpected WAV format in {path}")
        frames = wav.getnframes()
        raw = wav.readframes(frames)
    values = array("h")
    values.frombytes(raw)
    if sys.byteorder != "little":
        values.byteswap()
    return [value / 32768.0 for value in values]


if len(sys.argv) != 3:
    raise SystemExit("usage: analyze_fm_render.py <fm-off.wav> <fm-on.wav>")

dry = read_samples(sys.argv[1])
wet = read_samples(sys.argv[2])
if len(dry) != len(wet) or not dry:
    raise SystemExit("FAIL: render lengths differ or are empty")
if not all(math.isfinite(x) for x in dry + wet):
    raise SystemExit("FAIL: non-finite samples")

difference = math.sqrt(sum((a - b) ** 2 for a, b in zip(dry, wet)) / len(dry))
wet_rms = math.sqrt(sum(x * x for x in wet) / len(wet))
if difference < 0.002:
    raise SystemExit(f"FAIL: FM has no measurable effect (difference RMS={difference:.6f})")
if wet_rms < 0.0001 or max(abs(x) for x in wet) >= 0.999:
    raise SystemExit(f"FAIL: FM render is silent or clipped (RMS={wet_rms:.6f})")

print(f"PASS: FM changes the host render (difference RMS={difference:.5f}, FM RMS={wet_rms:.5f})")
