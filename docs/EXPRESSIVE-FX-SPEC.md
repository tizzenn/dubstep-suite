# Expressive FX — product and DSP specification

Status: Manual Wah, per-voice Auto-Wah, LFO Wah, two-formant Vowel Filter, four-stage Phaser and fixed-memory Flanger prototypes are integrated and CI-validated on `foundation/project-specification` (Phaser #511, 50/50; Flanger #562, 53/53). Physical MPC Live II audio/CPU qualification remains outstanding. Bitcrush is CI-validated as a prototype (CI #631, 55/55). Ring Mod is integrated and CI-validated as a prototype (CI #675, 60/60). Physical MPC Live II audio/CPU qualification remains outstanding.
Target: Dubstep Suite on MPC Live II Gen 1, pinned MPC Plugin Builder SDK 1.2.

## Product direction

Dubstep Suite should feel playable and characterful, not merely expose technical synthesizer parameters. Prioritise expressive movement and recognisable tone-shaping effects, with direct controls and Q-Link-friendly groupings. Preserve the current six-page UI and existing Q-Link column contract until an actual MPC touch workflow validates any change.

The user explicitly called out wah-wah and asked for similarly fun effects. Treat wah as a first-class design goal, not a throwaway preset trick.

## Effect roadmap and implementation status

### Tier 1 — expressive filter movement

1. **Manual Wah** — a pedal-like, continuously controllable resonant band-pass / peak sweep. It must feel smooth across the useful range, avoid harsh jumps and offer a practical sweep range rather than simply mapping 0–100 linearly to 20–18 kHz.
2. **Auto-Wah** — implemented as a per-voice envelope follower driving the same upper-layer wah SVF. Each note follows its own post-Harmonic-Lab signal multiplied by its amp envelope and velocity, so one loud note does not move another note's filter. Sensitivity scales the detector input; attack is fixed at 5 ms and release is adjustable from 20–500 ms.
3. **LFO Wah** — implemented as a fourth Wah mode using the existing tempo-capable LFO 1. Its existing shape, rate, depth, sync and division controls sweep the Wah cutoff; depth scales the sweep around the centre position. Set LFO Target to Off for Wah-only movement, or choose another target to animate both destinations.
4. **Expression input** — evaluate a documented MIDI CC / expression route (e.g. assignable pedal CC) only after confirming the SDK event and host contracts. Do not silently hijack pitch bend, sustain or another existing controller.

Wah must be available as a performance gesture: one main sweep control, one depth/amount control, and optional sensitivity or resonance on a secondary control. Keep the low sub clean and stable unless the user deliberately routes it through the effect.

### Tier 2 — vocal and animated character

- **Vowel / Formant Filter** — implemented as two parallel resonant band-pass SVFs per voice, with A/E/I/O/U targets and cyclic logarithmic morph between adjacent vowels. A wet/dry control blends the filtered upper layer. This is a deliberately simplified two-formant synthetic colour, not a physical vocal model and not a true talkbox.
- **Phaser (CI-validated prototype; MPC qualification pending)** — four first-order all-pass stages per voice on the upper layer only, with bounded feedback (maximum 0.95) and wet/dry mix. Reuses LFO 2 raw waveform, rate and tempo-sync phase; dedicated Depth, Feedback, Mix and On/Off controls occupy the fourth FILTER Q-Link column. Coefficients update at the existing 1/16-sample cadence, not per sample. The sub is summed after Phaser. CI validates maximum-feedback stability, audible movement, clipping/DC, four-voice load, callback allocation guard, MPCP state round-trip and exact sub bypass. The CI host_sim CPU comparison is desktop-only and does not qualify MPC hardware performance.
- **Flanger (CI-validated prototype; MPC qualification pending)** — four fixed 4096-sample delay buffers per voice (64 KiB total), linear fractional interpolation, 0.75–7.75 ms sweep driven by LFO 2, positive feedback capped at 0.85, wet/dry mix and O(1) voice reset using a valid-sample warm-up count. It follows Phaser on the upper layer; clean sub is summed afterwards. Controls occupy PLAY Q-Link column 3. CI #562 passed helper, real-plugin render, state, allocation, native/ARM32/ARM64, host_sim and package gates. Desktop benchmark is not an MPC CPU result.
- **Stutter / repeat** — only if transport/event timing can be handled deterministically and bounded without allocating or blocking in process().

### Tier 3 — aggressive texture

- **Bitcrush (CI-validated prototype; MPC qualification pending; design: `docs/BITCRUSH-DESIGN.md`)** — per-voice sample-and-hold plus signed PCM quantization on the upper layer after Flanger and before clean-sub summing. Mode Off/On, Bits 4–16 (default 12), Rate 500–48000 Hz (default 24000), Mix 0–100 (default 100). PLAY Q-Link column 4. No allocation in process; reset hold phase/sample on voice reuse. Intentional aliasing and quantization are part of the creative sound, not transparent sample-rate conversion. CI #618/#631 passed helper, real-plugin, sub-bypass, four-voice, allocation, state, native/ARM32/ARM64, host_sim and package gates.
- **Ring Mod (CI-validated prototype; MPC qualification pending)** — per-voice sine carrier applied after Bitcrush and before clean-sub summing. Frequency 20–2000 Hz, Bias 0–100% (bipolar ring modulation through unipolar AM/tremolo), Mix 0–100%, Off by default. Controls use the fourth OSC Q-Link column; the six existing MPC pages remain unchanged. The bias endpoint can produce up to 2× instantaneous upper-layer gain before the existing master safety stage; no claim of loudness normalization. CI #675 passed helper and real-plugin tests, audible frequency/bias changes, mix-zero bypass, finite output, four voices, clean-sub identity, callback allocation, 69-value state, native/ARM32/ARM64 package builds, host_sim renders, touch UI preview and complete package validation. The four-voice native reference benchmark is desktop-only and does not qualify MPC CPU.
- **Additional distortion colours** — fold/wavefold or asymmetric variants only where they offer a clearly different sound from existing Harmonic Lab (Smooth/Tube/Round/Hard).
- **Tape-stop / pitch-drop transition** — defer until transport, note lifecycle, and automation behaviour can be tested reliably.

## Current signal path (verified)

Per voice: oscillator A/B and FM -> Harmonic Lab -> Formant (upper layer) -> Wah (upper layer) -> Phaser (upper layer) -> Flanger (upper layer) -> Bitcrush (upper layer) -> Ring Mod (upper layer) -> dedicated clean sub added -> Filter A -> optional Filter B -> amp envelope / voice mix. A final master safety stage follows polyphony summing, then the stereo Space side processor. The sub is added before Filter A/B, so it is undistorted by Harmonic Lab, Formant, Wah, Phaser, Flanger, Bitcrush and Ring Mod, but is not filter-isolated.

Consequences:
- Reusing Filter A for wah would override the user's existing filter mode/cutoff and sweep the sub along with the upper layer. The preferred first implementation is therefore a dedicated, fixed-state SVF per voice, active only in Manual Wah mode and applied to the Harmonic Lab upper layer before the existing sub is summed. The sub must not enter this additional wah stage; it remains on the existing Filter A/B path so current patches retain their routing. This adds one filter state per voice and must pass ARM32 and four-voice stress gates before acceptance.
- Proposed first host controls: append `wah_mode` (Off/Manual, default Off) and `wah_pedal` (0–100%, default 50) after all existing stable IDs. Use the spare third Q-Link column on the existing FILTER page; keep all six pages and existing columns intact. In Manual mode, pedal travel maps logarithmically to 350–2200 Hz and the wah SVF uses a bounded resonance target around 0.85. No existing Filter A/B control is repurposed.
- The pinned SDK SVF is designed for fast cutoff modulation, but its set(cutoff, resonance) recalculates tan(); update coefficients at a bounded control rate (the current engine already uses a 1/16-sample filter-control cadence), not on every sample.
- Auto-Wah now uses one fixed-state follower per voice, fed by the Harmonic Lab upper layer after the voice amp envelope and velocity. This gives independent note tracking for the four-voice synth; the dedicated sub is not part of the detector. Attack is configured at 5 ms in prepare(). Release is selected from 33 precomputed coefficients spanning 20–500 ms, so host release changes require no exponential calculation in the audio callback. Sensitivity maps 0–100% to a bounded 0.5–4.0 detector gain. Filter coefficients still update at the existing 16-sample cadence.
- LFO Wah uses the existing LFO 1 output, including tempo sync and transport phase handling. The bipolar LFO value is scaled by LFO Depth and centred around 50% pedal position, then mapped through the same logarithmic 350–2200 Hz sweep. It adds no new parameter IDs or DSP state. LFO Target Off gives a dedicated Wah movement; selecting another target intentionally lets one LFO move both destinations.
- Formant/Vowel Filter uses two fixed-state SVFs per voice in parallel on the upper layer after Harmonic Lab and before Wah/Phaser/sub summing. The five approximate F1/F2 target pairs are interpolated logarithmically and cyclically (A→E→I→O→U→A). Morph and wet/dry mix are smoothed; coefficients update at the existing 16-sample cadence. The sub bypasses both formant SVFs and every Wah mode. This adds two filter states per voice and needs the full ARM32 build/render gate plus later real MPC CPU measurement.
- Phaser is implemented as four fixed-state all-pass stages per voice after Wah and before clean-sub summing. The four stages use one coefficient shared per block-control interval; LFO 2 drives a logarithmic 150–4500 Hz sweep. Dedicated Depth/Feedback/Mix controls are smoothed over 8 ms; feedback is capped at 0.95. Phaser Off bypasses the stage and the sub never enters it. CI #510/#511 validate helper, real-plugin renders, state, allocation and package builds; desktop tests do not establish MPC CPU performance.
- The dedicated sub is currently added before Filter A, so the existing filters affect it. If the desired wah should leave sub untouched, define an explicit split/route rather than assuming it is already isolated.

## Parameter and UI compatibility

- Never rename, reorder or repurpose the existing 45 stable parameter IDs.
- Manual Wah appended `wah_mode` (Off/Manual/Auto/LFO) and `wah_pedal` (0–100%); Auto-Wah then appended `wah_sensitivity` (0–100%, default 45) and `wah_release` (20–500 ms, default 140). The contract is now 69 parameters. Preset defaults keep Wah Off, pedal 50, sensitivity 45 and release 140; Formant Off, vowel A, morph 0 and mix 70; Phaser Off, depth 65, feedback 35 and mix 55; Flanger Off, depth 65, feedback 25 and mix 50; Bitcrush Off, Bits12, Rate24000 and Mix100; Ring Mod Off, Frequency110, Bias0 and Mix50. Never change the original 45 IDs or the twenty-four appended Wah/Formant/Phaser/Flanger/Bitcrush/Ring Mod IDs.
- Any future parameters are appended with new stable IDs and added to the MPCP state, preset manifest, description checks, Teacher catalog validation and render tests.
- Do not claim a parameter exists until it is declared in the plugin and exposed through the validated host contract.
- The current six pages (MIX, OSC, FILTER, ENV, MOTION, PLAY) and vertical Q-Link group contract remain unchanged. Formant controls occupy the third Q-Link column on OSC (Formant / Vowel / Morph / Fmnt Mix); Wah controls remain on the third FILTER column; Phaser controls occupy the fourth FILTER column; Flanger controls occupy the third PLAY column; Bitcrush controls occupy the fourth PLAY column.
- The pinned SDK's ordinary touch UI is function-key pages. Its GUI-Popout.json / GUI-ProgramEdit.json are desktop GUI layouts, not a supported MPC Live II touch overlay. Do not use a desktop popout as proof of a hardware Teacher/Lab or FX overlay.
- Wah uses the spare third Q-Link column on FILTER (Wah Mode / Wah Pedal / Wah Sens / Wah Rel) while preserving the six-page structure and current first two columns. The static SDK preview is a layout check only; real MPC touch/Q-Link interaction remains unverified.

## Real-time and acceptance requirements

- All per-voice state is fixed-size and prepared outside process(); no allocation, locks, I/O, logging or blocking in the audio callback.
- SDK parameter reads are atomic and documented safe from any thread; read a per-block snapshot in process(). Keep mutable filter/follower state audio-thread-owned.
- Smooth all continuous controls and coefficient changes; prevent zipper noise and unstable resonant feedback.
- Bound envelope follower state and all feedback loops; clamp pathological parameter combinations.
- Test silence, DC, clipping, denormals, NaN/Inf, abrupt parameter changes, note stealing, reset, polyphonic overlap and mono fold-down.
- Render isolated effect on/off and parameter sweeps at native sample rates; compare spectral output and confirm the effect is audible at moderate settings. For Formant, verify A/E and adjacent-vowel morph differences, wet/dry operation, and sub-only equality. For Flanger, verify fractional delay interpolation and startup guard, depth/mix, bounded feedback, reset/no stale voice bleed, four-voice stability, callback allocation, state roundtrip and exact sub-only equality. For Bitcrush, verify bit-depth and rate changes, exact mix-zero bypass, intentional aliasing, finite values, four-voice load, callback allocation and exact sub-only equality.
- Measure worst-case ARM32 cost on the MPC Live II target. Native desktop benchmarks are reference data only.
- Stress four voices, both existing filters, FM, Drive, both LFOs and the proposed effect simultaneously at 44.1/48 kHz and multiple block sizes.
- No release or hardware installation without explicit authorisation.

## Initial implementation order

1. Keep Teacher/Lab data work separate from DSP.
2. Integrate Manual Wah as an optional upper-layer-only SVF stage, with a fixed-state per-voice implementation, appended host parameters, a dedicated FILTER Q-Link column, unit tests and isolated on/off/pedal render tests.
3. Add Auto-Wah with a per-voice envelope source, adjustable sensitivity/release, precomputed release coefficients, isolated render tests and clean-sub verification.
4. Add LFO Wah by reusing the existing tempo-synchronised LFO controls, with render and clean-sub checks and no additional parameter IDs.
5. The two-formant Vowel Filter, Phaser and Flanger prototypes are CI-validated on native/ARM32/ARM64 builds and automated renders. Bitcrush is integrated and CI-validated (CI #631, 55/55); Ring Mod is integrated and CI-validated (CI #675, 60/60). Physical MPC qualification remains outstanding; Stutter/Repeat remains staged.

This document is a design constraint and prioritisation record, not a promise that all listed effects will ship.

## Validation — two-formant Vowel Filter prototype (CI #427)

- CI #427 completed successfully across all 42 workflow steps on the 53-parameter branch: native, ARM32 and ARM64 package builds; Formant helper tests; real plugin MIDI/MPCP state round-trip; Teacher catalog (7 lessons / 23 steps / 53 live IDs / 30 presets); exact parameter/UI/preset validation; touch UI preview; and complete package validation.
- Render checks passed for Formant Off/On, A vs E, dry vs wet, morph, clipping/DC and sub-only bypass. Off vs A difference RMS was 0.05068; A vs E was 0.03267; dry vs wet was 0.05068. All rendered examples were audible and unclipped. Formant sub-only Off/On comparison was sample-identical (max delta 0).
- host_sim Formant renders reported approximately 0.40–0.44% of real time on the CI computer. This is a desktop simulator result, not an MPC Live II CPU measurement. ARM32/ARM64 builds establish build compatibility only.
- Latest documentation workflow #429 on the current branch head also passed. No hardware MPC performance or touch workflow has been qualified.


## Phaser prototype — implementation and validation (CI #506–#511)

- Implemented four fixed first-order all-pass stages per voice on the upper layer only, after Formant/Wah and before clean sub summing. The sub oscillator is not processed by Phaser.
- Phaser sweep is logarithmic from 150 to 4500 Hz, driven by existing LFO 2 raw phase/waveform/rate/tempo-sync. Coefficient calculation (including `tan()`) is bounded to the existing 16-sample control cadence; it is not called per sample.
- Feedback is clamped to 0–0.95. Depth, feedback and mix are smoothed; per-voice state is fixed-size and reset on mode changes, note-on/voice reuse and plugin reset. No allocation, locks or I/O in the audio callback.
- Four appended stable IDs: `phaser_mode` (Off/On), `phaser_depth` (0–100, default 65), `phaser_feedback` (0–95, default 35), `phaser_mix` (0–100, default 55). Total contract: 57 parameters. All seven base presets and MPCP state round-trip cover the new values. The fourth FILTER Q-Link column is used; existing six MPC pages and earlier IDs remain unchanged.
- Validation: CI #506/#507/#508/#509/#510/#511 passed, including helper sweep/finite/clamp/feedback tests; real-plugin Off/On and Depth20/100 audible differences; exact sub-only equality; four simultaneous voices at maximum feedback; audio-callback allocation guard; 57-value state round-trip; native/ARM32/ARM64 builds; host_sim clipping/DC/silence and Phaser Off/On/depth/sub renders; UI preview and complete package validation.
- Four-voice native reference benchmark (#511): baseline 2.17 ns/frame; Phaser active 14.36 ns/frame; incremental 12.19 ns/frame; active processing 0.0689% of 48 kHz real time on the CI desktop. This is a microbenchmark of four PhaserVoice instances, not a whole-plugin or ARM32/MPC measurement. ARM builds establish compatibility, not target CPU headroom. Do not claim MPC Live II performance until measured on hardware.
- Phaser prototype is validated for automated builds and renders. Physical MPC sound, CPU, latency and Q-Link feel remain unverified. Flanger has now been implemented and budgeted independently; its own benchmark and validation are recorded below. Neither effect's desktop benchmark predicts MPC CPU cost.




## Flanger prototype — validated by CI #562

- Flanger uses one fixed 4096-sample ring buffer per voice, with fractional linear interpolation and a 7.75 ms maximum delay sweep. Reset invalidates the history without clearing the full buffer; the warm-up guard prevents stale samples from being read after note-on or voice reuse.
- It reuses LFO 2 at audio sample rate for modulation. Delay moves around 4.25 ms with ±3.5 ms excursion at full depth (0.75–7.75 ms); feedback is bounded to 0.85. It is serial after Phaser and before the clean sub is summed.
- Four new stable parameters append after Phaser: `flanger_mode` (Off/On), `flanger_depth` (0–100, default 65), `flanger_feedback` (0–85, default 25), and `flanger_mix` (0–100, default 50). Total contract: 61 parameters. The third PLAY Q-Link column is used; existing six MPC pages and earlier assignments remain unchanged.
- CI #562 completed successfully (53/53 steps): helper interpolation/finite/feedback tests, four-voice native benchmark, real-plugin Off/On and Depth20/100 renders, exact sub-only equality, four-voice maximum-feedback render, combined Phaser+Flanger audio-callback allocation guard, 61-parameter MPCP round-trip, native/ARM32/ARM64 builds, Teacher/preset/UI validators, touch UI preview and package validation all passed.
- Four-voice native reference benchmark: baseline 2.90 ns/frame, Flanger active 12.96 ns/frame, incremental 10.06 ns/frame, 0.0622% of 48 kHz real time on the CI desktop. This is a DSP microbenchmark, not a full-plugin or ARM32/MPC measurement. ARM builds establish compatibility only. No hardware installation or release.


## Bitcrush / sample-rate reduction prototype — validated by CI #631

- Added `dsp/Bitcrush.h`: per-voice sample-and-hold phase accumulator plus signed PCM quantizer. It uses no buffer, allocation, locks or I/O; state is only a phase and held sample per voice. Quantization clamps the signal to the signed normalized range, with 4–16 bit depth. Sample-and-hold rate clamps to the host sample rate.
- Appended four IDs after Flanger: `bitcrush_mode` Off/On (default Off), `bitcrush_bits` 4–16 (default 12), `bitcrush_rate` 500–48000 Hz (default 24000), `bitcrush_mix` 0–100% (default 100). Total contract: 65 parameters. Controls occupy the fourth PLAY Q-Link column.
- Signal path is Phaser → Flanger → Bitcrush → clean sub summing. The sub is outside Bitcrush. Bitcrush is intentionally aliasing and quantizing; it is a creative effect, not transparent sample-rate conversion. No anti-alias filtering is promised.
- Teacher snapshot/adapter capacity increased from 64 to 80 so 65 live parameters fit with headroom. All 30 factory preset entries include safe Bitcrush Off defaults. Host render differences: Off/On RMS 0.02012, 4-bit/16-bit 0.00367, 4 kHz/1 kHz 0.03698; all renders were audible and unclipped, with exact sub-only equality.
- Four-voice native worst-case reference benchmark: baseline 3.28 ns/frame, Bitcrush active 14.84 ns/frame, incremental 11.56 ns/frame, 0.0713% of 48 kHz real time on the CI desktop. This is a DSP microbenchmark, not a full-plugin or ARM32/MPC CPU measurement. No physical MPC qualification has been performed.
- CI #618 and #631 completed successfully (55/55 steps each). #631 adds explicit 4/8/12/16-bit quantization steps and signed rails plus half-rate sample-hold cadence. Real-plugin Off/On, Bits4/16, Rate1000/48000, exact sub-only equality, four-voice bounds, combined Phaser+Flanger+Bitcrush audio-callback allocation guard, 65-parameter MPCP round-trip, Teacher/preset/UI validators, native/ARM32/ARM64 builds, host_sim analysis, touch UI preview and complete package validation passed.
