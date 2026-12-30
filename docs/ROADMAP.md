# Roadmap

## Phase 0: browser prototype (built)

- Engine with all 52 presets in one generator grammar, deterministic rendering and rulebook guards
- Recording analyser in a Web Worker; synth kit fallback
- Encoder macros, Memory, history hold and Commit, lane Lock / Mute / Solo
- Kit: main-sample selection, Tune, Bend, Drift, Snap
- Matrix Pastel look with the aquamarine accent

**Still to do in Phase 0**

- [ ] Listen through every preset and tune the rulebook defaults marked [D] in the spec
- [x] Snapshots with morph between them (0.10)
- [ ] Verify the cáscara and partido-alto grids and the citations flagged in the research reports

## Phase 1: JUCE plugin (VST3, Apple Silicon first) — first build

- [x] `engine.js` ported to plain C++ (`Source/engine`); 9,984 of 9,984 test bars match the prototype (52 presets × 4 macro and seed settings × 48 bars, including Remix, Lock and fills)
- [x] Host-synced timing at 840 ticks per beat, with an internal clock when the host is stopped
- [x] Recording analyser from Pullup Selecta (`Source/chopper`) running on a background thread, with per-slice pitch and onset delay
- [x] Sampler: 96 voices, choke, Bend glide, 1.5 ms end fade, per-role Fit to role filters, levels and compressors, Texture ducking, master compressor
- [x] Freeze 1x/4x/16x that holds through preset changes, history hold and Commit
- [x] Matrix Pastel editor: triangle grid with tilt by slice rank and sound-length trails, history strip, encoder macros, kit chips (click to hear, right-click to make main), Tune / Bend / Drift / Release / Snap
- [x] Preset bank loaded from `presets/presets.json`
- [x] State saving: parameters, recording path and analysis, slice order
- [x] CI on macOS arm64 and Linux

**Still to do in Phase 1**

- [ ] Listen-through in a DAW (Ableton, Logic, Bitwig) and compare with the prototype by ear
- [x] Save commits, locks, mutes, solos, Shuffle and Remix with the session (0.10)
- [ ] Keep the recording's audio in the project
- [ ] Notarised, signed macOS build
- [x] AU, CLAP and Intel Mac builds (0.10; not yet tried in Logic)

## Later

- Split the shared code into a `selecta-core` repo used by both plugins
- A Generate feature in Pullup Selecta built on this engine
- Pitch shifting that keeps sound length
