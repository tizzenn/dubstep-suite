#!/usr/bin/env python3
"""Assert a stopped, tempo-synced LFO holds its phase and leaves the render static."""
import math
import sys
import wave
from array import array


def read(path):
    with wave.open(path, "rb") as wav:
        fmt = (wav.getnchannels(), wav.getsampwidth(), wav.getframerate(), wav.getnframes())
        raw = wav.readframes(wav.getnframes())
    if fmt[:3] != (2, 2, 44100) or fmt[3] < 1024:
        raise SystemExit(f"FAIL: unexpected WAV format in {path}: {fmt}")
    samples = array("h")
    samples.frombytes(raw)
    if sys.byteorder != "little":
        samples.byteswap()
    return fmt, samples


if len(sys.argv) != 3:
    raise SystemExit("usage: assert_lfo_stopped.py NO_MODULATION.wav STOPPED_SYNC.wav")

fmt_a, reference = read(sys.argv[1])
fmt_b, stopped = read(sys.argv[2])
if fmt_a != fmt_b:
    raise SystemExit("FAIL: reference and stopped-transport WAV formats differ")

diff_sq = 0.0
ref_sq = 0.0
for a, b in zip(reference, stopped):
    x, y = a / 32768.0, b / 32768.0
    diff_sq += (x - y) ** 2
    ref_sq += x * x
difference = math.sqrt(diff_sq / len(reference))
reference_rms = math.sqrt(ref_sq / len(reference))
if not math.isfinite(difference) or reference_rms < 1.0e-4:
    raise SystemExit(f"FAIL: invalid/silent reference (RMS={reference_rms:.6g})")
if difference > 2.0e-4:
    raise SystemExit(f"FAIL: stopped synced LFO changed the static render (difference RMS={difference:.6g})")
print(f"PASS: stopped synced LFO holds its initial phase (difference RMS={difference:.7g}, signal RMS={reference_rms:.5f})")
