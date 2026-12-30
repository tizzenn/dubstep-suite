# MVP parameter contract

This is the proposed final parameter map for the Bass Core instrument. It is a design target, not a claim that every control or DSP module already exists. The current executable prototype uses a smaller, temporary 36-parameter contract (listed below); it is not yet frozen for public project compatibility. Before the first public release, reconcile the implementation with the final map and then keep every released ID and index stable.

## Compatibility rules

- Parameter 0 is `master` (Master Level). The MPC host briefly nudges parameter 0 during every prepare cycle. Its handler must remain cheap, allocation-free and inaudible in practice: snapshot the value and apply a short smoothed gain ramp; do not trigger preset loads, table rebuilds or other work.
- IDs are permanent machine identifiers. Display names may be refined, but do not rename IDs or reorder existing parameters after users can save projects.
- No MPE parameters are declared in the MVP. Do not call `enableMpe()`, do not set `supportsMPE` in `plugin.json`, and do not add an MPE page or badge. Standard MIDI note, velocity, note-off, pitch bend, sustain and modulation-wheel behaviour remain in scope.
- Macros are normal automatable host parameters. Their mappings are deterministic and versioned in code; changing a mapping later must be treated as a sound-design compatibility change.
- Expose only controls that have a working, tested audible effect. Do not create placeholder parameters for future modules.

## Current executable prototype (temporary order)

The current four-voice prototype exposes these real controls, all with audible DSP connections:

| Index | Stable ID | Display name | Current behaviour |
|---:|---|---|---|
| 0 | `master` | Master | Smoothed output gain |
| 1 | `osc_a_wave` | A Wave | Oscillator A waveform |
| 2 | `osc_a_oct` | A Oct | Oscillator A octave, -2 to +2 |
| 3 | `osc_a_level` | A Level | Smoothed oscillator A level |
| 4 | `osc_b_wave` | B Wave | Oscillator B waveform |
| 5 | `osc_b_oct` | B Oct | Oscillator B octave, -2 to +2 |
| 6 | `osc_b_level` | B Level | Smoothed oscillator B level |
| 7 | `sub_wave` | Sub Wave | Sine / triangle sub waveform |
| 8 | `sub_oct` | Sub Oct | Sub octave, -2 to 0 |
| 9 | `sub_level` | Sub Level | Smoothed sub level |
| 10 | `lfo_rate` | LFO Rate | Free-running LFO speed, 0.05–20 Hz |
| 11 | `lfo_depth` | LFO Depth | Smoothed modulation depth |
| 12 | `lfo_shape` | LFO Shape | Sine / Triangle / Saw / Square |
| 13 | `lfo_target` | LFO Target | Off / Filter A / Filter B / A Morph / B Morph |
| 14 | `lfo_sync` | LFO Sync | Follow host tempo and PPQ position |
| 15 | `lfo_division` | LFO Division | 1/1 through 1/16, triplets and dotted divisions |
| 16 | `lfo2_rate` | LFO 2 Rate | Independent free-running speed, 0.05–20 Hz |
| 17 | `lfo2_depth` | LFO 2 Depth | Smoothed Pitch (±2 st), Filter B or B Morph depth |
| 18 | `lfo2_shape` | LFO 2 Shape | Sine / Triangle / Saw / Square |
| 19 | `lfo2_target` | LFO 2 Target | Off / Pitch / Filter B / B Morph |
| 20 | `lfo2_sync` | LFO 2 Sync | Independent host tempo and PPQ sync |
| 21 | `lfo2_division` | LFO 2 Division | Independent straight/triplet/dotted division |
| 22 | `fm_amount` | FM Amount | Smoothed phase-modulation index, conservatively limited |
| 23 | `fm_ratio` | FM Ratio | Dedicated sine modulator ratio, 0.25–8.0x |
| 24 | `attack` | Attack | Amp envelope attack |
| 25 | `decay` | Decay | Amp envelope decay |
| 26 | `sustain` | Sustain | Amp envelope sustain |
| 27 | `release` | Release | Amp envelope release |
| 28 | `filter_a_mode` | A Mode | Filter A: LP / BP / HP / Notch |
| 29 | `filter_a_cutoff` | A Cutoff | Filter A cutoff |
| 30 | `filter_a_res` | A Res | Filter A resonance |
| 31 | `filter_b_mode` | B Mode | Filter B: Off / LP / BP / HP / Notch |
| 32 | `filter_b_cutoff` | B Cutoff | Filter B cutoff |
| 33 | `filter_b_res` | B Res | Filter B resonance |
| 34 | `bend_range` | Bend Range | Standard MIDI pitch-bend range |
| 35 | `drive` | Drive | ADAA tanh saturation on oscillators A/B; sub is added after this stage |

This prototype order is deliberately distinct from the final target table below. Do not copy the final target indices into code until the complete parameter migration is planned and tested.

## Initial parameter order

The following order is intentional. Parameter 0 is first for the host quirk above; macro controls follow so the first performance page can be concise.

