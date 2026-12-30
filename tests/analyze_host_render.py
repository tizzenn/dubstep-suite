#!/usr/bin/env python3
"""Sanity-check the WAV rendered by the MPC SDK host simulator."""

import math
import sys
import wave
from array import array

if len(sys.argv) != 2:
    raise SystemExit("usage: analyze_host_render.py <host-sim.wav>")

path = sys.argv[1]
with wave.open(path, "rb") as wav:
    channels = wav.getnchannels()
    sample_width = wav.getsampwidth()
    sample_rate = wav.getframerate()
    frames = wav.getnframes()
    raw = wav.readframes(frames)

if channels != 2 or sample_width != 2 or sample_rate != 44100 or frames == 0:
    raise SystemExit(
        f"FAIL: unexpected WAV format: channels={channels}, width={sample_width}, "
        f"rate={sample_rate}, frames={frames}"
    )

samples = array("h")
samples.frombytes(raw)
if sys.byteorder != "little":
    samples.byteswap()

peak = max(abs(value) for value in samples) / 32768.0
mean = sum(samples) / (len(samples) * 32768.0)
rms = math.sqrt(sum((value / 32768.0) ** 2 for value in samples) / len(samples))
clips = sum(1 for value in samples if abs(value) >= 32767)

if not all(math.isfinite(value) for value in (peak, mean, rms)):
    raise SystemExit("FAIL: non-finite render statistics")
if peak < 0.001 or rms < 0.0001:
    raise SystemExit(f"FAIL: render is effectively silent (peak={peak:.6f}, rms={rms:.6f})")
if peak > 0.999 or clips:
    raise SystemExit(f"FAIL: render clips (peak={peak:.6f}, clipped samples={clips})")
if abs(mean) > 0.03:
    raise SystemExit(f"FAIL: excessive DC offset ({mean:.6f})")

print(
    f"PASS: host render is audible and unclipped "
    f"(peak={peak:.4f}, rms={rms:.4f}, dc={mean:.5f}, frames={frames})"
)
