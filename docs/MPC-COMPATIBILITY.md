# MPC compatibility and SDK integration

## Target device

- **Akai MPC Live II**
- 32-bit ARM / ARMv7-A class target.
- MPC OS **3.10.1 or later**.
- Enable both **Enable Enhancements** and **External Plugin Support** in Preferences → Enhancements (Beta).

The official SDK documentation lists MPC Live II in its 32-bit MPC family. The plugin package must include the ARM32 library. The project will optimise for the 32-bit family even if the SDK can also produce builds for newer 64-bit MPC models.

## Official SDK

Repository: https://github.com/inmusic-software/mpc-plugin-builder-sdk

The SDK provides the plugin framework, build tools, host simulator, validator, package generation and UI skin formats. Its own licence is MIT; it is a separate third-party component and must retain its copyright and licence notices. Do not copy SDK files into this repository until the exact version and required files have been reviewed.

**Pinning policy:** before implementation, record an exact SDK release/tag and commit SHA in `docs/SDK-VERSION.md`. Do not track a floating `main` branch as a build dependency.

## Host contract points that affect design

- MPC plugins are hosted through a VST 2.4-compatible interface.
- The MPC does not open a conventional custom plugin editor; its UI comes from supported skin/data files.
- Instruments receive MIDI; effects do not.
- Parameters are the interface for touch controls, Q-Link mapping, automation and saved state.
- The host may restore state and update automation while audio processing is active.
- Audio processing is in-place; read each input frame before writing its output.
- The audio callback must be real-time safe.
- Third-party plugins execute inside the MPC process without a sandbox.

The precise host contract must be rechecked against the pinned SDK revision before relying on any detail.

## Validation sequence

1. Build an unmodified official SDK instrument example.
2. Run the SDK validator and host simulator.
3. Build the smallest Dubstep Suite instrument adapter.
4. Run simulator tests for MIDI, parameters, automation, state and in-place audio.
5. Profile the ARM32 binary and test edge cases.
6. Only after a clean validation, ask before installing anything on the user's MPC.
7. Hardware testing is opt-in and must never be treated as authorised by a successful build.

## Installation safety

A faulty third-party plugin can freeze or restart the MPC. Save projects before testing. Keep a known-good recovery path and remove only the test plugin folder if it prevents normal operation. Never automatically install, replace or remove a plugin on the user's device.
