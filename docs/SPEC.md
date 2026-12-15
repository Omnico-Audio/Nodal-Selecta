# Nodal Selecta: research, rulebook and presets

Dec 14, 2026 · @omnico

## Direction

Build this as a standalone plugin that shares Pullup Selecta's engine core, with the generator written as plain C++ (no JUCE) so Pullup Selecta and other sequencers can add a Generate feature later.

- **Already built:** the analyser (8 sound types, 8 ranked alternatives per pad, about 275× realtime) and Pullup Selecta's engine (840 ticks per beat, per-pad resolution and loop length, probability, conditional trigs, ratchets, groove, seeded humanize).
- **New work:** a generator layer that writes and evolves patterns, plus macro controls, memory and capture.
- **Scope:** percussion only. Tone slices are excluded. Texture is limited to sparse phrase-level accents.
- **Main risk:** output that sounds random rather than alive. The rulebook below addresses it, and a browser prototype should be heard before any JUCE work.
- **Why separate:** Pullup Selecta is a hand-programmed UK garage instrument. This one is rule-driven and evolves over long stretches, with its own controls and branding.

## Engine principles

Every random choice is a hash of (seed, lane, bar, step, purpose), so any bar sounds identical however playback reaches it: looping, scrubbing or offline bounce.

1. **Hashed randomness, separate streams.** Each purpose (fire, velocity, timing, ratchet, sample choice) has its own stream, so changing velocity spread never changes which steps fire.
2. **Evolving generators replay from bar 0.** Walks, cellular automata, Markov chains and mutation save a checkpoint every 16–32 bars.
3. **Generators write step data, not sounds.** They fill the existing probability, velocity, nudge, ratchet and conditional-trig fields. Any result can be printed to ordinary editable pads.
4. **Every grid lands on whole ticks.** At 840 ticks per beat: 1/16 = 210, 1/16T = 140, quintuplet 1/16 = 168, septuplet 1/16 = 120, 1/32 = 105.
5. **Euclidean uses Bjorklund** so rotation numbers match Toussaint's published rhythms. The shortcut formula gives the same rhythm at a different rotation.
6. **Grids-style maps use our own pattern tables.** Mutable Instruments' data may be GPL-licensed, so it is not copied.
7. **Changes land on bar or phrase boundaries only.** Each preset has an anchor lane that never mutates.

**v1 generators, in priority order:** Euclidean with rotation and ghost-note probability · density by metric weight · Grids-style density map · Turing shift register shared across lanes · anchored mutation (try 8 small edits, keep the best within a drift limit) · pink-noise humanize. Fixed timelines, phasing and polymeter come from the same primitives.

## Musicality rulebook

Randomness sounds alive only inside firm limits: strong beats stay nearly fixed, patterns lock for a phrase, and changes stay close to an anchor. Values marked \[D\] are design defaults to tune by ear, not published results.

| Rule | Default | Basis |
| --- | --- | --- |
| Chance of firing follows metric weight w | p = p\_lo + (p\_hi − p\_lo) · w^1.5 | Groove research; Barlow weights |
| Downbeat kick | p ≥ 0.97, zero timing jitter | Witek 2014; Butler |
| Syncopation band (whole kit, per bar) | Minimal 0.05–0.25, groove 0.20–0.45, reject > 0.60 | Witek 2014, Matthews 2019 (Senn 2018: weak effect, so a guard rail only) |
| Lock then mutate | Hold a pattern 4, 8 or 16 bars. Only weak hat, shaker and texture steps change every bar | Butler; genre research |
| Lanes changed per mutation | 1–2 at most | Villalobos, Hood interviews \[D\] |
| Drift from anchor | Weighted edit distance ≤ 3, 5 or 8. Past 75% of the limit, the next change moves back | \[D\] |
| Surprise budget | ≤ 2 high-surprise events per bar, mostly in the last beat of a phrase | Sioros 2014 \[D threshold\] |
| Timing jitter cap | min(20 ms, 0.15 × 16th length): about 18 ms at 124 bpm. Pink drift ≤ 3–4 ms, white ≤ 2 ms | Hofmann 2017; Hennig 2011; Senn 2016 |
| Attack compensation | Trigger each slice early by its measured perceived-onset delay, up to 30 ms | Danielsen et al. 2023 |
| Velocity follows meter | vel = v\_min + Δ · w^k, k = 0.6 hats and shakers, 1.0 other percussion, random spread ≤ 0.06 | \[D\] |
| Swing cap | ≤ 66% below 100 bpm, ≤ 62% at 100–135, ≤ 58% above 135. Kick stays straight | Friberg & Sundström (to verify) |
| Density | 10–28 onsets per bar. Texture ≤ 1 per bar | \[D\] |
| Kick and offbeat hat | Alternate ≥ 85% of the time in four-on-the-floor presets | Zeiner-Henriksen |
| Polymeter | ≤ 2 odd-length lanes, realigning within 80 steps. Prefer shifting a lane to changing its length | Butler \[D limit\] |
| Rare events | Use conditional trigs, not low probabilities | Tools survey |