| Index | Stable ID | Display name | Kind / range | Purpose |
|---:|---|---|---|---|
| 0 | `master` | Master | Float, -36 to +6 dB | Output gain; smoothed |
| 1 | `macro_weight` | Weight | Float, 0–100% | Sub and low-mid body |
| 2 | `macro_bite` | Bite | Float, 0–100% | Upper harmonics and edge |
| 3 | `macro_motion` | Motion | Float, 0–100% | Modulation depth |
| 4 | `macro_growl` | Growl | Float, 0–100% | Filter/formant movement |
| 5 | `macro_space` | Space | Float, 0–100% | Stereo width above the sub |
| 6 | `macro_grit` | Grit | Float, 0–100% | Nonlinear drive |
| 7 | `macro_sub` | Sub | Float, 0–100% | Sub oscillator level |
| 8 | `macro_shape` | Shape | Float, 0–100% | Oscillator blend / timbre |
| 9 | `osc_a_table` | A Table | Choice | Oscillator A wavetable |
| 10 | `osc_a_pos` | A Position | Float, 0–100% | Wavetable scan |
| 11 | `osc_a_oct` | A Octave | Int, -2 to +2 | Oscillator A octave |
| 12 | `osc_a_level` | A Level | Float, 0–100% | Oscillator A level |
| 13 | `osc_b_table` | B Table | Choice | Oscillator B wavetable |
| 14 | `osc_b_pos` | B Position | Float, 0–100% | Wavetable scan |
| 15 | `osc_b_oct` | B Octave | Int, -2 to +2 | Oscillator B octave |
| 16 | `osc_b_level` | B Level | Float, 0–100% | Oscillator B level |
| 17 | `fm_amount` | FM Amount | Float, 0–100% | Bounded oscillator FM depth |
| 18 | `fm_ratio` | FM Ratio | Float, 0.25–8.0 | Modulator/carrier ratio |
| 19 | `sub_wave` | Sub Wave | Choice | Sine / triangle |
| 20 | `sub_oct` | Sub Oct | Int, -2 to 0 | Sub oscillator octave |
| 21 | `sub_level` | Sub Level | Float, 0–100% | Sub oscillator level |
| 22 | `filter_a_type` | Filter A | Choice | Initial quality filter modes |
| 23 | `filter_a_cut` | A Cutoff | Log float, 20–18000 Hz | Filter A cutoff |
| 24 | `filter_a_res` | A Resonance | Float, 0–100% | Filter A resonance |
| 25 | `filter_b_type` | Filter B | Choice | Initial quality filter modes |
| 26 | `filter_b_cut` | B Cutoff | Log float, 20–18000 Hz | Filter B cutoff |
| 27 | `filter_b_res` | B Resonance | Float, 0–100% | Filter B resonance |
| 28 | `amp_attack` | Attack | Log float, 1–5000 ms | Amp envelope attack |
| 29 | `amp_decay` | Decay | Log float, 1–5000 ms | Amp envelope decay |
| 30 | `amp_sustain` | Sustain | Float, 0–100% | Amp envelope sustain |
| 31 | `amp_release` | Release | Log float, 1–5000 ms | Amp envelope release |
| 32 | `lfo_1_rate` | LFO 1 Rate | Log float, 0.05–30 Hz | First LFO rate |
| 33 | `lfo_1_depth` | LFO 1 Depth | Float, 0–100% | First LFO depth |
| 34 | `lfo_2_rate` | LFO 2 Rate | Log float, 0.05–30 Hz | Second LFO rate |
| 35 | `lfo_2_depth` | LFO 2 Depth | Float, 0–100% | Second LFO depth |
| 36 | `drive` | Drive | Float, 0–100% | Main nonlinear stage drive |
| 37 | `unison` | Unison | Choice | Off / 2 voices / 3 voices |
| 38 | `glide` | Glide | Log float, 1–1000 ms | Monophonic glide time |

Choice lists and defaults must be finalised alongside the first DSP implementation. If a feature cannot be implemented to the required quality in the first playable build, omit its parameter until it is ready rather than shipping a non-functional control. The index table must then be revised before the first public preset/project format is frozen.

## MPC page plan

The first screen should prioritise performance rather than mirror the parameter table:

1. **PLAY** — Weight, Bite, Motion, Growl, Space, Grit, Sub, Shape, Master.
2. **OSC** — A/B table, position, octave and level; FM amount and ratio.
3. **FILTER** — Filter A/B type, cutoff and resonance.
4. **AMP** — Attack, Decay, Sustain, Release, Glide.
5. **MOTION** — LFO 1/2 rate and depth; later modulation destinations only when implemented.
6. **MORE** — Sub waveform/octave/level, Drive and Unison.

Keep the most-used controls large and reachable. Q-Link assignments should follow the same logical groups. The MPC UI must be generated from the pinned SDK's supported `ui.json` schema and validated; do not assume arbitrary widget types or custom UI code.

## Macro mapping policy

Macros are musical controls, not aliases for a single hidden parameter. A macro may drive a small, curated group of underlying values with bounded ranges and smoothing. Each mapping must:

- Preserve sub fundamentals and avoid excessive low-frequency stereo.
- Avoid sudden jumps or unstable feedback at extreme settings.
- Respect user-edited values as far as practical; document any intentional macro override.
- Be repeatable and saved through the normal parameter state.
- Be explained in Teacher/Laboratory help so the user can learn what it changes.

The first version should use simple, transparent mappings. Do not introduce a complex modulation matrix until the core voice is stable and profiled on ARM32.
