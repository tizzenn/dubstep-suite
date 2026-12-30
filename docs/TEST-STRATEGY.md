# DSP and host test strategy

## Why a green build is not enough

The SDK host simulator validates the generic plugin ABI and several host behaviours. It does not prove that the instrument's DSP is musically useful, alias-free, stable under every event sequence, or fast enough on the MPC Live II CPU. Keep these test layers separate.

## Current CI coverage

The current prototype workflow runs these concrete checks before package validation:

- Wavetable DSP: finite/bounded output, DC balance, pitch/RMS, phase continuity, mip progression and octave-boundary continuity, saw polarity, phase modulation and one coherent alias-suppression case.
- FM integration and spectrum: phase-modulation safety helper bounds, ratio/index parameter contract, high-note PM spectral render with out-of-band energy limited to the regression threshold, and an MPC host-simulator FM-off/FM-on render comparison that must show a measurable output difference without clipping or silence.
- LFO DSP: free-rate phase advance, host PPQ phase alignment across straight/triplet/dotted divisions, phase continuity after rate changes, all four shapes and finite output bounds; both LFO instances use the same tested core.
- SDK description contract: ordered parameter IDs, choice lists, numeric ranges, all factory-program value arrays, UI-to-parameter mapping and MPE disabled.
- Host audio: four-note chord render, WAV silence/clipping/DC analysis, isolated oscillator A/B/sub renders, filter-B-in-series render, LFO filter/morph renders an audible phase-modulation render host-tempo-synchronised LFO1 and LFO2 renders, second-LFO pitch/filter/morph routing renders, and a pitch-on/pitch-off WAV comparison that must exceed a minimum difference RMS.
- Build/package: native, ARM32, ARM64, host simulator and SDK package validator.

These are initial numerical and integration gates, not full spectral qualification or physical MPC performance certification.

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
- FM ratio accuracy over multiple notes and ratios, modulation-index response, feedback stability and alias energy; the current single FM-off/FM-on render check is only an integration smoke test, not spectral qualification.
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
