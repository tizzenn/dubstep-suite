# Teacher / Lab — implementable product and test specification

Status: Teacher control-thread runtime and headless Lab state/controller prototypes implemented and exercised through the real plugin SDK; interactive Teacher/Lab UI is not implemented.
Target: Dubstep Suite on MPC Live II Gen 1, pinned MPC Plugin Builder SDK 1.2.
Branch: `foundation/project-specification`.

## 1. Product contract

Teacher and Lab are two complementary learning/work modes over the existing synthesizer. They must teach the instrument that exists today, not advertise future synthesis features.

- **Teacher** turns real parameter changes into short, audible, verifiable lessons.
- **Lab** provides controlled exploration of the same parameters, with reversible experiments and A/B comparison.
- Both work offline, are deterministic, preserve the current sound unless the user acts, and never run work on the audio thread.
- Neither mode may change stable parameter IDs, DSP routing, the six MPC pages, or the established Q-Link column contract as a side effect of implementation.
- No cloud, account, analytics, network, or generated content dependency.

The six existing MPC pages remain the authoritative direct-control surface: MIX, OSC, FILTER, ENV, MOTION, PLAY. Teacher/Lab must be introduced only through UI primitives supported by the pinned SDK and host. If the SDK cannot provide a reliable secondary view/overlay without consuming a function-key page or breaking Q-Link mapping, ship the learning engine as host-side documentation/state first and defer its on-device UI rather than faking navigation.

## 2. Original parameter inventory (45 stable parameters)

All lessons and Lab operations are restricted to these existing controls:

| Area | Parameters | Actual ranges / choices |
|---|---|---|
| Output | Master | -36 to +6 dB |
| Oscillator A | A Wave, A Oct, A Level | Sine/Triangle/Saw/Square; -2 to +2 st; 0–100% |
| Oscillator B | B Wave, B Oct, B Level | Sine/Triangle/Saw/Square; -2 to +2 st; 0–100% |
| Sub | Sub Wave, Sub Oct, Sub Level | Sine/Triangle; -2 to 0 st; 0–100% |
| LFO 1 | Rate, Depth, Shape, Target, Sync, Division | 0.05–20 Hz; 0–100%; Sine/Triangle/Saw/Square; Off/Filter A/Filter B/A Morph/B Morph; 9 divisions |
| LFO 2 | Rate, Depth, Shape, Target, Sync, Division | 0.05–20 Hz; 0–100%; Sine/Triangle/Saw/Square; Off/Pitch/Filter B/B Morph; 9 divisions |
| FM | FM Amount, FM Ratio | 0–100%; 0.25–8x |
| Envelope | Attack, Decay, Sustain, Release | 1–5000 ms; 1–5000 ms; 0–100%; 1–5000 ms |
| Filter A | Mode, Cutoff, Resonance | LP/BP/HP/Notch; 20–18000 Hz; 0–100% |
| Filter B | Mode, Cutoff, Resonance | Off/LP/BP/HP/Notch; 20–18000 Hz; 0–100% |
| Performance | Bend Range | 0–12 semitones |
| Harmonic Lab | Drive, Drive Char | 0–100%; Smooth/Tube/Round/Hard |
| Macros | Weight, Bite, Motion, Growl, Space, Grit, Sub, Shape | 0–100%; Shape is bipolar around its 50% centre |

Parameter IDs and ranges are defined in `plugins/Dubstep Suite/src/DubstepSuite.cpp`; this table is a human-readable contract, not a second source of truth. The manifest contains 30 MPC-native factory presets in `plugins/Dubstep Suite/presets/presets.json`.

## 3. Teacher mode

### Lesson model

Each lesson is data, not bespoke UI code. A lesson contains:

- stable lesson ID, title, skill level, estimated duration and prerequisite IDs;
- one audible objective described in plain language;
- a starting preset ID (one of the 30 validated factory sounds);
- ordered steps, each with a concise explanation, target parameter IDs, target values or ranges, and a short listening instruction;
- optional hint text and a reset-to-step-start action;
- evaluation predicates based only on parameter values and user-confirmed listening checks;
- completion state stored with the current plugin state only if the host offers a safe supported state mechanism; otherwise completion remains session-local.

### Required step flow