Timing feel mainly comes from fixed per-lane offsets. Correlated (pink) drift is preferred to random jitter, but the exponent should stay adjustable.

## Controls and UX

Nine macro knobs, one Memory knob with a click-stop at locked, and a bar history to capture good moments. The main complaint across about 20 tools surveyed was not knowing what the randomness just did.

| Macro | What it does |
| --- | --- |
| Density | Adds or removes hits in ranked order. Never removes anchor hits |
| Complexity | Shifts weight onto weak and off-beat steps (syncopation) |
| Mutation | Chance that a lane's stored choices are redrawn at each mutation point |
| Memory | Bipolar: fresh, locked at the centre detent, or reshuffled, with a Memory Length (odd lengths give polymeter) |
| Dynamics | Accent depth and velocity spread |
| Feel | Groove depth, timing drift and jitter |
| Ornament | Ratchets (accelerating or decelerating rolls with a velocity ramp), flams, ghost notes |
| Texture | How often Texture accents play |
| Variety | How often a lane picks a different slice from its pool |

**Global actions:** visible, lockable Seed · Generate · graded Shuffle < Remix < Random · hold-to-audition Temp · Fill · Capture from history · Commit · Snapshots with morph.

**Per lane:** Lock, Pool lock, Exclude from macros.

**Showing state:**

- Ghost steps show hits that might fire.
- A countdown shows bars until the next mutation, and changed steps flash.
- Arrows show which lanes depend on which. Dependencies use absolute time because lane loop lengths differ.
- A history strip keeps the last \~32 rendered bars for one-click Capture and Commit.

Generate, Mutate, per-pass chance and Commit stay four separate actions. Users praise tools such as Polyend Play that keep them apart.

## Analyser to lane mapping

Each lane draws from a pool of analyser slices for its role. Role fit is judged on band, envelope and length, never on what the source was.

1. **Filter first.** Reject slices with quality < 0.35 or SNR < 12 dB. Pitchedness > 0.7 with duration > 400 ms counts as Tone and is excluded. Down-rank a low drone under a noise hit (the "fridge hum" case). Keep an "Other" bucket for slices that fit no role.
2. **Choosing among the 8 ranked alternatives.**
   - Anchors and cadence hits use one fixed slice.
   - Near-identical takes round-robin in cycles of 5 or 7, never 4 or 8.
   - Mid-spread pools choose by velocity or beat position: strong beats use ranks 1–2, weak 16ths use ranks 3–8.
   - Loose pools use weighted random on ornament steps only, with no back-to-back repeats.
   - Rank 1 plays at least 50% of a lane's hits in any 2-bar window.
