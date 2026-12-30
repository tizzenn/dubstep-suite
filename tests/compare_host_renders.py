#!/usr/bin/env python3
"""Compare two host-simulator WAVs and require a meaningful audible difference."""

import math
import sys
import wave
from array import array


def read_wav(path):
    with wave.open(path, "rb") as wav:
        fmt = (wav.getnchannels(), wav.getsampwidth(), wav.getframerate(), wav.getnframes())
        raw = wav.readframes(wav.getnframes())
    if fmt[0] != 2 or fmt[1] != 2 or fmt[2] != 44100 or fmt[3] == 0:
        raise SystemExit(f"FAIL: unexpected WAV format in {path}: {fmt}")
    samples = array("h")
    samples.frombytes(raw)
    if sys.byteorder != "little":
        samples.byteswap()
    return fmt, samples


if len(sys.argv) != 3:
    raise SystemExit("usage: compare_host_renders.py <reference.wav> <processed.wav>")

fmt_a, a = read_wav(sys.argv[1])
fmt_b, b = read_wav(sys.argv[2])
if fmt_a != fmt_b or len(a) != len(b):
    raise SystemExit("FAIL: WAV renders do not have matching formats and lengths")

diff_sq = 0.0
ref_sq = 0.0
for left, right in zip(a, b):
    x = left / 32768.0
    y = right / 32768.0
    diff_sq += (x - y) ** 2
    ref_sq += x ** 2

diff_rms = math.sqrt(diff_sq / len(a))
ref_rms = math.sqrt(ref_sq / len(a))
if not math.isfinite(diff_rms) or diff_rms < 0.001:
    raise SystemExit(f"FAIL: processing made no meaningful difference (difference RMS={diff_rms:.6f})")
if ref_rms < 0.0001:
    raise SystemExit(f"FAIL: reference render is silent (RMS={ref_rms:.6f})")

print(f"PASS: renders differ audibly (difference RMS={diff_rms:.5f}, reference RMS={ref_rms:.5f})")