1. **Objective** — what the learner should hear or achieve.
2. **Listen** — play the starting sound without changing it.
3. **Explain** — introduce one concept, naming the exact control and its audible role.
4. **Try** — guide one or two parameter changes; do not silently move controls.
5. **Compare** — A/B the known starting state and the learner's current state.
6. **Check** — verify numeric targets where possible, then ask for a deliberate listening judgement where a machine cannot assess timbre reliably.
7. **Continue** — show the next small step or a concise retry hint.

No lesson may claim the sound is correct based only on numeric thresholds when the objective is subjective (for example, “more aggressive” or “more vocal”). Numeric checks can verify that the learner explored the intended controls; listening remains the final judgement.

### Initial curriculum (MVP)

| ID | Lesson | Controls used | Observable result |
|---|---|---|---|
| T01 | Build a clean sub | Sub Wave, Sub Oct, Sub Level, A/B Levels, Master | Stable low fundamental; upper layers can be muted independently |
| T02 | Shape a classic wobble | LFO 1 Rate/Depth/Shape/Target/Sync/Division, Filter A Cutoff/Res | Repeating filter movement, free or tempo-synced |
| T03 | Make a growl | A/B Wave and Level, FM Amount/Ratio, Drive/Drive Char, Filter A/B | Increased harmonic complexity and changing spectral character |
| T04 | Sculpt a punchy stab | Attack, Decay, Sustain, Release, Filter A Cutoff/Res, Drive | Short transient and controlled tail |
| T05 | Add controlled movement | LFO 2 controls, A/B Morph, Filter B, Pitch target | A second independent modulation layer |
| T06 | Keep the low end solid | Sub controls, Space macro, A/B Levels | Sub remains centred while the upper layer gains width |
| T07 | Shape a playable macro patch | Weight, Bite, Motion, Growl, Space, Grit, Sub, Shape | Learn the eight performance macros and their intended roles |

### Lesson authoring rules

- Every named control must exist in the live 69-parameter inventory; the original 45 IDs remain stable.
- Explain the actual mapping. For example, Weight changes oscillator-layer gain and Filter A cutoff; Bite affects FM and Filter A cutoff; Motion changes both LFO depths; Growl changes both filter resonances; Space adds a stereo side path with low-frequency rejection and mono fold-down cancellation; Grit controls Harmonic Lab drive; Sub changes clean sub level; Shape changes A/B balance.
- Do not claim that the current engine has formant filters, sample playback, wavetable import, multiband distortion, oversampling controls, sequencers, or per-step automation.
- Do not ask the learner to change a parameter that is not available on the current plugin.
- Each lesson must have a regression test that validates IDs, legal values, prerequisites, and every referenced preset.

## 4. Lab mode

### MVP interaction model

Lab is an experiment workspace, not a random preset generator. It uses a bounded parameter snapshot model:

- **A snapshot**: immutable copy of all 69 current parameter values.
- **B snapshot**: second immutable copy for comparison, also covering all 69 current parameter values.
- **Working state**: current live parameter values.
- **Reset**: restore the selected snapshot through the host's supported parameter/state API.
- **A/B**: switch between snapshots using a non-audio-thread state transition; parameter updates must be smoothed by the existing DSP path.
- **Mutation**: change only a user-selected subset of parameters, within legal ranges, with an explicit amount and deterministic seed.
- **Undo/redo**: bounded history of parameter snapshots, not a log of audio buffers or unbounded events.

A mutation must never touch MIDI lifecycle state, voice allocation, transport, host routing, or plugin identity. It must not change parameters outside the selected set. Choice parameters are selected from their legal choice set; booleans are flipped only when selected. Continuous values are clamped to their declared ranges. Mutations use a fixed seed supplied by the experiment state so tests and user sessions can reproduce them.

### Safe exploration presets

Initial mutation groups:
- Oscillators: A/B waveform, octave, level.
- Low end: sub waveform, octave, level.
- Motion: both LFO rates, depths, shapes, targets, sync and divisions.
- Harmonics: FM amount/ratio, Drive/Drive Char.
- Filters: A/B mode, cutoff and resonance.
- Envelope: Attack, Decay, Sustain, Release.
- Performance: eight macros.

