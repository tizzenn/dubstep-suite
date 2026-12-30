# Dubstep Suite — first executable prototype

This is the first host-integration instrument prototype for Akai MPC standalone hardware. It is intentionally small: four MIDI voices, Dubstep Suite's fixed-memory band-limited wavetable oscillator (four waveforms, ten mip levels and smoothed table morph), an ADSR amplitude envelope, a state-variable filter and smoothed master gain. It handles sample-offset note events, pitch bend, sustain pedal and all-notes-off. The shared wavetable bank is built during prepare(), never in the audio callback.

**CI status:** the custom wavetable DSP tests and the pinned SDK 1.2 native, ARM32 and ARM64 builds, host simulator (19/19 checks) and complete package validator (0 errors, 0 warnings) passed on 2026-12-30. The integration was verified in run 31 (commit `1906b5e5859eaa05c12a3d677e63a3d985bd4cb1`). The rising-saw polarity regression test passed in run 34; the reduced-lookup audio-thread optimisation and expanded DC/phase-continuity gates are being validated in later runs. See [DSP implementation roadmap](../../docs/IMPLEMENTATION-ROADMAP.md) for remaining gates.

This is **not** the Dubstep Suite MVP. It does not yet contain oscillator A/B, a dedicated sub oscillator, FM, the harmonic lab, modulation system, production tools or learning modes. CI success proves build/package and generic host-simulator behaviour, not physical MPC compatibility, sound quality or ARM32 real-time performance. The active wavetable path still needs broader spectral, note-transition and on-device performance qualification.

## Target and decisions

- Akai MPC Live II, ARM32 acceptance target.
- MPC OS 3.10.1 or later with External Plugin Support enabled.
- MPC Plugin Builder SDK 1.2, pinned in the repository documentation.
- The package also contains an ARM64 library because SDK 1.2 requires both `file32` and `file64` in the manifest; ARM64 is not the Live II target.
- MPE is excluded from the MVP: no MPE controls, parameters, badge or processing.
- The initial 10-parameter prototype is temporary. The long-term parameter IDs and page plan are defined in [MVP-PARAMETERS.md](../../docs/MVP-PARAMETERS.md); freeze that contract before the first public release.

## Build (from a checkout of the pinned SDK)

Use the default all-target build. SDK 1.2's package validator requires both ARM manifest entries:

```bash
python tools/build.py "../plugins/Dubstep Suite"
```

The native build and host simulator must pass before any hardware test. Do not install this prototype on the MPC until explicitly authorised.

## Licence

GPL-3.0-only. See the repository root `LICENSE`.
