# Learning and creative assistant

Dubstep Suite is intended to teach production as well as generate sound. The learning system must remain useful offline and should explain concepts in the context of the sound being edited.

## Teacher mode

A progressive, structured path for someone who enjoys dubstep but needs help understanding how its sounds and arrangements are built.

A lesson should contain:
- A clear musical goal.
- A short explanation using plain language.
- A guided sequence of actions on the instrument or MPC.
- Listening checkpoints and questions that encourage comparison.
- A small exercise with a concrete result.
- Optional deeper explanations for advanced users.

Initial learning paths:
1. Hearing the role of sub, mid-bass and high-frequency layers.
2. Building a stable sub and a playable bass foundation.
3. Creating movement with envelopes and tempo-synced LFOs.
4. Designing growls, Reese basses and formant-like motion.
5. Using distortion without losing pitch definition or low-end clarity.
6. Building call-and-response phrases and drop variations.
7. Understanding half-time drums, syncopation, swing and fills.
8. Arranging transitions, tension, impact and contrast.

Lessons should be modular and tagged by difficulty, style, concepts and required features. They must not require network access.

## Laboratory mode

An open-ended environment for exploration:
- A/B comparison of parameter changes.
- Controlled preset mutation with bounded ranges.
- Randomisation by category, with lock/protect controls.
- A visible history of experiments and the ability to revert.
- Save discoveries as a new preset without overwriting the source.
- Explain which parameters changed and what audible result to listen for.

Randomisation must be musically constrained and repeatable from a stored seed where practical.

## Contextual parameter help

Every exposed parameter should have:
- A concise explanation of what it changes.
- An audible description of what to listen for.
- A safe starting range or example setting.
- Interactions with related parameters.
- A short warning where extreme settings can cause harshness, unstable feedback or excessive output.

## Style profiles

Initial profile families: Deep, Brostep, Riddim and Melodic. The broader design includes UK / Deep Dubstep, Classic Dubstep, Heavy/Brostep, Riddim, Melodic, Tearout, Neuro and Experimental.

Profiles are curated starting points that configure the same underlying engine. They must not lock users into a style or hide the underlying controls.

## Content format and versioning

Store lessons and recipes as versioned local data. Separate explanatory text from parameter IDs and preset references so content can evolve without breaking saved projects. Every lesson must declare the minimum instrument/content version it requires.
