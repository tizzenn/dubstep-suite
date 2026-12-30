# Dubstep Suite

**A dubstep instrument and production-learning environment for Akai MPC standalone.**

Dubstep Suite is an original, local-first instrument project focused on helping producers create, understand and shape dubstep sounds and arrangements directly on the **Akai MPC Live II**.

> **Project status:** foundation / pre-alpha. Native simulator builds and MPC ARM32/ARM64 packages compile and pass CI validation. No build has been installed or tested on a physical MPC Live II yet.

## Identity

- Product / plugin name: **Dubstep Suite**.
- Manufacturer shown in MPC plugin metadata and output folder: **Dubstep Suite**.
- GitHub repository: `tizzenn/dubstep-suite`.

## Target platform

- Akai MPC Live II (32-bit ARM / ARMv7-A).
- MPC OS 3.10.1 or later with **Enable Enhancements** and **External Plugin Support** enabled.
- Built with the official [inMusic MPC Plugin Builder SDK](https://github.com/inmusic-software/mpc-plugin-builder-sdk), pinned to version 1.2; see [SDK-VERSION](docs/SDK-VERSION.md) and [SDK implementation notes](docs/SDK-IMPLEMENTATION.md).
- The MPC SDK hosts third-party plugins through its VST 2.4-compatible plugin interface. The MPC-facing UI is supplied through SDK data/skin files, not a custom native plugin window.

The project is intentionally scoped to MPC standalone. Linux VST3 and desktop standalone builds are not project deliverables.

## Product goals

- Professional sound quality and expressive, playable instruments.
- Deep, classic and modern dubstep workflows rather than a single narrow subgenre.
- Sound design that remains editable: synthesis, modulation, filtering and harmonic processing.
- A guided **Teacher** mode and an exploratory **Laboratory** mode.
- Offline-first learning material and locally stored presets/projects.
- A simple performance-oriented surface with deeper parameter access.

### Styles in scope

UK / Deep Dubstep, Classic Dubstep, Brostep / Heavy Dubstep, Riddim, Melodic Dubstep, Tearout, Neuro and Experimental. Style profiles are starting points, not isolated engines; their building blocks can be freely combined.

## Planned instrument architecture

1. **Bass Engine** — wavetable oscillators, sub, FM, Reese, growls, formants and unison.
2. **Harmonic Lab** — waveshaping, saturation, multistage distortion, parallel and multiband processing.
3. **Motion Engine** — tempo-synced LFOs, envelopes, step modulation and controlled randomness.
4. **Filter & Resonance** — multimode filters, serial/parallel routing and resonant character.
5. **Groove Engine** — half-time patterns, drums, bass rhythms, swing, ghost notes and fills.
6. **Melodic Engine** — pads, plucks, leads, arpeggios, chords and tonal tools.
7. **Mix Tools** — sub management, EQ, dynamics, phase, mono compatibility and loudness metering.
8. **Learning Assistant** — contextual explanations, guided exercises, sound analysis and creative prompts.

## First milestone (MVP)

- Two wavetable oscillators and a sub oscillator.
- Basic FM, two filters, two LFOs and two envelopes.
- Unison and a first distortion stage.
- Eight performance macros with access to underlying parameters.
- Initial editable presets and sound recall.
- First style profiles: Deep, Brostep, Riddim and Melodic.
- First guided lessons and laboratory experiments.

The MVP is a target, not a claim that these features already exist. The initial parameter order and UI page plan are recorded in [MVP-PARAMETERS.md](docs/MVP-PARAMETERS.md).

## Engineering principles

- DSP core separated from MPC SDK integration and UI data.
- Real-time audio safety: no allocation, locks, logging, file I/O or blocking in the audio callback.
- Anti-aliasing and parameter smoothing designed into oscillators, FM and nonlinear processing.
- Conservative CPU and memory budgets for the Live II's 32-bit ARM platform.
- Deterministic preset/state recall and stable parameter identifiers.
- Host-simulator tests before any hardware installation.
- Pin SDK versions/commits and audit dependency licences before shipping.

## Learning modes

- **Teacher:** progressive paths, short explanations, practical exercises and guided sound construction.
- **Laboratory:** safe experimentation, A/B comparison, controlled mutation/randomisation, history and saving discoveries.

Learning content must work offline; no cloud account or online service is required for core operation.

## Repository map

The documentation under `docs/` defines the architecture and constraints before implementation. DSP modules, SDK adapter, UI/skin data, presets, tests and learning content will be added incrementally.

## Build and test

The SDK pin, actual host contract, implementation patterns and simulator workflow are documented in [SDK-IMPLEMENTATION.md](docs/SDK-IMPLEMENTATION.md). The current prototype builds for native, ARM32 and ARM64 and passes the SDK host simulator, render checks and package validation (run 278). DSP regression coverage includes ADAA alias-energy comparison, channel-aware MIDI voice lifecycle, CC64/CC120/CC121/CC123 handling and independent pitch-bend conversion. A plugin-level integration test instantiates the actual plugin and exercises sample-offset MIDI dispatch, channel-scoped CC120, CC121 sustain release, velocity-zero Note On, CC123 ADSR release, pitch-bend range and channel isolation, repeated-note sustain pairing, and CC123 under sustain. Tempo-synced LFO stop/phase-hold is tested in the host simulator by comparing stopped renders at different BPM values. No physical MPC Live II test has been performed.

## Licence

The project is licensed under **GNU GPL-3.0-only**. See [LICENSE](LICENSE). Third-party SDKs and assets retain their own licences; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) as dependencies are introduced.

## Safety notice

MPC third-party plugins run inside the MPC application without a sandbox. A faulty plugin can freeze or restart the device. Every build must pass the SDK host simulator and validation tools before any optional hardware test. Save projects before testing experimental builds.
