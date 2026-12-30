#!/usr/bin/env python3
"""Compare free-rate and host-tempo-synchronised MPC LFO renders."""
import math
import struct
import sys
import wave


def read_wav(path):
    with wave.open(path, "rb") as wav:
        channels = wav.getnchannels()
        width = wav.getsampwidth()
        frames = wav.getnframes()
        raw = wav.readframes(frames)
    if width != 2 or channels != 2:
        raise SystemExit(f"{path}: expected stereo 16-bit PCM, got {channels} channels / {width * 8}-bit")
    count = len(raw) // 2
    values = struct.unpack("<" + "h" * count, raw)
    mono = []
    for frame in range(frames):
        start = frame * channels
        mono.append(sum(values[start:start + channels]) / (channels * 32768.0))
    if not mono or not all(math.isfinite(x) for x in mono):
        raise SystemExit(f"{path}: empty or non-finite audio")
    return mono


def rms(values):
    return math.sqrt(sum(x * x for x in values) / len(values))


if len(sys.argv) != 3:
    raise SystemExit("usage: analyze_lfo_sync.py FREE.wav SYNC.wav")

free = read_wav(sys.argv[1])
sync = read_wav(sys.argv[2])
n = min(len(free), len(sync))
if n < 1024:
    raise SystemExit("FAIL: renders are too short")
free, sync = free[:n], sync[:n]
free_rms, sync_rms = rms(free), rms(sync)
difference = rms([a - b for a, b in zip(free, sync)])
if min(free_rms, sync_rms) < 1.0e-4:
    raise SystemExit(f"FAIL: silent render (free={free_rms:.6g}, sync={sync_rms:.6g})")
if difference < 0.005:
    raise SystemExit(f"FAIL: sync did not measurably change the render (difference RMS={difference:.6g})")
print(f"PASS: tempo sync changes audible modulation (free RMS={free_rms:.5f}, sync RMS={sync_rms:.5f}, difference RMS={difference:.5f})")
