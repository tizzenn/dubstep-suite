# Dubstep Suite — first executable prototype

This is the first host-integration smoke-test instrument for Akai MPC standalone hardware. It is intentionally small: four MIDI voices, a band-limited basic oscillator, a simple low-pass stage and an amplitude envelope.

It is **not** the Dubstep Suite MVP and does not yet contain the planned wavetable/FM bass engine, harmonic lab, modulation system, production tools or learning modes.

## Target and decisions

- Akai MPC Live II, ARM32.
- MPC OS 3.10.1 or later with External Plugin Support enabled.
- MPC Plugin Builder SDK 1.2, pinned in the repository documentation.
- MPE is excluded from the MVP: no MPE controls, parameters, badge or processing. Voice records retain MIDI channel identity to leave a clean extension point for future per-note expression.

## Build (from a checkout of the pinned SDK)

```bash
python tools/build.py "plugins/Dubstep Suite" --target native
python tools/build.py "plugins/Dubstep Suite" --target arm32
```

The native build and host simulator must pass before any hardware test. Do not install this prototype on the MPC until explicitly authorised.

## Licence

GPL-3.0-only. See the repository root `LICENSE`.
