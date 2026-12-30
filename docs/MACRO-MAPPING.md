# Performance macro mapping contract

Status: initial integration in progress. Eight macro parameters and a dedicated PLAY page have been added; DSP regression and MPC package validation are pending.

## Compatibility and defaults

- The current plugin has 37 real parameters with stable IDs and a tested SDK MPCP round-trip. Preserve their order and IDs.
- Append the eight macro parameters after the existing parameters, in this order: `macro_weight`, `macro_bite`, `macro_motion`, `macro_growl`, `macro_space`, `macro_grit`, `macro_sub`, `macro_shape`.
- All macros use a 0–100% range. Weight, Bite, Motion, Growl, Space, Grit and Sub default to 0%; Shape defaults to 50% and is bipolar around that midpoint. Those defaults are neutral: existing factory programs and user patches must sound unchanged.
- Macro processing is additive/bounded over the existing core parameters. Core parameters remain directly editable and automatable.
- Smooth every macro contribution. Do not allocate, lock, log, rebuild tables or perform I/O in the audio callback.
- Update all factory program vectors with eight trailing zero values when the parameters are introduced. Extend the MPCP state round-trip test to cover all 45 parameters, including non-default macro values.
- Only expose a macro after its DSP path, parameter contract, UI mapping and audible regression tests are complete.

## Mapping intent

| Macro | Audible role | Bounded target mapping |
|---|---|---|
| Weight | More low-mid body without replacing the sub control | Increase the combined A/B layer by up to 20%; gently lower Filter A cutoff by up to half an octave. |
| Bite | More harmonic edge and attack | Add up to 30 percentage points of FM amount; raise Filter A cutoff by up to 0.75 octave. |
| Motion | More animated movement | Add up to 35 percentage points to both LFO depths, respecting the existing 0–100% ceiling and each LFO's target. |
| Growl | More vocal/resonant character | Add up to 20 percentage points of resonance to each active filter, with safe clamping and no self-oscillation claim. |
| Space | Wider upper layer while keeping the fundamental centred | Create a fixed-memory, short stereo decorrelation side signal from a high-passed version of the post-master signal; keep the dry centre intact, exclude sub frequencies with a high-pass stage, and use opposite-polarity side injection so the side cancels on mono fold-down. Cap the side contribution conservatively. |
| Grit | More nonlinear density | Add up to 35 percentage points of Harmonic Lab drive; retain the clean sub path and the selected drive character. |
| Sub | More fundamental weight | Add up to 35 percentage points of sub level, clamped to unity; do not distort or widen the sub. |
| Shape | Rebalance the two oscillator layers | Move A/B balance in opposite directions by up to 25% while respecting each source's base level and output headroom. |

## DSP and regression requirements

1. Implement a small pure helper for macro-to-effective-value calculations. Clamp inputs and outputs, make neutral behaviour exact, and test monotonicity and endpoint bounds.
2. Add smoothers for macro values. Snapshot host parameter values once per block; avoid expensive coefficient calculations in the sample loop.
3. Filter-related mappings must update coefficients at the existing control cadence, not every sample. Ensure LFO cutoff modulation and macro cutoff offsets combine rather than overwrite one another.
4. The Space side path must use fixed-size storage prepared/reset outside the audio loop. Test bounded output, no callback allocations, no DC buildup, low-frequency/sub rejection from the side path, and mono fold-down compatibility.
5. Test each macro independently with actual plugin audio renders. Confirm each has an audible, intended effect and that zero preserves the baseline render within deterministic tolerance.
6. Extend parameter/program contract checks, SDK UI mapping checks, and actual SDK MPCP save/restore coverage. The macro controls must be reachable on a dedicated PLAY page with coherent Q-Link columns.
7. Profile the worst-case four-voice path on ARM32 before treating the full macro set as performance-qualified. Native x86 timings are not a substitute for MPC measurements.

## Non-goals

- No fake or decorative controls.
- No hidden rewriting of the user's base parameters.
- No macro mapping to unimplemented wavetable scanning, reverb, chorus or a modulation matrix.
- No parameter reordering to match the aspirational parameter table in `MVP-PARAMETERS.md`; append to the currently shipped prototype contract until a separately tested migration is designed.
