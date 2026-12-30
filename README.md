# Nodal Selecta

A stochastic minimal drum sequencer. It writes percussion patterns from rules, lets them evolve slowly, and plays them with sounds sliced from any long recording you drop in. There is no bass or melody: percussion only.

**Status: Phase 1, the first JUCE plugin build (VST3, AU, CLAP and Standalone).** The C++ engine is a port of the browser prototype's engine and is tested to render the same bars. The recording analyser comes from [Pullup Selecta](https://github.com/Omnico-Audio/Pullup-Selecta).

**[User manual](docs/MANUAL.md)**: everything the plugin does, how to use it, and what is saved. It's also in every download.

- Playable prototype: <https://claude.ai/artifact/EkvwtqcDGUVEeKXW4XzYbW>, or open `prototype/index.html` in a browser
- Spec, rulebook and preset list: [docs/SPEC.md](docs/SPEC.md)
- Research behind it: [docs/research](docs/research)
- Roadmap: [docs/ROADMAP.md](docs/ROADMAP.md)

## What it does

- **52 presets in 8 banks.** Minimal techno, microhouse, rominimal, clicks and cuts, polymeter and phasing, African and Afro-Cuban timelines, broken techno, and generative engines (Euclidean, Grids-style maps, shift registers, cellular automata, random walks, sieves, L-systems, Hawkes clouds).
- **Repeatable randomness.** Every decision hashes (seed, lane, bar, step, purpose), so the same settings from the same start give the same bars.
- **Anchored mutation.** At phrase boundaries one or two lanes change by a small edit, within a drift limit of their anchor pattern. Anchor lanes never mutate.
- **Musicality rulebook.** Locked downbeat kick, a syncopation band with re-rolls, at most one Texture hit per two bars, swing capped by tempo, capped timing jitter and attack compensation.
- **Nine encoder macros:** Density, Complexity, Mutation, Memory (fresh, locked, reshuffle), Variety, Dynamics, Feel, Ornament, Texture. Each preset starts at its most minimal (Density 0) so you build complexity up yourself.
- **Freeze:** loops the last 1, 4 or 16 bars you heard until you press it again.
- **History strip:** hold any of the last 32 bars, and Commit one as the new anchor.
- **Recording analyser:** finds sounds in up to ~30 minutes of audio, sorts them into Kick, Snare, Hat, Rim, Tom/Bell, Shaker and Texture (Tone is excluded), and keeps up to 8 ranked slices per role. It also measures each slice's pitch and attack delay.
- **Fit to role:** each role is filtered toward its sound, levelled to the Sample Chopper spectral-slope targets (adjustable SPAN) and lightly compressed, so a kit from dishes or footsteps still balances like kick, snare and hats.
- **Kit controls:** right-click a slice to make it the main sample. Each role has Tune, Bend, Drift, Release and Snap.
- **Grid:** triangles sized by velocity, upright for the main slice and tilted for alternatives, with dotted trails for sound length.

## Layout

| Path | What it is |
| --- | --- |
| `Source/engine/` | The C++ engine (`NodalEngine`, a line-by-line port of `engine.js`), the kit (`Kit`: synth sounds, Fit to role filters and levels) and the `Player` (bar scheduling, Freeze, hold, voices, role buses). Plain C++17, no JUCE. |
| `Source/engine/Club` | Club Pass on Nodal's slices. |
| `Source/chopper/` | The Sample Chopper analyser, shared with Pullup Selecta. |
| `Source/plugin/` | The JUCE processor (parameters, host sync, state, recording loading), `Shared` (snapshots, undo, MIDI routes, Club Pass) and the Matrix Pastel editor. |
| `tests/EngineEquivalence.cpp` | Renders 52 presets × 4 settings × 48 bars and compares each bar with `tests/reference/fingerprints.json`, written from the prototype by `tools/export_reference.js`. |
| `tests/RenderCheck.cpp` | Plays 8 bars of every preset and checks the audio is clean. |
| `tests/PluginTests.cpp` | Loads the plugin, plays it on its internal clock and round-trips its state. |
| `tests/Unchanged.cpp` | Plays every preset through the plugin and compares each note with a recording of 0.9. |
| `tests/ModuleTests.cpp` | Phrase Lock, morph, mutes and Club Pass inside Nodal. |
| `tools/EditorSnapshot.cpp` | Renders the editor to a PNG without a window (build with `-DNS_BUILD_SNAPSHOT=ON`). |
| `prototype/` | The browser prototype. `index.html` is built from `index.src.html`, `presets.js`, `engine.js` and `app.js`. |
| `prototype/engine.js` | The generator engine: hashed randomness, state replay, mutation, rulebook guards, bar rendering. No DOM or audio, so it runs in Node. |
| `presets/preset-bank.yaml` | The 52 presets as researched (source of truth). |
| `presets/presets.json` | The same presets in the single generator grammar the engine runs. |
| `tools/build_presets.py` | Translates the YAML bank into the grammar (writes `presets.json` and `prototype/presets.js`). |
| `tests/engine_check.js` | Renders 64 bars of every preset and checks determinism, the syncopation limit and the Texture gap. |
| `docs/` | Spec, roadmap and the five research reports. |

## Building and testing

The plugin needs CMake 3.22+ and a C++20 compiler. JUCE 9.0.7 is fetched automatically, or point `NS_JUCE_DIR` at a local copy. It also needs selecta-core, the private library of engines shared by the Selecta plugins: with access it is fetched automatically, or point `NS_CORE_DIR` at a local copy. Its code never goes in this repo.

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release        # add -DCMAKE_OSX_ARCHITECTURES=arm64 on a Mac
cmake --build build -j 4
ctest --test-dir build --output-on-failure        # engine equals the prototype, presets play cleanly, plugin loads
cmake -B build -DNS_BUILD_PLUGIN=OFF              # engine and tests only, no JUCE
```

The plugin appears as **Nodal Selecta 0.10** (bundle id `com.omnicoaudio.nodalselecta.v0-10`), so each minor version installs beside the last. GitHub Actions builds and tests every push on macOS (Apple Silicon and Intel), Windows (x64) and Linux, and each push to `phase-1` updates a preview release with a direct download. Before packaging, the Mac build loads the plugin in [pluginval](https://github.com/Tracktion/pluginval), the way a DAW does.

Prototype and presets:

```sh
python3 tools/build_presets.py   # after editing presets/preset-bank.yaml (needs PyYAML)
python3 prototype/build.py       # after editing anything in prototype/
node tests/engine_check.js       # engine rules across all presets
```

## Licence

© Omnico Audio, all rights reserved. The source is public to read while Nodal is in development; that gives no permission to copy, change or sell it.
