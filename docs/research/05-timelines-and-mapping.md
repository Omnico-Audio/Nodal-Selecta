# 05 — Timelines, Polymeter, Found-Sound Practice and Sound-to-Role Mapping

Track 5 of 5 for the stochastic minimal-beat sequencer (built on the Pullup Selecta engine: 16 pads, 840 ticks per beat, step resolution per pad, loop length per pad, probability/ratchet/nudge/condition per step, seeded humanize). Percussion only. No bass or melody, and the analyser's **Tone** class is excluded.

Conventions:
- **[S]** = taken from a cited source. **[I]** = my inference or design proposal, not stated by a source.
- Grids: `X` = timeline anchor stroke (probability 1.0, never mutated), `x` = strong optional, `o` = ghost/ornament, `.` = rest. Step 0 is the downbeat.
- Tick maths (840 ticks per quarter): 1/16 = 210 ticks, 1/8T (12 per bar) = 280, 1/16T = 140, quintuplet 1/16 (5 per beat) = 168, septuplet (7 per beat) = 120. 840 divides evenly by 3, 4, 5 and 7, so every tuplet in this report falls on whole ticks.

---

## Part A — Rhythmic traditions as stochastic templates

### A.0 The core idea: timeline anchor + probabilistic ornament

In West and Central African and Afro-Cuban practice, one instrument (usually a bell or claves) plays a fixed **key pattern / timeline / guide pattern**. The [Bell pattern article](https://en.wikipedia.org/wiki/Bell_pattern) says "the key pattern defines the musical period", that key patterns "typically consist of 12 or 16 pulses, and have a bipartite structure", and that Kubik treats them as "the structural core of a musical piece" [S]. Everything else (supporting drums, master-drum calls) varies around that core.

The same split works for a stochastic generator [I]:

| Layer | Behaviour | Engine mapping |
|---|---|---|
| **Anchor** (timeline) | Fixed and never mutated. It is the listener's reference. | Steps with prob 1.0 and conditional trig `ALWAYS`; mutation is locked |
| **Support** | Takes part of the timeline (its antecedent or consequent half), plus pulse layers | Prob 0.6–0.9; mutation may only move strokes ±1 step |
| **Ornament** | Ghosts, ratchets and fills drawn from the gaps of the timeline | Prob 0.1–0.45; resampled every `bars_before_mutation` bars |
| **Event** | Texture accents and tihai-like cadences at phrase ends | Probability set per phrase, not per step |

Mutation rule [I]: never remove an anchor stroke. Ornaments are drawn mainly from **the complement of the timeline**, with weight 3× on steps next to an anchor and 1× elsewhere. That keeps the timeline audible as the figure.

### A.1 West African bell timelines

**Standard pattern (12/8, 7 strokes).** [S] [Wikipedia – Bell pattern](https://en.wikipedia.org/wiki/Bell_pattern) gives `X . X . X X . X . X . X` (strokes on 1, 1a, 2&, 2a, 3&, 4, 4a). Toussaint shows it is the Euclidean rhythm E(7,12) in one rotation (onsets 1,3,4,6,8,9,11 in his rotation) and notes that E(5,8), E(7,12), E(9,16) and E(13,24) "appear only in sub-Saharan African music" ([Toussaint, *The Euclidean algorithm generates traditional musical rhythms*](https://cgm.cs.mcgill.ca/~godfried/publications/banff.pdf)) [S].

```
12/8 standard bell  (resolution 1/8T = 280 ticks, loop 12)
step:  0  1  2  3  4  5  6  7  8  9 10 11
bell:  X  .  X  .  X  X  .  X  .  X  .  X
beat:  1        2        3        4          (dotted-quarter pulse: steps 0,3,6,9)
kick:  x  .  .  x  .  .  x  .  .  x  .  .    <- the 4-pulse that the bell plays against
```

The same pattern on a 16-step duple grid [S] (same source): `X . . X . . X X . . X . X . . X`.

```
16-step duple version
step:  0 1 2 3 4 5 6 7 8 9 A B C D E F
bell:  X . . X . . X X . . X . X . . X
```

**Gahu and kpanlogo.** [S] The Bell pattern article says gahu (Ewe) and kpanlogo (Ga) use their own key-pattern variants, but gives them only as images. The [Kpanlogo article](https://en.wikipedia.org/wiki/Kpanlogo) says "the bell pattern used in kpanlogo is the same as the son clave pattern heard in Cuban music" and calls it "one of the most common and oldest key patterns found in sub-Saharan Africa" [S]. Toussaint's [Bridges 2002 paper](https://archive.bridgesmathart.org/2002/bridges2002-157.html) analyses "the six fundamental 4/4 time clave and bell rhythm timelines" (shiko, son, soukous, rumba, bossa-nova, gahu) [S]. The step positions below come from my recall of Toussaint's tables [I]. Check them against the PDF before shipping.

```
16 steps, onset positions (0-based)          [I: transcribed from memory of Toussaint]
shiko   X . . . X . X . . . X . X . . .     0 4 6 10 12
son     X . . X . . X . . . X . X . . .     0 3 6 10 12   (= kpanlogo bell [S])
soukous X . . X . . X . . . X X . . . .     0 3 6 10 11
rumba   X . . X . . . X . . X . X . . .     0 3 7 10 12   [S: Clave article]
bossa   X . . X . . X . . . X . . X . .     0 3 6 10 13
gahu    X . . X . . X . . . X . . . X .     0 3 6 10 14
```

These six differ by moving **one stroke** in the second half. That makes them good material for mutation: a "timeline drift" mutation can move only the 4th/5th stroke between neighbouring members of the family (son→rumba→bossa→gahu) while the first half (the tresillo `X..X..X.`) stays fixed [I].

### A.2 Afro-Cuban clave and cáscara

[S] [Clave (rhythm)](https://en.wikipedia.org/wiki/Clave_(rhythm)):
- son `X . . X . . X . . . X . X . . .`
- rumba `X . . X . . . X . . X . X . . .`
- 12/8 son `X . X . X . . X . X . .`
- 12/8 rumba `X . X . . X . X . X . .`

A section is "in 3–2 clave" when it starts on the three-side. Rumba clave is "the archetypal form of the guide pattern" in Afro-Cuban folkloric genres.

**Cáscara** (timbale shell pattern, played around clave): the standard 2-bar 8th-note figure, in the version most often taught (3–2) [I, from memory; see [Soundbrenner – Cáscara](https://www.soundbrenner.com/blogs/articles/cascara) for an orientation, whose own 8th-note grid differs]:

```
cáscara 3-2 (8ths, 16 steps = 2 bars at 1/8)    [I]
step:  0 1 2 3 4 5 6 7 | 8 9 A B C D E F
cásc:  X . X X . X . X | . X X . X . X .
clave: X . . X . . X . | . . X . X . . .   (son 3-2, on 8ths)
```

Template use [I]: the clave goes on **Rim** as the anchor. Cáscara goes on **Hat/Shaker** at 0.85 probability, with ghost fill-ins (prob 0.25) on the cáscara rests. A 2–3 / 3–2 flip is an allowed mutation, but only at a 2-bar boundary.

### A.3 Brazilian partido alto

[S] [Buster Birch](https://busterbirch.co.uk/rhythm-skills/the-brazilian-partido-alto-rhythm): partido alto is "a two-bar rhythm repeated throughout the music, providing the phrasing for melody, harmony and backing figures". The common form starts with a rest and a strong note on the "and" of one, which "can feel hard at first because listeners usually hear the downbeat accented". [Wikipedia](https://en.wikipedia.org/wiki/Partido_alto) mentions the pandeiro's "violent, dry snap" on the centre of the head [S].

```
partido-alto-like figure (2/4 feel, 16 steps = 2 bars of 2/4 in 16ths)   [I: approximate, verify]
step:  0 1 2 3 4 5 6 7 | 8 9 A B C D E F
pa:    . . X . . X . X | . . X . . X . .
surdo: x . . . . . . . | x . . . . . . .   (dry low pulse on 0 and 8, 2nd stronger)
pand:  o o x o o o x o   o o x o o o x o   (16th shaker carpet, accent the 'snap')
```

Mapping idea [I]: the partido-alto line is a good **Rim/Snare-click** anchor because it avoids the downbeat. The Kick plays only beats 1 and 2 of the 2/4, so the result sounds minimal-house, not samba.

### A.4 Indian tala and tihai cadences

[S] [Tihai](https://en.wikipedia.org/wiki/Tihai): "three equal repetitions of a rhythmic pattern", usually with two equal rests between them, calculated to land on a significant point, "most often the first beat" (sam). Worked example: an anagat tihai in 16 beats as `4 2 4 2 4` (4+2+4+2+4 = 16). Jhaptaal (10 beats) uses `6 1 6 1 6 1`.

Tihai generator for a step sequencer [I]:

```
Given: target landing step T (usually step 0 of the next phrase), phrase P (length p steps), gap g.
Total length L = 3p + 2g.  Start step S = T - L (mod cycle) and the final stroke of the 3rd P lands on T.
Valid when 3p + 2g <= available steps (e.g. last 1-2 bars of a 4-bar phrase).

Example (16th grid, tihai fills last bar + lands on next downbeat):
p = 3 (X o x), g = 2, L = 13 -> starts at step 4 of bar 4, lands on step 0 of bar 5 (counted: P ends at L-1, then lands).
bar4:  . . . . X o x . . X o x . . X o | x(=landing on next bar step 0, accented on Kick+Snare)
```

Stochastic use [I]: the tihai is a **phrase-end event** on Tom/Bell or Snare. Fire probability per phrase is 0.2–0.35. It is the only event allowed to override a lane's density cap (see Mapping rulebook §M5). Every repetition must use the **same sample** (a fixed alternative). Three repetitions of the same sound object make the cadence recognisable; round-robin inside a tihai would blur it.

The tala idea in general [I]: the theka (cycle with weighted beats: sam, tali, khali) suggests **"khali" velocity templates**. One section of the cycle drops the Kick or low-band material (khali = "empty"), for example bar 3 of 4 at Kick prob × 0.3. It gives tension without changing the timeline.

### A.5 Balinese kotekan interlocking

[S] [Kotekan](https://en.wikipedia.org/wiki/Kotekan): two parts, *polos* and *sangsih*, each fill the gaps of the other, "neither sounds complete alone", and together they sound like one fast line. The subdivisions are "usually played four or eight times faster than the pokok". *Nyog cag* is "a straightforward alternation between polos and sangsih, each playing only every other note". In *telu* the parts share three pitches, with the middle one in unison. In *empat* they use four pitches with no shared notes.

```
Interlock as two complementary lanes (1/16, 16 steps)               [I]
composite: x x x x x x x x x x x x x x x x
polos:     X . X X . X . X X . X X . X . X     (any mask M)
sangsih:   . X . . X . X . . X . . X . X .     (= NOT M)
-> assign polos=Rim alt#1, sangsih=Hat or Tom/Bell alt#2 (different spectra, close loudness)
```

Stochastic interlock rule [I]: generate mask M (for example Euclidean E(9,16) with random rotation). Lane A gets M and lane B gets ¬M. When the ornament layer **removes** a stroke from A at step i, B may **add** step i with probability 0.5, so the composite stays dense while ownership flips. That is the found-sound version of kotekan. Applied to Tom/Bell pitch, kotekan *telu* gives a strict non-melodic pitch rule: at most 3 pitch slots, the middle one shared (§M4).

### A.6 Reich phasing, Reich/Glass additive processes

[S] [Puget Sound – Phase shifting](https://musictheory.pugetsound.edu/mt21c/PhaseShifting.html): in Reich's tape loops, loops of slightly different lengths "drift slowly out of phase and then gradually back into phase". In the live version one part keeps the pattern while the other rotates it one note at a time until it returns to the start. In *Piano Phase* the second player gradually speeds up. In *Clapping Music* the players jump to the next rotation "on the downbeat of a measure".

[S] [Puget Sound – Additive minimalism](https://musictheory.pugetsound.edu/mt21c/AdditiveMinimalism.html): in Glass's *Two Pages* a pattern grows by repetition, and in *Einstein on the Beach* chords are "gradually lengthened" by added subdivisions.

Engine implementations [I]:
- **Discrete phase (Clapping Music style):** lane B = lane A's pattern rotated by `k` steps, with `k += 1` every N bars (N = 4–8). After `loop_steps` rotations it is back in unison, which makes an audible macro form.
- **Continuous phase (Piano Phase style):** lane B gets a nudge offset that grows by +3 to +10 ticks per bar until it reaches one full step (210 ticks at 1/16), then resets and rotates. At 124 BPM that is about 25–50 bars per step of phase, which comes close to the slow drift of the tape pieces.
- **Additive:** start with a 1-stroke cell. Every M bars append one step (loop length 3→4→5…→8) or one stroke inside the cell, then run the reverse (subtractive). Pairs well with the engine's per-pad loop length.

### A.7 Gnawa / Moroccan 6/8–4/4 ambiguity and non-isochronous swing

[S] [Gnawa music](https://en.wikipedia.org/wiki/Gnawa_music): the rhythm is "particularly characterized by interplay between triple and duple meters". The krakeb (iron castanets) are "central" and play "continuous rhythmic patterns". Phrases repeat for hours to support trance.

Gnawa krakeb timing has no measurements in my sources. The closest measured analogue is Rainer Polak's work on Malian jembe music ([MTO 16.4](https://www.mtosmt.org/issues/mto.10.16.4/mto.10.16.4.polak.php)) [S]:
- ternary beats with uneven subdivisions such as SML ≈ 27:33:40 and SLL ≈ 28:36:36
- binary LS ≈ 54:46 (range 53:47–58:42)
- "LS can be transformed into SFL by regularly inserting an extra stroke early in the duration of the first (long) pulse". This is exactly a duple↔triple ambiguity.

Engine implementation [I]: a **"krakeb" groove template** on a triplet grid (1/8T or 1/16T) whose 3 subdivisions per beat sit at 0 / 0.27 / 0.60 of the beat (ticks 0 / 227 / 504 of 840) instead of 0 / 280 / 560. A duple lane (Kick on quarters, Hat on 1/8) plays against it, so the ear hears both 6/8 and 4/4. A morph parameter 0..1 interpolates the triplet timing from 0:33:67 (straight triplet) toward 0:46:… (duple-ish LS) so the lane can slide between meters. (Polak's LS ratio means the second stroke at 54% of the beat; dropping the middle triplet stroke gives a duple feel.)

```
12/8 vs 4/4 cross (48-tick-ish common grid shown as 12 triplet steps per bar)
triplet:  X . x X . x X . x X . x      krakeb (Shaker/Hat), uneven SML timing
duple:    K . . K . . K . . K . .      Kick on beats (same in both meters)
6/8 feel: A . . . . . A . . . . .      accent every 6 = half-bar, 'big' 2
```

### A.8 Polymeter and polyrhythm in minimal techno

[S] [Ableton – Asynchronous / polyrhythmic loops](https://makingmusic.ableton.com/asynchronous-or-polyrhythmic-loops): clips of 4 and 5 sixteenths "play out of sync with each other but in time with a shared pulse". The composite realigns only every 20 sixteenths, and adding a 3-step loop extends that to 60. Eno's *Music for Airports* used uneven tape loops "unlikely to ever resynchronize".

[S] [Attack – Polyrhythms](https://www.attackmagazine.com/technique/passing-notes/polyrhythms/): polyrhythms "can be employed just as effectively in house and techno". Example: hats/marimba on 12ths against kick/snare on 16ths, aligned on a 48th grid.

Terminology [I]:
- **Polymeter** = same step size, different loop length (engine: per-pad `loop_steps`).
- **Polyrhythm** = different step sizes in the same span (engine: per-pad resolution: 1/16 vs 1/8T vs quintuplets).

```
3:2  (1/8T vs 1/8 over one half-bar = 2 beats)
     1/8T lane (6 steps, accent every 2): X . X . X .   -> 3 strokes per 2 beats
     1/4  lane                            K . . K . .   -> 2 strokes per 2 beats
4:3  (1/16 over 12-step loop vs 16)   lane loop 12 on a 1/16 grid -> realigns every 3 bars (lcm 48)
5:4  (quintuplet 1/16 = 168 ticks, 5 per beat) vs 1/16 (4 per beat)
     Euclid E(3,5) at quintuplets: X . X . X | X . X . X ...  against 4-on-floor

Polymeter alignment periods (1/16 steps; bar = 16):
loop 12 -> 3 bars   loop 10 -> 5 bars   loop 7 -> 7 bars   loop 5,7,16 -> 35 bars
```

Design rule [I]: give **at most two lanes** non-16 lengths at once, and keep Kick at 16 (or 32). Use the alignment period as a natural `bars_before_mutation` (for example loop 12 → mutate every 3 or 6 bars), so mutations land on realignments and do not smear them.

---

## Part B — Found-sound / musique concrète rhythm practice

### B.1 Matthew Herbert — PCCOM and process

[S] The [Personal Contract for the Composition of Music](https://prruk.org/personal-contract-for-the-composition-of-music-incorporating-the-manifesto-of-mistakes), which Herbert calls "a template for my own work":
- "The use of sounds that exist already is not allowed. No drum machines. No synthesizers. No presets."
- Only sounds generated at the start of the composition, or from his own unused archive, may be sampled.
- Accidents are encouraged and have equal standing with decisions.
- **Samples should not be truncated from the rear.**
- A list of the sounds used should be made public.

[S] In [Sound On Sound](https://www.soundonsound.com/people/matthew-herbert-sampling-pig-noises):
- "the composition process starts with the selection of the sounds". He uses "a farm gate as a bass drum" instead of an 808.
- He dislikes Logic chopping that "nudges them straight up to the transients, whereas I much prefer a more random approach". He wants transients to sometimes arrive late.
- A record can involve "two to three thousand recordings". Background fridge tones gave one track an unexpected melody.
- *Around the House* was built from "clattering kitchen utensils, washing machines, and swishing toothbrushes" ([Bandcamp Daily](https://daily.bandcamp.com/lists/matthew-herbert-guide)).

Takeaways for the plugin [I]:
1. **Role comes from function, not source.** A gate can be a kick. Assign by the low-band share and envelope the analyser measures, never by the recording's label.
2. **Keep tails.** Do not hard-truncate. When a lane re-triggers, use a choke fade of at least 15–30 ms, and let tails ring when density allows.
3. **Onset imperfection is a feature.** Allow a "pre-roll" offset: start a slice 0–8 ms before its detected onset on some hits, so the transient arrives late, as Herbert wants.
4. **Fridge-hum problem.** Background tonal hum across slices can create accidental melody. Reject or down-rank slices whose pitchedness comes from a sustained low tone under a noisy transient (high pitchedness + low crest + long decay).
5. **Provenance list.** Export "notation of sounds used": a list of the slice IDs used and their timecodes in the source recording. This is cheap and in the spirit of PCCOM.

### B.2 Akufen — microsampling radio

[S] [12edit blog on *My Way*](https://blog.12edit.com/akufen-my-way): Akufen scanned tuners and shortwave each morning for material "in between stations, the ads, the interference": "A fraction of a vocal, of a pad, a glitch or interference integrated with an ad or a song". The aim was to give new life to "that fraction of a second". He "dissect[s] the sounds and grab[s] what I need", like a butcher.

Takeaways [I]:
- In microsampling **every hit can be a different sound**. Variety per hit is the style, not an artefact.
- For this plugin, an **"Akufen mode"** on Hat/Rim/Shaker lanes: each trig picks from the 8 alternatives with no-repeat, and may also take a sub-slice offset (start 0–40 ms into the slice). Rhythmic identity comes from the grid and the envelope, not from timbre.
- The density of this mode must stay high (0.5–0.8 at 1/16) so the cut-up reads as a groove rather than as random events.

### B.3 Schaeffer — typology and morphology

[S] [Frontiers in Psychology (Godøy 2021)](https://www.frontiersin.org/journals/psychology/articles/10.3389/fpsyg.2021.672949/full) summarises Schaeffer's typology:
- **Facture:** *impulsive* ("a fast and short sound, typically as by striking or plucking"), *sustained* ("a prolonged sound with a steady level energy envelope"), *iterative* (a stream of impulses, as in a drumroll).
- **Mass:** *tonic* ("a perceivable and stable pitch"), *complex* ("inharmonic or noise-dominated"), *varied*.
- Suitable sound objects are typically "in the 0.5–5 s duration range".

(TARTYP's full table of balanced/redundant/eccentric objects is not covered in my sources. The 3×3 facture × mass core is what matters here.)

Mapping of the analyser classes onto Schaeffer's 3×3 [I]:

| | Impulsive | Iterative | Sustained |
|---|---|---|---|
| **Complex (noise)** | Snare, Hat, Rim | Shaker (and ratchets of any impulse) | Texture |
| **Tonic (pitched)** | Tom/Bell, Kick (low tonic) | Tom/Bell ratchet / roll | Tone (EXCLUDED) |
| **Varied** | Kick with pitch drop | rolling objects (bath water, rattles) | Texture with glide |

Engine consequence [I]: **iterative** facture can be *synthesised* from impulsive slices with ratchets (a 2–4 ratchet on a Rim gives an iterative object). Ratchet probability should be highest on lanes whose source is short and noisy (Rim/Hat), and almost zero on Kick and Texture.

### B.4 Smalley — spectromorphology

[S] [Spectromorphology](https://en.wikipedia.org/wiki/Spectromorphology): Smalley's morphological archetypes are:
- **attack-impulse**: "a sudden onset which is immediately terminated"
- **attack-decay**, closed or open. In the open form "the ear is drawn away from the formative influence of the attack".
- **graduated continuant**: "attention is drawn to the way in which the sound is maintained rather than to its initiation"

The spectral typology runs on a noise–node–note continuum; a node is "an event having a more complex texture than a single pitch".

Takeaways [I]:
- Attack-impulse sounds (Rim, Hat, short Snare) can sit at any rhythmic density.
- Closed attack-decay sounds (Kick, Tom/Bell with decay < 300 ms) are the groove carriers.
- Open attack-decay and graduated continuants (long decays, Texture) pull attention away from the attack, so they **cannot carry pulse**. They should be accents at phrase level. This is the theoretical basis of the length→density rule (§M3).
- The **node** category is the safe zone for Tom/Bell: a "pitched but complex" object (inharmonic bell, bowl, bottle) gives colour without melody. Prefer slices with mid pitchedness 0.35–0.7 over pure notes (§M4).

### B.5 Trevor Wishart

[S] [Wishart, *Audible Design*](https://trevorwishart.co.uk/audfull.html) presents "sound transformation as a unifying principle", observes that "a systematic approach to sound itself had to wait for the invention of sound recording", and lists grain manipulation among his processes ([*On Sonic Art*](https://www.routledge.com/On-Sonic-Art/Emmerson-Wishart/p/book/9783718658473)).

Takeaway [I]: the 8 ranked alternatives of a pad are a **transformation path** from the most typical to the most deviant example. Moving gradually down the ranks over a phrase (rank 1 → 2 → 3…) is a cheap "transformation" macro: the role stays the same while the timbre drifts.

### B.6 Burial, Four Tet, Actress, Villalobos

- **Burial** [S] ([MusicRadar on *Untrue*](https://www.musicradar.com/artists/once-i-change-something-i-can-never-un-change-it-how-the-rigid-limitations-of-basic-audio-editing-software-were-key-to-the-magic-of-burials-greatest-album)): drums were built unquantised in Sound Forge and placed by ear. Many came from self-recorded household "twangs, hits, clanks and impacts", plus *Metal Gear Solid* bullet casings and film extracts. He judged patterns visually ("I can only see the waves"). "The drums… flicker across the surface of the tune."
  - Takeaway [I]: shuffled 2-step skeletons with **microtiming jitter of 5–15 ms** on non-anchor hits, and metallic "casing" type sounds (Rim/Tom/Bell with high crest and short decay) as hat substitutes.
- **Four Tet** [S] ([Sound On Sound](https://www.soundonsound.com/people/four-tet-kieran-hebden)): edits audio directly in the Live arrangement and samples his own recordings (for example cracking ice). He used to move things by hand before discovering that swing was "a revelation".
  - Takeaway [I]: manual micro-placement plus a global swing parameter. The engine's groove templates and nudge cover both.
- **Actress** [S] ([MusicRadar interview](https://www.musicradar.com/news/actress-interview)): a snare "timed in such a way that it doesn't need a hi-hat programmed around it"; "samplers… allow you to organise noise"; collage of millisecond-long sounds.
  - Takeaway [I]: **sparse placement can replace density**. A single well-timed off-grid Snare/Rim can carry a bar. This justifies presets with only 2–3 lanes.
- **Ricardo Villalobos** [S]: *Fizheuer Zieheuer* is built mainly on a repeating horn sample from a Serbian brass song, with the rest "percussion run through layers of filters and delays" over a 37-minute CD version ([Wikipedia](https://en.wikipedia.org/wiki/Fizheuer_Zieheuer)). In the [RBMA interview](https://daily.redbullmusicacademy.com/2012/11/ricardo-villalobos-interview) he says percussion and voice "is enough to have a party the whole night" and that dance music needs "static rhythmic construction".
  - Takeaway [I]: keep the skeleton **static for long spans** (high `bars_before_mutation`, low `mutation_rate`) and put the variety into timbre (sample alternation, filter/delay sends) rather than into pattern changes.
  - Note: my sources did not document Villalobos's field-recording practice. Treat that link as unverified.

### B.7 Keeping sample variety interesting — sampler practice

[S] [MusicRadar – round-robin](https://musicradar.com/tuition/tech/how-to-avoid-the-machine-gun-effect-using-round-robin-sampling-632302):
- round-robin assigns several samples to one key, played in sequence or at random, which avoids "the dreaded 'machine gun' effect".
- Random mode "is in theory more realistic" but "runs the risk of the same sample playing twice in a row", so block back-to-back repeats.
- Use "five or seven samples in a 4/4 piece" so the cycle does not lock to groupings of four.
- Arrange the order so accents do not line up with the bar.

**How practitioners decide which found sound plays which role (synthesis) [I]:**
1. **Function over source** (Herbert's gate-as-kick). Role is set by frequency band, envelope and loudness.
2. **The most stable sound gets the timeline**: the clearest transient and most consistent repeats (Burial's casings, the bell in African ensembles). Variable sounds go to ornaments (Akufen's cut-ups).
3. **Long or evolving sounds are punctuation**, not pulse (Smalley's open attack-decay and continuants; Villalobos's horn sample as an occasional event).
4. **Variety lives in the ornament layer.** The anchor uses a fixed sample or a very tight cluster of alternatives, while ghosts and fills rotate freely.

---

## Mapping rulebook

All thresholds are **[I] proposals**, to be tuned against real analyser output. Notation: `dur` = duration to −30 dB (ms), `att` = attack time (ms), `cent` = spectral centroid (Hz), `B1..B4` = band shares (low <250, low-mid 250–2k, high-mid 2k–6k, high >6k; adjust to the analyser's real bands), `flat` = spectral flatness 0–1, `pitch` = pitchedness 0–1, `q` = quality 0–1, `conf` = confidence 0–1.

### M1. Lane assignment (slice → role)

Step 1, hard gates (a slice that fails all gates is not used):
- Reject if `q < 0.35` or `conf < 0.4` or `SNR < 12 dB`.
- Reject as **Tone** (excluded) if `pitch > 0.7 AND dur > 400` **or** `pitch > 0.6 AND att > 40 AND dur > 600`.
- Reject the "fridge-hum" case: `pitch > 0.5 AND crest < 4 AND B1 > 0.6 AND dur > 500` (a low drone under a noise hit).

Step 2, role-fit score in [0, 1]. Use the analyser's class as the prior (×1.0 own class, ×0.6 neighbouring class) times a feature fit:

| Role | Ideal ranges (score 1 inside, linear falloff to 0 at 2× distance) |
|---|---|
| Kick | B1 ≥ 0.55, cent < 400, att < 15, dur 80–600, crest ≥ 6 |
| Snare | flat ≥ 0.3, B2+B3 ≥ 0.5, att < 10, dur 80–400 |
| Hat | cent ≥ 4000, B4 ≥ 0.35, dur ≤ 150, flat ≥ 0.45 |
| Rim | dur ≤ 60, att ≤ 3, crest ≥ 8 |
| Tom/Bell | pitch 0.35–0.75, att < 10, dur 100–800 |
| Shaker | flat ≥ 0.5, att 8–40, dur 80–350, crest ≤ 6 |
| Texture | dur ≥ 800, flat ≥ 0.35 or "evolving" (centroid variance high) |

Step 3, fill the lanes:
- For each role, take the top 8 slices by `score × q`. Those are the pad's 8 ranked alternatives.
- **Cross-role borrowing:** if a role has fewer than 3 alternatives with score ≥ 0.5, borrow from the neighbouring class at most once per pad. Neighbours: Rim↔Hat, Snare↔Shaker, Kick↔Tom/Bell (low), Hat↔Shaker.
- **Lane uniqueness:** the same slice may not appear on two active lanes at once, except Rim↔Hat in Akufen mode.
- **Spectral separation** between lanes that play together: the centroid difference between the rank-1 slices of any two simultaneously active lanes should be ≥ 0.5 octave. If it is not, swap one lane to its next alternative.

### M2. Choosing among the 8 alternatives per hit

Compute per pad a **cluster tightness** `σ` = mean pairwise feature distance between alternatives (normalised features: centroid in octaves, dur in log, flat, pitch).

| Mode | When to use | Rule |
|---|---|---|
| `fixed` | Anchor/timeline lanes, tihai repeats, Kick in 4/4 presets | Always rank 1. With mutation on, swap rank only at phrase boundaries (≥ 8 bars). |
| `by_velocity` | Snare, Tom/Bell, Shaker where alternatives differ in peak/attack | Sort the alternatives by `peak × (1/att)` into a loudness ladder. Map velocity v to index = round(v × (n−1)) ± 1 (jitter 30%). Ghosts (v < 0.35) use the bottom 3. |
| `by_metric` | Hat/Rim on timeline-based presets | Metric weight w(step): downbeat 1.0, beat 0.75, 8th 0.5, 16th 0.25, tuplet off-beats 0.2. Steps with w ≥ 0.75 use ranks 1–2; w ≤ 0.25 draws from ranks 3–8. |
| `round_robin` | High-rate lanes (1/16 Hat or Shaker) with tight clusters (σ small) | Cycle length = 5 or 7 alternatives (never 4 or 8, per MusicRadar). Reorder the cycle each phrase. Reset the cycle at the bar start only if the lane is an anchor. |
| `random_weighted` | Ornament lanes, Akufen mode, loose clusters | P(i) ∝ q_i² × fit_i. No-repeat window = 1 (or 2 if n ≥ 6). The weight of the previous pick ×0.2 for the next hit. |

Automatic choice when the preset says `auto` [I]:
- σ < 0.15 (near-identical takes): `round_robin`. The only point is to avoid the machine-gun effect.
- 0.15 ≤ σ < 0.4: `by_velocity` if peak spread ≥ 6 dB, else `by_metric`.
- σ ≥ 0.4 (very different objects): `fixed` on anchors and `random_weighted` on ornaments only, with at most 2 alternatives per bar on non-ornament steps. Wildly different sounds per hit would otherwise destroy the role's identity.
- **Repetition budget:** in any 2-bar window, the rank-1 slice should take ≥ 50% of a lane's hits unless the lane is in Akufen mode. This keeps recognisability.

### M3. Sound length constrains resolution, density and choke

Let `Δ` = step length in ms (= 60000 / BPM × 4 / steps_per_bar). At 124 BPM: 1/16 = 121 ms, 1/8T = 161 ms, 1/8 = 242 ms, 1/16T = 81 ms, quintuplet 1/16 = 97 ms.

Let `dur_eff` = duration to −30 dB, taken as the median of the lane's alternatives.

1. **Overlap ratio** `r = dur_eff / Δ`.
2. **Density cap** `density_max = clamp(1.6 / r, 0.05, 1.0)`. Examples at 124 BPM on 1/16:
   - 60 ms Rim → r 0.5 → cap 1.0
   - 200 ms Snare → r 1.65 → cap ≈ 0.97
   - 400 ms → r 3.3 → cap ≈ 0.48
   - 1200 ms → r 9.9 → cap ≈ 0.16
3. **Resolution floor:** if `r > 4` at the chosen resolution, the lane auto-coarsens (1/16 → 1/8 → 1/4) until `r ≤ 4`. Tuplet resolutions finer than 1/16 (1/16T, septuplets) are allowed only for `dur_eff ≤ 90 ms` (Rim/Hat/short Shaker).
4. **Choke policy:** self-choke when the next hit arrives before `0.7 × dur_eff`. Fade time = min(30 ms, 0.25 × Δ); never a hard cut (Herbert's "don't truncate from the rear" spirit, with clicks avoided).
   - Default choke group Hat↔Shaker (open/closed logic): the shorter sound chokes the longer.
   - Texture is never choked by other lanes; it ducks them instead (§M5).
5. **Ratchet eligibility:** ratchet sub-hit spacing must be ≥ 1.2 × att and ≥ 25 ms. Ratchets are only allowed if `dur_eff ≤ 1.5 × sub-spacing × count`; otherwise the ratchet smears into a roll.
   - Default ratchet_prob: Rim 0.08, Hat 0.05, Shaker 0.04, Snare 0.02, Tom/Bell 0.03, Kick 0, Texture 0.
6. **Long Kicks** (`dur_eff > 350 ms`) force the Kick lane to ≤ 4 hits per bar and add a sidechain-style −3 dB duck on Tom/Bell for 120 ms after each kick.

### M4. Pitchedness of Tom/Bell without melody

1. **Pitch slots, not pitch sequences.** Each Tom/Bell pad stores at most **3 pitch slots** (kotekan *telu* logic: low/mid/high, mid shared). The pitch slot is a function of **metric position**, never of the previous note. For example, the downbeat and the timeline stroke 1 → low; other anchors → mid; ornaments → high. A fixed mapping from position to pitch makes a timbral cycle, not a melodic contour.
2. **Interval filter between slots.** The fundamentals of the alternatives in one pad's active set must have pairwise intervals in {0, ±1–2 semitones (cluster), ≥ 6 semitones (tritone or wider)} or be inharmonic (pitch 0.35–0.6). Reject sets that form a major or minor third plus a fifth (triad) [I: triads read as harmony/melody].
3. **No retuning** beyond ±35 cents (humanize only). Pitch the sample down for weight only via the pad's fixed transpose, applied uniformly to all its alternatives.
4. **Prefer nodes over notes** (Smalley): weight in the fit score `1 − |pitch − 0.55| × 1.5`. Very pure tones (pitch > 0.75) are allowed only on ≤ 15% of hits and only on anchor steps.
5. **Contour guard:** if 4 or more consecutive Tom/Bell hits form a strictly ascending or descending pitch line, swap the 4th to a shared-slot (mid) alternative.
6. **Density:** Tom/Bell density ≤ 0.35 at 1/16, or ≤ 0.5 at 1/8T. Bells are colour, not carpet, unless the preset is an explicit interlock (§A.5), where two Tom/Bell lanes split one composite with combined density ≤ 0.75.
7. **Global key-free check:** across all pitched hits in an 8-bar window, if more than 70% of energy sits on pitch classes of one diatonic scale with a clear tonic, raise the weight of the inharmonic alternatives. This is a soft rule.

### M5. Texture accents

1. **Placement grid:** phrase level only. Candidate positions:
   - step 0 of bar 1 of a phrase (sam), probability 0.25
   - the "anticipation" slot 1/8 before a phrase downbeat (last 8th of bar 4 or 8), probability 0.2
   - the landing point of a tihai or phase realignment, probability 0.5
   - the khali bar (bar 3 of 4) as a replacement for the Kick, probability 0.15
2. **Rate cap:** at most 1 Texture onset per 2 bars, at most 1 sounding at a time, and a minimum gap of `max(2 bars, dur_eff + 1 bar)`.
3. **Ducking:** while a Texture sounds, Hat and Shaker density × 0.7, and all lanes are ducked −2 dB with 200 ms release. Kick is not ducked.
4. **Truncation:** play from the slice start with ≥ 250 ms fade-out. If `dur_eff` > 2 bars, start at a random offset inside the slice (Akufen/Wishart-style excerpting) and play 1–2 bars only.
5. **Sample choice:** `random_weighted` with no-repeat window 3. Textures must not become a recognisable loop.
6. **Level:** velocity 0.4–0.65 so textures stay behind the grid.

### M6. Microtiming and the anchor/ornament split

- Anchors: jitter ≤ 2 ms, nudge from the groove template only.
- Support: jitter 3–6 ms.
- Ornaments: jitter 6–15 ms, pink drift (Burial-like "flicker").
- Polak-style uneven subdivision is applied as a **groove template** (deterministic), not as jitter.
- Seeded humanize keeps everything reproducible per preset seed.

### M7. Mutation guardrails

- Locked: anchor steps, loop lengths (unless the preset is Additive), tihai content.
- Mutable: ornament steps (resampled), alternative ranks, velocity spreads, Texture placement.
- `mutation_rate` = fraction of ornament steps resampled at each mutation point.
- At a timeline-drift mutation, at most one anchor stroke moves, by ±1 step, and only within the clave family (§A.1).

---

## Preset proposals

```yaml
name: "Standard Bell Ritual"
family: "Timeline"
tempo_hint: 122
swing: 50
bars_before_mutation: 8
mutation_rate: 0.2
lanes:
  - role: Rim
    generator: "fixed timeline: 12/8 standard bell X.X.XX.X.X.X (anchor, locked)"
    resolution: "1/8T"
    loop_steps: 12
    density: 0.58
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.8, spread: 0.08, accent_steps: [0, 7]}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.0
    sample_selection: "fixed"
    notes: "The bell is the reference that everything else is heard against. It stays fixed so the duple kick creates the 3-against-4 tension."
  - role: Kick
    generator: "four-on-floor, beat 3 at 0.85"
    resolution: "1/4"
    loop_steps: 4
    density: 0.95
    prob_floor_ceiling: [0.85, 1.0]
    velocity: {mean: 0.85, spread: 0.06, accent_steps: [0]}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.0
    sample_selection: "fixed"
    notes: "Duple pulse against the ternary bell. This is the African 4-beat foundation that the key pattern is built on."
  - role: Shaker
    generator: "triplet carpet with uneven SML timing (27:33:40 krakeb template)"
    resolution: "1/8T"
    loop_steps: 12
    density: 0.75
    prob_floor_ceiling: [0.35, 0.9]
    velocity: {mean: 0.45, spread: 0.18, accent_steps: [0, 3, 6, 9]}
    microtiming_ms: {jitter: 4, drift: "pink"}
    ratchet_prob: 0.03
    sample_selection: "round_robin"
    notes: "Polak-style non-isochronous subdivision gives a lilt that is neither straight triplet nor swung 16th. Round-robin cycle of 5."
  - role: Tom/Bell
    generator: "ornaments drawn from bell complement, weight 3x next to anchors"
    resolution: "1/8T"
    loop_steps: 24
    density: 0.2
    prob_floor_ceiling: [0.15, 0.5]
    velocity: {mean: 0.55, spread: 0.2, accent_steps: []}
    microtiming_ms: {jitter: 6, drift: "pink"}
    ratchet_prob: 0.03
    sample_selection: "by_metric"
    notes: "Master-drum-like calls in the gaps. A 24-step loop gives a 2-bar question/answer. Three pitch slots maximum, fixed by position."
```

```yaml
name: "Clave Family Drift"
family: "Timeline"
tempo_hint: 124
swing: 54
bars_before_mutation: 8
mutation_rate: 0.15
lanes:
  - role: Rim
    generator: "son clave anchor; timeline-drift mutation may move 4th/5th stroke to rumba/bossa/gahu variant"
    resolution: "1/16"
    loop_steps: 16
    density: 0.31
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.78, spread: 0.06, accent_steps: [0, 12]}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.0
    sample_selection: "fixed"
    notes: "Toussaint's six timelines differ by one stroke in the second half, so they mutate smoothly while the tresillo half stays fixed."
  - role: Kick
    generator: "beats 1 and 3, beat 2/4 at 0.3"
    resolution: "1/4"
    loop_steps: 4
    density: 0.65
    prob_floor_ceiling: [0.3, 1.0]
    velocity: {mean: 0.85, spread: 0.08, accent_steps: [0]}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.0
    sample_selection: "fixed"
    notes: "Sparse kick lets the clave carry the syncopation."
  - role: Hat
    generator: "cascara-like 8ths with ghost fill-ins on rests"
    resolution: "1/8"
    loop_steps: 16
    density: 0.6
    prob_floor_ceiling: [0.25, 0.85]
    velocity: {mean: 0.55, spread: 0.15, accent_steps: [0, 3, 6]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.05
    sample_selection: "by_velocity"
    notes: "Shell-pattern role. Velocity-driven choice of alternatives gives open/closed-like variation from found metal."
  - role: Texture
    generator: "phrase accent at anticipation slot (last 8th of bar 8)"
    resolution: "1/8"
    loop_steps: 64
    density: 0.03
    prob_floor_ceiling: [0.2, 0.4]
    velocity: {mean: 0.5, spread: 0.1, accent_steps: []}
    microtiming_ms: {jitter: 10, drift: "pink"}
    ratchet_prob: 0.0
    sample_selection: "random_weighted"
    notes: "Marks the 8-bar boundary where clave mutations happen."
```

```yaml
name: "Kotekan Dishes"
family: "Interlock"
tempo_hint: 118
swing: 50
bars_before_mutation: 4
mutation_rate: 0.3
lanes:
  - role: Tom/Bell
    generator: "polos = Euclid E(9,16) random rotation; pitch slots low/mid (telu)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.56
    prob_floor_ceiling: [0.7, 1.0]
    velocity: {mean: 0.62, spread: 0.12, accent_steps: [0, 8]}
    microtiming_ms: {jitter: 2, drift: "none"}
    ratchet_prob: 0.0
    sample_selection: "by_metric"
    notes: "Half of an interlock. On its own it sounds incomplete, which is the point."
  - role: Rim
    generator: "sangsih = NOT(polos); when polos drops a step, sangsih may take it (p 0.5)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.44
    prob_floor_ceiling: [0.7, 1.0]
    velocity: {mean: 0.6, spread: 0.12, accent_steps: []}
    microtiming_ms: {jitter: 2, drift: "none"}
    ratchet_prob: 0.04
    sample_selection: "round_robin"
    notes: "The composite stays a continuous 16th line whose timbre ownership flips. This is kotekan nyog cag made from kitchen clicks."
  - role: Kick
    generator: "pokok-like slow pulse: beats 1 and 3 only"
    resolution: "1/4"
    loop_steps: 4
    density: 0.5
    prob_floor_ceiling: [0.9, 1.0]
    velocity: {mean: 0.8, spread: 0.05, accent_steps: [0]}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.0
    sample_selection: "fixed"
    notes: "Kotekan runs 4x faster than the core melody. Here the kick is the slow core."
```

```yaml
name: "Clapping Phase"
family: "Phase"
tempo_hint: 126
swing: 50
bars_before_mutation: 6
mutation_rate: 0.0
lanes:
  - role: Rim
    generator: "fixed 12-step cell X X X . X X . X . X X ."
    resolution: "1/8T"
    loop_steps: 12
    density: 0.67
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.75, spread: 0.06, accent_steps: [0]}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.0
    sample_selection: "fixed"
    notes: "Reference voice."
  - role: Snare
    generator: "same cell, rotated +1 step every 6 bars (discrete phase, Clapping Music); back in unison after 12 rotations"
    resolution: "1/8T"
    loop_steps: 12
    density: 0.67
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.7, spread: 0.08, accent_steps: [0]}
    microtiming_ms: {jitter: 2, drift: "none"}
    ratchet_prob: 0.0
    sample_selection: "by_velocity"
    notes: "The process is the composition, so mutation_rate is 0. A 72-bar macro cycle gives the long form. Use a short, dry snare-type slice."
  - role: Kick
    generator: "four-on-floor"
    resolution: "1/4"
    loop_steps: 4
    density: 1.0
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.85, spread: 0.04, accent_steps: [0]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    sample_selection: "fixed"
    notes: "A straight duple pulse under a ternary phase process keeps it danceable."
```

```yaml
name: "Tape Drift (continuous phase)"
family: "Phase"
tempo_hint: 120
swing: 50
bars_before_mutation: 16
mutation_rate: 0.1
lanes:
  - role: Hat
    generator: "Euclid E(5,16) cell"
    resolution: "1/16"
    loop_steps: 16
    density: 0.31
    prob_floor_ceiling: [0.9, 1.0]
    velocity: {mean: 0.6, spread: 0.1, accent_steps: [0]}
    microtiming_ms: {jitter: 2, drift: "none"}
    ratchet_prob: 0.03
    sample_selection: "round_robin"
    notes: "Reference voice."
  - role: Shaker
    generator: "same cell; nudge offset +6 ticks per bar, wraps at 210 ticks then rotates one step (Piano Phase style)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.31
    prob_floor_ceiling: [0.9, 1.0]
    velocity: {mean: 0.55, spread: 0.12, accent_steps: []}
    microtiming_ms: {jitter: 2, drift: "none"}
    ratchet_prob: 0.02
    sample_selection: "round_robin"
    notes: "About 35 bars per step of drift. Flams turn into echoes and then into new syncopations, like Reich's tape loops."
  - role: Kick
    generator: "beats 1, 2, 3, 4 with beat 4 at 0.6"
    resolution: "1/4"
    loop_steps: 4
    density: 0.9
    prob_floor_ceiling: [0.6, 1.0]
    velocity: {mean: 0.85, spread: 0.05, accent_steps: [0]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    sample_selection: "fixed"
    notes: "Fixed grid that the drift is heard against."
```

```yaml
name: "Additive Woods"
family: "Additive"
tempo_hint: 128
swing: 52
bars_before_mutation: 4
mutation_rate: 0.0
lanes:
  - role: Tom/Bell
    generator: "Glass-style additive: loop length 3->4->5->6->7->8 every 4 bars, then subtractive back; new step gets a stroke at p 0.6"
    resolution: "1/16"
    loop_steps: 3
    density: 0.6
    prob_floor_ceiling: [0.8, 1.0]
    velocity: {mean: 0.6, spread: 0.12, accent_steps: [0]}
    microtiming_ms: {jitter: 2, drift: "none"}
    ratchet_prob: 0.02
    sample_selection: "by_metric"
    notes: "The cell's downbeat walks across the bar as the loop length grows. A 44-bar arc with no random mutation needed."
  - role: Kick
    generator: "four-on-floor"
    resolution: "1/4"
    loop_steps: 4
    density: 1.0
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.85, spread: 0.04, accent_steps: [0]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    sample_selection: "fixed"
    notes: "Reference."
  - role: Hat
    generator: "offbeat 8ths, ghost 16ths p 0.2"
    resolution: "1/16"
    loop_steps: 16
    density: 0.35
    prob_floor_ceiling: [0.2, 0.95]
    velocity: {mean: 0.5, spread: 0.15, accent_steps: [2, 6, 10, 14]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.05
    sample_selection: "round_robin"
    notes: "Minimal-techno glue. Five-alternative cycle against 4/4."
```

```yaml
name: "Krakeb Ambiguity"
family: "Timeline"
tempo_hint: 116
swing: 50
bars_before_mutation: 8
mutation_rate: 0.2
lanes:
  - role: Shaker
    generator: "triplet krakeb pattern X.xX.xX.xX.x with morphable SML timing (0:27:60 <-> straight triplet), morph LFO over 16 bars"
    resolution: "1/8T"
    loop_steps: 12
    density: 0.67
    prob_floor_ceiling: [0.6, 1.0]
    velocity: {mean: 0.55, spread: 0.15, accent_steps: [0, 6]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.02
    sample_selection: "round_robin"
    notes: "Gnawa-style interplay of triple and duple. Accents every 6 steps give a 'big 2' that both 6/8 and 4/4 readings agree on."
  - role: Kick
    generator: "quarters (shared by both meters)"
    resolution: "1/4"
    loop_steps: 4
    density: 0.9
    prob_floor_ceiling: [0.7, 1.0]
    velocity: {mean: 0.85, spread: 0.06, accent_steps: [0]}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.0
    sample_selection: "fixed"
    notes: "The beat both meters share. Ambiguity lives above it."
  - role: Hat
    generator: "duple 8ths p 0.5; dropped when shaker morph is fully ternary"
    resolution: "1/8"
    loop_steps: 8
    density: 0.5
    prob_floor_ceiling: [0.2, 0.8]
    velocity: {mean: 0.45, spread: 0.15, accent_steps: [1, 3, 5, 7]}
    microtiming_ms: {jitter: 4, drift: "pink"}
    ratchet_prob: 0.03
    sample_selection: "by_velocity"
    notes: "Pulls the ear toward 4/4 while the shaker pulls toward 6/8."
```

```yaml
name: "Tihai Cadence Minimal"
family: "Timeline"
tempo_hint: 125
swing: 55
bars_before_mutation: 4
mutation_rate: 0.25
lanes:
  - role: Kick
    generator: "four-on-floor; khali: bar 3 of 4 kick prob x0.3"
    resolution: "1/4"
    loop_steps: 16
    density: 0.85
    prob_floor_ceiling: [0.3, 1.0]
    velocity: {mean: 0.85, spread: 0.05, accent_steps: [0]}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.0
    sample_selection: "fixed"
    notes: "The 'empty' bar builds tension before the cadence."
  - role: Tom/Bell
    generator: "tihai event: p=3, g=2, lands on next phrase step 0; fires with prob 0.3 per 4-bar phrase"
    resolution: "1/16"
    loop_steps: 64
    density: 0.05
    prob_floor_ceiling: [0.3, 0.3]
    velocity: {mean: 0.7, spread: 0.05, accent_steps: []}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.0
    sample_selection: "fixed"
    notes: "Three identical repetitions landing on sam. Same sample all three times so the cadence reads. May exceed the density cap."
  - role: Rim
    generator: "Euclid E(5,16) ghost layer, ornaments only"
    resolution: "1/16"
    loop_steps: 16
    density: 0.3
    prob_floor_ceiling: [0.2, 0.7]
    velocity: {mean: 0.45, spread: 0.18, accent_steps: []}
    microtiming_ms: {jitter: 5, drift: "pink"}
    ratchet_prob: 0.08
    sample_selection: "random_weighted"
    notes: "Background chatter, suppressed while the tihai plays."
  - role: Texture
    generator: "on tihai landing (p 0.5) else phrase start (p 0.2)"
    resolution: "1/4"
    loop_steps: 16
    density: 0.03
    prob_floor_ceiling: [0.2, 0.5]
    velocity: {mean: 0.5, spread: 0.1, accent_steps: []}
    microtiming_ms: {jitter: 8, drift: "pink"}
    ratchet_prob: 0.0
    sample_selection: "random_weighted"
    notes: "Rewards the landing."
```

```yaml
name: "Polymeter 16/12/10 Kitchen"
family: "Polymeter"
tempo_hint: 127
swing: 52
bars_before_mutation: 15
mutation_rate: 0.2
lanes:
  - role: Kick
    generator: "four-on-floor"
    resolution: "1/16"
    loop_steps: 16
    density: 0.25
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.85, spread: 0.04, accent_steps: [0]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    sample_selection: "fixed"
    notes: "Kick stays at 16 (rule: at most two non-16 lanes)."
  - role: Rim
    generator: "E(3,12) dotted figure (4:3 cross)"
    resolution: "1/16"
    loop_steps: 12
    density: 0.25
    prob_floor_ceiling: [0.8, 1.0]
    velocity: {mean: 0.7, spread: 0.1, accent_steps: [0]}
    microtiming_ms: {jitter: 2, drift: "none"}
    ratchet_prob: 0.06
    sample_selection: "by_metric"
    notes: "Realigns every 3 bars."
  - role: Shaker
    generator: "E(4,10) with ghosts"
    resolution: "1/16"
    loop_steps: 10
    density: 0.4
    prob_floor_ceiling: [0.3, 0.9]
    velocity: {mean: 0.5, spread: 0.15, accent_steps: [0]}
    microtiming_ms: {jitter: 4, drift: "pink"}
    ratchet_prob: 0.03
    sample_selection: "round_robin"
    notes: "Realigns every 5 bars. With the Rim the full cycle is 15 bars, so mutation is set to 15."
  - role: Hat
    generator: "offbeat 8ths"
    resolution: "1/16"
    loop_steps: 16
    density: 0.25
    prob_floor_ceiling: [0.7, 1.0]
    velocity: {mean: 0.55, spread: 0.1, accent_steps: [2, 6, 10, 14]}
    microtiming_ms: {jitter: 2, drift: "none"}
    ratchet_prob: 0.04
    sample_selection: "round_robin"
    notes: "Grounds the polymeter in house syntax."
```

```yaml
name: "Quintuplet Rain (5:4)"
family: "Polyrhythm"
tempo_hint: 120
swing: 50
bars_before_mutation: 8
mutation_rate: 0.3
lanes:
  - role: Hat
    generator: "E(3,5) per beat at quintuplet 1/16 (168 ticks)"
    resolution: "1/16Q"
    loop_steps: 20
    density: 0.55
    prob_floor_ceiling: [0.4, 0.95]
    velocity: {mean: 0.5, spread: 0.18, accent_steps: [0, 5, 10, 15]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.02
    sample_selection: "round_robin"
    notes: "5 against 4. Short bright slices only (dur_eff <= 90 ms rule for fine tuplets)."
  - role: Kick
    generator: "four-on-floor"
    resolution: "1/4"
    loop_steps: 4
    density: 1.0
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.85, spread: 0.04, accent_steps: [0]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    sample_selection: "fixed"
    notes: "Reference."
  - role: Snare
    generator: "beat 2 and 4 at p 0.5, alternating with Rim"
    resolution: "1/4"
    loop_steps: 8
    density: 0.25
    prob_floor_ceiling: [0.5, 0.9]
    velocity: {mean: 0.7, spread: 0.12, accent_steps: [1]}
    microtiming_ms: {jitter: 3, drift: "none"}
    ratchet_prob: 0.0
    sample_selection: "by_velocity"
    notes: "A sparse backbeat makes the 5:4 shimmer above it read as groove."
```

```yaml
name: "Flicker (Burial/Akufen cut-up)"
family: "Found-sound"
tempo_hint: 132
swing: 58
bars_before_mutation: 4
mutation_rate: 0.4
lanes:
  - role: Kick
    generator: "2-step: step 0 and step 10, step 7 p 0.25"
    resolution: "1/16"
    loop_steps: 16
    density: 0.15
    prob_floor_ceiling: [0.25, 1.0]
    velocity: {mean: 0.85, spread: 0.08, accent_steps: [0]}
    microtiming_ms: {jitter: 2, drift: "none"}
    ratchet_prob: 0.0
    sample_selection: "fixed"
    notes: "Broken skeleton, not 4/4."
  - role: Snare
    generator: "steps 4 and 12, late-nudged +8 to +15 ms"
    resolution: "1/16"
    loop_steps: 16
    density: 0.13
    prob_floor_ceiling: [0.9, 1.0]
    velocity: {mean: 0.75, spread: 0.1, accent_steps: [12]}
    microtiming_ms: {jitter: 6, drift: "pink"}
    ratchet_prob: 0.0
    sample_selection: "by_velocity"
    notes: "Actress: a well-timed snare doesn't need hats around it."
  - role: Rim
    generator: "Akufen mode: every hit a different alternative + 0-40 ms start offset; random 16ths"
    resolution: "1/16"
    loop_steps: 16
    density: 0.55
    prob_floor_ceiling: [0.15, 0.7]
    velocity: {mean: 0.45, spread: 0.25, accent_steps: []}
    microtiming_ms: {jitter: 12, drift: "pink"}
    ratchet_prob: 0.1
    sample_selection: "random_weighted"
    notes: "Casings and clicks flickering across the surface, unquantised in feel. No-repeat window 2."
  - role: Texture
    generator: "phrase start p 0.3, random offset excerpt 1-2 bars"
    resolution: "1/4"
    loop_steps: 16
    density: 0.04
    prob_floor_ceiling: [0.3, 0.3]
    velocity: {mean: 0.45, spread: 0.1, accent_steps: []}
    microtiming_ms: {jitter: 15, drift: "pink"}
    ratchet_prob: 0.0
    sample_selection: "random_weighted"
    notes: "Rain/room bed fragments as atmosphere."
```

```yaml
name: "Static Party (Villalobos-long)"
family: "Found-sound"
tempo_hint: 123
swing: 56
bars_before_mutation: 32
mutation_rate: 0.08
lanes:
  - role: Kick
    generator: "four-on-floor"
    resolution: "1/4"
    loop_steps: 4
    density: 1.0
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.82, spread: 0.04, accent_steps: [0]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    sample_selection: "fixed"
    notes: "Static construction you can dance to."
  - role: Shaker
    generator: "16th carpet with accents on 3rd 16th of each beat"
    resolution: "1/16"
    loop_steps: 16
    density: 0.7
    prob_floor_ceiling: [0.3, 0.9]
    velocity: {mean: 0.45, spread: 0.2, accent_steps: [2, 6, 10, 14]}
    microtiming_ms: {jitter: 4, drift: "pink"}
    ratchet_prob: 0.03
    sample_selection: "round_robin"
    notes: "Variety comes from cycling 7 alternatives, not from pattern change."
  - role: Tom/Bell
    generator: "son-clave-derived 2-bar figure, ornament hits p 0.3, 3 pitch slots"
    resolution: "1/16"
    loop_steps: 32
    density: 0.18
    prob_floor_ceiling: [0.3, 1.0]
    velocity: {mean: 0.55, spread: 0.15, accent_steps: [0, 19]}
    microtiming_ms: {jitter: 4, drift: "pink"}
    ratchet_prob: 0.03
    sample_selection: "by_metric"
    notes: "Percussive 'voice' loop. Rank walk 1->2->3 over 32 bars (Wishart-style transformation path)."
  - role: Texture
    generator: "1 accent per 16 bars at anticipation slot"
    resolution: "1/8"
    loop_steps: 128
    density: 0.01
    prob_floor_ceiling: [0.5, 0.5]
    velocity: {mean: 0.5, spread: 0.1, accent_steps: []}
    microtiming_ms: {jitter: 10, drift: "pink"}
    ratchet_prob: 0.0
    sample_selection: "random_weighted"
    notes: "A rare event, like the horn sample that appears only a few times."
```

---

## Sources

- Bell pattern — https://en.wikipedia.org/wiki/Bell_pattern
- Kpanlogo — https://en.wikipedia.org/wiki/Kpanlogo
- Toussaint, Euclidean rhythms (Banff/BRIDGES) — https://cgm.cs.mcgill.ca/~godfried/publications/banff.pdf
- Toussaint, Bridges 2002 clave analysis — https://archive.bridgesmathart.org/2002/bridges2002-157.html
- Clave (rhythm) — https://en.wikipedia.org/wiki/Clave_(rhythm)
- Cáscara — https://www.soundbrenner.com/blogs/articles/cascara
- Partido alto — https://busterbirch.co.uk/rhythm-skills/the-brazilian-partido-alto-rhythm ; https://en.wikipedia.org/wiki/Partido_alto
- Tihai — https://en.wikipedia.org/wiki/Tihai
- Kotekan — https://en.wikipedia.org/wiki/Kotekan
- Phase shifting / Additive minimalism — https://musictheory.pugetsound.edu/mt21c/PhaseShifting.html ; https://musictheory.pugetsound.edu/mt21c/AdditiveMinimalism.html
- Gnawa music — https://en.wikipedia.org/wiki/Gnawa_music
- Polak, jembe non-isochronous subdivision (MTO 16.4) — https://www.mtosmt.org/issues/mto.10.16.4/mto.10.16.4.polak.php
- Ableton, asynchronous loops — https://makingmusic.ableton.com/asynchronous-or-polyrhythmic-loops
- Attack, polyrhythms — https://www.attackmagazine.com/technique/passing-notes/polyrhythms/
- Herbert PCCOM — https://prruk.org/personal-contract-for-the-composition-of-music-incorporating-the-manifesto-of-mistakes
- Herbert, Sound On Sound — https://www.soundonsound.com/people/matthew-herbert-sampling-pig-noises
- Herbert, Bandcamp Daily — https://daily.bandcamp.com/lists/matthew-herbert-guide
- Akufen *My Way* — https://blog.12edit.com/akufen-my-way
- Schaeffer typology (Godøy 2021) — https://www.frontiersin.org/journals/psychology/articles/10.3389/fpsyg.2021.672949/full
- Spectromorphology — https://en.wikipedia.org/wiki/Spectromorphology
- Wishart, Audible Design — https://trevorwishart.co.uk/audfull.html
- Burial *Untrue* — https://www.musicradar.com/artists/once-i-change-something-i-can-never-un-change-it-how-the-rigid-limitations-of-basic-audio-editing-software-were-key-to-the-magic-of-burials-greatest-album
- Four Tet, Sound On Sound — https://www.soundonsound.com/people/four-tet-kieran-hebden
- Actress, MusicRadar — https://www.musicradar.com/news/actress-interview
- Villalobos, RBMA interview — https://daily.redbullmusicacademy.com/2012/11/ricardo-villalobos-interview ; Fizheuer Zieheuer — https://en.wikipedia.org/wiki/Fizheuer_Zieheuer
- Round-robin / machine-gun effect — https://musicradar.com/tuition/tech/how-to-avoid-the-machine-gun-effect-using-round-robin-sampling-632302

**Gaps and verification flags:**
- The positions of shiko, soukous, bossa and gahu, the cáscara and the partido-alto grids are recalled or approximate [I]. Verify them against the Toussaint PDF and a percussion method book.
- TARTYP's full table is not covered here.
- Gnawa krakeb timing ratios were not found. The Polak jembe data is used as an analogue.
- Villalobos's field-recording practice is not documented in the sources reached.
