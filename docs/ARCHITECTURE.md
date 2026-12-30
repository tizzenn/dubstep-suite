# System architecture

## Scope and host model

Dubstep Suite is an **MPC standalone instrument**, initially targeting the Akai MPC Live II. The official inMusic MPC Plugin Builder SDK supplies the host-facing plugin framework, cross-compilation, package format, validation and host simulator. The project owns its sound engine, musical systems, learning content and UI/skin design.

The MPC plugin interface is VST 2.4-compatible. This is a host integration detail, not a promise of general VST2/VST3 compatibility. The MPC screen UI is described through SDK-supported data files; the host does not open a conventional custom plugin editor window.

## Layered architecture

```text
MPC pads / keys / sequencer / automation
                  |
          MPC SDK adapter
      (MIDI, parameters, state,
       transport, program mapping)
                  |
             Instrument
                  |
       Voice & note management
                  |
     +------------+-------------+
     |            |             |
 Bass Engine  Melodic Engine  Groove Engine
     |            |             |
     +------ Modulation / Motion+
                  |
        Filter & Harmonic Lab
                  |
       Output / Mix / Metering
                  |
             MPC audio host

Teacher + Laboratory systems
     |       |        |
 lessons  sound map  experiments
     +-------+--------+
             |
   parameters / presets / state
```

## Boundaries

### DSP core

- No dependency on MPC-specific UI or filesystem paths.
- Owns oscillator, voice, modulation, filter and nonlinear processing algorithms.
- Exposes explicit prepare/process/reset contracts.
- Must remain testable on a development computer with deterministic test signals.

### MPC adapter

- Thin translation layer around the exact pinned SDK API.
- Converts host parameters and MIDI events into engine commands.
- Maps persistent parameter IDs, programs and state chunks.
- Does not duplicate DSP algorithms.

### UI and controls

- Uses only UI constructs supported by the pinned SDK version.
- Parameter order and identifiers are treated as compatibility contracts.
- Pages are grouped for the MPC touch screen and Q-Link controls.
- Macro controls are musical abstractions over stable underlying parameters.

### Presets and content

- Presets are versioned data, not hard-coded UI states.
- Wavetables and other binary assets must be original or have documented redistribution rights.
- Teacher lessons and Laboratory recipes are local files and remain available offline.

## Voice architecture and future expression

The MVP does **not** implement MPE. No MPE configuration page, MPE-specific parameters, per-note pressure/slide controls or MPE badge will be exposed in the initial instrument.

Keep note and voice handling modular: MIDI note identity/channel, voice allocation, pitch expression and per-voice modulation should have clear boundaries. This allows a future MPE layer to be added without changing the core oscillator/filter signal path or invalidating existing preset parameter IDs. The initial implementation should support the standard MIDI note, velocity, pitch-bend and modulation-wheel behaviour required by the product; do not reserve CPU or UI space for MPE processing in the MVP.

MPE is a possible post-MVP enhancement, not a committed feature or a blocker for the first release.

## Threading and state

The MPC host may restore state or change automation while audio processing is active. The audio callback must not allocate, lock, perform I/O, log or wait. Any non-audio-thread state changes must be transferred safely to the audio thread. Large immutable assets are prepared before processing and swapped only through a verified real-time-safe mechanism.

Preset loading must not produce clicks or partially updated parameter sets. Stable parameter IDs and explicit state versioning are required so projects remain recoverable as the instrument evolves.

## Performance policy

The MPC Live II's 32-bit ARM target defines the performance ceiling. Optimisations must be guided by reproducible benchmarks on representative sample rates and block sizes, plus host-simulator and hardware measurements. Avoid unsupported CPU-budget claims until measurements exist.

## Development stages

1. Validate SDK toolchain and a minimal instrument example.
2. Build independent DSP primitives and unit tests.
3. Integrate the first voice and parameter set with the SDK.
4. Add UI skins, state, programs and preset data.
5. Profile on the 32-bit target and reduce worst-case CPU/memory.
6. Add learning systems and additional engines incrementally.