No “mutate everything” action in MVP. The user must choose one group and see which controls are eligible before applying.

### Save and persistence boundary

The plugin currently validates MPCP parameter state and ships a build-time MPC-native `.xpl` factory manifest. That does **not** prove that runtime creation or writing of new `.xpl` files is supported.

Therefore:
- MVP may keep A/B snapshots and bounded history in memory.
- Use only the host's documented state/preset save workflow for persistent user work.
- Do not write files from the audio callback.
- Do not implement “Export .xpl” or promise runtime “Save as Factory Preset” until the pinned SDK/host contract explicitly supports it and a host-level test verifies it.
- If host save/restore does not preserve the Lab snapshot metadata, keep snapshots session-local and label them accordingly.

## 5. Runtime architecture

Keep the feature engine independent of SDK UI code:

- `LessonCatalog`: immutable lesson definitions and schema validation.
- `LessonSession`: current lesson, step, completion flags and learner actions.
- `ParameterSnapshot`: fixed-size storage indexed by the 69 live stable parameter indices.
- `LabHistory`: bounded ring/stack of snapshots with deterministic undo/redo.
- `MutationEngine`: deterministic PRNG, explicit parameter mask, group validation and range-safe mutation.
- `LearningController`: coordinates lessons/Lab with the host parameter interface; no DSP internals or direct audio-thread calls.

Rules:
- No dynamic allocation, locks, I/O, logging or blocking work in `process()`.
- All lesson/Lab actions originate from the UI/control thread and use the SDK-supported parameter/state API.
- Parameter changes continue through the existing smoothing path.
- The DSP callback must not read mutable lesson objects, strings, vectors or UI state.
- Snapshot storage must be fixed-capacity and bounded. History depth is a compile-time constant (initial proposal: 16 snapshots); memory use must be measured and tested.
- Avoid duplicate parameter metadata. Generate or validate lesson references against the plugin's authoritative parameter description.

## 6. UI integration constraints

- Preserve the six existing pages and their exact Q-Link column grouping.
- Teacher/Lab must not displace the four primary MIX Q-Links or overload MOTION.
- Use an SDK-supported overlay/secondary view only if verified by the pinned SDK and static preview; otherwise keep the first delivery as a tested engine plus accessible documentation and defer touch UI.
- Keep the shared restrained graphite/red design, readable labels, large touch targets and low visual density.
- Provide visible status for current lesson/step, selected Lab group, A/B snapshot state, and undo availability; never communicate state by colour alone.
- No new navigation paradigm until a real interactive MPC host can verify it.

## 7. Test plan and acceptance gates

### Unit tests
- Validate every lesson schema, unique ID, prerequisite graph (no cycles), known preset references and parameter IDs.
- Reject out-of-range values and invalid choice labels.
- Verify step progression, retry, reset and completion deterministically.
- Snapshot round-trip across all 69 parameters, including choices, booleans, Wah modes, Formant choices and Shape's 50% centre.
- A/B switching preserves exact values and never modifies unrelated parameters.
- Undo/redo ordering, empty history, full history wrap and reset behavior.
- Mutation determinism for a fixed seed; different seeds produce variation; selected-only mask; group isolation; min/max clamping; legal enum/boolean selection.
- Confirm Lab never mutates MIDI/transport/host state.

### Plugin integration tests
- Exercise LearningController through the same supported parameter/state path as the real plugin.
- Confirm each action updates the intended stable parameter IDs and the next audio render is finite, bounded and audible where expected.
- Confirm save/restore of normal plugin state remains compatible with the 45-parameter MPCP round-trip.
- Verify no heap allocation in the audio callback after learning/Lab operations; retain the scope limitations of the existing allocation guard.
- Render A/B lesson checkpoints for the audible objectives (sub isolation, filter wobble, envelope transient, FM/Drive harmonic change, Space mono fold-down).

### UI / host acceptance
- SDK preview: verify any new view or overlay is supported and has zero layout warnings.
- Interactive acceptance is mandatory before calling the UI complete: navigate lessons, change controls, A/B snapshots, mutation, undo/redo, Q-Link mappings, audio/MIDI and long-session stability in a supported interactive MPC Desktop host (Windows/macOS) or the MPC Live II.
- Linux `host_sim` remains a headless audio/MIDI/state harness, not an interactive MPC emulator. Static screenshots do not satisfy this gate.

