# DSP implementation roadmap

## Current milestone update — 2027-01-01 (Bitcrush prototype integrated; validation underway)

- Teacher control core is complete and validated: CI #473 passed 47/47 steps, including real-plugin exercise of all 7 lessons / 23 steps / 23 targets, the SDK parameter adapter, complete 53-parameter snapshot restore at that milestone and MIDI/ADSR regression checks. Documentation workflows #474 and #475 also passed 47/47 each. The current live 65-parameter fixtures are being revalidated after Flanger and Bitcrush additions. The callable control API is not an interactive MPC Teacher screen; Lab remains design-only.
- Phaser is the next expressive effect after Teacher. Added `dsp/Phaser.h`: four fixed first-order all-pass stages per voice, bounded feedback capped at 0.95, logarithmic 150 Hz–4.5 kHz sweep, finite-value guards and exact wet/dry zero bypass. Coefficient calculation is intended for the existing 1/16-sample control cadence, not per-sample trigonometry.
- Integrated Phaser after Formant and Wah on the upper layer and before clean sub summing. It reuses LFO 2 raw waveform/rate/tempo-sync phase; dedicated Depth, Feedback and Mix smoothers control sweep width, feedback and wet blend. The sub is added after Phaser and must remain sample-identical with Phaser Off/On when A/B are muted.
- Appended four IDs after the existing 53, total 57: `phaser_mode`, `phaser_depth`, `phaser_feedback`, `phaser_mix`. Defaults are Off / 65 / 35 / 55; mode is off by default. Added the fourth FILTER Q-Link column (Phaser, Phs Depth, Phs Fdbk, Phs Mix) without changing the existing three columns or six pages. Updated all seven complete base factory presets.
- Added helper tests for sweep bounds, coefficient finiteness, audible movement, exact wet/dry bypass, per-voice isolation and maximum-feedback stability. Real-plugin tests cover Off/On difference, Depth20/100 response, exact clean-sub bypass, four simultaneous voices at maximum feedback, zero audio-thread allocations and MPCP save/load of all 57 values. CI #509 (run ID `53163836210`, commit `788f483dc4dd6287a1672f6ab6959d6caccfec1d`) passed all 49/49 steps, including native/ARM32/ARM64 builds, UI preview, package validation and dedicated host_sim Phaser renders.
- Current live contract is 65 parameters: original 45 + four Wah + four Formant + four Phaser + four Flanger + four Bitcrush. Teacher catalog generator, validators, fixtures and integration tests are being reconciled to 65. host_sim reports Phaser Off at 0.39% and Phaser On/Depth100/Feedback95/Mix75 at 0.42% of real time on the CI computer; this is only a desktop comparison, not an MPC Live II CPU estimate. The On render peak was -7.2 dBFS with RMS -22.1 dBFS and DC -0.00174; Off/On difference RMS 0.09255; Depth100/20 difference RMS 0.07866. Clean-sub renders were sample-identical. A separate native four-voice DSP microbenchmark measured 2.17 ns/frame baseline vs 14.36 ns/frame with Phaser (12.19 ns/frame incremental; 0.0689% of 48 kHz real time) on the CI computer; this excludes host/plugin overhead and is not an ARM32 or MPC measurement. Flanger CI #562 (run `53166305638`, commit `e850cda5cd202cc7711f9e9d807ca1398a68c665`) passed 53/53 steps, including native/ARM32/ARM64 builds, helper/benchmark, Teacher 61-parameter checks, real-plugin Flanger render/sub/Depth/feedback/allocation/state tests, host_sim renders, UI preview and package validation. Flanger host_sim Off 0.31%, On/Depth100/Feedback85/Mix75 0.33%, shallow Depth20 0.33%; On peak -6.7 dBFS, RMS -22.4 dBFS, DC -0.00060; Off/On difference RMS0.08231; Depth100/20 difference RMS0.08426; clean-sub sample-identical. Native four-voice Flanger benchmark: 2.90 ns/frame baseline vs 12.96 ns/frame with Flanger (10.06 ns/frame incremental; 0.0622% of 48 kHz real time). All CPU figures are CI desktop only, not MPC.
- Phaser is CI-validated as a prototype, not physically qualified on MPC Live II.
- Bitcrush is now integrated after Flanger and before clean-sub summing as a prototype (design: `docs/BITCRUSH-DESIGN.md`): per-voice sample-and-hold plus signed PCM quantization, bit depth 4–16, rate 500–48000 Hz, wet/dry, Off by default. Four IDs append after Flanger, bringing the current contract to 65; controls use PLAY Q-Link column 4. Helper, real-plugin render, sub bypass, four-voice allocation and native benchmark steps are present; full CI has not yet passed for the 65-parameter state. No anti-aliasing is applied by design; this is a deliberate lo-fi effect, not a clean sample-rate converter.
 Flanger is CI-validated as a prototype after Phaser and before clean-sub summing, but not physically qualified on MPC Live II: four fixed 4096-sample per-voice buffers (64 KiB total), 0.75–7.75 ms delay, linear interpolation, positive feedback capped at 0.85, O(1) voice reset via valid-sample count, LFO2 modulation and exact sub bypass. Four Flanger IDs brought the contract to 61; controls occupy PLAY Q-Link column 3. CI #562 passed all 53 steps, including helper, render, state, allocation, benchmark, native/ARM32/ARM64, host_sim, UI and package gates. Native benchmark is desktop-only, not MPC CPU qualification. No merge to main, release, or physical MPC installation/test.

## Current milestone update — 2026-12-31 (Formant validation complete; Phaser next)

