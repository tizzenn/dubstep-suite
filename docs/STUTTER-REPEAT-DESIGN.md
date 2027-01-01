 # Stutter / Beat Repeat design

Status: transport contract verified in the pinned MPC Plugin Builder SDK; fixed-buffer DSP helper and synthetic-transport tests are in progress. No plugin parameter/UI integration or physical MPC qualification yet.

## Pinned SDK transport contract

The pinned SDK commit 0e1866d2bb7d7527b4a1bde532aa754516bd0544 exposes ProcessContext::transport for the duration of process(). It contains valid, playing, tempoValid, ppqValid, bpm, ppqPos (song position in quarter notes), samplePos, cycle and time-signature fields. The SDK fetches VST transport information once per process block. Beat Repeat must calculate sample timing from the block-start PPQ position and BPM. It must not assume transport is always available. If transport, tempo or PPQ is invalid, or playback is stopped, the effect must reset and pass audio through unchanged.

## Proposed user controls

- Stutter Off/On, default Off.
- Division: 1/16, 1/8 or 1/4 note, default 1/8.
- Mix 0–100%, default 100%.
- Use the unused MIX Q-Link columns after Master; preserve all six existing MPC pages and existing Q-Link assignments.

## Audio behaviour

- Master stereo effect after polyphony summing and Space, so it repeats the complete audible mix including the clean sub and effect tails. This is intentionally different from the per-voice upper-layer effects.
- When enabled during playback, wait until the next division boundary, capture one complete division into fixed left/right buffers, then repeat that captured stereo slice.
- A 64-sample linear crossfade at each loop start reduces discontinuities. Mix 0 remains dry.
- Supported maximum loop: one quarter note at 30 BPM and 96 kHz (192000 samples/channel). Longer or invalid loops bypass safely rather than truncating or allocating.
- Fixed buffers are approximately 1.5 MiB total. No heap allocation, locks, I/O, logging or blocking in the audio callback.
- Reset/re-capture on disable, stop, missing transport, tempo/division/sample-rate changes, seek, cycle wrap or discontinuous PPQ position. If the host cannot provide stable PPQ, the effect remains bypassed.
- Do not use MIDI event arrival as a proxy for beat position; use the SDK transport contract.

## Implementation stages and gates

1. DSP helper with synthetic transport: exact capture length, grid wait, stereo repeat, crossfade, dry mix, stopped/invalid transport bypass, sample-rate/tempo/seek resets and max-buffer guard.
2. Plugin integration after the existing Space side processor. Read parameters once per block; use ProcessContext::transport and fixed instance memory.
3. Real-plugin integration test with synthetic ProcessContext::transport, verifying the first division passes through, the next repeats, stop/seek resets and all72 state values round-trip.
4. Host simulator may not supply transport; it must not be used as evidence of Beat Repeat functionality. Synthetic SDK-context tests cover deterministic behaviour; physical MPC Live II testing must verify the host actually supplies stable PPQ/tempo and that the loop feels correct.
5. Native/ARM32/ARM64 builds, callback allocation guard and full package validation.

No claims of MPC transport compatibility, audio quality or CPU headroom until tested on hardware.
