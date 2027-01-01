# Bitcrush DSP design

Status: a per-voice helper and plugin integration prototype are present on `foundation/project-specification`; full CI validation of the current 65-parameter contract is pending.

## Signal path and controls

- Signal path: Oscillators A/B + FM → Harmonic Lab → Formant → Wah → Phaser → Flanger → Bitcrush → clean sub sum → Filter A → optional Filter B → amp/voice mix.
- Bitcrush touches only the upper layer. The dedicated sub is summed afterwards and must remain sample-identical with Bitcrush Off/On when A/B are muted.
- Per voice, hold one quantized sample at the selected sample rate, then blend it with the original upper-layer signal.
- Controls use PLAY Q-Link column 4: Bitcrush, Crush Bits, Crush Rate, Crush Mix. Flanger remains in PLAY column 3.
- Four stable IDs append after Flanger: `bitcrush_mode` Off/On (default Off), `bitcrush_bits` 4–16 (default12), `bitcrush_rate` 500–48000 Hz (default24000), `bitcrush_mix` 0–100% (default100). The current plugin contract is 65 parameters; preserve all previous IDs.

## Quantizer and sample clock

- Signed PCM quantization: clamp input to [-1,1], set `scale = 2^(bits-1)`, round `input × scale`, clamp code to [-scale, scale−1], then divide by scale.
- Bits clamp to 4–16. Rate clamps to [1 Hz, host sample rate].
- Per-voice phase accumulator advances by `rateHz / sampleRate`. When phase is <=0, capture a newly quantized sample and add 1 to phase; subtract the rate increment each sample.
- Rate equal to host sample rate captures every sample. Lower rates hold each quantized sample for the corresponding number of host samples.
- Wet/dry: `input + (heldSample − input) × mix`. Mix zero must be an exact output bypass while the sample clock continues.
- No anti-aliasing filter is applied. Quantization distortion and sample-rate aliasing are intentional creative character, not transparent downsampling.

## Real-time and voice-reuse constraints

- Fixed per-voice state only: held sample and phase accumulator. No heap allocation, locks, I/O or blocking in `process()`.
- Smooth rate over 8 ms and mix over 5 ms in the plugin; bit-depth is an integer parameter read from the block snapshot.
- Reset held sample and phase on note-on, voice steal, mode change and plugin reset. Reset is O(1).
- Guard non-finite input/rate/sample-rate/mix; clamp bits and rate to legal ranges.
- Keep the clean sub outside the effect and preserve all previous parameter IDs.

## Required tests before calling it validated

1. Quantization step sizes and signed rails at 4, 8, 12 and 16 bits.
2. Sample-and-hold cadence at full, half and quarter sample rates; rate clamp at host sample rate.
3. Exact mix-zero output bypass; mode Off bypass.
4. Reset/no stale held sample across note reuse and mode transitions.
5. Independent state across four voices; no cross-voice bleed.
6. Finite, bounded output at minimum bit depth/rate and maximum sample rate.
7. Real-plugin Off/On and parameter renders, clean-sub sample identity, four-voice callback allocation guard.
8. MPCP save/load roundtrip for all 65 parameters; all seven base preset defaults and PLAY fourth Q-Link column validation.
9. Native, ARM32 and ARM64 package builds, host render analysis and a native four-voice CPU benchmark. Desktop timing is not MPC hardware qualification.

## Qualification boundary

The helper currently covers bit-depth quantization, sample-and-hold cadence, full-rate behavior, finite-value handling, mix-zero bypass, reset and four-voice independence. The plugin prototype adds Off/On, parameter smoothing, clean-sub bypass, state, allocation and benchmark gates. Do not call Bitcrush validated until the complete 65-parameter CI workflow passes. Physical MPC Live II audio/CPU qualification remains separate.