- Formant prototype is validated by CI #427 (run ID `52880599547`, commit `77dd060054d062ed64c4216fe7878fa181e16373`): all 42 steps passed, including native/ARM32/ARM64 package builds, Formant helper tests, real plugin MIDI/MPCP state round-trip with 53 parameters, Teacher catalog, exact parameter/UI/preset checks, touch UI preview and complete package validation.
- Formant renders passed: Off vs A difference RMS 0.05068; A vs E 0.03267; dry vs wet 0.05068. All outputs were audible and unclipped. Sub-only Off/On comparison was sample-identical (max delta 0). host_sim reported roughly 0.40–0.44% real time on the CI computer; this is not an MPC Live II CPU figure.
- Documentation-only workflow #429 on current branch head `9be30ed79c5d4cfc5909cecaac16b9b25aee85d5` also passed. No physical MPC performance or touch workflow validation.
- Phaser and Flanger prototypes are now implemented and CI-validated on the upper layer only, both reusing LFO 2 and preserving exact clean-sub bypass. Phaser: CI #511, 50/50; Flanger: CI #562, 53/53. Physical MPC Live II CPU/audio qualification remains outstanding.

## Previous milestone update — 2026-12-31 (two-formant Vowel Filter prototype)

- Added `dsp/Formant.h` with approximate two-formant targets for A/E/I/O/U and logarithmic cyclic morph to the next vowel. This is a simplified synthetic formant colour, not a physical vocal model or a true talkbox.
- Integrated two parallel fixed-state SDK SVFs per voice on the upper layer after Harmonic Lab and before Wah/sub summing. Formant Off/On, Vowel, Morph (0–100 cyclic to next vowel) and Fmnt Mix (0–100 wet/dry) occupy the spare third OSC Q-Link column. Morph/mix smoothers are 10/5 ms; coefficients update at the existing 16-sample cadence. The sub bypasses Formant and all Wah modes.
- Appended four IDs after the existing 49, total 53: `formant_mode`, `formant_vowel`, `formant_morph`, `formant_mix`. Updated all seven complete base presets with Off/A/0/70 defaults; derived presets inherit. Updated exact parameter/UI checker, Teacher validator and MPCP state round-trip fixture to 53 IDs/values.
- Added unit tests for A/E/I/O/U targets, logarithmic midpoint, cyclic boundary equivalence, clamping and NaN. CI render step checks Off vs A, A vs E, dry vs wet, and sub-only Off/On equality.
- At the time of this earlier note, CI #427 was still running. Its final result is recorded in the validation section above: all 42 steps passed.
- Next: inspect build/render output and desktop CPU; fix any concrete failures. Do not claim MPC performance from desktop measurements. No merge to main, release, or MPC installation/test.

## Current milestone update — 2026-12-31 (LFO Wah prototype)

- Extended `wah_mode` to Off / Manual / Auto / LFO. LFO mode reuses the existing LFO 1 output, so its waveform, rate, depth, tempo sync, division and transport handling control the Wah sweep without adding parameter IDs or another DSP oscillator. LFO depth scales a bipolar sweep around the 50% pedal centre. Set LFO Target Off for Wah-only movement; another target can be driven simultaneously by the same LFO.
- Added CI render checks for Wah Off vs LFO Wah, shallow vs full depth, and sub-only Off/LFO comparison. The sub continues to bypass every Wah mode.
- CI #411 (run ID `52879805546`, commit `22dce9f828b88cd9f3a00d7bd8ce2471afcbb88b`) completed successfully across all 41 steps. Native/ARM32/ARM64 builds passed; all prior Wah tests, the new LFO Wah renders, UI preview and package validation passed. LFO Wah Off-vs-On and shallow-vs-full-depth comparisons were audible; the sub-only Off/LFO comparison passed unchanged. The source-comment-only #412 and docs #413 workflows are still in progress at last poll.
- Next: inspect CI #409 and latest run; fix any concrete render/UI/build failure. Then plan Formant/Vowel Filter, with no talkbox claims. No merge to main, release, or MPC installation/test.

## Current milestone update — 2026-12-31 (Auto-Wah integration prototype)

- Extended `wah_mode` choices to Off / Manual / Auto and appended `wah_sensitivity` (0–100%, default 45) and `wah_release` (20–500 ms, default 140) after the 47 existing IDs. Contract now has 49 parameters; all original IDs and the Manual Wah IDs remain stable.
- Added a per-voice `WahEnvelopeFollower` with 5 ms attack and a 33-step release coefficient table precomputed in `prepare()`. Release changes select a table entry in the audio callback without exp/log calculations or allocation. Sensitivity maps to a bounded 0.5–4.0 detector gain.
- Auto-Wah follows each voice's Harmonic Lab upper layer multiplied by that voice's amp envelope and velocity. This means independent notes have independent envelopes, and the detector responds naturally to note release. The dedicated sub bypasses both the new Manual and Auto Wah stages and is not included in the Auto detector.
- Updated FILTER third Q-Link column: Wah Mode, Wah Pedal, Wah Sens, Wah Rel. Updated all seven complete base factory presets with Wah Off / pedal 50 / sensitivity 45 / release 140 defaults. Derived presets inherit these values.
- Updated exact parameter/UI checker to expect 49 IDs and Off/Manual/Auto choices; Teacher validator now expects 49 IDs. Updated MPCP state round-trip fixture to cover all 49 parameters. Unit tests cover sensitivity range and fast/slow release selection. CI now renders Auto-Wah off/soft/sensitive and fast/slow release, and verifies sub-only output is unchanged.
- CI #405 (run ID `52879278576`, commit `b0406cadea7fc763ce798f2faefa78c2bf94dfea`) completed successfully across all 39 workflow steps. Native, ARM32 and ARM64 builds passed; MIDI/state round-trip, 49 parameter/UI mapping, Teacher catalog, package validation and touch UI preview passed. Manual Wah and Auto-Wah renders were audible/unclipped. Auto-Wah sensitivity change produced difference RMS 0.03290, fast/slow release produced difference RMS 0.01107, and Off-vs-Auto produced difference RMS 0.03856. Auto-Wah sub-only Off/Auto render was sample-identical (max delta 0). Desktop host_sim reported roughly 0.23–0.25% of real time for Auto-Wah test renders; this is not an MPC Live II measurement. Later documentation commits #406/#407 are still in progress at last poll; source/code validation is green on #405.
- Next: inspect build, Teacher/preset/UI validators, Auto-Wah render differences and sub test; fix concrete failures. No merge to main, release, or MPC installation/test. ARM32 build is compile validation, not a physical MPC CPU benchmark.

