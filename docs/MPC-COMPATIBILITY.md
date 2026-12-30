# MPC compatibility and SDK integration

## Target device

- **Akai MPC Live II**.
- 32-bit ARMv7-A / Cortex-A17-class processor with NEON.
- MPC OS **3.10.1 or later**.
- In Preferences → Enhancements (Beta), enable **Enable Enhancements** and **External Plugin Support**.

The official SDK 1.2 lists MPC Live II in its 32-bit MPC family. The Live II loads the ARM32 shared library at `VST/dubstep-suite-arm32.so`, referenced by `file32` in `plugin.json`. SDK 1.2's validator nevertheless requires both `file32` and `file64` to be present and non-empty, and the default build creates both libraries. ARM64 is built to satisfy the manifest and SDK validation contract; it is not the hardware acceptance target for this project. Performance acceptance remains focused on ARM32.

## Official SDK and fixed pin

- Repository: https://github.com/inmusic-software/mpc-plugin-builder-sdk
- Version: **1.2**
- Commit: `0e1866d2bb7d7527b4a1bde532aa754516bd0544`
- Upstream licence: MIT (separate from Dubstep Suite's GPL-3.0-only licence).

The SDK is not a generic VST3 target. It builds MPC external-plugin folders containing Linux shared libraries using the VST 2.4-compatible host interface, a `plugin.json` manifest, version metadata, and UI skin data. Keep the SDK's own licence and notices intact. Do not copy SDK files into this repository without reviewing provenance and notices.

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

## Build and validation workflow

From the pinned SDK checkout, the default command builds the native simulator target and both standalone MPC architectures, assembles the plugin folder, and runs validation:

```bash
python tools/build.py "../plugins/Dubstep Suite"
```

The manifest must declare both `file32` and `file64` because SDK 1.2's validator treats both as required keys and checks their referenced binaries. The ARM64 build is retained for SDK manifest completeness; the MPC Live II acceptance target is ARM32.

The validation path is:
1. Build native, ARM32 and ARM64 using the pinned SDK.
2. Run the SDK host simulator against the native binary.
3. Validate the assembled package, including architecture, dynamic libraries, GLIBC requirements, exported entry point, manifest identity and UI parameter handles.
4. Profile CPU and memory on the ARM32 target.
5. Only then offer an opt-in hardware test.

The first recorded CI run on commit `e129b21c34be613194b87175fbd37a93d9775b61` passed the native build and host simulator (19 checks), and compiled ARM32 successfully. Package validation then failed because `file64` had been removed from the manifest. The CI correction is to restore the ARM64 manifest entry and use the SDK's default all-target build. A new CI run must confirm that correction; it is not yet considered passed.

## MIDI behaviour and current limits

The adapter pairs note-on/note-off by MIDI channel, maintains sustain-pedal state independently for all 16 channels, and handles CC120 (All Sound Off) and CC123 (All Notes Off) on the addressed channel. CC120 clears matching voices immediately; CC123 follows note-release behaviour and respects that channel's sustain pedal. These are adapter-level behaviours because SDK 1.2's allocator exposes a single global sustain state and global pitch bend.

Pitch bend is currently global across the four voices, not channel-isolated. Do not treat the current prototype as a multitimbral or MPE instrument. Per-channel pitch bend and expression remain future work.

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
