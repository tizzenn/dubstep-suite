# Dubstep Suite — first executable prototype

This is the first host-integration instrument prototype for Akai MPC standalone hardware. It is intentionally small: four MIDI voices, two independent fixed-memory band-limited wavetable oscillators plus a dedicated sine/triangle sub oscillator, two independent wavetable LFOs (sine/triangle/saw/square), each with free rate or host-tempo/PPQ sync and separate rhythmic divisions; LFO1 modulates filter/morph and LFO2 adds pitch, Filter B and B Morph destinations, a dedicated sine phase-modulation operator with conservative modulation-depth/mip limits, an ADSR amplitude envelope, two independently configurable state-variable filter stages, smoothed oscillator/sub levels, a per-voice ADAA Harmonic Lab drive stage on A/B (the sub is added after it), and smoothed master gain. It handles sample-offset note events, pitch bend, sustain pedal and all-notes-off. The shared wavetable bank is built during prepare(), never in the audio callback.

**CI status:** the custom wavetable DSP tests and the pinned SDK 1.2 native, ARM32 and ARM64 builds, host simulator (19/19 checks) and complete package validator (0 errors, 0 warnings) passed on 2026-12-30. The integrated dual-oscillator/sub, dual-filter and LFO revision passed run 88 (commit `a9f3e4de42ea5849ada73e6ff01a27ae328cbace`). The phase-modulation engine, modulation-aware mip selection, high-note spectral regression and 27-parameter/UI contract passed run 117 (commit `a2f98dd6812545ff625f6d5d1f8b09a22e362d70`). Both independent LFOs, their host-tempo/PPQ sync, the second-LFO pitch/filter/morph destinations and the 35-parameter/UI contract passed run 159 (commit `f7be73fdb5e83f94f7365cb0edf5c97acbe1af59`). Native/ARM32/ARM64 builds, host simulator, all DSP checks, isolated A/B/sub/filter/LFO/FM renders, second-LFO audible pitch comparison and package validation passed. See [DSP implementation roadmap](../../docs/IMPLEMENTATION-ROADMAP.md) for remaining gates.

This is **not** the Dubstep Suite MVP. It does not yet contain operator feedback, a multi-destination modulation matrix, the complete multistage/multiband Harmonic Lab, production tools or learning modes. CI success proves build/package and generic host-simulator behaviour, not physical MPC compatibility, sound quality or ARM32 real-time performance. The active wavetable path still needs broader spectral, note-transition and on-device performance qualification.

## Target and decisions

- Akai MPC Live II, ARM32 acceptance target.
- MPC OS 3.10.1 or later with External Plugin Support enabled.
- MPC Plugin Builder SDK 1.2, pinned in the repository documentation.
- The package also contains an ARM64 library because SDK 1.2 requires both `file32` and `file64` in the manifest; ARM64 is not the Live II target.
- MPE is excluded from the MVP: no MPE controls, parameters, badge or processing.
- The current prototype has 36 working parameters and seven starter factory programs: Init, Deep Sub, Classic Saw, Brostep Bite, Riddim Core, Melodic Lead and Soft Pad. The long-term parameter IDs and page plan are defined in [MVP-PARAMETERS.md](../../docs/MVP-PARAMETERS.md); reconcile and freeze that contract before the first public release.

## Build (from a checkout of the pinned SDK)

Use the default all-target build. SDK 1.2's package validator requires both ARM manifest entries:

```bash
python tools/build.py "../plugins/Dubstep Suite"
```

The native build and host simulator must pass before any hardware test. Do not install this prototype on the MPC until explicitly authorised.

## Licence

GPL-3.0-only. See the repository root `LICENSE`.