## Current milestone update — 2026-12-31 (Manual Wah integration prototype)

- Integrated the first Manual Wah stage into `plugins/Dubstep Suite/src/DubstepSuite.cpp`: each voice now owns a fixed-state SDK SVF used as an optional band-pass stage on the Harmonic Lab upper layer. The dedicated sub is added after this new stage and therefore bypasses the wah itself; it retains the existing Filter A/B routing.
- Appended two stable host parameters after the existing 45: `wah_mode` (Off/Manual, default Off) and `wah_pedal` (0–100%, default 50). The pedal maps logarithmically to 350–2200 Hz, cutoff changes are smoothed over 5 ms, and SVF coefficients are updated on the existing 16-sample control cadence with bounded resonance. No existing parameter IDs or defaults were repurposed.
- Added Wah Mode / Wah Pedal to the spare third Q-Link column on FILTER, preserving the six pages and the existing first two FILTER columns. Updated the seven complete base factory presets with Off/50 defaults; the remaining derived presets inherit their base values. Updated the exact parameter/UI checker and Teacher catalog validator to expect 47 IDs.
- Added CI render coverage for Wah Off vs Manual at both pedal extremes, plus a sub-only off/on comparison that must remain sample-identical (within one 16-bit quantisation step). The new render gate has not completed yet.
- CI #391 (52877830736), commit `1576d7c3263aa0b80dd0e6d403acfaed6f5221e7`, completed successfully with every workflow step green. Native/ARM32/ARM64 builds, Teacher/preset/UI validators, all renders and package validation passed. Manual Wah Off/Manual low/high renders were audible and unclipped; off-vs-low and low-vs-high differences passed. The sub-only comparison was sample-identical (max delta 0). host_sim reported 0.21–0.23% CPU on the CI computer; this is only a desktop reference, not an MPC Live II performance measurement. Later documentation-only commits triggered CI #392/#393; check the newest run before claiming the current branch's latest workflow is green.
- Next: inspect the native/ARM builds, Teacher/preset/UI validators and new wah renders. Fix any concrete failure before adding Auto-Wah. Then benchmark combined four-voice load; ARM32 CI compilation is not a physical MPC CPU measurement.
- No merge to main, release, or MPC installation/test.

## Current milestone update — 2026-12-31 (wah integration architecture and CI #381)

- Rechecked the latest branch head: `95dd571ef3bf8b6c825a8b97c9e446a888bb8c5a`. CI #380 (wah helper test correction) and #381 (latest documentation commit) both completed successfully; #381 passed all 37 workflow steps, including native/ARM32/ARM64 package builds, host simulator, Teacher catalog validation, render checks, six-page UI preview and package validation. The dedicated wah helper test passed.
- Source audit confirmed that the dedicated sub is added before Filter A and optional Filter B. It is not affected by Harmonic Lab, but it does pass through both existing filters. Reusing Filter A as wah would override the user's existing filter settings and sweep the sub too.
- Preferred Manual Wah architecture: one additional fixed-state SVF per voice, active only when enabled, processing the Harmonic Lab upper layer before the sub is added. The sub stays outside the new wah stage and continues through the existing Filter A/B route. This preserves current routing when Wah is Off and avoids changing existing filter controls. Additional per-voice CPU cost is not yet qualified on ARM32.
- Proposed host contract: append `wah_mode` (Off/Manual, default Off) and `wah_pedal` (0–100%, default 50) after the existing 45 IDs; use the spare third Q-Link column on the FILTER page. Keep all six pages and current first two FILTER columns. Pedal maps logarithmically to 350–2200 Hz; wah resonance is bounded around 0.85. This is architecture/design only; no plugin parameter or signal-path integration has been committed yet.
- Next: implement the new stage and appended parameters; update the MPC UI and exact parameter/Teacher/preset validators; add isolated wah-off/on and pedal-sweep render checks; then verify ARM32 build and four-voice combined load. Do not claim physical MPC CPU performance without hardware measurement.
- No merge to main, release, or MPC installation/test.

This roadmap turns the approved Dubstep Suite design into small, testable milestones. It deliberately separates a successful SDK build from proof of sound quality or device performance.

## Current milestone update — 2026-12-31 (six-page UI, MPC-native presets and Linux validation)