## 8. Delivery sequence

1. **Spec and parameter contract** — this document; no runtime behavior change.
2. **Lesson schema and catalog** — add T01–T07 data plus schema/graph/parameter validation tests.
3. **Teacher session engine** — deterministic step progression, value checks, reset/retry; no UI yet.
4. **Snapshot and Lab core** — fixed-capacity A/B snapshots, 16-step history, deterministic group mutation; unit/integration tests.
5. **DSP render evidence** — A/B checkpoints for each lesson's audible claim and Lab group isolation.
6. **Supported UI integration** — only after SDK capabilities are confirmed; preserve six-page/Q-Link contract.
7. **Interactive host acceptance** — Windows/macOS MPC Desktop or physical MPC Live II. This remains a separate gate; no Linux emulator substitution.

## 9. Explicit non-goals for this milestone

- Runtime `.xpl` export or factory-bank editing.
- Cloud lessons, online accounts, telemetry or AI-generated instructions.
- New oscillators, filters, formant banks, sample playback, sequencers or modulation destinations.
- Automatic subjective sound-quality scoring.
- Automatic parameter movement while the user is playing unless explicitly triggered.
- Claiming UI/emulator/hardware validation based on compile, headless host_sim or static preview alone.


## Addendum — live parameter contract (2026-12-31)

The original inventory above described the 45-parameter instrument before the expressive FX additions. It is superseded by the current live contract of **65 stable parameters**. The first 45 IDs remain unchanged; twenty IDs have been appended in order:

| Area | Parameters | Ranges / choices |
|---|---|---|
| Wah | Wah Mode, Wah Pedal, Wah Sens, Wah Rel | Off/Manual/Auto/LFO; 0–100%; 0–100%; 20–500 ms |
| Formant/Vowel | Formant, Vowel, Morph, Fmnt Mix | Off/On; A/E/I/O/U; 0–100%; 0–100% |
| Phaser | Phaser, Phs Depth, Phs Fdbk, Phs Mix | Off/On; 0–100%; 0–95%; 0–100% |
| Flanger | Flanger, Flng Depth, Flng Fdbk, Flng Mix | Off/On; 0–100%; 0–85%; 0–100% |
| Bitcrush | Bitcrush, Crush Bits, Crush Rate, Crush Mix | Off/On; 4–16 bits; 500–48000 Hz; 0–100% |

Teacher/Lab implementations must read the authoritative live parameter description and validate against all 69 IDs; do not hard-code the obsolete 45-ID count. Existing T01–T07 lessons remain valid, and new lessons may teach Wah, Formant, Phaser, Flanger, Bitcrush and Ring Mod only through these real controls. All six expressive effects (Wah, Formant, Phaser, Flanger, Bitcrush and Ring Mod) affect only the upper layer; the clean sub bypasses them. Formant is a simplified synthetic two-formant colour, not a talkbox or physical vocal model. Phaser and Flanger reuse LFO 2 for movement and have bounded feedback. Ring Mod uses a per-voice sine carrier and a bias control that morphs bipolar ring modulation into unipolar amplitude modulation.

The session engine should use a fixed-capacity parameter snapshot sized for at least 69 values (a small compile-time reserve is acceptable), preserving stable parameter order. The audio callback must remain unaware of lesson/session state.


## 8. Implementation status — 2027-01-01

