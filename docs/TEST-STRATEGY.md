# DSP and host test strategy

## Why a green build is not enough

The SDK host simulator validates the generic plugin ABI and several host behaviours. It does not prove that the instrument's DSP is musically useful, alias-free, stable under every event sequence, or fast enough on the MPC Live II CPU. Keep these test layers separate.

## Required test layers

### 1. Compile and package
- Native simulator build.
- ARM32 build for MPC Live II.
- ARM64 package build required by SDK 1.2 manifest validation.
- SDK package validator, including binary architecture, GLIBC ceiling, exported entry point, identity and UI parameter handles.

### 2. Host integration
- Load/unload, prepare/reset/resume/stop lifecycle.
- Variable block sizes and event sample offsets.
- Parameter reads/writes and automation while audio is running.
- State save/load, malformed state rejection and preset recall.
- MIDI note-on/off, velocity-zero note-on, repeated keys, sustain, all-notes-off and pitch bend.
- Voice allocation and voice stealing with overlapping notes.
- No NaN/Inf, denormals, unbounded output or stuck notes.

### 3. DSP unit and spectral tests
- Oscillator pitch error in cents over the note range.
- Harmonic spectrum and alias energy at several pitches and sample rates.
- Wavetable interpolation and mip-level transitions.
- Sub fundamental amplitude, phase and mono correlation.
- Filter magnitude response, resonance, self-oscillation boundary and stability.
- ADSR stage durations, retrigger, release and zero-time edge cases.
- FM ratio accuracy, modulation index, feedback stability and alias energy.
- Drive harmonic spectrum, DC offset and oversampling behaviour.
- Parameter smoothing discontinuity and zipper-noise checks.

### 4. Performance
- Native microbenchmarks to compare algorithm variants (not to certify hardware).
- ARM32 measurements on actual MPC Live II.
- Worst-case patch tests: all active voices, two oscillators, FM, both filters, both LFOs, drive and automation.
- Record CPU, memory, audio dropouts and thermal/long-session behaviour.
- Keep headroom; do not optimise solely for a synthetic average block.

## Regression assets

For each DSP milestone, retain:
- A small deterministic input/render fixture.
- Expected frequency and amplitude measurements with tolerances.
- Spectral snapshots or numeric harmonic/alias metrics.
- A short listening reference render for subjective comparison.
- Test seed and build/SDK commit metadata.

Tests must fail on regressions that exceed the agreed tolerances. Listening checks complement numeric tests; they do not replace them.