3. **Length limits density.** With r = slice length ÷ step length, maximum density = clamp(1.6 / r, 0.05, 1). Above r = 4 the lane moves to a coarser grid. Tuplets finer than 1/16 only for slices ≤ 90 ms.
4. **Choke with a fade.** A hit arriving before 70% of the previous slice's length fades it out over ≤ 30 ms, never a hard cut.
5. **Tom/Bell without melody.**
   - At most 3 pitches, each tied to a beat position, never to the previous note.
   - Only unison, 1–2 semitone clusters, tritones or wider, or inharmonic pitch. No triads.
   - Retune by ±35 cents at most. Prefer pitchedness 0.35–0.7 (bell-like over pure notes).
   - Break any run of 4 hits that rises or falls steadily. Density ≤ 0.35 at 1/16.
6. **Texture at phrase boundaries only:** the phrase downbeat, the last 8th before it, or a cadence or phase landing point. At most 1 every 2 bars, velocity 0.4–0.65. Long slices play a 1–2 bar excerpt from a random offset and duck the other lanes by 2 dB.
7. **Attack compensation.** The analyser stores each slice's perceived-onset delay so the engine can trigger it early (see the rulebook).

## Preset banks

The five research tracks proposed 55 presets. Three near-duplicates were merged, leaving 52 in 8 banks of 4–8. Swing uses the MPC convention (50 = straight, 66 = triplet). Mutation is the chance a lane is redrawn at each mutation point. None has been heard yet. Full lane settings are in `presets/preset-bank.yaml`.

