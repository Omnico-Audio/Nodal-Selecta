# Roadmap

## Phase 0: browser prototype (built)

- Engine with all 52 presets in one generator grammar, deterministic rendering and rulebook guards
- Recording analyser in a Web Worker; synth kit fallback
- Encoder macros, Memory, history hold and Commit, lane Lock / Mute / Solo
- Kit: main-sample selection, Tune, Bend, Drift, Snap
- Matrix Pastel look with the aquamarine accent

**Still to do in Phase 0**

- [ ] Listen through every preset and tune the rulebook defaults marked [D] in the spec
- [ ] Snapshots with morph between them
- [ ] Verify the cáscara and partido-alto grids and the citations flagged in the research reports

## Phase 1: JUCE plugin (VST3, Apple Silicon first)

- Port `engine.js` to plain C++ (no JUCE dependency), with `tests/engine_check.js` as the reference: the C++ engine must render the same events for the same seed
- Reuse from Pullup Selecta: host-synced sequencer timing (840 ticks per beat), the recording analyser (`Source/core`) and the sampler
- Add the analyser outputs Nodal needs: per-slice pitch and perceived-onset delay
- Matrix Pastel editor, aquamarine accent
- Preset bank loaded from `presets/presets.json`
- State saving, including the seed, captured bars, commits and kit choices

## Later

- Split the shared code into a `selecta-core` repo used by both plugins
- A Generate feature in Pullup Selecta built on this engine
- Pitch shifting that keeps sound length
