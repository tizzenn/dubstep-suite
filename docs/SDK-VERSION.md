# MPC Plugin Builder SDK pin

## Selected upstream revision

- Repository: https://github.com/inmusic-software/mpc-plugin-builder-sdk
- SDK version reported by upstream `VERSION`: **1.2**
- Pinned commit: `0e1866d2bb7d7527b4a1bde532aa754516bd0544`
- Release commit date: 2026-12-15
- Upstream licence: MIT (see upstream `LICENSE`).

This is a fixed revision, not a floating dependency on `main`. Revalidate this pin before upgrading; do not silently change SDK revisions.

## Why this revision

The upstream 1.2 documentation explicitly lists MPC Live II among the 32-bit ARM devices and requires MPC OS 3.10.1 or later with External Plugin Support enabled. Its `SimpleSynth` example demonstrates an instrument project, MIDI event handling, parameter declaration, voice allocation, state/preset handling and a real-time-safe processing structure.

The SDK supplies:
- `framework/mpc_plugin.h` and the `framework/dsp/` headers.
- Native host simulator and validation tools.
- ARM32 and ARM64 cross-build support.
- Plugin folder and UI/skin generation.
- Preset and packaging tools.

## Reproducible checkout

```bash
git clone https://github.com/inmusic-software/mpc-plugin-builder-sdk.git
cd mpc-plugin-builder-sdk
git checkout 0e1866d2bb7d7527b4a1bde532aa754516bd0544
cat VERSION
# Expected: 1.2
```

## Integration and licence boundary

Dubstep Suite remains GPL-3.0-only. The upstream SDK remains a separate MIT-licensed build/host dependency; its source and copyright notices must not be relicensed as GPL. Any SDK files copied or vendored into this repository require a separate review of their provenance and notices.

## Compatibility caveat

The upstream SDK supports MPC OS 3.10.1 or later, but newer SDK features may rely on newer firmware. Dubstep Suite will use only APIs and UI features verified against the pinned 1.2 SDK and the Live II target. The minimum firmware will be re-evaluated if a required feature is found to need a later MPC OS.