| Bank | Preset | Style | BPM | Swing % | Mutation | Core idea |
| --- | --- | --- | --- | --- | --- | --- |
| A Anchored Minimal | Axis Tick | Detroit minimal (Hood) | 132 | 52 | 0.15 | Locked 4/4 kick, two hat layers, tresillo bell; variation by removal |
| A Anchored Minimal | Ping Pong Click | Berlin minimal (M\_nus) | 127 | 53 | 0.25 | Answering rims over 4/4, 7-step Euclidean bell |
| A Anchored Minimal | Quiet Intensity | Japanese minimal | 129 | 52 | 0.10 | Tight hats, 7- and 5-step perc loops, one Texture hit per 4 bars |
| A Anchored Minimal | Metronome Heart | Low syncopation | 122 | 54 | 0.15 | Plain grid; feel comes from fixed per-lane offsets |
| A Anchored Minimal | Poumtchak Minimal | Low entropy | 126 | 53 | 0.10 | Kick and offbeat hat locked; motion from slow sample rotation |
| A Anchored Minimal | Chain Reaction Hiss | Dub techno | 122 | 51 | 0.10 | Hiss-like shaker bed, rare rim, one Texture swell per 4 bars |
| A Anchored Minimal | Fourth Iteration | Elektron trig conditions | 128 | 50 | 0.05 | Ghost pickups every 4th bar; rims play only if others didn't |
| B Micro & Romanian | Radio Collage | Microhouse (Akufen) | 124 | 59 | 0.35 | Chopped found-sound perc on probability maps |
| B Micro & Romanian | Second Kick Dance | Perlon / Villalobos | 126 | 56 | 0.25 | Second higher kick around downbeats; tresillo toms; triplet bongos |
| B Micro & Romanian | Sunwaves Surface | Rominimal | 123 | 58 | 0.30 | Elements fade in and out by probability, nothing added |
| B Micro & Romanian | Reset Groove | Minimal deep tech | 124 | 56 | 0.35 | Full kit with Euclidean rims and a 3-bar Texture cycle |
| B Micro & Romanian | Field Minimal Drift | Microhouse × rominimal | 122 | 57 | 0.30 | Signature preset: 15-step rims and 8-step triplet toms drift against 4/4 |
| B Micro & Romanian | Sweet Spot | Medium-syncopation groove | 124 | 56 | 0.35 | Targets the 0.20–0.45 syncopation band |
| B Micro & Romanian | Static Party | Villalobos long-form | 123 | 56 | 0.08 | 16th shaker carpet; clave toms; one Texture per 16 bars |
| C Clicks & Cuts | Spastik Lattice | Plastikman percussive | 127 | 50 | 0.30 | 32nd snare roll with dropouts; Texture on the offbeat |
| C Clicks & Cuts | Consumed Feedback | Plastikman (Consumed) | 112 | 58 | 0.10 | Half-time kick, 8-, 5- and 12-step loops |
| C Clicks & Cuts | Data Bits | Clicks & cuts / Raster-Noton | 126 | 50 | 0.40 | Dense rim code, 32nd Euclidean ticks, 15-step bell |
| C Clicks & Cuts | Flicker | Burial / Akufen cut-up | 132 | 58 | 0.40 | 2-step kick; every rim hit a different slice and start offset |
| C Clicks & Cuts | Markov Ghost Rims | Markov | 120 | 58 | 0.30 | Position-aware Markov rims; bar-level hat states with fills |
| C Clicks & Cuts | Recurrence Ghosts | Bitwig recurrence | 122 | 55 | 0.12 | Hits recur on set bars of a cycle; septuplet bell |
| D Polymeter & Phase | Prime Lattice | Monolake polymeter | 130 | 50 | 0.12 | 3-, 5- and 7-step loops over a straight anchor |
| D Polymeter & Phase | Polymeter Drift | Long-scale novelty | 120 | 55 | 0.20 | 10- and 12-step Euclidean lanes over a locked kick |
| D Polymeter & Phase | Polymeter 16/12/10 Kitchen | Polymeter | 127 | 52 | 0.20 | 4:3 rim cross and 10-step shaker; realigns every 15 bars |
| D Polymeter & Phase | Prime Factor | Numeric Repetitor style | 125 | 53 | 0.10 | Lanes derived arithmetically from one source pattern |
| D Polymeter & Phase | Clapping Phase | Reich (discrete phase) | 126 | 50 | 0.00 | Second lane rotates one step every 6 bars |
| D Polymeter & Phase | Tape Drift | Reich (continuous phase) | 120 | 50 | 0.10 | Copy lane drifts +6 ticks per bar against the original |
| D Polymeter & Phase | Additive Woods | Glass additive | 128 | 52 | 0.00 | Tom loop grows 3→8 steps and shrinks back |
| D Polymeter & Phase | Quintuplet Rain | 5:4 polyrhythm | 120 | 50 | 0.30 | Quintuplet hats over straight quarters |
| E Timelines & Interlock | Standard Bell Ritual | West African 12/8 bell | 122 | 50 | 0.20 | Locked bell on rim; ornaments only in its gaps |
| E Timelines & Interlock | Clave Family Drift | Afro-Cuban clave | 124 | 54 | 0.15 | Clave mutates one stroke between son, rumba, bossa and gahu |
| E Timelines & Interlock | Kotekan Dishes | Balinese interlock | 118 | 50 | 0.30 | Two lanes split one pattern; each fills the other's gaps |
| E Timelines & Interlock | Krakeb Ambiguity | Gnawa 6/8 vs 4/4 | 116 | 50 | 0.20 | Uneven triplet shaker morphs between swung and straight |
| E Timelines & Interlock | Tihai Cadence Minimal | Indian tihai | 125 | 55 | 0.25 | Phrase-end triple figure landing on the next downbeat |
| E Timelines & Interlock | Three-Three-Two | Tresillo | 118 | 57 | 0.30 | 3+3+2 kick with locked downbeat |
| E Timelines & Interlock | Bossa Dust | Euclidean bossa | 122 | 54 | 0.15 | E(5,16) rims with metric ghosts; 7-in-12 triplet shaker |
| F Broken & Swung | Carved Break | Kangding Ray broken techno | 128 | 50 | 0.20 | Broken kick, 5-step rim, rare Texture pickup |
| F Broken & Swung | Hessle Tumble | UK minimal / bass crossover | 132 | 62 | 0.30 | Tumbling kick and snare probabilities, triplet toms |
| F Broken & Swung | Broken Swing | Strong swing | 132 | 60 | 0.40 | 2-step Markov kick on weak steps only, locked backbeat |
| F Broken & Swung | Dice Measure | Vermona metric dice | 118 | 58 | 0.35 | Every lane re-rolled each bar by metric weight |
| F Broken & Swung | Deja Vu Coin | Marbles style | 122 | 52 | 0.30 | Kick and snare alternate; 5- and 7-step memory loops |
| G Generative Engines | Topograph Dust | Grids style | 124 | 54 | 0.15 | Kick, rim and hat read one density map; chaos 0.2 |
| G Generative Engines | Shift Register Rims | Turing style | 120 | 50 | 0.25 | Rim and shaker read different bits of one register |
| G Generative Engines | Pulse Garden | Torso T-1 style | 126 | 56 | 0.20 | Euclidean lanes of 16, 13 and 10 steps; decelerating hat rolls |
| G Generative Engines | Rule 184 Shuffle | Cellular automaton | 128 | 53 | 0.50 | Hits flow like traffic: count stays constant, positions drift |
| G Generative Engines | Elastic Evolver | Evolutionary | 126 | 55 | 0.35 | Small edits around anchors, at most 2 steps of drift |
| G Generative Engines | Walking Rotations | Random walk | 130 | 50 | 0.40 | Rotations and pulse counts walk but are pulled back home |
| G Generative Engines | Sieve Minimal | Xenakis sieve | 123 | 52 | 0.12 | Patterns from unions and intersections of step cycles |
| G Generative Engines | Fibonacci Bells | L-system | 118 | 50 | 0.05 | Fibonacci-word bell line that never repeats exactly |
| H Sparse & Chaos | Cloud Percussion | Xenakis cloud | 112 | 50 | 0.60 | Self-exciting shaker clusters; rare Poisson toms |
| H Sparse & Chaos | Dust Pulse | Low density | 112 | 55 | 0.25 | Half-time, few hits, high velocity and slice variety |
| H Sparse & Chaos | Anchored Chaos | Max entropy, anchored | 128 | 52 | 0.70 | Kick and offbeat hat locked; everything weak re-rolls |
| H Sparse & Chaos | Infinity Keeper | Playbeat / XO style | 130 | 52 | 0.60 | New bar every 2 bars, kick locked; built around Capture |

