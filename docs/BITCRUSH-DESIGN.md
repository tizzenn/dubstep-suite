# Bitcrush DSP design

Status: Bitcrush prototype is CI-validated on `foundation/project-specification` (#631, 55/55). Physical MPC Live II audio/CPU qualification remains outstanding.

## Signal path and controls

- Signal path: Oscillators A/B + FM → Harmonic Lab → Formant → Wah → Phaser → Flanger → Bitcrush → clean sub sum → Filter A → optional Filter B → amp/voice mix.
- Bitcrush touches only the upper layer. The dedicated sub is summed afterwards and must remain sample-identical with Bitcrush Off/On when A/B are muted.
- Per voice, hold one quantized sample at the selected sample rate, then blend it with the original upper-layer signal.
- Controls use PLAY Q-Link column 4: Bitcrush, Crush Bits, Crush Rate, Crush Mix. Flanger remains in PLAY column 3.
- Four stable IDs append after Flanger: `bitcrush_mode` Off/On (default Off), `bitcrush_bits` 4–16 (default12), `bitcrush_rate` 500–48000 Hz (default24000), `bitcrush_mix` 0–100% (default100). At the Bitcrush milestone the plugin contract was 65 parameters; Ring Mod has since appended four IDs, so the current contract is 69. Preserve all previous IDs.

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

## Automated validation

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

CI #618 completed successfully (55/55 steps) for the initial prototype; CI #631 also completed successfully (55/55) after expanding helper tests. Coverage includes 4/8/12/16-bit quantization steps and signed rails, full/half/quarter sample-rate cadence, rate clamp, exact mix-zero bypass, reset, finite inputs and four-voice independence. Real-plugin Off/On, Bits4/16, Rate1000/48000, exact clean-sub equality, four-voice bounds, combined Phaser+Flanger+Bitcrush callback-allocation guard and 65-parameter MPCP round-trip passed. Host renders were audible and unclipped: Off/On difference RMS 0.02012, 4-bit/16-bit difference RMS 0.00367, 4 kHz/1 kHz difference RMS 0.03698; clean-sub renders were sample-identical. Four-voice full-rate native worst-case benchmark: baseline 3.28 ns/frame, Bitcrush active 14.84 ns/frame, incremental 11.56 ns/frame, 0.0713% of 48 kHz real time on the CI desktop. This is a DSP microbenchmark, not a full-plugin or MPC/ARM32 CPU measurement. Physical MPC Live II audio/CPU qualification remains separate.