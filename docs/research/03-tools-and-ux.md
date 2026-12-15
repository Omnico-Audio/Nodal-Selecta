# 03 — Existing Tools and the UX of Controlled Randomness

Track 3 of 5. This is a survey of hardware and software that generates or randomises rhythm. For each tool it covers how randomness is shown to the user, how results are locked or recalled, how the output stays musical, and what users praise or complain about. It ends with a proposed control surface, macro set and presets for a stochastic minimal-beat sequencer built on the Pullup Selecta engine (16 pads, 840 PPQ, per-pad resolution and loop length, per-step velocity, probability, ratchet, nudge and conditions, grooves, seeded humanize).

> **Source confidence.** Claims marked with a link were checked against the linked page during this research (Dec 2026). Claims marked **[GK]** come from general product knowledge and were *not* re-verified this session. Check those before quoting them externally.

---

## 1. Randomness models: a taxonomy

Every tool surveyed uses one or more of six models. Naming them up front makes the comparison easier and maps straight onto engine features.

| # | Model | What is random | Canonical tools | Engine mapping |
|---|---|---|---|---|
| A | **Per-event chance** | Whether a pre-placed hit fires, re-rolled every pass | Elektron %, Live 11 Chance, Logic Chance, Bitwig Chance, Polyend Chance, BeatStep Pro Probability | Per-step probability (exists) |
| B | **Deterministic cyclic conditions** | Nothing is random. Hits fire on iteration rules (A:B, 1st, Fill, PRE/NEI) | Elektron trig conditions, Bitwig Occurrence/Recurrence, Polyend Skip/Play | Conditional trigs (exists) |
| C | **Parametric/algorithmic generation** | Pattern made by a formula from a few numbers | Euclidean (T-1, Digitakt II, Live 12 Euclidean, Pam's), Numeric Repetitor binary arithmetic | New generator layer |
| D | **Learned/curated pattern space** | A position in a map of real patterns, plus density and chaos | Grids, GRE, Playbeat 4 "genres", Krusis, XO Beat Combiner | New generator layer (small embedded corpus) |
| E | **Random generation + memory** | Fresh random values, recycled by a memory/lock control | Turing Machine, Marbles Déjà Vu, Vermona Random Rhythm dice mode, Playbeat Infinity | Seeded RNG with bar-indexed seeds |
| F | **Batch re-roll ("dice")** | Whole pattern/kit regenerated on a button press, then edited or committed | Playbeat, XO Playground, Polyend Fill/Randomize, Atlas New Kit, Live 12 Seed/Rhythm | "Generate" plus commit-to-grid |

The main insight: **musical results come from layering models.** For example, C or D gives the skeleton, A adds ornament on top, E gives memory over time, and B gives phrase structure. No tool that relies on model A alone is praised for musicality. Users say global % probability "would sound like a random trig generator" ([Elektronauts A4 TRC thread](https://www.elektronauts.com/t/a4-k-mkii-trig-conditions-thread/16997)).

---

## 2. Tool-by-tool survey

### 2.1 Elektron (Digitakt/Digitone/Analog Rytm/Octatrack; Digitakt II)

- **Randomness model:** A (per-step probability %) plus B (trig conditions: `A:B`, `FILL`/`!FILL`, `PRE`/`!PRE`, `NEI`/`!NEI`, `1ST`/`!1ST`). `A:B` "will be true on the A'th pattern iteration, then true again after B iterations" ([Elektronauts](https://www.elektronauts.com/t/a4-k-mkii-trig-conditions-thread/16997)). Also uses parameter locks per step, random LFO waveforms, and (Digitakt II) a **Euclidean mode** with two pulse layers that "can be phase-adjusted", plus the ability to **write the current Euclidean pattern to the track** ([SOS Digitakt II](https://www.soundonsound.com/reviews/elektron-digitakt-ii?amp)).
- **Key controls:** Per-trig COND parameter. Digitakt II has "separate slots for Probability, Fill and Condition", so one snare can be "Fill only, every 2nd bar, 70%" ([SOS](https://www.soundonsound.com/reviews/elektron-digitakt-ii?amp)).
- **Lock/freeze/recall:** Patterns are deterministic data. Randomness is live (re-rolled each pass) and cannot be captured. The FILL button acts as a momentary performance layer.
- **Keeping it musical:** Users favour **cyclic conditions over %**. One user said "random stuff always sounds too random" and recommended "2 in 4" style conditions, with conditions on retrigs so they don't keep landing in the same place ([Elektronauts IDM thread](https://www.elektronauts.com/t/whats-the-sequencing-theory-in-idm/173927?page=2)). Another tip: ratchets that fire only when a higher-probability trig *doesn't* (`!PRE`).
- **UX lessons:**
  - (+) TRCs are loved: "the best thing since sliced bread" ([A4 thread](https://www.elektronauts.com/t/a4-k-mkii-trig-conditions-thread/16997)).
  - (−) PRE/NEI logic is opaque. "I made it work, but do I fully understand what just happened? not so much…" — "me neither." NEI only "listens" to *conditional* trigs on the previous track, and differing track lengths make "the same trig" ambiguous ([Elektronauts NEI thread](https://www.elektronauts.com/t/trying-to-wrap-my-head-around-nei-trig-conditions/173080)). **Lesson: show inter-lane dependencies visually and define them explicitly when lanes have different loop lengths (our polymeter case).**
  - (−) The SOS reviewer wants "conditions or sequence modifiers that add generative operations beyond simply 'trigger/don't trigger'". Polyend Play and OP-Z do this better.
  - (−) A user request for a *sequence-wide* condition was rejected by others, but it points to a real need for per-lane macro control.

### 2.2 Mutable Instruments Grids (and clones: Topograph, uGrids, GRE, OMX-27, M4L ports)

- **Randomness model:** D. "Any pair of X/Y coordinates can be translated into a rhythm", on a map "laid out by similarity, trained on a large corpus of drum loops" ([manual](https://pichenette.readthedocs.io/en/latest/modules/grids/manual/), [blurb](https://pichenette.readthedocs.io/en/latest/modules/grids/original_blurb/)). Three channels: BD, SD, HH.
- **Key controls:** MAP X, MAP Y, three FILL (density) knobs, CHAOS, accent outputs. Each map node stores a **per-step intensity value**, and FILL acts as a threshold. That is why density changes are *nested*: sparse patterns are subsets of dense ones.
- **Lock/recall:** None beyond knob positions. Output is deterministic for a given X/Y/fill (except CHAOS), so the coordinates *are* the preset.
- **Keeping it musical:** Variation comes from "event density... from a sparse core pattern to a fuller one with ghost notes, rolls, and fills". CHAOS only perturbs fills, so at high values "rolls/ghost notes will be randomly added" ([manual](https://pichenette.readthedocs.io/en/latest/modules/grids/manual/)). Accent outputs mark "structurally important steps".
- **UX lessons:**
  - (+) **Density as a threshold over a ranked step list** is the single most reusable idea. A minimal beat can be thinned or thickened while staying itself.
  - (+) Two continuous axes are performable and CV-able.
  - (−) **[GK]** The axes have no semantic labels, so users navigate by ear. Patterns are fixed at 32 steps in 4/4, with a rock/house/electro bias. Swing works only on the internal clock.
  - The 2026 iOS/mac app **GRE** pairs a Grids engine with a Euclidean engine you can crossfade between, adds per-channel density/chaos/blend, and in v1.2 adds "six master sliders with soft and hard modes" ([Synth Anatomy](https://synthanatomy.com/2026/03/augmatic-audio-gre-an-algorithmic-drum-pattern-generator-for-ios-and-macos.html)). This shows that macro sliders over per-lane parameters are the current direction.

### 2.3 Mutable Instruments Marbles

- **Randomness model:** E. The t-section generates random gates in three modes: **coin toss** (BIAS sets fairness), **ratios** (random clock multiplications and divisions), and **alternating** ("like kick and snare"). JITTER adds timing randomness, from stable "to a player lagging and catching up to total chaos" ([manual](https://pichenette.readthedocs.io/en/latest/modules/marbles/manual/)).
- **Déjà Vu (the key concept):** From 7 to 12 o'clock, reuse of past random decisions goes from none to full. At 12 o'clock the module "never generates fresh random data". It has a **virtual notch**, so "near 12" is still a perfect loop. From 12 to 5 o'clock it jumps randomly *within* the loop, and at 5 o'clock it permutes the same values. **LENGTH** has detents at 5/7/10/14. Each decision stream cycles separately, so the combined pattern can be much longer ([manual](https://pichenette.readthedocs.io/en/latest/modules/marbles/manual/)). Déjà Vu can be enabled separately for timing and voltages ([SOS](https://www.soundonsound.com/reviews/mutable-instruments-marbles)).
- **UX lessons:**
  - (+) SOS: "none of this is complicated... the rewards are available from the outset". There are a few hold-and-turn shortcuts to memorise.
  - (+) **One bipolar knob gives a gradient from fresh to locked to shuffled-but-same-material.** This is better than a binary lock.
  - (+) **Odd loop lengths (5, 7)** create polymeter against a 16-step bar. This maps directly onto our per-pad row loop length.
  - (+) Separate déjà vu for *rhythm* and *values* maps to our need for separate memory for *which steps fire* and *velocity/microtiming*.

### 2.4 Music Thing Turing Machine (+ Pulses/Volts expanders)

- **Randomness model:** E. A looping shift register. The big knob at 12 gives random output. Fully clockwise **locks** ("lock it when you hear something you like"). Between those positions the loop **"slips"**, with bits replaced one by one, faster towards 12. Fully counter-clockwise locks *and doubles the length* ([SOS review](https://www.soundonsound.com/reviews/music-thing-modular-turing-machine-mkii)). The LENGTH switch offers 2/3/4/5/6/8/12/16. The WRITE button injects zeros ("clear"). The **Pulses** expander gives 7 gate outputs, one per register bit, plus OR combinations (1&2, 2&4, 4&7, 1&2&4&7).
- **Keeping it musical:** The loop length bounds the material. Slipping changes one step at a time, so the pattern *evolves* rather than jumps. Gates derived from bits of one register are **correlated**, so the lanes feel related.
- **UX lessons:**
  - (+) Hugely loved. "Whole days actually disappeared".
  - (−) "A large friendly black knob with no markings of any kind". The reviewer "was never completely certain" what it was doing ([SOS](https://www.soundonsound.com/reviews/music-thing-modular-turing-machine-mkii)). **Lesson: the knob concept is right, but the software must visualise state: locked/slipping, how many bits changed this bar, the countdown to next mutation.**
  - (+) **Multiple lanes derived from one shared random source** (Pulses OR outputs) give cohesion. This is useful for Hat/Shaker/Rim interplay.

### 2.5 ALM Pamela's (New/Pro) Workout

- **Randomness model:** A + C + E per output. Euclidean per output, skip probability, random waveforms, and **loop** parameters that turn random sources into "repeating rhythmic or note sequences" ([MATRIXSYNTH/ALM video](https://www.matrixsynth.com/2023/08/pamelas-pro-workout-generative_9.html)). The Pro adds loop "nap"/"wake" and cross-modulation between outputs ([SOS](https://www.soundonsound.com/reviews/almbusy-circuits-pamelas-pro-workout)).
- **UX lessons:** (+) Every output carries the same parameter set, so learning one teaches all. (−) The deep menus show "more or less one piece of information at a time", and the earlier display was "occasionally cramped". **Lesson: per-lane parameters need an at-a-glance overview, not menu diving.**

### 2.6 Noise Engineering Numeric Repetitor

- **Randomness model:** C, with no randomness at all. One of 32 curated "prime" 16-step rhythms (chosen from 65,536 candidates "using listed criteria", with rotations excluded) is multiplied by a factor in binary to produce 3 related "product" rhythms. Bits wrap round the bar ([manual](https://noiseengineering.us/manuals/numeric-repetitor/)).
- **UX lessons:** (+) **Curated seed set + deterministic transforms = always-related lanes.** This is a good model for minimal techno, where Hat, Rim and Shaker should be *derivations* of the kick/snare skeleton rather than independent dice rolls. (−) **[GK]** Binary arithmetic is opaque, so users browse by ear.

### 2.7 Torso T-1 (algorithmic sequencer) — very relevant

- **Randomness model:** C at its core, with A/E layered on. Per track (16 tracks): **Steps** (1–16), **Pulses**, **Rotate**, **Division** (1/1–1/64), **Repeats** (0–16, ∞) with **Repeat time**, **Repeat offset** (velocity ramp) and **Repeat pace** (bipolar accelerate/decelerate). Also **Accent** (velocity variation from one of 8 grooves), **Timing** (microtiming/swing) and **Groove** (8 timing+velocity templates). **Cycles** chain up to 16 Euclidean variations with per-cycle parameter automation. **RANDOM**: "each primary parameter has its own random sequence"; hold RANDOM and turn a knob to set randomisation depth *for that parameter* ([manual](https://manuals.online/torso-electronics/recording-equipment/t-1/user-manual/11d0p)).
- **Lock/recall:** **TEMP** — "any change you make is removed when you let go of the Temp pad" ([Perfect Circuit](https://www.perfectcircuit.com/signal/torso-t-1)). There is also "save temp to pattern".
- **Keeping it musical:** Euclidean spacing guarantees even distribution. Randomness is a *modulation depth on parameters*, not on notes, so the algorithm still shapes the outcome. "The results are far from random, though." The philosophy: "By trading direct control for serendipity you open up more opportunities for inspiration."
- **UX lessons:**
  - (+) "Intuitive design, great hands-on feel" ([MusicRadar](https://www.musicradar.com/reviews/torso-electronics-t-1-algorithmic-sequencer)). "A few quick turns of a knob can result in a whole new sound" ([Elektronauts](https://www.elektronauts.com/t/torso-t1-algorithmic-sequencer/115770?page=11)).
  - (+) **Hold-RANDOM-and-turn = per-parameter random depth.** This is an elegant two-gesture idiom that a plugin can mimic with modifier-drag or a "dice ring" around each knob.
  - (+) **Repeat pace** (accelerating/decelerating ratchets) and **repeat velocity offset** make ratchets sound like rolls or echoes rather than machine-gun retriggers. This is the right idea for our ratchet generator.
  - (+) **TEMP (audition, then commit or revert)** is the best "try it without risk" mechanism found.
  - (−) Price and the lack of MIDI-controller functionality, which don't apply to us.

### 2.8 Ableton Live (11/12) and Max for Live

- **Live 11 clip probability:** per-note **Chance** ("the likelihood that the note will play at all") and **Velocity Range** ("randomize velocity within a given range each time a note is played"). Ableton recommends velocity range for "injecting some life into repetitive parts such as hi-hats" ([Ableton blog](https://www.ableton.com/en/blog/take-chance-producing-probability-live-11)). **[GK]** Grouped notes ("play one of N") are also available.
- **Live 12 MIDI Generators/Transformations** (model F): **Rhythm** (Steps ≤16, Pattern, Density, Split, Shift, Velocity, Accent), **Seed**, **Euclidean** (up to 4 voices, per-voice Rotation and a randomize button), and **Stacks**. Transformations include **Ornament** (flams/grace notes), **Recombine** (shuffle/mirror/rotate positions or velocities), **Velocity Shaper**, **Connect**, **Time Warp** and Quantize with Amount. With **Auto Apply** on, changes are heard live, and toggling it off "will restore notes to their original state" ([Live 12 manual](https://www.ableton.com/en/live-manual/12/midi-tools/)).
  - (−) SOS found the Euclidean generator "the least successful" because "there's only up to four notes concurrently possible" ([SOS](https://www.soundonsound.com/techniques/ableton-live-12-midi-generators)).
  - (−) There is no user-facing seed for Rhythm/Seed. "Undo and Redo cover note changes only, not parameter changes" ([manual](https://www.ableton.com/en/live-manual/12/midi-tools/)). **Lesson: make the seed visible and keep a history of parameter states, not just of outputs.**
- **Rack Macro Variations and Randomize** **[GK]**: Racks store snapshots of macro positions ("Variations"), and a Rand button randomises macros. Individual macros can be **excluded from randomisation**. This is a good pattern for global dice with per-macro opt-out.
- **Probability Pack** (Sonic Faction, Live 10 era, now discontinued) included Rhythmic Probability ("probability of the velocity, length, and event of each step") and **Step Divider** ("each step can be divided into any number of smaller subdivisions") ([Ableton](https://www.ableton.com/en/packs/probability-pack/)).
- **Philip Meyer M4L devices** (*sq01 Step Sequencer, *sq02 Pattern Generator, *sq05 Euclidean, *sq09 Pattern Randomizer) ([Cycling '74](https://cycling74.com/projects/max-for-live-sq09-pattern-randomizer)). **[GK]** These are minimal, monochrome, per-lane step/probability devices popular with minimal/techno users. Their lesson is visual restraint: one row per lane, probability shown as bar height.

### 2.9 Bitwig Studio (clip operators, Grid, Note FX)

- **Randomness model:** A + B per event. **Chance** ("the only randomized operator, and it uses the clip's Seed"). **Repeats**, with Repeat Curve to bunch repeats towards the start or end and a velocity-end ramp. **Occurrence** (Always, First/Not First, With/Without Previous, Fill on/off...). **Recurrence** (1–8 loop cycle with per-cycle toggles) ([Bitwig user guide](https://www.bitwig.com/userguide/latest/operators/)). Chance is shown as a die face with 1–5 dots by range. There is a **"Slice At Repeats"** command to commit repeats into real notes. **[GK]** The Grid offers modular probability (Dice, Chance, Bernoulli-style gates), and Note FX include Randomize/Humanize.
- **UX lessons:**
  - (+) **Per-clip Seed** makes Chance reproducible. This is the right default for a DAW plugin: offline bounce equals what you heard.
  - (+) **Recurrence as a tiny 1–8 cycle toggle row** is clearer than Elektron's `A:B` text and suits our conditional-trig UI.
  - (+) Repeat Curve plus velocity ramp have the same benefit as T-1 repeat pace.
  - (+) Die-face glyphs show probability compactly at the event level.

### 2.10 Logic Pro (Step Sequencer, Drummer)

- **Step Sequencer:** a **Chance** edit mode ("drag up on a step to increase the variation"). It "is recalculated on each pattern repeat". There is also Note Repeat per step, and "each row can play back at its own step rate and direction" ([Apple](https://support.apple.com/HT211026)).
- **Drummer** **[GK]**: an XY pad (Simple↔Complex, Soft↔Loud), per-kit-piece pattern variation sliders, Fills knob, Swing knob and Follow. It is curated, not stochastic, but the XY pad metaphor of **complexity × loudness** is widely understood by non-experts.
- **Lesson:** Drummer shows that two well-labelled axes beat many unlabelled ones. Compare Grids' unlabelled X/Y.

### 2.11 Stochas (Audio Vitamins → Surge Synth Team, open source)

- **Randomness model:** A + F. Grid of up to 64 steps × 125 rows, with "4 layers and 8 patterns". It "takes into consideration the probability set for each" cell. Mono mode (pick one row per step) and poly mode. **Note chains** for phrases, polyrhythm/polymeter, groove templates, humanize ([KVR](https://www.kvraudio.com/product/stochas-by-surge-synth-team), [Synthtopia](https://www.synthtopia.com/content/2017/04/14/new-midi-sequencer-stochas-features-unique-randomization-engine/)). **[GK]** Probability is set with a few coloured levels (e.g. always / high / medium / low) rather than a free %, and chains link cells so one firing triggers or blocks another.
- **UX lessons:** (+) **Quantised probability levels** are faster to paint than continuous values and read at a glance. (+) Mono mode (one of N per column) is ideal for "choose which percussion hits here". (−) **[GK]** Dense UI and dated look. It is still the most relevant *open-source JUCE* reference: Stochas is a JUCE plugin, GPL, on GitHub under surge-synthesizer.

### 2.12 Audiomodern Playbeat 3/4

- **Randomness model:** F + E. A big red button shuffles everything, and dice per section (Density, Pitch, Flam, Volume, Pan, Steps). **Remix** builds variations, while **Shuffle** makes "a slight adjustment... as opposed to a completely new pattern". **Infinity Mode** generates a new pattern every loop. "You can lock sequences you like before making global changes". The SMART algorithm "studies how you use it" ([MusicRadar](https://www.musicradar.com/reviews/audiomodern-playbeat-3)). Playbeat 4 (2025) adds "four randomization modes: random, remix, smart, and instant" and genre-based AI ("pick up to three genres") ([Synth Anatomy](https://synthanatomy.com/2025/03/audiomodern-playbeat-4-drum-machine-plugin-is-even-smarter-now-with-new-ai-genre-based-algorithms.html)).
- **UX lessons:**
  - (+) "Super fast", "a hell of a lot of fun". Attack: "the only software random-sequence generator you need".
  - (+) **Graded re-roll strength** (Shuffle < Remix < Random) is the key idea. Users need *small* and *large* mutation as separate gestures.
  - (−) "It's watching you…". The learning is opaque. **Lesson: any adaptive behaviour must be visible and switchable.**
  - (−) Infinity Mode with no "go back" loses good bars. That is exactly the "keep the good bar" problem.

### 2.13 XLN Audio XO (+ Playground)

- **Analysis:** samples become coloured dots by instrument type (red kicks, blue snares...) in a t-SNE "XO Space". The reviewer found the import analysis's type assignment "very accurate". There is a 15-item Similarity List and filters including **"Drumminess"** ([MusicRadar](https://musicradar.com/reviews/xln-audio-xo)).
- **Sequencing/randomness model:** F. **Beat Combiner** (per-lane preset patterns on a wheel, plus Random) and **Sample Combiner** (swap from similar sounds, Live Filter re-rolls the kit from a search). Playground is "a safe space... Clicking Cancel returns you to the state you were in". "Lock the lanes you like to avoid further changes to them" ([XLN support](https://support.xlnaudio.com/hc/en-us/articles/16920452674845-Beat-Sample-Combiner-Playground-Mode)). The **Accentuator** accents or attenuates on half/quarter/eighth/dotted-eighth grids. Grooves come with depth. Each lane has up to ¼-step nudge.
- **UX lessons:**
  - (+) **Sandbox with Accept/Cancel** plus **per-lane lock**. Praised as "powerful and fun".
  - (+) The Accentuator is a *metric* accent layer, separate from the pattern. That is ideal for minimal beats.
  - (−) "Sequencer lanes are fixed at 16 steps, which limits the compositional potential". The Get Started guide is "wholly insufficient". Search causes pauses. **Our polymeter/tuplet engine already beats this.**

### 2.14 Sonic Charge Microtonic

- **[GK]** Microtonic has a long-standing **patch randomiser** (per-channel or whole-kit) with a "morph" slider between two pattern/patch states, plus menu-driven pattern operations (shift, reverse, exchange; [manual p.20](https://www.manualsdir.com/manuals/349731/sonic-charge-microtonic.html?page=20)). Pattern randomisation itself is limited. Sound randomisation is its known strength. Users praise the **morph** as a continuous route from kit A to kit B. **Lesson: offer *interpolation between two captured states* as well as random generation.**

### 2.15 Polyend Play / Play+ / Drums (2026)

- **Three distinct verbs** ([SOS Play review](https://www.soundonsound.com/reviews/polyend-play?amp)):
  - **Fill** generates new patterns at a set density, with re-taps to re-roll, a deterministic Euclidean option, and **Kicks/Snares/Hats modes that pick random sounds from matching folders**.
  - **Randomize** alters existing steps (notes, volume, sample flips, FX, "Nuke"). The amount runs "from subtle variation to full mayhem", and you can re-roll then **commit** into the steps.
  - **Chance** is a per-step probability or cycle condition plus an **action**: Humanize (random microtiming), Random Sample Start/End, Random Repeat, **Rnd Sample** (random sample from the folder), Random Note, and Skip/Play ratios ([Polyend](https://polyend.com/whats-up/polyend-play-10-ways-to-get-creative-using-chance-action/)).
- **UX lessons:**
  - (+) "Just randomising samples proved an inspiring source of happy accidents". On Chance: "It's brilliant".
  - (+) **Generate vs mutate vs per-play chance are separate verbs.** This is the clearest mental model in the survey.
  - (+) **Role-folder random sample picking** is directly analogous to our analyser output (per-hit choice among Kick/Snare/Hat slices).
  - (−) Only one Chance action per step. Chance results can't be committed. Randomness can't be captured via automation. **Lesson: everything stochastic should be capturable.**
  - Polyend Drums (2026) lists "probability, micro-timing, parameter locks... generative tools... polyrhythms" ([Magnetic](https://magneticmag.com/2026/05/polyend-drums/)). No details were published.

### 2.16 Arturia BeatStep Pro

- **[GK]** Global **Probability** and **Randomness** knobs per sequencer (drum sequencer included) act in real time on the whole track. Firmware 2 added per-step randomness options, including an octave-only random mode ([Synthtopia](https://www.synthtopia.com/content/2017/06/23/arturia-updates-beatstep-pro-firmware-to-version-2/)). **Lesson:** a global live probability knob is a great *performance* control but blunt for composition. Users pair it with mutes. A global knob needs per-lane *anchors* exempt from it, so the kick doesn't drop out.

### 2.17 Vermona Random Rhythm (hardware; Softube software, 2020s)

- **Model:** A + E. Two channels, each with **four sliders tied to subdivisions** (quarter, eighth, ...). Raising a slider raises the trigger chance on that subdivision. **Realtime mode** re-rolls every count. **Dice mode** "generates random values for a whole measure and repeats that measure" ([MusicTech](https://www.musictech.net/news/gear/softube-vermona-random-rhythm/)).
- **Lesson:** **Probability by metric level** (not by step) is a compact, highly musical parametrisation for minimal beats. "Dice mode" is a one-bar déjà vu. Very relevant to our "Metric weight" generator.

### 2.18 Akai MPC

- **[GK]** MPC 2.x/3.x firmware adds per-note probability (MPC 3 track/step editing) plus note repeat with swing. Slice "Random" order exists in Slice Motion ([MPC 3.4.1 notes](https://cdn.inmusicbrands.com/akai/MPC3-NI/MPC%203.4.1%20Firmware%20Update%20Release%20Notes.pdf)). It is not a generative leader. Its contribution is the swing/note-repeat feel that users treat as the reference for "humanised" timing.

### 2.19 Other / newer (2024–2026)

- **Augmatic GRE** (2026): Grids plus Euclid crossfade, per-channel density/chaos/blend, master sliders, a "linear drumming priority matrix" ([Synth Anatomy](https://synthanatomy.com/2026/03/augmatic-audio-gre-an-algorithmic-drum-pattern-generator-for-ios-and-macos.html)).
- **Dystopian Waves Krusis** (Dec 2026): 20 genre groove generators, 1–8 bars, "density, complexity, syncopation, mutation and custom phrasing", morph/auto-bridge tools, and **"eight persistent snapshots"** ([Synthtopia](https://synthtopia.com/content/2026/12/07/dystopian-waves-intros-krusis-algorithmic-drum-generator)). This confirms the macro vocabulary *density / complexity / syncopation / mutation* is converging industry-wide.
- **HoRNet RhyGenerator MK2** (16 lanes of Euclidean MIDI), **Orgeldream WOAS** (interchangeable generative engines), **DAACI Natural Drums**, **Session Loops DrumNet 2** (AI) are listed in the 2025–26 news ([search roundup](https://synthanatomy.com/?p=98585)). They were not reviewed in depth.
- **Erica Synths / Euclidean modules** **[GK]**: Erica's Pico/Drum sequencers and countless Euclid modules all share Steps/Fills/Rotate (+ sometimes probability). The *Atlantis* named in the brief could not be identified as a generative drum product. It is probably a confusion with **Algonaut Atlas** (below).

---

## 3. Tools that analyse audio and auto-assign drum roles

| Tool | Analysis | Role assignment | How it then sequences | Lesson for us |
|---|---|---|---|---|
| **XLN XO** | ML features, t-SNE 2D map, "Drumminess", frequency, length | Type colour per dot. Import classification "very accurate" ([MR](https://musicradar.com/reviews/xln-audio-xo)) | 8-lane 16-step sequencer. Sample Combiner swaps within *similar* sounds. Lane lock | Show slices on a 2D similarity map coloured by role. Allow "swap within role/similarity" per lane |
| **Algonaut Atlas 2** | "AI audio analysis" into kick, snare, clap, closed hat, bongo... anything else becomes **"Other"** | Map with "colourful continents". **New Kit** = "one-click random kit creation" from multiple packs. Learns likes/dislikes | Sequencer with per-lane lengths, rotate, nudge, "automatic variation creation", and a Variation section for "subtle, random changes from note to note". "Not as effective for pitched or looped content" ([MusicTech](https://musictech.net/reviews/software-instruments/algonaut-atlas-2-review/)) | Keep an explicit "Other/uncertain" bucket. Per-note variation over a sample pool. Field recordings resemble "looped content", so **confidence scores matter** |
| **Sononym** | ML tags. Similarity on "Overall, Spectrum, Timbre, Pitch and Amplitude". Search by vocal imitation ([SOS](https://www.soundonsound.com/news/sononym-aim-make-sample-substitution-easy)) | Tags (kick, hat...) | None (browser only) | Expose similarity axes. "Find more like this slice" inside a role |
| **Polyend Play** | Folder-based (no analysis) | Folder name = role | **Fill Kicks/Snares/Hats** pick random sounds from matching folders. **Rnd Sample** per step | Per-hit random choice among role slices = instant field-recording variety |
| **Ableton Live (Slice to Drum Rack / Simpler Slice)** | Transient/beat/region slicing ([Ableton help](https://help.ableton.com/hc/en-us/articles/17130785137820-Slice-to-MIDI-preset-changes-in-Live-12-1)) | **None**: slices map chromatically. **[GK]** Live 12 adds Sound Similarity search in the browser, not role assignment | Slices become MIDI notes that recreate the original order | The gap we fill: slice **and** classify **and** sequence by role |
| **MPC Slice Motion** | Transient chop | None | "Random, plays your slices in a random order" | Random slice order is a crude texture generator. Ours should be role-aware |

**Synthesis for the analyser hand-off:** treat each role as a **pool** of slices with per-slice confidence and similarity coordinates. The sequencer then needs three things:
1. A per-lane **"slice choice" policy**: fixed / round-robin / random / random-within-similarity-radius / velocity-mapped (loud hits pick brighter or longer slices).
2. A per-lane **pool lock** (XO lane lock).
3. A **"swap within role"** gesture (XO Sample Combiner).

Low-confidence slices should be eligible only for the Texture lane or opted in manually.

---

## 4. Comparison table

| Tool | Model(s) | Main random controls | Lock / freeze / recall | Musicality guard | Notable praise | Notable complaint |
|---|---|---|---|---|---|---|
| Elektron (DT/DN/AR/OT, DT II) | A, B, (C on DT II) | Per-step %, TRC (A:B, FILL, PRE, NEI, 1ST), p-locks, Euclid mode | None for live randomness. Write Euclid to track | Cyclic conditions, linked conditions | "best thing since sliced bread" | PRE/NEI opaque. Only trigger/don't-trigger |
| MI Grids | D (+A via chaos) | Map X/Y, 3× Fill, Chaos | Deterministic by coordinates | Nested density over ranked steps, accents | Performable, always "meaningful" | **[GK]** Unlabelled axes, 4/4 bias |
| MI Marbles | E | Déjà Vu, Length, Bias, Jitter, t-mode | Déjà Vu at 12 = perfect loop (virtual notch) | Loop memory, odd lengths, alternating mode | "none of this is complicated" | Hold-and-turn shortcuts to memorise |
| Turing Machine | E | Big knob, Length, Write | Fully CW lock. CCW lock ×2 length | Slow "slip" mutation, correlated bit outputs | Days disappear | No markings, unclear state |
| Pam's Pro Workout | A, C, E | Per-output Euclid, skip prob, loop | Loop random sources | Per-output loop lengths | Big colour screen | One item at a time, menus |
| NE Numeric Repetitor | C | Prime, Factor, Set | Fully deterministic | Curated primes, derived lanes | Lanes always relate | **[GK]** Opaque arithmetic |
| Torso T-1 | C (+A/E) | Steps, Pulses, Rotate, Repeats/pace, Accent, Timing, Groove, Random depth per param | TEMP (hold, then release reverts) + save temp | Euclidean spacing, random as modulation depth | Hands-on, "far from random" | Price. Button/knob juggling |
| Ableton Live 11/12 | A, C, F | Chance, Velocity Range, Generators, Transformations | Auto Apply toggle restores. **[GK]** Rack Variations + exclude-from-rand | User curates offline | Fast ideation | No visible seed. Param undo missing. 4-voice Euclid |
| Bitwig | A, B | Chance (seeded), Repeats+curve, Occurrence, Recurrence | Clip Seed, Slice At Repeats | Recurrence cycles, die glyphs | Clear per-event ops | **[GK]** Scattered across inspector |
| Logic Step Seq / Drummer | A / curated | Chance mode, Note Repeat, row rate. Drummer XY | Drummer region is deterministic | Labelled Complex/Loud axes | Accessible | **[GK]** Chance re-rolls each repeat, no seed |
| Stochas | A, F | Per-cell probability levels, mono/poly, chains | Patterns/layers | Mono "one of N", chains | Free, open source JUCE | **[GK]** Dense UI |
| Playbeat 3/4 | F, E | Big dice, per-section dice, Shuffle/Remix/Smart, Infinity | Lane lock | Graded re-roll strength, genre AI | "Super fast", fun | "It's watching you". Infinity loses good bars |
| XO | F | Beat/Sample Combiner, Random, Live Filter | Accept/Cancel sandbox, lane lock | Similarity, Accentuator, grooves | Space "amazing" | Fixed 16 steps, weak guide |
| Microtonic | F (sound) | Patch randomiser, morph | Morph between states | Morph interpolation | Morph | **[GK]** Little pattern randomness |
| Polyend Play | A, B, C, F | Fill, Randomize (amount), Chance+Action | Commit Randomize | Separate verbs, role folders | "Chance... It's brilliant" | One action per step, Chance can't be committed |
| BeatStep Pro | A | Global Probability, Randomness knobs | None | None (user mutes) | Instant performance | **[GK]** Blunt, kick drops out |
| Vermona Random Rhythm | A, E | 4 sliders per channel (by subdivision) | Dice mode = repeat measure | Probability by metric level | Compact, musical | **[GK]** 2 channels only |
| Atlas 2 | F (kits) | New Kit, Variation | Lock/hot-swap samples | Similarity map | Library joy | One-shots only |
| GRE / Krusis (2026) | C, D | Density, chaos, complexity, syncopation, mutation | Snapshots (Krusis 8) | Genre corpus, master sliders | New | Unproven |

---

## 5. Cross-cutting UX lessons (ranked by importance)

1. **Separate the verbs:** *Generate* (new pattern), *Mutate* (change some of it), *Chance* (per-pass variation) and *Commit* (bake to grid). Polyend Play is praised because these are distinct. Live 12 and Playbeat show graded re-roll strengths.
2. **Memory beats a binary lock.** Marbles' Déjà Vu and the Turing big knob give a *continuum* from fresh to slipping to locked, with a detent at "locked". Binary locks (XO, Playbeat) are needed *as well*, but per lane.
3. **Visualise state.** The Turing Machine's main criticism is its unmarked knob and unclear state. Elektron's is PRE/NEI opacity. Software can show what hardware can't: ghost steps for probability, a bar-countdown ring to the next mutation, per-step "changed this bar" flashes, and dependency arrows for linked conditions.
4. **Seeds must be visible, reproducible and recallable** (Bitwig clip seed). Live's lack of seed and parameter-undo is a complaint. Deterministic seeding also makes the offline bounce match the live render, which matters for a JUCE plugin.
5. **"Keep the good bar."** Infinity modes (Playbeat), per-pass Chance (Polyend) and live % (Elektron) all lose good moments. Fix: a rolling **history buffer of rendered bars** (e.g. the last 16–32 bars as concrete step data plus seed) with a one-click **Capture**. That moment becomes a locked pattern or snapshot, and it is draggable as MIDI.
6. **Anchor vs ornament.** Users hate "random stuff always sounds too random". Musical tools constrain randomness by structure: Grids' ranked steps and accents, Vermona's metric weights, Euclidean spacing, NR's curated primes. Each role needs a **probability floor and ceiling**, and global density should never remove anchors (the kick on 1).
7. **Derive lanes from each other.** Turing Pulses, NR products, Elektron NEI and Stochas chains all relate lanes. Independent dice per lane sound incoherent. Offer "follow/avoid lane X" relations with a clear, polymeter-safe definition (evaluate against the *same absolute tick window*, not "same step index").
8. **Ratchets are rolls, not stutters.** T-1 repeat pace/offset and Bitwig Repeat Curve plus velocity ramp make repeats accelerate or decay.
9. **Audition safely.** T-1 TEMP and XO Playground Accept/Cancel. A momentary "what-if" mode cuts the fear of losing a good state.
10. **Macros over menus, with per-lane override.** GRE master sliders (soft/hard modes), Krusis' density/complexity/syncopation/mutation, Pam's per-output sameness, and T-1's hold-RANDOM-turn all point to one design: a small set of global macros, each scaling the per-lane parameters, with a per-lane "exclude from macro" toggle (Ableton rack randomize exclusion).
11. **Don't learn behind the user's back.** Playbeat's "it's watching you" con. Any adaptive weighting must be explicit and resettable.
12. **Microtiming is cheap to overdo.** "Keep sustain short and stiff, since too much looseness gets messy quickly" ([Elektronauts](https://www.elektronauts.com/t/whats-the-sequencing-theory-in-idm/173927?page=2)). Apply jitter mainly to ornaments (hats, shakers, rims). Keep the kick tight, and prefer correlated drift (pink/brown) over white jitter.

---

## 6. Proposed control surface

### 6.1 Architecture (how randomness flows)

```
            ┌───────────── Global seed (visible, 8-char code, dice + lock) ─────────────┐
            │                                                                          │
Generator per lane (Euclid | MetricWeight | GridsMap | ShiftRegister | Prime×Factor | Manual)
            │   → ranked step intensities (Grids-style), loop_steps, resolution
            ▼
Density threshold (macro × lane)  → candidate hits (anchors always pass)
            ▼
Memory/mutation layer (Déjà Vu): per bar, each lane's decision stream is either
   reused from bar (n − loopBars) or freshly drawn with p = Mutation; detent = locked
            ▼
Per-pass Chance (existing per-step probability, clamped to role floor/ceiling)
            ▼
Conditions/relations (existing conditional trigs + follow/avoid lane)
            ▼
Ornaments: ratchet (with pace + vel ramp), flam, ghost; velocity (accent map + spread);
microtiming (groove template + jitter + drift)   ← all from seeded streams
            ▼
Slice choice per hit (role pool policy)  →  render  →  History ring buffer (last 32 bars)
```

Seeding: `rng(lane, stream, barIndex) = hash(globalSeed, laneSalt, streamId, barIndex mod memoryLen)`. Memory then comes free: with Déjà Vu at full, `barIndex mod memoryLen` repeats exactly. Mutation is "with probability m, replace this bar's slot salt". Separate streams for **hits / velocity / timing / ratchet / slice** allow separate memory per stream, as in Marbles' independent déjà vu for t and X.

### 6.2 Global macro controls (proposed set of 9)

| Macro | One-line description |
|---|---|
| **Density** | Global threshold over every lane's ranked step intensities (Grids FILL). Anchors are never removed. |
| **Complexity** | Shifts weight from strong metric positions to weak or off-beat ones and raises syncopation (Drummer/Krusis axis, Vermona metric sliders). |
| **Mutation** | Probability per mutation event that a lane's stored decisions are redrawn. 0 = static, high = always fresh (Turing slip speed). |
| **Memory (Déjà Vu)** | Bipolar. Left = fresh, centre detent = locked loop, right = reshuffle the same material (Marbles). Paired with **Memory Length** in bars (1/2/3/4/5/7/8/16). |
| **Dynamics** | Accent depth and velocity spread together. Low = flat and hypnotic, high = ghosted and accented (T-1 Accent, XO Accentuator). |
| **Feel** | Groove-template depth plus microtiming jitter and drift on ornament lanes. The kick stays tight unless the lane overrides it (T-1 Timing/Groove). |
| **Ornament** | Global scaler for ratchet, flam and ghost-note probability, using pace and velocity-ramp shaping (T-1 Repeats, Bitwig Repeat Curve). |
| **Texture** | Rate and level of sparse Texture-role accents, usually tied to phrase boundaries or fills (Polyend Chance actions). |
| **Variety (Slice)** | How often each hit picks a different slice from its role pool: 0 = fixed sample, max = random within the role (Polyend Rnd Sample, Atlas Variation). |

Non-macro **global actions** (buttons):
- **Seed** field with dice, copy/paste and lock.
- **Generate** (new skeleton, respects lane locks).
- **Nudge / Shuffle / Remix** (graded mutate strengths, as in Playbeat).
- **Capture** (keep the good bar: pick from the history strip of the last 32 bars, which becomes a locked pattern or snapshot).
- **Hold-to-Audition / Temp** (T-1: changes revert on release unless committed).
- **Fill** (momentary, drives FILL conditions).
- **Commit** (bake all stochastic layers to concrete steps, as Polyend commit and Bitwig Slice At Repeats do).
- **Snapshots A–H** with **morph** between two (Microtonic/Krusis).

Per-lane strip: generator type, resolution, loop steps, rotate, density offset, prob floor/ceiling, **lock** (pattern), **pool lock** (slice), **exclude from macros**, relation (follow/avoid lane X, A:B recurrence row), Feel override.

**Mutation over time:** `bars_before_mutation` sets how often the mutation dice are thrown. Mutation is applied to **one lane at a time** (round-robin or weighted to the most ornamental lanes), and only to a fraction of that lane's steps (Turing slip). The UI shows a countdown ring and briefly highlights changed steps.

---

## 7. Preset proposals

Engine notes: 840 ticks/beat. Resolutions used: `1/16` (210 ticks), `1/16T` (140), `1/20` quintuplet (168), `1/28` septuplet (120), `1/8` (420), `1/32` (105). Swing uses the engine convention 50 = straight. Step indices are 0-based within the lane loop.

### 7.1 Topograph Dust — Grids-style

```yaml
name: "Topograph Dust"
family: "Grids-style"
tempo_hint: 124
swing: 54
bars_before_mutation: 8
mutation_rate: 0.15
lanes:
  - role: Kick
    generator: "grids_map(x=0.20,y=0.35) ranked intensities; anchors steps 0,4,8,12"
    resolution: "1/16"
    loop_steps: 16
    density: 0.30
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.90, spread: 0.05, accent_steps: [0, 8]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Grids-style ranked map, thresholded low, so the four-on-floor core never moves; fill only adds rare off-beat ghost kicks when Density rises."
  - role: Rim
    generator: "grids_map(x=0.20,y=0.35) SD channel"
    resolution: "1/16"
    loop_steps: 16
    density: 0.25
    prob_floor_ceiling: [0.5, 1.0]
    velocity: {mean: 0.70, spread: 0.15, accent_steps: [4, 12]}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.03
    notes: "Rim takes the snare channel at low fill: backbeat plus sparse syncopated ghosts, which suits minimal better than a full snare."
  - role: Hat
    generator: "grids_map(x=0.20,y=0.35) HH channel; chaos 0.2"
    resolution: "1/16"
    loop_steps: 16
    density: 0.55
    prob_floor_ceiling: [0.6, 1.0]
    velocity: {mean: 0.55, spread: 0.20, accent_steps: [2, 6, 10, 14]}
    microtiming_ms: {jitter: 4, drift: "pink"}
    ratchet_prob: 0.05
    notes: "Grids CHAOS only perturbs fills, so the off-beat hat accents stay; variation lives in ghost 16ths."
  - role: Texture
    generator: "phrase_accent(every=8 bars, step=0, prob=0.5)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.05
    prob_floor_ceiling: [0.0, 0.5]
    velocity: {mean: 0.50, spread: 0.20, accent_steps: [0]}
    microtiming_ms: {jitter: 10, drift: "brown"}
    ratchet_prob: 0.0
    notes: "Sparse field-recording swell marking 8-bar phrases."
```

### 7.2 Shift Register Rims — Turing-style

```yaml
name: "Shift Register Rims"
family: "Turing-style"
tempo_hint: 120
swing: 50
bars_before_mutation: 2
mutation_rate: 0.25
lanes:
  - role: Kick
    generator: "euclid(4,16) anchor"
    resolution: "1/16"
    loop_steps: 16
    density: 0.25
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.90, spread: 0.03, accent_steps: [0]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Fixed pulse so the evolving register lanes have a grid to slip against."
  - role: Rim
    generator: "shift_register(len=7, bit=1, slip=mutation)"
    resolution: "1/16"
    loop_steps: 7
    density: 0.45
    prob_floor_ceiling: [0.8, 1.0]
    velocity: {mean: 0.65, spread: 0.10, accent_steps: [0]}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.02
    notes: "7-step register against 16 = polymeter; slip replaces one bit at a time so the figure evolves, never jumps."
  - role: Shaker
    generator: "shift_register(len=7, bits=2|4 OR) — same register as Rim"
    resolution: "1/16"
    loop_steps: 7
    density: 0.55
    prob_floor_ceiling: [0.7, 1.0]
    velocity: {mean: 0.45, spread: 0.20, accent_steps: []}
    microtiming_ms: {jitter: 5, drift: "pink"}
    ratchet_prob: 0.04
    notes: "Turing Pulses-style OR output from the same register: correlated with the rim, so the two read as one part."
  - role: Hat
    generator: "shift_register(len=5, bit=4) separate seed stream"
    resolution: "1/16"
    loop_steps: 5
    density: 0.40
    prob_floor_ceiling: [0.6, 1.0]
    velocity: {mean: 0.50, spread: 0.15, accent_steps: [0]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.03
    notes: "5 vs 7 vs 16 gives a 560-step composite cycle from tiny material."
```

### 7.3 Pulse Garden — T-1-style

```yaml
name: "Pulse Garden"
family: "T-1-style"
tempo_hint: 126
swing: 56
bars_before_mutation: 4
mutation_rate: 0.20
lanes:
  - role: Kick
    generator: "euclid(steps=16,pulses=4,rotate=0)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.25
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.92, spread: 0.04, accent_steps: [0, 8]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Even pulse; random depth on Rotate = 0 keeps it grounded."
  - role: Rim
    generator: "euclid(steps=13,pulses=5,rotate=rand_depth 0.3)"
    resolution: "1/16"
    loop_steps: 13
    density: 0.38
    prob_floor_ceiling: [0.75, 1.0]
    velocity: {mean: 0.65, spread: 0.12, accent_steps: [0, 5]}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.06
    notes: "T-1 idiom: random acts as modulation depth on Rotate, so placement shifts but spacing stays Euclidean."
  - role: Hat
    generator: "euclid(steps=16,pulses=7,rotate=2); repeats(time=1/32,pace=-0.3,vel_offset=-0.25)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.44
    prob_floor_ceiling: [0.7, 1.0]
    velocity: {mean: 0.55, spread: 0.18, accent_steps: [2, 10]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.10
    notes: "Ratchets decelerate and decay (repeat pace/offset) like a rolled hat, not a stutter."
  - role: Tom/Bell
    generator: "euclid(steps=10,pulses=3) at quintuplet"
    resolution: "1/20"
    loop_steps: 10
    density: 0.30
    prob_floor_ceiling: [0.5, 0.9]
    velocity: {mean: 0.60, spread: 0.15, accent_steps: [0]}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Quintuplet bell over a 16th grid: the engine's tuplet support gives T-1-style division per track."
```

### 7.4 Déjà Vu Coin — Marbles-style

```yaml
name: "Deja Vu Coin"
family: "Marbles-style"
tempo_hint: 122
swing: 52
bars_before_mutation: 5
mutation_rate: 0.30
lanes:
  - role: Kick
    generator: "marbles_t(mode=alternating, partner=Snare); kick on even pulses"
    resolution: "1/8"
    loop_steps: 8
    density: 0.50
    prob_floor_ceiling: [0.9, 1.0]
    velocity: {mean: 0.90, spread: 0.05, accent_steps: [0]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Alternating mode yields the kick/snare see-saw; downbeat floor keeps it danceable."
  - role: Snare
    generator: "marbles_t(mode=alternating, partner=Kick); low velocity"
    resolution: "1/8"
    loop_steps: 8
    density: 0.25
    prob_floor_ceiling: [0.4, 0.8]
    velocity: {mean: 0.55, spread: 0.20, accent_steps: [2, 6]}
    microtiming_ms: {jitter: 3, drift: "brown"}
    ratchet_prob: 0.02
    notes: "Field-recorded snare slices at low level read as a soft clap; brown drift = 'player lagging and catching up'."
  - role: Shaker
    generator: "marbles_t(mode=coin_toss, bias=0.65, dejavu=0.85, length=5)"
    resolution: "1/16"
    loop_steps: 5
    density: 0.65
    prob_floor_ceiling: [0.5, 1.0]
    velocity: {mean: 0.45, spread: 0.22, accent_steps: [0]}
    microtiming_ms: {jitter: 5, drift: "pink"}
    ratchet_prob: 0.03
    notes: "Deja vu 0.85 means 85% of coin tosses are recycled from the 5-step memory: recognisable but alive."
  - role: Hat
    generator: "marbles_t(mode=ratios, bias=0.4, dejavu=1.0 locked, length=7)"
    resolution: "1/16"
    loop_steps: 7
    density: 0.40
    prob_floor_ceiling: [0.8, 1.0]
    velocity: {mean: 0.50, spread: 0.12, accent_steps: [0, 3]}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.05
    notes: "Locked at the virtual notch: a found ratio pattern frozen until the user moves Memory off-centre."
```

### 7.5 Fourth Iteration — Elektron trig-condition style

```yaml
name: "Fourth Iteration"
family: "Elektron-TRC-style"
tempo_hint: 128
swing: 50
bars_before_mutation: 16
mutation_rate: 0.05
lanes:
  - role: Kick
    generator: "manual 4/4; step 14 cond A:B=4:4 (ghost pickup every 4th bar)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.28
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.95, spread: 0.03, accent_steps: [0]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Cyclic, not random: users prefer '2 in 4' conditions over % for structural events."
  - role: Rim
    generator: "steps 3,11 prob 0.6; step 7 cond !PRE (plays only if step 3 didn't)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.20
    prob_floor_ceiling: [0.5, 0.9]
    velocity: {mean: 0.70, spread: 0.10, accent_steps: [11]}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.0
    notes: "PRE logic keeps hit count stable while placement varies; the UI must draw the dependency arrow."
  - role: Hat
    generator: "off-beats 2,6,10,14 always; 16ths prob 0.35; ratchet on step 15 cond !NEI(Rim)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.45
    prob_floor_ceiling: [0.35, 1.0]
    velocity: {mean: 0.55, spread: 0.15, accent_steps: [2, 6, 10, 14]}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.15
    notes: "Elektronauts tip: ratchet fires only when the neighbour lane's conditional hit didn't — fills gaps instead of stacking."
  - role: Texture
    generator: "step 0 cond FILL or A:B=1:8"
    resolution: "1/16"
    loop_steps: 16
    density: 0.06
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.60, spread: 0.10, accent_steps: [0]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Texture only on 8-bar boundary or when Fill is held."
```

### 7.6 Prime Factor — Numeric Repetitor-style

```yaml
name: "Prime Factor"
family: "NR-style (binary arithmetic)"
tempo_hint: 125
swing: 53
bars_before_mutation: 8
mutation_rate: 0.10
lanes:
  - role: Kick
    generator: "prime(set=1,index=0)  # four-on-floor"
    resolution: "1/16"
    loop_steps: 16
    density: 0.25
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.92, spread: 0.04, accent_steps: [0, 8]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "The prime is the skeleton; mutation only changes the factor on other lanes."
  - role: Hat
    generator: "product(prime=7, factor=3, wrap=true)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.50
    prob_floor_ceiling: [0.7, 1.0]
    velocity: {mean: 0.50, spread: 0.18, accent_steps: [2, 10]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.04
    notes: "Derived lanes are arithmetic transforms of one curated prime, so they always interlock."
  - role: Rim
    generator: "product(prime=7, factor=5, wrap=true)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.30
    prob_floor_ceiling: [0.6, 1.0]
    velocity: {mean: 0.65, spread: 0.12, accent_steps: []}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Mutation = step factor ±1 every 8 bars: big-but-related change."
  - role: Tom/Bell
    generator: "product(prime=7, factor=9) AND NOT Rim"
    resolution: "1/16"
    loop_steps: 16
    density: 0.15
    prob_floor_ceiling: [0.4, 0.8]
    velocity: {mean: 0.55, spread: 0.15, accent_steps: []}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Boolean AND-NOT (Digitakt II Euclid ops, NR products) avoids clutter."
```

### 7.7 Dice Measure — Vermona Random Rhythm-style

```yaml
name: "Dice Measure"
family: "Metric-weight / Vermona-style"
tempo_hint: 118
swing: 58
bars_before_mutation: 1
mutation_rate: 0.35
lanes:
  - role: Kick
    generator: "metric_weight(q=1.0, 8th=0.10, 16th=0.05, 32nd=0); dice=bar"
    resolution: "1/16"
    loop_steps: 16
    density: 0.30
    prob_floor_ceiling: [0.95, 1.0]
    velocity: {mean: 0.90, spread: 0.06, accent_steps: [0]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Probability by metric level, not by step; dice mode rolls a whole bar then repeats it until the next mutation."
  - role: Snare
    generator: "metric_weight(half_off=0.9, 8th=0.15, 16th=0.10); dice=bar"
    resolution: "1/16"
    loop_steps: 16
    density: 0.20
    prob_floor_ceiling: [0.4, 1.0]
    velocity: {mean: 0.70, spread: 0.18, accent_steps: [4, 12]}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.02
    notes: "Backbeat strong, ghosts on weak metric levels only."
  - role: Shaker
    generator: "metric_weight(8th_off=0.8, 16th=0.45); dice=realtime"
    resolution: "1/16"
    loop_steps: 16
    density: 0.60
    prob_floor_ceiling: [0.4, 1.0]
    velocity: {mean: 0.45, spread: 0.25, accent_steps: [2, 6, 10, 14]}
    microtiming_ms: {jitter: 6, drift: "pink"}
    ratchet_prob: 0.05
    notes: "Realtime re-roll on the ornament lane only; skeleton lanes use bar dice."
  - role: Hat
    generator: "metric_weight(16th_T=0.3) at triplets; dice=bar"
    resolution: "1/16T"
    loop_steps: 12
    density: 0.30
    prob_floor_ceiling: [0.3, 0.9]
    velocity: {mean: 0.45, spread: 0.20, accent_steps: [0, 6]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.03
    notes: "Triplet hat over swung 16ths: shuffle tension with almost no events."
```

### 7.8 Infinity Keeper — Playbeat/XO-style with capture

```yaml
name: "Infinity Keeper"
family: "Playbeat/XO-style (generate-per-loop + lane locks + capture)"
tempo_hint: 130
swing: 52
bars_before_mutation: 2
mutation_rate: 0.60
lanes:
  - role: Kick
    generator: "locked pattern (captured), lane lock ON"
    resolution: "1/16"
    loop_steps: 16
    density: 0.28
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.92, spread: 0.04, accent_steps: [0, 8]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Lane lock (XO/Playbeat) protects the foundation while everything else re-rolls."
  - role: Hat
    generator: "remix(strength=0.3) of previous bar"
    resolution: "1/16"
    loop_steps: 16
    density: 0.50
    prob_floor_ceiling: [0.5, 1.0]
    velocity: {mean: 0.50, spread: 0.20, accent_steps: [2, 6, 10, 14]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.08
    notes: "Graded mutation (Shuffle < Remix < Random): small changes each 2 bars; history strip lets user Capture any bar."
  - role: Rim
    generator: "random(density) within role pool; slice_variety=0.6"
    resolution: "1/16"
    loop_steps: 16
    density: 0.25
    prob_floor_ceiling: [0.5, 1.0]
    velocity: {mean: 0.60, spread: 0.15, accent_steps: []}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.03
    notes: "Polyend Rnd Sample: different rim slices from the field recording per hit add timbral motion."
  - role: Texture
    generator: "random(prob=0.15 per bar) at step 0 or 8"
    resolution: "1/16"
    loop_steps: 16
    density: 0.04
    prob_floor_ceiling: [0.0, 0.4]
    velocity: {mean: 0.45, spread: 0.20, accent_steps: [0]}
    microtiming_ms: {jitter: 12, drift: "brown"}
    ratchet_prob: 0.0
    notes: "Occasional texture, never more than one per bar."
```

### 7.9 Recurrence Ghosts — Bitwig-style

```yaml
name: "Recurrence Ghosts"
family: "Bitwig Occurrence/Recurrence-style"
tempo_hint: 122
swing: 55
bars_before_mutation: 8
mutation_rate: 0.12
lanes:
  - role: Kick
    generator: "4/4; step 10 recurrence(len=4, on=[4])"
    resolution: "1/16"
    loop_steps: 16
    density: 0.28
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.92, spread: 0.04, accent_steps: [0]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Recurrence toggles (1–8 cycle) are clearer than A:B text and read as phrase structure."
  - role: Hat
    generator: "off-beats; 16ths chance 0.3 (seeded clip seed); repeats(rate=3, curve=+0.4, vel_end=0.4)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.45
    prob_floor_ceiling: [0.3, 1.0]
    velocity: {mean: 0.50, spread: 0.15, accent_steps: [2, 6, 10, 14]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.12
    notes: "Seeded chance means bounce = playback; repeat curve bunches the roll toward the end like a flam-in."
  - role: Rim
    generator: "steps 3,7,13 occurrence=without_previous(Hat ratchet)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.18
    prob_floor_ceiling: [0.6, 1.0]
    velocity: {mean: 0.62, spread: 0.12, accent_steps: [13]}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Rim avoids landing right after a hat roll: call and response."
  - role: Tom/Bell
    generator: "septuplet bell, step 0 recurrence(len=8, on=[1,5])"
    resolution: "1/28"
    loop_steps: 7
    density: 0.14
    prob_floor_ceiling: [0.7, 1.0]
    velocity: {mean: 0.55, spread: 0.10, accent_steps: [0]}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.0
    notes: "A rare septuplet bell on bars 1 and 5 of 8 marks the phrase without clutter."
```

---

## 8. Summary: global macro set (for copy into the spec)

1. **Density** — threshold over ranked step intensities. Anchors are immune.
2. **Complexity** — weight shifts from strong to weak metric positions (syncopation).
3. **Mutation** — probability that a lane's stored decisions are redrawn at each mutation event.
4. **Memory (Déjà Vu)** — bipolar: fresh / locked (detent) / reshuffled. Paired with Memory Length.
5. **Dynamics** — accent depth plus velocity spread.
6. **Feel** — groove depth plus microtiming jitter and drift (ornament lanes first).
7. **Ornament** — ratchet, flam and ghost probability, with pace and velocity-ramp shaping.
8. **Texture** — rate of sparse Texture-role accents at phrase points.
9. **Variety** — per-hit slice choice within the role pool.

Plus actions: Seed (visible, lockable), Generate, Shuffle/Remix (graded), Temp/Audition, Fill, Capture-from-history, Commit, Snapshots with morph, per-lane Lock / Pool-lock / Exclude-from-macros.