- The six-page UI is on the checker-approved vertical Q-Link column contract. CI run #354 passed all 32 steps; the latest full run #362 (commit bd36415cf1d62a262bd3f306e54d444dbe45607e) also passed all 32 steps, including DSP/MIDI tests, native/ARM32/ARM64 builds, host simulator, renders, eight macro comparisons, six-page SDK UI preview with zero layout warnings and complete SDK package validation.
- Factory sounds have migrated from seven flat VST built-in programs to the SDK's MPC-native .xpl preset system. The first seven manifest entries preserve the exact parameter arrays of Init, Deep Sub, Classic Saw, Brostep Bite, Riddim Core, Melodic Lead and Soft Pad, converted to stable parameter IDs and choice labels. 23 additional original variations bring the manifest to 30 sounds across Bass, Classic, Growls, Riddim, Leads, Pads and FX folders under the Factory group.
- The C++ constructor no longer registers built-in programs. The manifest is plugins/Dubstep Suite/presets/presets.json; CI asserts 30 uniquely named, numbered presets and an empty SDK built-in-program list, runs presets.py check, builds all .xpl files and validates the complete package. All checks passed in run #362.
- The SDK intentionally exposes one inert VST2 Default slot when no addProgram() calls exist. The SDK's authoritative description array programs remains empty. The custom checker was corrected to test that array instead of incorrectly requiring vst.numPrograms == 0. Fix commit: bd36415cf1d62a262bd3f306e54d444dbe45607e.
- Linux/Arch validation is deliberately split: SDK host_sim is a headless audio/MIDI/state harness, not an interactive MPC emulator; the SDK UI preview produces screenshots of the six MPC pages. The official MPC desktop application is not available for Linux. Interactive touch/Q-Link acceptance remains for a supported MPC Desktop host (Windows/macOS) or the MPC Live II hardware.
- The latest preview artifact (run #362, artifact 18290142647) contains MIX, OSC, FILTER, ENV, MOTION and PLAY screenshots plus the desktop fallback. Visual review confirms the same layout pattern as before: MIX/ENV are sparse, MOTION is dense, and PLAY shows eight macro knobs in two columns. No layout warnings were emitted. Do not make speculative layout changes without interactive validation.
- No merge to main, public release or physical MPC installation/test is authorised.


## Current milestone update — 2026-12-31 (Teacher catalog CI and expressive FX direction)

- Teacher lesson catalog now contains 7 lessons / 23 steps and is checked against the live 45 parameter IDs and 30 factory presets. CI run #370 (commit b60bee343db2ceac63f4db7934ed4735b675fc8a) completed successfully; all 32 validation steps passed, including DSP/MIDI, native/ARM32/ARM64 builds, host_sim, catalog validation, audio renders, six-page UI preview and complete package validation.
- Pinned SDK 1.2 UI documentation was inspected. The regular MPC touch UI is function-key pages; GUI-Popout.json and GUI-ProgramEdit.json are desktop GUI layouts, not an MPC Live II touch overlay. Do not claim they solve on-device Teacher/Lab navigation.
- Added docs/EXPRESSIVE-FX-SPEC.md. It records the user's explicit wah-wah request as a first-class feature direction and proposes Manual Wah, Auto-Wah, LFO Wah, vowel/formant filtering, phaser, flanger, stutter, bitcrush and additional distortion colours in staged tiers. This is a design document only; none of those new effects or parameters are implemented.
- Current signal path was verified in source: oscillator A/B + FM -> Harmonic Lab (upper layer) -> clean sub added -> Filter A -> optional Filter B -> amp/voice mix -> master safety -> stereo Space side processor. A first Manual Wah prototype may reuse an existing filter stage; Auto-Wah needs a defined envelope source and smoothing. The sub currently passes through Filter A/B, so preserving a clean sub during wah requires an explicit routing decision.
- Preserve the 45 stable parameter IDs, six MPC pages and vertical Q-Link grouping until a tested UI/DSP change is deliberately approved. No merge to main, release, or MPC hardware installation/test.

## Current milestone update — 2026-12-31 (first wah DSP building blocks)

- Added `dsp/Wah.h` with logarithmic pedal-frequency mapping (350–2200 Hz default), bounded resonance mapping and a fixed-state attack/release envelope follower. These are isolated DSP helpers only; the plugin signal path, UI, parameter list and presets are unchanged.
- Added `tests/wah_test.cpp` for range clamping, logarithmic midpoint, resonance bounds, NaN handling, envelope attack/release and reset. Added a dedicated CI step in `.github/workflows/mpc-plugin-validation.yml`.
- The helper is deliberately not yet wired to Filter A/B. Integration needs a user-facing parameter and a deliberate choice of filter mode/routing; no stable IDs were repurposed. Auto-Wah envelope source (per-voice vs shared) also remains an explicit design decision.
- CI runs #374–#377 were triggered by the incremental commits; #377 is the first run containing the complete workflow step. Poll #377 before calling the helper validated.
- No merge, release, or MPC installation/test.

## Current baseline — evolving MPC instrument prototype

**Verified core (latest completed full CI run 325, merged from `foundation/ui-ergonomics` into `foundation/project-specification`):** dual wavetable oscillators, dedicated sub, dual filters, two independently tempo/PPQ-synchronised LFOs, phase-modulation/FM path, per-voice ADAA Harmonic Lab with four selectable curves, seven factory programs and 37 parameter IDs. CI builds native, ARM32 and ARM64 packages; runs direct-plugin MIDI, DSP, simulator and audio-render checks; previews the seven-page MPC UI; and validates the complete package. Runs 286, 291, 308, 313, 318 and 321 add legal-parameter stress coverage, a scoped C++ and C heap-allocation guard, SDK adapter MIDI offset tests, full seven-page UI validation, malformed process-context guards, and real SDK MPCP state round-trip coverage. Earlier milestones remain recorded below for history; the current baseline is the implementation described here.

The current plugin contains:
- Four MIDI voices; two independent band-limited wavetable oscillators plus a sine/triangle sub per voice.
- Four waveform families and ten mip levels per table; shared bank built in `prepare()`.
- Per-voice ADSR and two independently configurable SDK SVF stages (filter B bypass).
- Two independent wavetable LFOs with four shapes and independent free-rate or host-tempo/PPQ sync; LFO1 targets Filter A/Filter B/A Morph/B Morph, while LFO2 targets Pitch/Filter B/B Morph.
- Smoothed source levels, master gain, table morph and polyphony gain; constant-power voice-count compensation with a 10 ms transition and a soft safety stage.
- Sample-offset MIDI note events, channel-local sustain, channel-scoped All Sound Off/All Notes Off, Reset All Controllers (sustain release and pitch-bend centring), and per-channel pitch bend.
- Seven factory programs and 37 working parameters across seven MPC pages: MIX, OSC, FILTER, ENV, MOTION, LFO 2 and TONE. TONE groups FM Amount/Ratio in one Q-Link column and Drive/Drive Char in the next.
- CI checks for wavetable/LFO/phase-mod DSP, four-character ADAA and alias reduction, parameter/program/UI mapping, MPE disabled, audio WAV sanity, isolated A/B/sub, filter B, both LFO destinations, FM on/off comparison, host simulator, native state round-trip and package validation. The latest completed run 325 passed every step, including native, ARM32 and ARM64 builds, the host simulator, audio renders, seven-page SDK UI preview with zero layout warnings and package validation. Since run 217, channel-aware voice-selection helpers and regression coverage for repeated-note pairing after voice-slot reuse, per-channel deferred releases and per-channel All Notes Off selection have also passed. The extracted channel-aware MIDI lifecycle used by the plugin covers CC64 isolation and pedal release, CC123 with and without sustain, channel-scoped CC120, overlapping same-pitch sustain ordering and reset. The plugin also integrates CC121 to release that channel's sustain-held notes and centre its pitch bend. Run 263 passed dedicated CC121 isolation tests, verifying that Reset All Controllers releases sustain-held notes on its own channel without disturbing another channel's pedal state. Run 274 added a plugin-level integration test that instantiates the actual `DubstepSuite` class and exercises the real `process()` MIDI dispatch and audio path. Run 278 extended it with measured pitch-bend range and channel isolation, overlapping same-pitch note pairing under sustain, and CC123-under-sustain. Run 285 added direct-plugin checks for variable block sizes (64, 128, 256 and 511 frames), an event exactly at block end, and stable same-sample event ordering in both Note On/CC120 orders. Run 308 then exercised the pinned SDK VST adapter itself: negative `deltaFrames` is clamped to sample 0, and an offset at the block length is clamped to the final valid sample. The actual plugin was run through `internalAddMidi()` and `internalProcess()` for both cases. Run 316 added malformed `ProcessContext` guards and direct plugin tests for negative frame/event counts, missing output array, null primary output, optional null secondary output, null MIDI pointer and zero-frame MIDI-only dispatch. Run 318 added linker-wrapped callback allocation counters for direct `malloc`, `calloc`, `realloc` and ordinary C++ `new`/`new[]`; these observe only tested callback paths and do not prove complete real-time safety or lock-free behaviour. Run 321 adds an actual SDK `MPCP` state save/restore test covering all 37 parameters by stable ID after changing to a factory program. Run 325 validates the plugin-level negative and beyond-block MIDI offset regressions: negative offsets start at sample 0, and offsets beyond the current block are deferred to the next callback. Other SDK host/transport behaviours and broader controller edge cases remain open.

Earlier verified baseline: GitHub Actions run 88, commit `a9f3e4de42ea5849ada73e6ff01a27ae328cbace`. The FM integration, high-note spectral regression and 27-parameter contract passed run 117, commit `a2f98dd6812545ff625f6d5d1f8b09a22e362d70`. Host-tempo/PPQ LFO sync and the expanded 29-parameter contract passed run 137, commit `ea9f01e21779959535ba55506f0a0e7a7a22fea7`. Do not treat queued or in-progress Actions runs as fully passing.

This remains a prototype, not the finished Bass Engine MVP. It has not been installed or tested on a physical MPC Live II. The Harmonic Lab benchmark is an x86 native reference only; it is not an ARM32 performance measurement. Run 313's seven-page SDK preview and package validation are static/CI checks, not physical touch or Q-Link acceptance.

## Stage 0 — harden the host shell

Before adding more synthesis features:
1. Compare lifecycle, event handling, output clearing, state/preset handling and voice stealing against the pinned SDK SimpleSynth example.
2. Continue expanding plugin-specific MIDI lifecycle tests. The plugin delegates channel-aware note-on/off, sustain and CC120/CC121/CC123 semantics to `dsp/MidiVoiceLifecycle.h`; dedicated tests exercise that exact helper with the SDK allocator. A plugin-level integration test now also instantiates the actual plugin and verifies sample-offset event dispatch, channel-scoped CC120, CC121 sustain release through the ADSR callback, velocity-zero Note On, CC123 ADSR release, pitch-bend range and channel isolation, repeated same-pitch note pairing under sustain, and CC123 while sustain is active. These expanded direct-path tests passed run 278. Run 285 now covers block-end offsets, multiple events at one sample and variable block sizes at the plugin process() level. Remaining work: broader controller edge cases, SDK host/transport behaviour on hardware, and physical MIDI/Q-Link acceptance. Adapter-level negative/out-of-range MIDI offsets and legal parameter-extreme stress at multiple sample rates are covered by CI.
3. Exercise event offsets at 0, block end, multiple events on one sample, and variable block sizes. Plugin-level boundaries and adapter negative/out-of-range offsets are now regression-tested; additional real-host event scheduling still requires device validation.
4. Test sample rates and frame counts supported by the actual pinned SDK contract; do not assume the desktop simulator's one test configuration covers hardware.
5. Check every output sample for finite values and bounded peaks under extreme legal parameter values.
6. Keep audio-thread work bounded: no allocations, locks, logging, file I/O or table construction in process(). CI run 318 observes zero direct `malloc`/`calloc`/`realloc` and ordinary C++ `new`/`new[]` calls in the tested real callback. This is not exhaustive (e.g. aligned/platform-specific allocators, locks and blocking calls are outside the probe), so the complete real-time audit remains open.
7. Make plugin-specific DSP tests part of CI, rather than relying only on the generic host simulator.

Exit criteria: deterministic tests for MIDI/voice lifecycle and state, no sanitizer findings on native builds, simulator green, package validator green.

## Stage 1 — oscillator and sub foundation

**Progress:** the first fixed-memory wavetable bank/oscillator in `dsp/WavetableOsc.h` is now connected to the prototype's active audio path. The current plugin uses four MIDI voices, a shared table bank built in `prepare()`, two independent wavetable oscillators plus a dedicated sine/triangle sub oscillator per voice, four waveform families, ten band-limited mip levels, 5 ms table-position smoothing, an ADSR, two SDK SVF stages with independent modes/cutoff/resonance (filter B bypass), smoothed source levels and a polyphony-normalised output safety stage. The CI host renders now exercise A, B and sub independently and verify the resulting WAV files are audible, unclipped and DC-safe. CI runs the standalone DSP test before building native/ARM32/ARM64 packages and running the host simulator. The first oscillator integration passed run 31. The saw-polarity correction passed runs 33–34, the lookup-cost optimisation passed run 35, and the expanded DC/phase-continuity gates passed run 39. The dual-oscillator/sub build, isolated A/B/sub audio renders and package validation passed run 51 (commit `3327b1a8beb3d05519c50810fbdd43a184b3c6f2`). Four-note polyphony and SDK description/parameter contract checks are now included in the newest workflow revision.

Remaining work: broaden spectral and transition tests, measure table-build cost and memory on physical ARM32, qualify source-level headroom and polyphony compensation by multivoice renders, review modulation limits, qualify FM with frequency/ratio/index sweeps, and expand measured alias-energy limits. The current FM route is an initial implementation, not an alias-free or production-qualified engine.

Implement the first custom Dubstep Suite DSP module outside the SDK adapter:
- Fixed-size, read-only wavetable bank with multiple band-limited mip levels per waveform/table.
- Phase accumulator with stable interpolation and phase reset/sync.
- Frequency limits and mip selection that prevent table aliasing as pitch rises.
- Oscillator A and B with independent table, position, octave, level and phase.
- Dedicated sine/triangle sub path, selectable octave and level.
- Parameter smoothing for pitch, table position and oscillator mix.
- Sub path is mono and phase-coherent; stereo processing must not widen the fundamental.

Do not expose a wavetable-position control until it actually scans a bank and passes interpolation/aliasing tests. Do not use a naive single-cycle saw table for the final instrument.

Exit criteria: pitch accuracy, DC, phase continuity, table interpolation, high-note aliasing and sub fundamental tests; reference renders retained for regression.

## Stage 2 — FM and modulation

**Progress:** two independent wavetable LFOs are implemented with sine/triangle/saw/square shapes, 0.05–20 Hz free rate or host-tempo/PPQ sync and nine rhythmic divisions. LFO1 targets Off/Filter A/Filter B/A Morph/B Morph; LFO2 targets Off/Pitch/Filter B/B Morph. Tempo-synced LFOs hold phase when the host transport is valid and stopped; free-running LFOs continue. A first phase-modulation path is integrated: a dedicated sine modulator, 0.25–8.0x ratio, smoothed amount, capped index and modulation-aware mip selection. CI includes helper tests and an FM-off/FM-on host-render comparison. Host-independent regressions now cover transport validity, stopped-phase hold, restart realignment, backward seeks, loop-wrap PPQ realignment and tempo changes without phase discontinuity. CI now also renders a stopped host-simulator transport with tempo sync enabled at two different BPM values and verifies the audio is identical, demonstrating that the LFO holds its phase rather than following a changed tempo while stopped; actual MPC host PPQ/block-boundary behaviour still needs device validation. Full spectral qualification and CPU profiling remain open.

- Add a defined FM topology (operator roles, ratio convention, feedback limits and modulation index).
- Prefer phase modulation or a carefully band-limited frequency-modulation implementation with documented behaviour.
- Add oversampling/mip strategy where required; prove it with spectral tests instead of assuming it is alias-free.
- Keep both LFOs deterministic across host transport start/stop, seeks, loop wrap, tempo changes and variable block sizes.
- Test PPQ alignment across transport start/stop, seeks, loop wrap, tempo changes and variable host block sizes.
- Smooth modulation depth and destinations; reset/retrigger behaviour must be deterministic.
- Bound feedback and all legal parameter combinations.

Exit criteria: stable output across the complete parameter range, repeatable ratios, no runaway feedback, aliasing measurements and worst-case CPU profiling.

## Stage 3 — filters and harmonics

**Progress:** the prototype has two per-voice SDK SVF stages in series, with independent A/B mode, cutoff and resonance controls; filter B can be bypassed. The parameter IDs, factory programs and MPC page mapping are covered by CI.\n\n**Harmonic Lab first pass:** a per-voice ADAA nonlinear stage is integrated on the A/B oscillator layer before the filter chain. The dedicated sub oscillator is added after this stage, so Drive does not process the sub. Four selectable curves are exposed in the HARMONIC page: Smooth (tanh), Tube (asymmetric biased tanh), Round (atan) and Hard (hard clip). Each curve uses its own antiderivative for first-order ADAA; Drive=0 is a bit-transparent bypass. The character selector is block-snapshotted outside the audio sample loop, and character changes reset ADAA history. Tube headroom normalisation and alias-reduction tests for all four characters passed CI run 214; run 217 also passed the full package workflow. This is a first character stage, not a finished multistage/multiband distortion suite. Oversampling and ARM32 CPU/alias measurements remain open qualification work. A native x86 benchmark now records reference cost for all four characters; it must not be interpreted as MPC timing.

- Retain the SDK SVF as the initial reference filter, then benchmark alternatives only where audible quality warrants it.
- Add two filter stages with independent modes and series/parallel routing.
- Add a custom nonlinear stage with oversampling and DC management.
- Keep the sub path clean and mono by default; allow controlled harmonic contribution without destroying its fundamental.
- Add resonance and drive stress tests.

Exit criteria: measured response curves, stability under modulation, aliasing and DC tests, and ARM32 profiling.

## Stage 4 — macros, presets and MPC performance UI

**Progress:** the last fully green pre-macro baseline is run 325. Eight macro parameters have now been appended after the original 37 without reordering them, and all seven factory programs have neutral macro defaults. The plugin render path uses the tested macro mapping helper with per-control smoothing; a fixed-memory stereo Space side processor has been extracted and given its own DSP test. The MPC UI has been consolidated to six pages (MIX, OSC, FILTER, ENV, MOTION, PLAY) to fit the six function-key tabs; MOTION holds both LFOs plus FM/Drive, and PLAY holds the eight macros. The SDK parameter checker and MPCP integration test have been extended to 45 parameters, and the CI workflow now renders each macro against a baseline. CI run #65544776 completed successfully on the integrated macro head, including the corrected Space DSP test, all macro audio comparisons, native/ARM32/ARM64 builds, six-page preview with zero layout warnings and complete package validation. Physical MPC Live II interaction, ARM32 on-device performance and long-session stability remain untested. This does not replace physical touch-target, overlay or navigation testing.

- Complete CI validation for the eight integrated deterministic macro mappings (Weight, Bite, Motion, Growl, Space, Grit, Sub, Shape), including actual audio comparisons and stereo Space regression tests.
- Keep core parameters individually accessible on secondary pages.
- Review the six-page PLAY/OSC/FILTER/ENV/MOTION/MIX structure with the SDK UI generator and verify all controls on the six MPC function keys.
- Ensure every displayed control has a working audible effect and stable parameter ID.
- Create original presets only from features that have passed their tests.

Exit criteria: parameter-handle validation, state/preset round-trip, Q-Link mapping review and hands-on touch workflow review.

## Stage 5 — learning and creative assistant

- Teacher mode: short progressive lessons, explain controls in context, exercises and guided sound-building.
- Laboratory mode: safe randomisation, A/B snapshots, mutation, undo/history and save-as-preset.
- Offline content and deterministic behaviour; no cloud dependency.
- Lessons reference the actual current parameter implementation, not future controls.

Exit criteria: all instructions map to real controls; exercises are reproducible and usable without network access.

## Device acceptance gate

Only after all relevant CI and DSP tests pass:
1. Produce a clearly versioned test package.
2. Ask the user before any installation or change on their MPC Live II.
3. Measure ARM32 CPU and memory on hardware with representative patches, polyphony and automation.
4. Test project reopen, preset recall, transport, MIDI, Q-Links, long sessions, suspend/resume and crash recovery.
5. Do not call a build release-ready until hardware stability and audio quality have been evaluated.

No merge to `main`, public release or MPC installation is authorised by this roadmap.


## Next phase — Teacher / Lab specification (2026-12-31)

- Added `docs/TEACHER-LAB-SPEC.md` in commit `dab0563f425189850214738b0648fd378fcb0e08`. This is a design specification only; no Teacher/Lab runtime feature is implemented yet.
- The spec is grounded in the current 45 stable parameters and the 30 validated MPC-native presets. It defines seven initial Teacher lessons, a deterministic fixed-capacity Lab snapshot/A-B/history/mutation model, data-driven lesson validation, thread-safety boundaries, and unit/integration/render/UI acceptance gates.
- Important SDK boundary: the existing MPCP state round-trip and build-time `.xpl` manifest do not establish that runtime `.xpl` export is supported. MVP therefore keeps snapshots session-local unless the pinned SDK/host provides a verified persistence mechanism; no runtime file writing is promised.
- The six existing pages and Q-Link grouping remain unchanged. Teacher/Lab UI is conditional on a genuinely supported SDK secondary view/overlay; otherwise the first implementation is the tested engine plus accessible documentation. Interactive host acceptance remains mandatory and cannot be replaced by Linux headless `host_sim` or static screenshots.
- Next implementation step: add the lesson schema/catalog and automated validation only, then build the deterministic Teacher session engine. Do not start UI work or add DSP parameters as part of that step.


### Teacher catalog foundation — implementation started

- Added `plugins/Dubstep Suite/learning/lessons.json`: seven data-driven lessons (T01–T07), 23 steps, with starting presets, prerequisites, referenced stable parameter IDs, optional target values and listening instructions.
- Added `tests/validate_teacher_catalog.py`. It extracts the live 45 parameter IDs from the C++ declarations, checks lesson IDs and step IDs, starting preset names, prerequisite references/cycles, and ensures every referenced/target parameter exists (and every target is declared in that step's parameter list).
- Added the validator to CI before the existing parameter/preset contract check. A parallel source-side contract audit found 45 unique parameter IDs, 30 presets, 7 lessons, 23 steps and zero reference/prerequisite issues. This is a local structural audit; CI is still the authoritative execution result.
- Source commits: catalog `8075be43b858ee8775e61c2bdaf2b0eb2923f822`; validator `94fff5b21c4e4ab522d3ab4122cfb09c0a62c8af`; CI integration `6d9179da675881abcf6612476fd68ef3c77a4d83`. CI run #368 (52872206335) was still in progress at last inspection; do not mark the catalog validated until the new step and full workflow pass.

## Follow-up — wah helper test correction

- The first wah test runs failed because the test used 480 samples at 48 kHz (10 ms) while asserting the response expected after 50 ms. The helper's 5 ms attack coefficient was not the cause.
- Corrected the attack test to 2400 samples (50 ms). On CI run #380, the dedicated wah sweep / Auto-Wah envelope step passed. The full 37-step workflow was still running at the last poll; do not mark the overall build green until it completes.
- Fix commit: 6819bebc38798358725c2e572d5c1b6f88ceef8e.



## Validation update — 2026-12-31 (CI #427 complete)

- CI #427 (run ID `52880599547`) completed successfully across the full validation job. Native, ARM32 and ARM64 package builds, host simulator, Teacher catalog/live parameter and preset validation, parameter ID/factory program/MPE policy, all audio renders, MPC touch UI preview (zero layout warnings), preview upload and complete package validation passed.
- Render gates passed for silence/clipping/DC, isolated oscillator A/B/sub, Filter B, LFO filter/morph, phase modulation, FM off/on, all performance macros, Harmonic Lab, Manual Wah and clean sub routing, per-voice Auto-Wah, tempo-synced LFO Wah, and the two-formant vowel filter.
- Formant/Vowel prototype is now validated by helper tests, real plugin MIDI/state integration (53 parameters), and render comparisons. This is a simplified synthetic two-formant colour, not a talkbox or physical vocal model. Automated renders and ARM compilation do not establish physical MPC sound quality, latency or CPU performance.
- Teacher catalog validation passed against 53 live parameters and 30 factory presets (7 lessons / 23 steps). Next implementation: deterministic Teacher session engine per `docs/TEACHER-LAB-SPEC.md`; keep the six MPC pages unchanged and do not assume unsupported secondary UI or runtime .xpl persistence.
- No merge to `main`, release or physical MPC installation/test. Device acceptance remains outstanding.


## Next phase — Teacher session engine prototype (2026-12-31)

- Corrected the Teacher/Lab specification with an addendum for the current 53-parameter contract; the old 45-parameter inventory is historical and must not be used for runtime sizing or validation. The first 45 IDs remain stable; Wah and Formant/Vowel IDs are appended.
- Added `dsp/TeacherSession.h`, a fixed-capacity, UI/control-thread-only session state machine with Listen → Explain → Try → Compare → Check progression, numeric target/tolerance validation, explicit learner listening confirmation, and bounded step-start snapshot copy/reset. It has no SDK/UI integration and is never read by the audio callback.
- Added `tests/teacher_session_test.cpp` and a dedicated standalone CI compile/run step. The test covers invalid setup, ordered progression, subjective confirmation, numeric checks, snapshot copy, step completion and lesson completion. Non-finite current/target/tolerance values are rejected.
- CI #437 (run ID `52881688054`, commit `cb36b48b3fc021d3a2d78018b9a8d54e87ffe916`) was queued after workflow integration; await the new test and full workflow before marking this prototype validated.
- Next: validate CI, then connect the session engine to an immutable validated lesson catalog. Preserve the six MPC pages and Q-Link contract; do not assume secondary UI support or audio-thread access.


## Teacher progress — SDK parameter adapter (2026-12-31)

- CI #445 (`52882576038`) passed all 40 validation steps, including the deterministic Teacher session engine test.
- Inspected the pinned SDK 1.2 implementation. The supported control-thread parameter path is `Plugin::param(i)`, `get(i)`, `set(i, plain)` and `notifyHostParameterChanged(i)`. The SDK separates parameter update from host automation notification; the adapter uses both.
- Added `dsp/TeacherParameterAdapter.h`: fixed-capacity 64-value plain-parameter snapshots; fully validated restore; numeric/integer, choice-label and boolean target conversion; duplicate/range/type rejection; all-or-nothing validation before writes; SDK parameter updates plus host notification. Not called from the audio callback.
- Added `tests/teacher_parameter_adapter_test.cpp` and a dedicated CI compile/run step against the pinned SDK. It tests numeric, integer, choice and bool targets, transactional rejection, snapshot roundtrip and invalid snapshot rejection.
- CI #447 (`52884749553`, adapter test commit) was running when this note was written. Do not call adapter green until full CI completes.
- Next: generate a compile-time immutable catalog from the authored JSON (no runtime filesystem or JSON parsing), resolve IDs against the SDK parameter description, then connect catalog → TeacherSession → adapter. Validate all 7 lessons / 23 steps, including choice/bool targets. UI stays deferred until actual SDK support is proven.


## Phaser prototype validated — 2027-01-01

- Phaser is implemented and validated as a four-stage first-order all-pass effect per voice, upper layer only, with the clean sub bypassing it. It reuses LFO 2, updates coefficients every 16 samples, smooths Depth/Feedback/Mix and clamps feedback to 95%.
- Four Phaser parameter IDs brought the plugin to 57 parameters; the fourth FILTER Q-Link column is used without changing the six-page MPC layout. Flanger appended four stable IDs at its milestone (61 total); Bitcrush has since appended four more, bringing the current contract to 65 parameters. Flanger uses PLAY Q-Link column3 and Bitcrush column4.
- CI #506–#511 completed successfully. Gates include helper tests, real-plugin Off/On and Depth20/100 renders, exact sub-only equality, four-voice maximum-feedback stability, audio callback allocation guard, MPCP 57-parameter roundtrip, host_sim silence/clipping/DC and Phaser render analysis, native/ARM32/ARM64 builds, UI preview and complete package validation.
- Four-voice native reference microbenchmark: 2.17 ns/frame baseline, 14.36 ns/frame Phaser active, 12.19 ns/frame incremental, 0.0689% of 48 kHz real time. This is not a full-plugin benchmark or an MPC/ARM32 CPU measurement. Do not infer target headroom from it.
- Next expressive effect candidate: Flanger. Before implementation, keep its delay buffer fixed-size and preallocated per voice, define a conservative maximum delay/depth/rate/feedback range, interpolate delay taps without allocation, bound feedback, keep the clean sub outside the effect, and update modulation/read positions at bounded control rate. Add unit tests for delay bounds, interpolation, feedback stability, reset/voice stealing, finite values and exact bypass; add real-plugin render gates for audible sweep, depth/mix, clean-sub equality, clipping/DC, four voices and audio callback allocation. Benchmark four voices separately; no hardware CPU claim.
- Phaser is validated in CI, but not installed or tested on a physical MPC Live II. No merge to main, release or hardware installation without explicit authorisation.


## Flanger prototype — validated by CI #562

- Added `dsp/Flanger.h`: per-voice fixed 4096-sample ring buffer, fractional linear interpolation, 0.75–7.75 ms delay sweep driven by sample-rate LFO 2, and feedback bounded to 0.85. Reset invalidates history without clearing the buffer; warm-up gating prevents stale voice data.
- Added four appended controls (Flanger On/Off, Depth, Feedback, Mix) and mapped them to the third PLAY Q-Link column. Signal path is Phaser → Flanger → clean sub summing; the sub remains outside both effects.
- Updated all 30 factory preset entries with Flanger Off defaults, preserving previous sound behavior. Teacher catalog, controller and state fixtures are being expanded from 57 to 61 live parameters.
- CI #562 completed successfully, 53/53 steps. Helper tests cover fractional impulse interpolation, exact dry output at Mix 0, reset/voice isolation, finite input guards and bounded feedback. Real-plugin Off/On and Depth20/100 renders, exact sub-only equality, four-voice maximum-feedback render, combined Phaser+Flanger audio callback allocation guard, 61-parameter MPCP round-trip, native/ARM32/ARM64 builds, UI preview and complete package validation passed.
- Four-voice buffer footprint is 64 KiB total (4 × 4096 float samples), fixed at construction. Four-voice native reference benchmark: baseline 2.15 ns/frame, Flanger active 14.40 ns/frame, incremental 12.24 ns/frame, 0.0691% of 48 kHz real time on the CI desktop. This is a DSP microbenchmark, not a full-plugin or ARM32/MPC CPU measurement.
