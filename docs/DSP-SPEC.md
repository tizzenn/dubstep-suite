# DSP specification

This document records engineering requirements and intended signal flow. It is not a claim that the DSP is implemented.

## Current prototype signal path

```text
MIDI note / velocity / pitch bend
              |
       4-voice allocator
              |
   Wavetable A ---- Wavetable B
         |               |
         +---- phase mod-+
              |
    A/B mix -> Harmonic Lab (ADAA)
              |                 Sub oscillator
              +----------------------+
                         |
                Filter A -> Filter B
                         |
                  Amp envelope
                         |
                Voice sum / gain law
                         |
                Master / safety stage
```

The active code currently uses four voices, one amplitude ADSR per voice, two serial filters, two LFOs and a pre-filter ADAA saturation stage on oscillators A/B. The sub oscillator is added after Harmonic Lab so its fundamental is not driven by that stage. This is a prototype topology, not a production-qualified final signal path.

The target design may evolve the filter/drive order and add independent modulation envelopes, but those changes must be measured and documented rather than implied by this diagram. A modulation matrix should be introduced only after the core parameter and state model is stable.

## MVP modules

- Two band-limited wavetable oscillators.
- One sub oscillator with selectable basic waveform and octave.
- Basic two-operator phase/frequency modulation with a dedicated sine modulator, adjustable ratio and conservatively bounded modulation index.
- Two filters with a small, high-quality initial mode set.
- Two LFOs and two envelopes.
- Current prototype: four-voice polyphony with voice stealing, channel-aware note matching, channel-scoped sustain / CC120 / CC123, and independent standard MIDI pitch bend. A dedicated monophonic legato/glide mode remains a planned performance option, not an implemented feature.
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

**Important limitations:** this is the first active dual-oscillator/sub path, not the finished production engine. It has discrete waveform selection and octave/level controls, two independent LFOs: LFO1 with Filter A/Filter B/A Morph/B Morph destinations, and LFO2 with Pitch/Filter B/B Morph destinations, and a first phase-modulation engine using a dedicated sine modulator, user ratio, capped modulation index and conservative carrier mip guard. It is not yet a full FM system: there is no operator feedback, multiple algorithms, a general-purpose multi-LFO routing matrix or continuous per-oscillator table scan. The current tests include a high-note PM spectral regression and host renders, but they are not complete spectral, listening or ARM32 performance qualification. Add pitch-sweep, multi-frequency spectral, parameter-stress and device profiling before calling it production-ready.
