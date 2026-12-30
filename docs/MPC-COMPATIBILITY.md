# MPC compatibility and SDK integration

## Target device

- **Akai MPC Live II**.
- 32-bit ARMv7-A / Cortex-A17-class processor with NEON.
- MPC OS **3.10.1 or later**.
- In Preferences → Enhancements (Beta), enable **Enable Enhancements** and **External Plugin Support**.

The official SDK 1.2 explicitly lists MPC Live II in its 32-bit MPC family. Its build produces an ARM32 shared library at `VST/<slug>-arm32.so`, referenced by `file32` in `plugin.json`. The same SDK can also produce ARM64 builds, but Dubstep Suite's acceptance target is the Live II ARM32 build. Performance must be designed and measured against the slower 32-bit target.

## Official SDK and fixed pin

- Repository: https://github.com/inmusic-software/mpc-plugin-builder-sdk
- Version: **1.2**
- Commit: `0e1866d2bb7d7527b4a1bde532aa754516bd0544`
- Upstream licence: MIT (separate from Dubstep Suite's GPL-3.0-only licence).

The SDK is not a generic VST3 target. It builds MPC external-plugin folders containing a Linux shared library using the VST 2.4-compatible host interface, a `plugin.json` manifest, version metadata, and UI skin data. Keep the SDK's own licence and notices intact. Do not copy SDK files into this repository without reviewing provenance and notices.

## Host contract verified against SDK 1.2

- Audio sample rate: **44,100 Hz**.
- Audio format: **32-bit float, non-interleaved**.
- Processing is in-place; read each input sample before writing its output.
- The host may deliver variable frame counts from **32 to 512**; the announced block size is a maximum, not a promise of an exact callback size.
- Instrument plugins receive sample-offset MIDI events and transport information. Effects receive no MIDI.
- Parameters are exposed as normalized host values; the framework maps them to useful ranges and choices.
- The host may restore state, update automation and write parameter values while audio processing is active.
- Parameter 0 is briefly nudged during each prepare cycle. It must be harmless and must not trigger expensive or audible side effects.
- The plugin runs inside the MPC process without a sandbox. A plugin crash can crash the MPC.

The framework in `framework/mpc_plugin.h` provides the plugin class, parameter helpers, lifecycle, MIDI, transport and state handling. The SDK's `framework/dsp/` contains reusable DSP primitives. Use these APIs as documented in the pinned revision rather than inventing a separate host wrapper.

## SDK build and test workflow

The pinned SDK documents this baseline workflow from the SDK checkout:

```bash
python tools/build.py examples/SimpleSynth
```

The build script creates a native build for simulator use, cross-compiles ARM32 and ARM64, generates/copies UI skins and content, creates version metadata, and runs validation. For the actual Dubstep Suite project, the intended command after scaffolding is:

```bash
python tools/new_plugin.py "Dubstep Suite" --vendor "Dubstep Suite" --kind instrument
python tools/build.py plugins/Dubstep\ Suite --target arm32
```

The exact scaffold output path and generated project must be inspected before adopting those commands in automation. The SDK default build also creates the ARM64 output; it is harmless but not a deliverable requirement for this Live II-only project.

The SDK's documented validation path includes:
1. Build the unmodified official `examples/SimpleSynth`.
2. Run the SDK validator and host simulator against the native build.
3. Scaffold the smallest Dubstep Suite instrument.
4. Verify MIDI note-on/off, parameter changes, automation, program/state recall and in-place output in the simulator.
5. Build ARM32 and inspect the validator report.
6. Profile CPU and memory on the ARM32 target.
7. Only then offer an opt-in hardware test.

No build or simulator test has been run yet. These are verified upstream commands and workflow notes, not a claim that Dubstep Suite already compiles.

## UI implications

The MPC does not open a conventional custom plugin editor. The screen UI is generated from SDK-supported JSON skin data. The SDK's simple `ui.json` generator creates `Plugin Skins/TUI.json` and `Q-Links.json`.

Design rules from the SDK UI guide:
- Pages are selected with the MPC function keys; keep page names short.
- Each page has a 4×4 control grid and up to 16 controls.
- Group related controls by task; 8–12 controls is typical, not a target to fill every slot.
- Controls should be large enough for touch; the guide recommends 90 px knobs and comfortable 64 px fader height.
- Use the SDK's `mpc-red` kit as the starting point for the project's dark/red direction.
- Keep primary performance controls visible; put less-used detail on a clearly named advanced page.
- Q-Link groups should be laid out in coherent blocks of four.

## Real-time and performance rules

- No allocation, locks, logging, file I/O or blocking in `process()`.
- Allocate buffers and load content only in construction or `prepare()`.
- Snapshot atomic parameters once per block; smooth audible changes.
- Handle all supported frame counts, not only 128.
- Use fixed-size scratch buffers and chunked rendering where needed.
- Expensive transcendental calculations belong at control rate, not in every sample's inner loop.
- The SDK guidance targets less than 15% of a 128-frame block for the whole plugin on Cortex-A17; use this as a ceiling during profiling, not as a substitute for measurements on hardware.
- Test state changes and preset loading for thread safety.

## Installation safety

Third-party plugins execute inside the MPC application. Save projects before testing. Do not install, replace, remove or restart anything on the user's MPC without explicit authorization. A successful build or simulator run is not permission to install.