Merged away: Turing Rims into Shift Register Rims, Topo Minimal 1 into Topograph Dust, Prime Drift into Prime Lattice.

## Checked, changed and still open

All 52 presets parse and were checked against the rulebook limits. 21 settings were changed to fit. Nothing has been played or heard yet.

**Checked:** The six clave and bell timelines (shiko, son, soukous, rumba, bossa, gahu) match the onsets in [Toussaint's 2002 Bridges paper](https://archive.bridgesmathart.org/2002/bridges2002-157.pdf).

**Changed in the merged bank:**

- Anchor kick timing jitter set to 0 ms in 18 presets. The ornament second kick in Second Kick Dance capped at 3 ms.
- Spastik Lattice Texture ceiling lowered from 0.8 to 0.5, about one hit per bar.
- Prime Lattice off-grid shaker jitter lowered from 18 to 15 ms. It is kept as a deliberate exception to the 17 ms cap at 130 bpm.
- Anchored Chaos Tom/Bell: a pitch random walk replaced with beat-position pitch slots, so the lane cannot form a melody.

**Still open:**

- [x] Write one generator grammar. Done: see `tools/build_presets.py` and `presets/presets.json`.
- [ ] Verify the cáscara and partido-alto grids against a percussion method book.
- [ ] Verify the Friberg & Sundström swing ratios and other citations flagged in the reports (Gómez 2007, Cheung/Gold 2019, Margulis 2013, Danielsen 2019).
- [ ] Verify the Achorripsis density figure before it appears in user-facing text.
- [ ] Check the tool details flagged in the tools report: Microtonic, BeatStep Pro, MPC chance, Logic Drummer, Stochas, Bitwig Grid.
- [ ] Tune every \[D\] default by ear in a browser prototype.
- [ ] Add perceived-onset delay to the analyser's per-slice measurements.

**Research reports** (in `docs/research/`): 01 algorithms, 02 genre corpus, 03 tools and UX, 04 perception rules, 05 timelines and mapping.
