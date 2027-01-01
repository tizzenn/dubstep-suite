# Flanger DSP design

Status: Flanger helper and plugin integration prototype are CI-validated on `foundation/project-specification` (#562, 53/53). Physical MPC Live II audio/CPU qualification remains outstanding.

## Placement and controls

- Signal path: Oscillators A/B + FM → Harmonic Lab → Formant → Wah → Phaser → Flanger → clean sub sum → Filter A → optional Filter B → amp/voice mix.
- Flanger processes only the upper layer. The dedicated sub is summed after it and must remain sample-identical with Flanger Off/On when A/B are muted.
- Reuse LFO 2 raw waveform, rate and tempo-sync phase. Flanger has an independent Depth control; it does not depend on LFO 2 Depth and does not add another LFO.
- Use the third Q-Link column on PLAY for Flanger, Flng Depth, Flng Fdbk, Flng Mix. This keeps modulation/effects controls grouped with the performance macros; existing six pages and all previous Q-Link assignments remain intact.
- Append four stable IDs after the Phaser parameters: `flanger_mode` Off/On, `flanger_depth` 0–100 (default 65), `flanger_feedback` 0–85 (default 25), `flanger_mix` 0–100 (default 50). Mode Off by default. At the Flanger milestone the total contract was 61; Bitcrush has since appended four IDs, so the current live contract is 65. Do not repurpose previous IDs.

## Delay architecture and resource budget

- Four independent per-voice delay lines. Fixed `std::array<float, 4096>` per voice; four voices require 16,384 floats / 65,536 bytes (64 KiB) total. No heap allocation.
- Power-of-two ring size 4096 and mask 4095. `writeIndex` wraps with the mask.
- Delay sweep: 4.25 ms centre ±3.5 ms at full depth, yielding 0.75–7.75 ms. At 384 kHz, 7.75 ms is 2976 samples, leaving margin for linear interpolation in a 4096-sample ring.
- Linear interpolation between adjacent delay samples. Keep interpolation bounded to two reads and one lerp per voice/sample; no cubic interpolation in the first version. Add high-frequency / maximum-LFO-rate render checks for modulation aliasing. If the measured aliasing is objectionable, stop and evaluate a bounded higher-order interpolator or low-pass strategy before integration; do not silently accept it.
- Feedback is positive-only and clamped to 0–0.85. The write value is input + delayed × feedback and bounded to ±8.0. No extra feedback gain after the loop.
- Wet/dry: input + (delayed − input) × mix. Mix zero must be an exact output bypass while the ring continues to advance.
- Flanger Off bypasses the DSP stage. A mode transition resets the per-voice delay history logically.

## Real-time and voice-reuse constraints

- Allocate nothing, lock nothing, perform no I/O and do not clear a 4096-sample buffer in `process()` or MIDI note-on/voice-steal handling.
- Avoid stale samples on voice reuse without clearing the array: reset `writeIndex=0` and `validSamples=0`; return zero delayed signal until at least `ceil(delaySamples)` valid samples have been written. This prevents a previous note's tail from leaking into the next note.
- The buffer is zero-initialized once with the voice object; `prepare()` may reset indices. Per-note reset must be O(1).
- LFO 2 is already generated sample-by-sample by the shared oscillator. Convert its raw bipolar value to the delay tap every sample; fractional read interpolation is also per sample. Smooth Depth, Feedback and Mix over 8 ms. No trigonometric or other transcendental calculation is performed by Flanger in the audio callback.
- Clamp requested delay to [0.75 ms, 7.75 ms] and to [1 sample, buffer capacity − 2] after sample-rate conversion. Guard non-finite inputs/controls.
- Reset each voice's delay indices/valid count on note-on, voice steal and plugin reset. Do not alter oscillator, envelope, filter or sub state.

## Required tests before integration

1. Ring wraparound at both ends; no out-of-range reads for every legal delay.
2. Fractional-delay interpolation with known ramps/impulses; do not emit partial early samples before both interpolation taps are valid. Test sample-rate boundaries including 44.1/48/96/192/384 kHz.
3. Voice reset is O(1) and stale samples from a previous note are never read.
4. Feedback 0, 0.85 and values above the clamp remain finite and bounded on impulse and sustained input.
5. Exact mix-zero output bypass; Flanger Off/On clean-sub-only renders are sample-identical.
6. Independent state across four voices; no cross-voice buffer bleed.
7. Audible Off/On and Depth20/100 render differences; no clipping or excessive DC.
8. Audio callback allocation guard with four voices, Flanger On and maximum feedback.
9. MPCP save/load roundtrip for all 65 current parameters; base preset defaults and PLAY third Q-Link column validation.
10. Native, ARM32 and ARM64 package builds, host render analysis and a native four-voice CPU/memory benchmark. Desktop timing is not MPC hardware qualification.

## Current prototype and integration gate

CI #562 completed successfully (53/53 steps): helper tests, real-plugin Off/On and Depth20/100 renders, exact sub-only equality, four-voice maximum-feedback render, combined Phaser+Flanger audio-callback allocation guard, 61-parameter MPCP round-trip, Teacher/preset/UI validators, native/ARM32/ARM64 builds, host_sim analysis, touch UI preview and complete package validation passed. Four-voice native reference benchmark: baseline 2.90 ns/frame, Flanger active 12.96 ns/frame, +10.06 ns/frame, 0.0622% of 48 kHz real time on the CI desktop. This is a DSP microbenchmark, not a full-plugin or MPC CPU measurement. Added helper coverage for fractional-delay startup, ring wraparound, sample-rate limits through 384 kHz, reset isolation and feedback stability. Keep the clean sub outside the effect and preserve all current parameter IDs.