- The fixed-capacity `dsp/TeacherSession.h` state machine is implemented and CI-validated. It stores an 80-float-capacity step-start snapshot, tracks Listen → Explain → Try → Compare → Check → Complete, and requires explicit listening confirmation alongside numeric target/tolerance checks.
- The authored curriculum remains `plugins/Dubstep Suite/learning/lessons.json` (7 lessons / 23 steps). `tests/generate_teacher_catalog.py` parses the authoritative 69 live `addParam` declarations and emits an immutable C++ catalog at build time. The MPC runtime does not parse JSON or access lesson files.
- `dsp/TeacherParameterAdapter.h` uses the pinned SDK parameter metadata and its `set()` / `notifyHostParameterChanged()` path on the control thread. It captures/restores all 69 parameters, validates complete batches before writes, and resolves numeric, integer, choice-label and boolean lesson targets. Float target checks use a bounded tolerance (max 0.01 or 2% of the target); integer, choice and boolean checks are exact.
- `dsp/TeacherController.h` coordinates the generated catalog, session state and SDK adapter. The plugin exposes control-thread entry points for beginning a lesson, marking each learning phase, checking with listening confirmation, continuing, resetting the step-start snapshot and ending a lesson. It does not call these from `process()`.
- CI #460 (run `53156132325`) passed all 45 steps, validating generated catalog construction, native/ARM32/ARM64 builds, renders, touch UI preview and package validation. CI #470 (run `53159446537`) passed all 46 steps with the controller attached to the plugin object and the generated-header include path resolved.
- `tests/teacher_controller_test.cpp` exercises all 7 lessons / 23 steps / 23 targets, choice and boolean mapping, explicit listening confirmation, targetless steps, progression and reset. The real-plugin integration exercise in `tests/plugin_midi_integration_test.cpp` drives the public control entry points against the current 69 SDK parameters, checks all lesson targets and restores the original parameter state before the existing MIDI tests. CI #631 completed successfully (55/55), validating the historical 65-parameter Bitcrush-inclusive Teacher catalog, controller, real-plugin state restore, native/ARM32/ARM64 builds, render, UI and package checks.
- The controller currently exposes a callable control API, not an interactive Teacher screen. No verified SDK overlay, secondary view or MPC touch navigation has been added. The existing six pages remain; Flanger uses the third PLAY Q-Link column and Bitcrush uses the fourth; all six pages and prior controls remain intact. Lesson preset IDs are catalog metadata; the controller does not automatically load MPC-native presets.
- Lab A/B snapshots, history, mutation engine and Lab UI remain unimplemented. Interactive host acceptance and physical MPC Live II testing remain separate gates. Do not claim an on-device Teacher/Lab UI, MPC performance qualification or hardware validation based on these headless tests.
- Teacher control API, catalog and real-plugin tests were green at the 53-parameter milestone (CI #473, 47/47); current 69-parameter fixtures are validated in CI #675 (60/60). Phaser is implemented and CI-validated as a prototype (CI #511, 50/50 steps); Flanger is implemented and CI-validated as a prototype (CI #562, 53/53 steps); Bitcrush is implemented and CI-validated as a prototype (CI #631, 55/55 steps). Physical MPC Live II audio/CPU qualification remains outstanding. No merge to `main`, release or hardware installation has been performed.


## Lab helper implementation update — 2027-01-01

- `dsp/LabState.h` provides a fixed 16-entry undo/redo history for up to 80 finite parameter values, plus deterministic selected-only mutation for Float, Integer, Choice and Boolean parameter specs. Mutations validate the full selected set before writing output and clamp to legal ranges.
- `dsp/LabController.h` coordinates session-local A/B snapshots, recall, undo/redo and mutation through a parameter bridge. It is UI/control-thread-only and uses the existing SDK adapter's capture/restore path; no audio callback or filesystem access.
- `TeacherParameterAdapter::describeLabParameters()` derives Float (including logarithmic Float), Integer, Choice and Boolean ranges from the pinned SDK's live parameter descriptions. `LabController::mutateSelected()` requests this metadata automatically, so the Lab does not maintain a second handwritten range/type table. The real-plugin integration test exercises metadata and mutation across all69 live parameters, including Ring Mod's choice and log-frequency controls.
- `tests/lab_state_test.cpp` and `tests/lab_controller_test.cpp` cover history branching/eviction, deterministic mutation, selected-only isolation and A/B/undo/redo. `tests/teacher_parameter_adapter_test.cpp` also exercises LabController against a real pinned-SDK test plugin, not only a fake bridge.
- This is the Lab state engine prototype, not an interactive MPC Lab UI or persistent snapshot format. Snapshots remain session-local; no runtime preset-file writing is claimed. CI #675 passed all 60 steps, including the 69-parameter Teacher catalog, Lab A/B controller and SDK bridge tests, Ring Mod helper/real-plugin/host renders, native/ARM32/ARM64 builds, touch UI preview and package validation.
