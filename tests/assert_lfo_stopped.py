#!/usr/bin/env python3
"""Verify tempo-synced LFOs remain phase-locked while host transport is stopped.

Two renders use identical notes and parameters but different host BPM values.
A stopped, PPQ-synchronised LFO must hold its phase, so the resulting audio
must be the same. A free-running LFO would advance and produce a different
filter trajectory.
"""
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
    raise SystemExit("usage: assert_lfo_stopped.py STOPPED_100_BPM.wav STOPPED_140_BPM.wav")

fmt_a, slow = read(sys.argv[1])
fmt_b, fast = read(sys.argv[2])
if fmt_a != fmt_b:
    raise SystemExit("FAIL: stopped-transport WAV formats differ")

diff_sq = 0.0
ref_sq = 0.0
for a, b in zip(slow, fast):
    x, y = a / 32768.0, b / 32768.0
    diff_sq += (x - y) ** 2
    ref_sq += x * x
difference = math.sqrt(diff_sq / len(slow))
signal_rms = math.sqrt(ref_sq / len(slow))
if not math.isfinite(difference) or signal_rms < 1.0e-4:
    raise SystemExit(f"FAIL: invalid/silent reference (RMS={signal_rms:.6g})")
if difference > 2.0e-4:
    raise SystemExit(f"FAIL: stopped synced LFO changed with host tempo (difference RMS={difference:.6g})")
print(f"PASS: stopped synced LFO holds phase across tempo changes (difference RMS={difference:.7g}, signal RMS={signal_rms:.5f})")
