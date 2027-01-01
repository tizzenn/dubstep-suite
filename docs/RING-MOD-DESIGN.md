# Ring Mod DSP design

Status: integrated prototype on \`foundation/project-specification\`; full 69-parameter CI and physical MPC Live II qualification are pending.

## Signal path and controls

- Per voice: oscillator A/B + FM → Harmonic Lab → Formant → Wah → Phaser → Flanger → Bitcrush → Ring Mod → clean sub summing → existing Filter A / optional Filter B.
- Ring Mod processes only the upper layer. The dedicated sub is added afterwards and must remain sample-identical with Ring Mod Off/On when A/B are muted.
- Four stable IDs append after the Bitcrush IDs: \`ring_mod_mode\` Off/On (default Off), \`ring_mod_frequency\` 20–2000 Hz (default 110 Hz), \`ring_mod_bias\` 0–100% (default 0), \`ring_mod_mix\` 0–100% (default 50).
- Controls use the fourth OSC Q-Link column: Ring Mod, Ring Freq, Ring Bias, Ring Mix. The six MPC pages and earlier Q-Link assignments remain unchanged.
- The current plugin contract is 69 parameters: original 45 plus Wah, Formant, Phaser, Flanger, Bitcrush and Ring Mod (four IDs each).

## Modulation law

- Each voice owns one fixed phase accumulator. The carrier is the shared band-limited sine wavetable, sampled at the per-voice phase.
- Phase advances by \`frequencyHz / sampleRate\` and wraps into [0,1). Frequency is clamped to 1 Hz–0.45 × sample rate in the DSP helper; the host parameter range is 20–2000 Hz.
- The bipolar carrier is shifted by Bias: \`modulator = sine + bias\`, where bias is 0–1.
- Bias 0 is classic bipolar ring modulation and suppresses the DC component of a constant input.
- Bias 1 produces a unipolar [0,2] amplitude modulator, giving tremolo/AM character. This endpoint can create up to 2× instantaneous upper-layer gain; it is not loudness-normalized. The existing master safety stage remains downstream.
- Wet/dry is \`input + (input × modulator − input) × mix\`. Mix 0 is an exact dry output bypass while the phase accumulator continues.
- The sine carrier is independent per voice phase, not a shared modulation phase; one note or voice reset cannot disturb another voice.

## Real-time and voice-reuse constraints

- Per voice state is one float phase accumulator. The wavetable is built in \`prepare()\`; no table construction occurs in the audio callback.
- No allocation, locks, I/O, logging or blocking in \`process()\`.
- Frequency, bias and mix use existing host parameter smoothers (8 ms frequency/bias, 5 ms mix) before the per-sample multiply.
- Reset phase on note-on/voice reuse, mode transitions and plugin reset. Reset is O(1).
- Guard non-finite input, frequency, sample rate, bias and mix; clamp legal ranges.
- Keep the clean sub outside Ring Mod and preserve every previous stable parameter ID.

## Automated validation gates

1. Helper: finite input guards, mix-zero exact bypass, bipolar ring-mod DC suppression, unipolar AM bounds/mean, frequency and bias differences, reset determinism and four independent voices.
2. Real plugin: Off/On audible difference, frequency and bias changes, finite/clipped output, four-voice maximum-frequency/full-bias bounds and exact clean-sub equality.
3. Include Ring Mod On in the combined audio-callback allocation guard with Phaser, Flanger and Bitcrush.
4. MPCP save/load roundtrip across all 69 parameters and Ring Mod Off defaults in all 30 factory presets.
5. Validate OSC Q-Link column 4 and all six MPC page layouts.
6. Native, ARM32 and ARM64 package builds, host render analysis and full package validation.

Desktop renders and ARM compilation do not establish physical MPC CPU headroom, latency, audio quality or Q-Link feel. Do not claim hardware qualification until tested on the MPC Live II.
