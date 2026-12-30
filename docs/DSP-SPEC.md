# DSP specification

This document records engineering requirements and intended signal flow. It is not a claim that the DSP is implemented.

## Initial signal path

```text
MIDI note / velocity / pitch bend
              |
       Voice allocator
              |
   Wavetable A ---- Wavetable B
         |               |
         +---- FM -------+
              |
         Sub oscillator
              |
       Mix / phase control
              |
     Filter 1 -> Filter 2
              |
   Harmonic drive / saturation
              |
      Amp envelope / voice mix
              |
       Output / safety stage
```

The exact order of FM, filtering and nonlinear stages remains configurable where the CPU budget allows. A modulation matrix should be introduced only after the core parameter and state model is stable.

## MVP modules

- Two band-limited wavetable oscillators.
- One sub oscillator with selectable basic waveform and octave.
- Basic two-operator phase/frequency modulation with a dedicated sine modulator, adjustable ratio and conservatively bounded modulation index.
- Two filters with a small, high-quality initial mode set.
- Two LFOs and two envelopes.
- Monophonic bass voice with legato and glide as the initial performance mode; architecture should not prevent later polyphony.
- Unison as a controlled extension, not at the expense of the basic voice's stability.
- One high-quality nonlinear drive stage.
- Eight macro parameters with deterministic mappings.

## Audio quality requirements

- Band-limited oscillator generation and anti-aliasing for discontinuous waveforms.
- Oversampling for nonlinear stages where measurements show it is beneficial; selectable quality modes only if their CPU cost is understood.
- Smooth parameter transitions, including cutoff, pitch, wavetable position and drive.
- No unintended DC offset; provide DC protection where the signal path requires it.
- Explicit phase and polarity handling.
- Predictable mono sub behaviour and controllable stereo width above the sub range.
- Denormal-safe processing.
- No clicks on note start/stop, voice stealing, preset changes or automation.
- No NaNs, infinities or runaway feedback under extreme legal parameter values.

## Real-time constraints

The process callback must not allocate or free memory, acquire mutexes, access the filesystem, print logs, sleep or wait for another thread. Allocate voice buffers, delay lines and tables during preparation. Parameter smoothing and state handoff must be bounded and real-time safe.

## Format and host constraints

The MPC SDK host contract currently documents 44.1 kHz, float32, non-interleaved audio and in-place processing. The engine adapter must respect the exact contract of the pinned SDK revision, including variable frame counts and lifecycle calls that may occur more than once. Do not assume desktop audio formats or double-precision processing.

## Test plan

- Oscillator frequency, waveform and aliasing tests.
- Sub fundamental, phase and level tests.
- Filter response, stability and resonance stress tests.
- Envelope timing and retrigger tests.
- FM stability and high-frequency aliasing tests.
- Nonlinear stage harmonic/aliasing tests.
- Parameter smoothing and automation discontinuity tests.
- Preset/state round-trip tests.
- Worst-case voice, modulation and unison CPU tests.
- Host simulator validation before any device installation.

Reference renders and numerical thresholds will be added with the first implementations.


## First dual-oscillator/sub prototype (integrated; not production-qualified)

`dsp/WavetableOsc.h` contains the fixed-memory wavetable bank and oscillator used by the prototype's active audio path. Each voice now has oscillator A, oscillator B and a dedicated sine/triangle sub oscillator:
- Four additive waveform families: sine, saw, square and triangle.
- Ten progressively band-limited mip levels per waveform.
- Linear table interpolation and crossfade between adjacent safe mip levels.
- Smoothed 5 ms wavetable-position automation, plus an explicit snap method for inactive voices/preset initialisation.
- Continuous phase accumulator and phase-modulation input in cycles.
- Fixed-size storage (approximately 320 KiB per bank); no dynamic allocation in sample processing.
- Explicit `build()` call intended for plugin preparation, outside the audio callback.

The standalone regression test is in `tests/wavetable_test.cpp` and runs in CI. It checks finite/bounded output, DC balance, mip progression and transition continuity, 440 Hz pitch, phase continuity under pitch changes, RMS, phase modulation and suppression of a high-frequency square-wave harmonic that would otherwise alias. A polarity check guards the rising saw waveform. The audio path also avoids redundant table/mip lookups when the waveform position is static.

**Important limitations:** this is the first active dual-oscillator/sub path, not the finished production engine. It has discrete waveform selection and octave/level controls plus one global LFO with filter-cutoff and oscillator-morph targets, The first phase-modulation path now uses a dedicated sine modulator, a user ratio, a capped modulation index and a conservative carrier mip guard. It is an initial PM/FM engine, not yet a full FM system: no operator feedback, multiple algorithms, tempo-synced modulation, multi-LFO matrix or continuous per-oscillator table scan controls. The current tests and host renders are numerical/sanity gates, not a complete spectral, listening or ARM32 performance qualification. Add pitch-sweep, multi-frequency spectral, parameter-stress and device profiling before calling it production-ready.
