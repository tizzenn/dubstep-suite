# SDK implementation notes — verified against MPC Plugin Builder SDK 1.2

This document records the concrete upstream interfaces and workflow inspected for Dubstep Suite. The source of truth is the pinned upstream commit in [SDK-VERSION.md](SDK-VERSION.md).

## Repository layout observed

The SDK repository contains:

- `framework/mpc_plugin.h`: plugin base class, parameter declarations, lifecycle and host integration.
- `framework/dsp/`: header-only DSP helpers in `mpc::dsp`.
- `examples/SimpleSynth/`: an 8-voice instrument demonstrating the framework.
- `templates/instrument/`: minimal instrument scaffold.
- `tools/new_plugin.py`: project generator.
- `tools/build.py`: native + ARM cross-build and validation workflow.
- `tools/host-sim/`: native command-line host simulator.
- `tools/validate.py`: package/binary validator.
- `tools/gen_ui.py`: converts `ui.json` into MPC skin data.
- `tools/presets.py`: preset generation and validation.

## Confirmed instrument API patterns

The pinned `examples/SimpleSynth/src/SimpleSynth.cpp` confirms these patterns:

- Derive the instrument class from `mpc::Plugin`.
- Return an `mpc::PluginInfo` with `isInstrument = true`, `numInputs = 0`, `numOutputs = 2`, a permanent `uniqueId` and version.
- Declare parameters in the constructor using helpers such as `floatParam`, `intParam`, `choiceParam`, `boolParam`, `logParam`.
- Give every parameter a stable string ID; keep parameter order stable once projects exist.
- Implement lifecycle methods such as `prepare(double sampleRate, int maxBlockSize)` and `reset()`.
- Implement `process(mpc::ProcessContext& ctx)`.
- Read parameters through `get()` / `getInt()`; take a per-block snapshot because host/UI writes may be concurrent.
- Handle MIDI events from `ctx.midi` using each event's `sampleOffset` so notes begin at the correct sample.
- Read transport from `ctx.transport` for tempo-synchronised modulation.
- Use `mpc::dsp` primitives where appropriate: `PolyBlepOsc`, `SVF`, `ADSR`, `LFO`, `Smoother`, `VoiceAllocator`, `MidiControllers`, `DelayLine` and tempo helpers.

These are observed API names and usage patterns from the pinned example, not a complete API reference. Before implementation, inspect the full header and the relevant example code for each class used.

## DSP primitives already available

The SDK's DSP folder includes:

| Header | Available functionality |
|---|---|
| `dsp/math.h` | Clamp/interpolation, dB/gain, pitch ratios, fast saturation helpers, time/sample conversion |
| `dsp/smoother.h` | One-pole smoother and block linear ramp |
| `dsp/oscillator.h` | PolyBLEP sine/triangle/saw/square and wavetable sine |
| `dsp/noise.h` | Xorshift, white and pink noise |
| `dsp/biquad.h` | RBJ low/high/band/notch/all-pass/peak/shelf filters |
| `dsp/svf.h` | TPT state-variable LP/BP/HP/notch/peak filter with drive |
| `dsp/onepole.h` | One-pole LP/HP and DC blocker |
| `dsp/adsr.h` | Exponential ADSR |
| `dsp/lfo.h` | LFO shapes, free-rate and tempo sync |
| `dsp/delay_line.h` | Fractional delay line; allocate in prepare only |
| `dsp/voice.h` | Voice allocator with note handling and sustain |
| `dsp/tempo.h` | Beat/time/sample conversions and divisions |
| `dsp/midi_cc.h` | MIDI controller handling and smoothing |

These primitives are useful foundations, not a reason to compromise on sound quality. Dubstep Suite-specific wavetable, FM, nonlinear, formant and multiband algorithms still need design, implementation and listening tests.

## UI generation

The SDK's `ui.json` describes pages, controls and visual style. The build generates the MPC skin files. Supported widgets include knobs, faders, switches, sliders, text and empty slots. The UI guide documents conditional visibility, film-strip kits, page art and Q-Link group layout.

Starting direction:
- Use the SDK's `mpc-red` kit.
- Organise pages around tasks (Play, Osc, Filter, Motion, Harmonics, More), not around internal code modules.
- Expose a small number of high-value performance macros on the first page.
- Keep detailed synthesis controls accessible without crowding the performance surface.
- Put rare/technical controls on a separate advanced page.
- Avoid a control-dense page just to expose every parameter at once.

## SDK build behaviour

The documented default build:

1. Compiles a native plugin for the development computer.
2. Runs the host simulator to extract/check parameters.
3. Cross-compiles ARM32 and ARM64 shared libraries.
4. Copies the manifest, generates/copies UI skins and content, writes version metadata.
5. Runs the validator.

For Dubstep Suite, ARM32 is the required device target. Native is for simulator testing. ARM64 is not a project acceptance requirement.

## Decisions for Dubstep Suite

- Use the SDK's plugin framework and host contract; do not write a separate VST wrapper.
- Use the SDK DSP helpers when they meet the quality requirements; implement or replace algorithms when they do not.
- Keep the DSP core organised into independent C++ modules behind the SDK instrument class.
- Keep UI skin data and preset/content assets separate from DSP source.
- Start with a conservative monophonic bass voice only if the product design calls for it; do not let the first implementation block later polyphonic melodic sounds.
- Use factory presets in the SDK-supported preset format; inspect the presets documentation before choosing between built-in programs and preset files. The SDK warns not to ship both mechanisms together.
- Treat the SDK's host simulator and validator as mandatory gates before any hardware test.

## Not yet done

- No SDK checkout or build has been run in the user's development environment.
- No scaffold has been generated.
- No Dubstep Suite C++ source exists yet.
- No native simulator run, ARM32 build, validator pass or MPC hardware test has occurred.
