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
- Basic frequency modulation with bounded modulation depth and stable ratio controls.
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
