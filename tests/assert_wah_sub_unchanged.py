#!/usr/bin/env python3
"""Verify Manual Wah is isolated from the dedicated sub signal."""
import sys
import wave
from array import array

if len(sys.argv) != 3:
    raise SystemExit("usage: assert_wah_sub_unchanged.py <wah-off.wav> <wah-on.wav>")

def read(path):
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

fmt_a, a = read(sys.argv[1])
fmt_b, b = read(sys.argv[2])
if fmt_a != fmt_b or len(a) != len(b):
    raise SystemExit("FAIL: sub-only renders do not match in format/length")
max_delta = max(abs(x - y) for x, y in zip(a, b))
if max_delta > 1:
    raise SystemExit(f"FAIL: Manual Wah changed the sub-only render (max sample delta={max_delta})")
print(f"PASS: Manual Wah leaves the sub-only render unchanged (max sample delta={max_delta})")
