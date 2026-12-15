# 02 — The Minimal Genre Corpus

Track 2 of 5 · Stochastic minimal-beat generator, built on the Pullup Selecta engine (840 ticks per beat)

Scope: percussion only, using the analyser classes Kick, Snare, Hat, Rim, Tom/Bell, Shaker and Texture (Texture only for sparse noise accents). Tone is excluded.

**Evidence tags**
- **[S]** sourced: an interview, tutorial or academic text found during this research. The link is given inline.
- **[I]** inferred: my own synthesis from repertoire knowledge, listening conventions and production practice. Treat as hypotheses to check by ear.
- **[S/I]** a sourced fact extended by inference.

**Grid legend**
- `x` = hit (normal or accent)
- `X` = strong accent
- `o` = ghost (low velocity)
- `.` = rest
- `?` = probabilistic hit (see the prob column or the notes)

Grids are 16 steps unless labelled otherwise, and `|` marks the beats.

---

## 0. Cross-cutting reference: swing, timing and the engine

### 0.1 Swing conventions [S]
- Roger Linn's swing convention, which the MPC uses: swing delays every second 16th, and 50% is straight. [Attack Magazine / Roger Linn interview](https://www.attackmagazine.com/features/interview/roger-linn-swing-groove-magic-mpc-timing/) gives these reference points:
  - 54% loosens straight 16ths "without sounding like swing".
  - 66% is perfect triplet swing.
  - Most useful settings lie between about 50% and 70%.
- DAW conventions differ. A reader comment on Attack's [swing-in-DAWs article](https://www.attackmagazine.com/technique/passing-notes/daw-drum-machine-swing/) maps FL/Cubase 0% to Logic/MPC 50%, and FL 100% to roughly 66.6%. **Use the MPC convention throughout this product: 50 = straight.**
- Elektron users commonly step through 50/54/58/62/66/70 ([Elektronauts thread](https://www.elektronauts.com/t/simulating-the-808-909-mpc-groove/46824?page=3)). Forum lore only, but a good preset quantisation set. [S, weak]
- Richie Hawtin on *Consumed*: "the 909 shuffle … usually shuffle at number three", plus triplet delays for syncopation ([Sound On Sound, Classic Tracks: Plastikman 'Consumed'](https://www.soundonsound.com/techniques/classic-tracks-plastikman-consumed)). [S]
  - I could not source the exact percentage for 909 shuffle 3. Community estimates put the mid settings around 56–62%. Use **58%** as the "909 shuffle 3" preset value. [I]
- Attack's "Sub Zero Minimal Techno" beat recipe gives tempo 125–130 and swing 55–70%, noting that higher swing adds a "jacking feel" ([Attack](https://www.attackmagazine.com/technique/beat-dissected/sub-zero-minimal-techno/)). [S]
- Attack's Basic Channel-style dub techno recipe uses **no swing** at 145 BPM, an unusual tempo for that recipe ([Attack](https://www.attackmagazine.com/technique/beat-dissected/basic-channel-style-dub-techno/)). [S]
- Attack's "Spastik-style percussive techno" (Hawtin) uses "Manual" swing: individual notes are nudged at 127 BPM rather than given a global swing ([Attack](https://www.attackmagazine.com/technique/beat-dissected/spastik-style-percussive-techno/)). [S]
- RITMO's study of Norwegian EDM producers ([Danielsen et al., *Popular Music* 2023, "Shaping rhythm"](https://www.cambridge.org/core/product/BBC410F9849DB982AEBFACEA14D38F32/core-reader)) reports four practices: [S]
  - one producer keeps some subdivisions in a "pocket" of about 22–40% Ableton swing;
  - others shuffle individual sounds "by milliseconds either behind or ahead of the grid";
  - attack envelope and level change perceived timing: "loud sounds seem slow and soft sounds seem fast";
  - "her sound *is* her groove".

  **Implication for this engine:** velocity and the slice's attack sharpness should feed into perceived-timing compensation. [S/I]

### 0.2 Converting swing to engine ticks (840 PPQ) [I, arithmetic]
- A 16th is 210 ticks, and a pair of 16ths is 420 ticks.
- At swing s, the offbeat 16th lands at `s × 420` ticks from the pair start, so the delay is `(s − 0.5) × 420` ticks.

| swing % | delay (ticks) | ms @ 120 | ms @ 125 | ms @ 130 |
|---|---|---|---|---|
| 52 | 8.4 | 5.0 | 4.8 | 4.6 |
| 54 | 16.8 | 10.0 | 9.6 | 9.2 |
| 56 | 25.2 | 15.0 | 14.4 | 13.8 |
| 58 | 33.6 | 20.0 | 19.2 | 18.5 |
| 60 | 42.0 | 25.0 | 24.0 | 23.1 |
| 62 | 50.4 | 30.0 | 28.8 | 27.7 |
| 66 | 67.2 | 40.0 | 38.4 | 36.9 |

(1 tick at 125 BPM ≈ 0.571 ms.)

### 0.3 Minimal-wide principles [S unless marked]
- **Subtraction over addition.** Minimal was "forged not through addition, but subtraction". The spaces between notes were "elevated to the same importance as the notes themselves". Percussion can be as little as a kick and a hi-hat ([RBMA, Making of *Minimal Nation*](https://daily.redbullmusicacademy.com/2019/05/robert-hood-minimal-nation-track-by-track)).
- **Constant frame, variation in between.** Villalobos: club music is "a static rhythmical construction" with the variation happening "in between" ([RBMA interview](https://daily.redbullmusicacademy.com/2012/11/ricardo-villalobos-interview)). This maps directly onto a fixed kick lane plus stochastic upper lanes. [S/I]
- **Envelope as variation.** Daniel Bell built momentum by removing a hi-hat's decay and then restoring it ([15 Questions](https://15questions.net/interview/daniel-bell-dbx-cybersonik-about-early-inspiration-detroit-90s-and-less-more/), paraphrased). For our engine this means per-step decay/length modulation as a mutation target, not just on/off. [S/I]
- **Variation cadence.** Introduce small changes every 8–16 bars, vary micro-timing, velocity and pan, use brief drum mutes to "reset the groove", and drop the kick in places ([Samplesound minimal deep tech guide](https://www.samplesoundmusic.com/blogs/news/minimal-deep-tech-the-ultimate-guide-to-producing-stripped-back-grooves)). A single loop can run "four, six or even ten or more minutes" with no real breakdowns ([MusicRadar](https://www.musicradar.com/how-to/less-is-more-the-beginners-guide-to-minimal-dance-music)).
- **Odd phrase lengths.** MusicRadar's minimal-groove tutorial uses "two percussive white-noise hits in a sparse sequence three bars long", which creates unusual phrasing at 122 BPM ([MusicRadar](https://www.musicradar.com/how-to/how-to-create-a-minimal-drum-groove-in-your-daw)). This maps directly onto **Texture lanes with loop lengths of 48 steps (3 bars)**. [S]
- **Machine-clock drift as groove.** Hawtin values the slight tempo fluctuations between hardware boxes over plug-ins that are "all just following the same clock" ([SOS](https://www.soundonsound.com/techniques/classic-tracks-plastikman-consumed)). On *Sheet One*'s "Gak", "each one had its own processor and interpretation of timing" ([MusicRadar](https://www.musicradar.com/news/tech/classic-album-richie-hawtin-on-plastikmans-sheet-one-633433)). This justifies **per-lane slow drift** (pink/brown) rather than white jitter. [S/I]

---

## 1. Detroit minimal techno: Robert Hood, Daniel Bell, early Jeff Mills/Axis

**Sources**
- [RBMA *Minimal Nation* track-by-track](https://daily.redbullmusicacademy.com/2019/05/robert-hood-minimal-nation-track-by-track)
- [Daniel Bell, 15 Questions](https://15questions.net/interview/daniel-bell-dbx-cybersonik-about-early-inspiration-detroit-90s-and-less-more/)

**Tempo:** 128–138 BPM; *Minimal Nation*-era records sit around 130–135. [I] Hood consciously reacted against rave's "increasing tempos" and shelved one track for being too fast. [S]

**Kit and processing:** TR-909 bought from Gerald Donald, QY pocket sequencer, Juno and SH-101. No reverb, compression or effects at tracking. [S] The drums are dry and up front, with no room or tail. [S/I]

**Kick:** four-to-the-floor, "thundering". A signature move is **alternating higher- and lower-pitched kicks**. [S]

**Hats:** "ticking hi-hats". Ride cymbals are used for transitions. [S] Hats are usually closed 909 hats on offbeats, often plus 16ths with accent cycles. [I]

**Rims/claps:** sparse. A rim or clap on 2 and 4 is optional; often the only extra element is one looping stab-like perc. [I]

**Density:** very low. Often 3–4 lanes. [S]

**Variation:** "Take your time, and get into a groove, and get into a rhythm, and stick to it". The working title was "Axis Authorized Repetition" [S]. In practice: [I]
- mutes and returns over 16–32 bars;
- hat decay opening and closing (Daniel Bell) [S];
- open-hat swaps;
- ride enters at a transition point.

Hood's "One Touch" was punched in live "to put the human element back in". [S]

**Swing:** low to moderate, 50–56%. Detroit minimal mostly runs straight on the 909 grid. [I]

**Microtiming:** grid-tight. The humanity comes from hand-played mutes and accent changes, not from timing. [I]

**Dynamics:** the 909 accent is a binary step accent, so use two velocity levels, not a continuum. [I]

```
Hood-style "ticking" core (128-135)
         |1...|2...|3...|4...|
Kick     x...x...x...x...         alternate pitch: bar A low / bar B high (S)
Hat cl   ..x...x...x...x.         offbeat
Hat 16   xoxoxoxoxoxoxoxo         optional ticking layer, accent on 8ths
Rim      ....x.......x...  ?0.5   sometimes absent for 16-32 bars
Ride     ................         enters at transitions only (S)
```

```
Daniel Bell "Losing Control"-style (125-128): fewer sounds, decay as variation
Kick     x...x...x...x...
Hat      ..x...x...x...x.         decay param: closed -> open over 16 bars, then reset (S)
Clap     ....x.......x...
Perc     x..x..x.........         3-step motif against the 4/4 (I)
```

---

## 2. Plastikman / Richie Hawtin / M_nus

**Sources**
- [SOS Classic Tracks: *Consumed*](https://www.soundonsound.com/techniques/classic-tracks-plastikman-consumed)
- [MusicRadar on *Sheet One*](https://www.musicradar.com/news/tech/classic-album-richie-hawtin-on-plastikmans-sheet-one-633433)
- [Attack, Spastik-style beat](https://www.attackmagazine.com/technique/beat-dissected/spastik-style-percussive-techno/)

**Tempo:** 120–130 for *Sheet One* and the M_nus era. *Consumed* is slower and closer to 100–115 in feel. [I] Attack's Spastik recipe uses 127. [S]

**Two modes.**
1. ***Sheet One*/*Musik* (1993–94).** Acid and percussion jams recorded live in a 48-hour session. [S]
   - "Plasticity" uses "two types of claps and very small rimshots"; there "isn't much 909 on there". [S]
   - "Helikopter" uses 808/606 with double kicks, toms and snares. [S]
   - "Glob" uses delayed rimshots and Chicago-style hats. [S]
2. ***Consumed* (1998).** The 909 serves as a sequencer and triggers sampled kicks and XD-5 sounds. [S]
   - "909 shuffle … at number three", with triplet delays. [S]
   - "Cyclical five-note patterns, 12-note patterns" on Doepfer sequencers. [S]
   - 8- or 16-bar loops left running overnight, with effect mutes automated by MIDI. [S]
   - The ethos is "an album of feedback". [S]

**Kick:** often softer and lower in the mix than in Detroit techno. On *Consumed* it is a sub thud. [I] "Spastik" is a quarter-note kick whose low end is filtered for half of a 4-bar loop. [S]

**Hats:** "Spastik" uses a 16th closed-hat loop with raised velocity randomness, with the fourth 16th nudged late. [S] The open hat is **reversed** and hits "slightly before the end of every half-bar". [S] A reversed open hat maps onto Texture in this product. [I]

**Rims/claps:** the signature. Tiny rims with delay throws, and rimshot echoes in triplets. [S/I]

**Snare rolls:** "Spastik" uses **32nd-note 808 snare rolls** in which specific 32nds are delayed, and bar 3 of 4 adds an extra 32nd. [S] This maps to 1/32 resolution plus nudge and per-bar conditional trigs.

**Polymeter:** cycles of 5 and 12 steps against 16. [S]

**Variation:** [S]
- ride fill at the end of bar 2;
- ride on every kick in bars 3–4;
- extra 32nd in bar 3;
- 4-bar loop with a 2+2 structure.

**Microtiming:** hand-nudged, with clock drift between devices. [S]

**Dynamics:** velocity randomisation on hats. [S] The 32nd snare rolls run at a flat level; the sounds themselves carry the dynamics. [I]

```
"Spastik"-style (127, manual swing)
          |1...|2...|3...|4...|        (1/32 snare lane shown as 32 cells)
Kick      x...x...x...x...
Snare32   xxxxx.xxxxxxxxxxxxxxxx.xxxxxxxxxx    '.' = delayed 32nd (nudged +), bar 3 adds 1 extra (S)
HatCl     xxxxxxxxxxxxxxxx   step 4 of each beat nudged + (S)
RevOH     .......?.......?   just before half-bar (S)
Ride      ...............x   bar 2 only (S)
```

```
Consumed-style (approx. 108-115 feel, shuffle 3 ~ 58%)
Kick      x.......x.......         half-time-ish, soft
Rim       ..x..x....x..x..   with triplet delay throw (S)
Hat       ?.?.?.?.?.?.?.?.   p 0.3-0.6
Tom/Bell  5-step cycle  x.?..   (S: five-note cycles)
Texture   48-step swell
```

---

## 3. Basic Channel / Chain Reaction / dub techno

**Sources**
- [Wikipedia, Dub techno](https://en.wikipedia.org/wiki/Dub_techno)
- [Attack, Basic Channel-style](https://www.attackmagazine.com/technique/beat-dissected/basic-channel-style-dub-techno/)

**Tempo:** 110–125 is typical per Wikipedia. [S] Attack's recipe at 145 is an outlier. [S] Classic Basic Channel/Maurizio cuts run about 120–130, Chain Reaction about 118–128, and DeepChord/Echospace 110–120. [I]

**Kick:** four-to-the-floor, soft and round, with low-passed attack. [S/I]

**Hats:** off-beat open hat with lows removed and highs boosted. [S] Hats often go through the delay. [I] The real hat activity is the **delay-smeared** offbeat and 16th hiss. [I]

**Snare:** an 808 snare "on every other downbeat", layered with a pitched-up bit-reduced clap. [S] Often absent, or a rim on 4 only. [I]

**Percussion:** a four-hit loop with "a couple hits exactly on offbeat 16th notes". [S]

**Density:** low, but the effects make it sound dense. Our engine has no delay, so emulate it with **low-velocity echo ghosts** at dotted-8th intervals (+3 steps) and triplet intervals. [I]

**Swing:** none, or very small (50–53%). [S/I]

**Microtiming:** grid-tight hits; delay feedback provides the smear. [I]

**Dynamics:** narrow velocity ranges, and everything sits back in the mix. Use the Texture class for vinyl and hiss-like swells. [I]

**Variation:** "sparse chord progressions that change subtly over time", "slowly developing" ([Wikipedia](https://en.wikipedia.org/wiki/Dub_techno)). [S] Percussion changes are glacial: new perc after 32–64 bars. [I]

```
Dub techno (120-125)
         |1...|2...|3...|4...|
Kick     x...x...x...x...
HatOpen  ..x...x...x...x.
HatEcho  .....o.....o..o.    'echo ghosts' at +3 steps (dotted 8th), v 0.2-0.35 (I)
Rim      ............x...  ?  every other bar (I)
Shaker   ?o?o?o?o?o?o?o?o    p 0.3, v 0.25, hiss layer (I)
Texture  ~~~~ 64-step swell, p 0.25 per 16 bars
```

---

## 4. Clicks & cuts: Mille Plateaux, Raster-Noton, Alva Noto, early Pole

**Sources**
- [Cascone, "The Aesthetics of Failure"](https://asmir.info/lib/Aesthetics%20of%20Failure.htm)
- [SOS on Alva Noto](https://www.soundonsound.com/people/alva-noto?amp)
- [Microhouse, Wikipedia](https://en.wikipedia.org/wiki/Microhouse)

**Aesthetic:** glitches, clipping, aliasing and quantisation noise used as material. Curtis Roads' "microsound". [S] Microhouse also "replaces typical kick drums and hi-hats with clicks, static, glitches and small bits of noise". [S]

**Tempo:** 4/4 tracks on *Clicks & Cuts* (Mille Plateaux, 2000–) range 110–130. Raster-Noton club material such as Alva Noto *Uni* and Byetone runs 120–135. Some pieces are beatless. [I]

**Grid:** Carsten Nicolai uses "sine waves and sharp rhythmic pulses", now prefers "unsynchronised stuff", and says "less can indeed be more". [S] Two modes follow from this: [I]
- **hyper-grid.** Machine-exact 16ths and 32nds with sub-1 ms jitter, many identical clicks, dynamics only from on/off patterns.
- **unsynced.** A drifting click lane with its own period.

**Kick:** a short sine-blip kick. The kick can be omitted and **implied** by a click on the beat. [I]

**Hats:** replaced by clicks or static bursts. **Use Rim/Hat slices shortened to 5–20 ms** and Texture slices gated very short. [I]

**Rhythm language:** 32nd-note click bursts (ratchets), on/off binary patterns read as data, and Euclidean-like distributions. Long silences followed by sudden density. [I]

**Swing:** none (50%). [I]

**Microtiming:** 0 jitter for the hyper-grid mode, or a deliberately detuned lane (a polymetric loop length such as 17 or 15 steps for unsynced drift). [I]

**Dynamics:** flat. Accents come from timbre and click length rather than level. [I]

```
Hyper-grid click minimal (126)
          |1...|2...|3...|4...|
Kick      x.......x..x....      sine blip, sparse/irregular (I)
Click A   x.x.xx.x.x.xx.x.      binary "data" pattern, all v=0.7
Click B   ................ xx  32nd ratchet on last 16th, p 0.3
Static    .....?.......?..      Texture gated 10ms
Rim       loop 15 steps: x......x...x...   drifts against 16 (I)
```

---

## 5. Microhouse: Akufen, Isolée, Kompakt, Farben/Jan Jelinek, Luomo

**Sources**
- [Wikipedia, Microhouse](https://en.wikipedia.org/wiki/Microhouse)
- [Ableton interview, Akufen](https://www.ableton.com/en/blog/akufen/)

**Tempo:** about 115–130 BPM. [S] The sweet spot is 122–126. [I]

**Sound sources:** Akufen samples "hours of radio airwaves" and cuts them into "fractions of seconds". [S] He assembles them "like a puzzle, or a collage". [S] He likes "the error margin and the unexpected factor". [S] His kicks are layered radio noises; a 909 kick attack sits over "a door slamming or a footstep on a wooden stair". [S]

**This is the closest stylistic match to our field-recording-sliced kit.** [I]

**Kick:** four-to-the-floor, often short and dry. House-y, but small. [S/I]

**Hats:** a swung offbeat hat plus 16th micro-shakers. "Dry and funky" sections versus "warmer and deeper" ones. [S] Swing is house-level, 56–62% (MPC). [I]

**Rims/perc:** microsamples act as perc. They are **non-repeating** collage hits placed on random 16ths at low probability, with a different slice per hit. [S/I]

**Density:** medium. Many tiny events, each very short. [I]

**Variation:** "never static, always moving". "Everything is loop based". [S] Per-step slice-randomisation (round-robin across the class pool) is essential. [I]

**Microtiming:** house-swung, plus small jitter on collage hits (±5–8 ms). [I]

**Dynamics:** wide velocity on the micro hits (0.2–0.8), steadier on kick and hat. [I]

```
Akufen/Isolée-style microhouse (124, swing 58-60)
          |1...|2...|3...|4...|
Kick      x...x...x...x...
Clap/Snr  ....x.......x...        sometimes only beat 4 (I)
Hat       ..x...x...x...x.
Shaker    oxoooxoooxooooxo        swung, wide vel
Micro A   ?..?.?..?..?.?..        p 0.25-0.45, new slice each hit (round robin)
Micro B   .?...?.?..?...?.        Rim/Tom-Bell pool
```

---

## 6. Perlon / Villalobos / Zip / Dandy Jack: "Perlonized" minimal house

**Sources**
- [RBMA Villalobos interview](https://daily.redbullmusicacademy.com/2012/11/ricardo-villalobos-interview)
- [Attack breakdown of "Dexter"](https://www.attackmagazine.com/technique/the-breakdown/ricardo-villalobos-dexter/)
- [Wikipedia, Perlon](https://en.wikipedia.org/wiki/Perlon)

**Label:** Perlon was founded in Frankfurt in 1997 by Zip (Thomas Franzmann) and Markus Nikolai. Its sound is "minimal techno and tech house". Artists include Villalobos, Dandy Jack, Baby Ford, Akufen and Luciano. [S]

**Tempo:** "Dexter" is 129 BPM. [S] The label generally runs 120–128, and Villalobos often plays slower, around 118–124. [I]

**Latin-percussion lineage:** Villalobos was a child conga player, and at Latin American gatherings "if they bring the percussion instruments and the voice" that is a whole party. [S] He references waltz, trio, 5/4 and 7/8 meters. [S] So expect conga- and bongo-like tom/bell patterns: the clave, the 3-3-2 tresillo, and 6-against-4 cross-rhythm. [S/I]

**"Dexter":** [S]
- soft, warm, electro-style kick, four-to-the-floor;
- a **second higher-pitched kick** plays "a different rhythm around the main downbeats";
- closed 8th hats only "at various points";
- micro-percussion (shakers);
- a "duck"-like pitched open-hat noise;
- distorted claps;
- elements enter and leave at different stages.

**Variation:** long arcs over 10–15+ minute tracks. Elements fade in and out independently on non-aligned cycles. [S/I]

**Swing:** moderate, 54–60%. The groove comes mostly from tom/bell placement against the grid and from micro-nudges, more than from global swing. [I]

**Microtiming:** loose, "played" feel. Late congas (+5–15 ms) and early shakers. [I]

**Dynamics:** **very wide** velocity on percussion (0.15–0.9) with conga-like accent cycles. The kick is soft. [I]

```
Villalobos-style "Dexter" frame (126-129)
          |1...|2...|3...|4...|
Kick1     x...x...x...x...         soft
Kick2     .......x.x.....?         higher pitch, around downbeats (S), p-gated
Hat8      ..x...x...x...x.   ?     present only some sections (S)
Shaker    xoooxooxoooxoxoo         wide velocity, slight early push
Tom/Bell  x..x..x...x.x...         tresillo + 2 = "bossa"/clave-ish (I)
Tom/Bell2 loop 12 (1/16T feel) 6-against-4 bongo line (I)
Clap      ....x.......x...  ?0.4   distorted (S)
```

```
Perlon "dry tool" (Zip/Baby Ford flavour) (I)
Kick      x...x...x...x...
Rim       ..x..x..x..x..x.         loop 15 -> slips 1 step each bar
Hat       oxoooxoooxoooxoo
Tom       .........x......   ?0.3
```

---

## 7. Romanian minimal ("rominimal"): Rhadoo, Petre Inspirescu, Raresh, Priku, Cezar

**Source:** [Beatportal, "The New Rise of Minimal"](https://www.beatportal.com/features/minimal-techno-romanian-berlin-bar25-paris/)

**Character:** "a loopy, drawn-out style of minimal techno". "An even more introspective and stripped-down style" than Berlin minimal. Raresh is "always groovy". Sets "sustain itself past any regular human metric of endurance". Sunwaves festival is "ground zero". [S]

**Tempo:** 120–126. Often 122–124, and long tracks of 8–12 minutes. [I]

**Kick:** four-to-the-floor, round and slightly long. Common variations: [I]
- **dropped kicks**: one beat missing every 4th or 8th bar;
- a skipped kick on beat 3 for a 1-bar breath;
- a short kick doubled on the 16th before beat 1 ("a-1").

**Hats:** in practice the **shaker** is the backbone, not the hat. Rolling 16th shakers carry a velocity contour that rises toward each offbeat. A swung closed hat sits on offbeats. [I]

**Rims/perc:** **the defining feature.** [I]
- small rims, woodblocks and toms in syncopated two-bar call-and-response phrases;
- frequent use of 1/16T and 1/8T percussion lines against straight 16ths;
- 3-step and 5-step micro-loops.

**Swing:** 55–62%. Hats and shakers are swung while the kick stays straight. [I]

**Variation:** almost entirely by **probability and dropouts**. A perc phrase plays 60–85% of the time and different elements drop out per 8 bars; nothing is "introduced", it surfaces. [I] This is the best possible fit for a probabilistic engine. [I]

**Microtiming:** soft. ±3–6 ms jitter on perc, and shakers slightly ahead (−3 ms). [I]

**Dynamics:** **very low average velocity** on percussion (0.3–0.6), so the kick dominates and the perc stays "far away". [I]

```
Rominimal rolling (123, swing 58)
          |1...|2...|3...|4...|
Kick      x...x...x...x...         bar 8: x...x.......x... (drop beat 3) (I)
Shaker    oooxoooxoooxooox         ramp vel to offbeat, swung
Hat       ..?...x...?...x.         offbeat, p 0.7 on 1st/3rd
Rim       ......x..x....?.         2-bar phrase, bar B: ...x..x.....x..? (I)
Tom/Bell  1/16T loop 9:  x..x....x   (3 against 4 drift) (I)
Clap      ............x...  ?0.35  only on 4, sparse
```

---

## 8. Minimal deep tech / minimal tech house (2010s–2020s club minimal)

**Sources**
- [Samplesound guide](https://www.samplesoundmusic.com/blogs/news/minimal-deep-tech-the-ultimate-guide-to-producing-stripped-back-grooves)
- [MusicRadar minimal groove](https://www.musicradar.com/how-to/how-to-create-a-minimal-drum-groove-in-your-daw)

**Tempo:** "Typically ranges between 120–126 BPM". [S] MusicRadar's example runs at 122. [S]

**Kick:** "punchy, short kick—clean and centered". [S] A **kickless break** every 16–32 bars is idiomatic. [S]

**Hats:** closed 909-style hats on offbeats with subtle reverb. [S] "Closed hats, shakers and soft percs … forward momentum". [S]

**Snare/clap:** soft claps on 2 and 4, nudged slightly off-grid. [S]

**Perc:** "knocks, clunks and fizzy noises" grooving around straight hats. [S] Includes the **3-bar noise-hit sequence**. [S]

**Variation:** "shift clap or hat positions slightly every few bars". [S] Micro-variations in velocity, timing and pan. [S] "Small sonic changes every 8–16 bars". [S] Mute automation to "reset the groove". [S]

**Swing:** 54–60%. [I]

**Microtiming:** claps late by +5–10 ms (laid-back). [S/I]

**Dynamics:** moderate, with clear accents. [I]

```
Minimal deep tech (124)
          |1...|2...|3...|4...|
Kick      x...x...x...x...         kick lane muted for 1 bar every 16 (p 0.5)
Clap      ....x.......x...         +6ms late
Hat       ..x...x...x...x.
Shaker    xoxoxoxoxoxoxoxo
Knock     ...x.....x....x.   ?     shift 1 step every 4 bars (S: "shift positions")
NoiseHit  48-step loop: hits at 11, 30  (S: 3-bar sequence)
```

---

## 9. Berlin and Japanese minimal

### 9a. Berlin minimal (M_nus, Cocoon-adjacent, Bpitch, 2003–2009)

**Tempo:** 124–130. [I]

**Grid:** sharply quantised and digital-clean. Many tracks centre on **one bouncy syncopated perc hook** plus a clicky kick and rim. Signature: **"clicky" 16th hats and rim offbeats**, and the "ping-pong" perc. [I] The Spastik recipe [S] sits at the extreme end of this family.

**Swing:** 50–56. [I]

**Variation:** filter and decay sweeps more than pattern changes. In our engine, emulate this with velocity ramps and decay mutation. [I]

### 9b. Japanese minimal (Fumiya Tanaka, DJ Nobu, So Inagawa, Masafumi Take, Wata Igarashi)

**Character:** Nobu's style has "great delicacy … much focus on the details of mixing, the opposite of the Berlin style". Elsewhere it is described as "almost mechanically well-produced, with a quiet intensity", with "elongated grooves" ([DJ Mag](https://djmag.com/content/meet-artists-shaping-japan%E2%80%99s-vital-techno-underground)). [S] Fumiya Tanaka has a long Perlon/Sushitech association as a DJ. [I]

**Tempo:** 125–132. [I]

**Kick:** steady and light. [I]

**Hats:** tight and very regular. [I]

**Perc:** small "metallic" bell and tom details, often in 5- or 7-step cycles. [I]

**Swing:** straight to slight (50–54). [I]

**Microtiming:** precise. Under ±2 ms. [I]

**Dynamics:** narrow but finely graded, with many velocity steps of small amplitude. [I]

**Variation:** extremely slow. One element changes per 32 bars. [I]

```
Japanese "delicate" minimal (128)
          |1...|2...|3...|4...|
Kick      x...x...x...x...
Hat       .xx..xx..xx..xx.   v: .5 .3  (tight pair, I)
Bell      loop 7:  x..x.x.        quiet, v 0.35
Rim       loop 5:  x.?..          v 0.4
Texture   64-step, one swell at step 48
```

---

## 10. Polymetric / IDM-adjacent techno: Monolake, Kangding Ray, Raster-Noton club, Ø [Phase]/Function adjacency

**Sources**
- [CDM conversation with Robert Henke](https://cdm.link/2010/02/25/a-conversation-with-robert-henke-silence-technology-and-process/)
- [Quietus, Kangding Ray](https://thequietus.com/?p=16880)
- [RBMA, Kangding Ray](https://daily.redbullmusicacademy.com/2015/12/kangding-ray-interview)

**Henke:**
- His Monolake PX-18 sequencer expands "a one bar loop into something that repeats in longer cycles". [S]
- He contrasts "totally straight 16th grooves with material" that sits off the grid. [S]
- "I move notes by hand". [S]
- Uses an arpeggiator "not synced to song time" whose rate is ridden on a slider. [S]

**Kangding Ray:** describes his process as "mainly subtractive", "carving and carving until I find the essence". [S] The *Cory Arcane* era is "violent … modular techno, straight, raw". [S]

**Tempo:** Monolake runs 125–135. Kangding Ray's techno runs 125–135, sometimes with half-time feel. [I]

**Kick:** four-to-the-floor or broken. Kangding Ray often uses **displaced and broken kicks**: beat 1, the "a" of 2 and beat 4. [I]

**Hats:** straight 16ths, often noise-based. [I]

**Perc:** the core idea is **cycles of 3, 5, 7, 9, 11 and 13 steps over a 16-step kick**. For example, a 3-step rim cycle realigns with the bar every 3 bars, and a 5-step cycle every 5 bars. [S/I] Ties directly to the Pullup Selecta per-pad loop length. [I]

**Swing:** none on the straight layer. Off-grid material is placed by hand. [S]

**Microtiming:** one lane perfectly quantised and one deliberately nudged (+10–25 ms) or unsynced. [S/I]

**Dynamics:** metallic accents with a wide dynamic range, plus Texture swells. [I]

**Variation:** emerges from the polymeter itself, so **mutation_rate can stay low**. [I]

```
Monolake-style polymeter (130)
          |1...|2...|3...|4...|
Kick      x...x...x...x...
Hat16     xxxxxxxxxxxxxxxx         straight, vel LFO 0.4-0.7
Rim  L=3  x..x..x..x..x..x|..x..   (realigns every 3 bars)
Bell L=5  x...?x...?x...?x|...?
Tom  L=7  x..x...x..x...x.|..x...  (7-step: euclid(3,7))
Texture   L=44 (11 beats) gated noise burst at step 0
```

```
Kangding Ray-style broken (128)
Kick      x.....x...x.....   + ghost kick ........o.....
Snare     ........x.......   heavy, sometimes beat 3 half-time
Hat       x.x.x.x.x.x.x.x.   noisy 8ths
Rim L=5   x..?.
```

---

## 11. Minimal UK / bass crossover: Hessle Audio, Pearson Sound, Livity Sound, Objekt

**Sources**
- [Quietus, Pearson Sound](https://thequietus.com/?p=9942)
- [Bleep Livity Sound spotlight](https://bleep.com/livity-sound-label-spotlight?lang=de)

**Character:** Pearson Sound has "clustered kicks and claps", "tumbling percussion and clipped phrasing", and a "consistently reductionist" approach. His warning: "There's a conflict between detail and ending up being fidgety." Also: "five minutes of a sixteen bar loop it would probably get quite boring". [S]

Livity Sound percussion is "taut, dry" with chattering hats, and drums that "pause at odd moments or deviate on a surprise left turn". It reads like "a club track using only elements of a modest size", drawing on dubstep, garage, grime, dub techno and Detroit minimal. [S]

**Tempo:** 128–140. Hessle and Livity often sit around 130–135, and dubstep-derived material at 140. [S/I]

**Kick:** **not** four-to-the-floor. [I]
- 2-step patterns: beat 1, the "a" of 2, beat 3½.
- Kick clusters: two to three kicks bunched within 1/8.
- Sudden gaps.

**Snare/clap:** beat 3 (half-time at 140) or 2 and 4 with displaced claps. Clap clusters. [S/I]

**Hats:** chattering, garage-swung 16ths. **Swing 58–66%**: garage swing is heavier than techno's. [I]

**Perc:** tom/bell "tumbling" triplet lines. [S/I]

**Variation:** "deviate on a surprise left turn". Single-bar pauses and fills at p ≈ 0.1 per bar. [S/I]

**Microtiming:** garage-style late snares (+5–10 ms). [I]

**Dynamics:** punchy, with large accent contrasts. [I]

```
Hessle/Livity-style (132, swing 62)
          |1...|2...|3...|4...|
Kick      x.....x...x.x...         clustered/2-step (I)
Clap      ....x.......x.x.         clustered claps (S)
Hat       .ox.oxx.ox.xoxx.         chattering, swung
Tom/Bell  1/8T loop 6: x.xx.x  tumbling (S/I)
Rim       ?......?.......?
```

---

## 12. Variation strategies over 8–64 bars (engine mapping)

| Strategy | Idiom source | Engine mapping |
|---|---|---|
| Kick pitch alternation (bar A/B) | Hood [S] | Two Kick slices in round-robin, `cond: 1:2 / 2:2` |
| Decay open/close | Daniel Bell [S] | Per-step length mutation, 16-bar ramp |
| Element in/out on independent cycles | Villalobos "Dexter" [S] | Lane mute probability per 8 bars; non-aligned `bars_before_mutation` per lane |
| Kickless bar every 16–32 | Deep tech [S] | Kick lane `cond: 16:16` mute, p 0.5 |
| Shift perc position every few bars | Deep tech [S] | Mutation op `rotate ±1` |
| 3-bar sparse noise sequence | MusicRadar [S] | Texture lane, `loop_steps 48` |
| 5- and 12-step cycles | Hawtin *Consumed* [S] | `loop_steps 5` and `loop_steps 12` |
| Extra 32nd in bar 3 of 4 | Spastik [S] | `cond: 3:4` ratchet |
| Ride fill at end of bar 2 | Spastik [S] | `cond: 2:4`, last step |
| Prime-length perc cycles | Monolake [S/I] | `loop_steps 3/5/7/11/13` |
| Surface/submerge by probability | Rominimal [I] | `prob_floor_ceiling`, slowly walking within range |
| Collage, a new slice every hit | Akufen [S] | Slice round-robin with random pick per hit |
| Echo ghosts (no FX) | Dub techno [I] | Ghost copies at +3 steps (dotted 8th), v × 0.35 |

**Mutation ops I recommend** [I]
- `drop(step)`, `add(step, ghost)`
- `rotate(±1)`
- `swap_slice`
- `decay_walk`
- `density_walk(±0.05)`
- `prob_walk(±0.1)`
- `mute_lane(bars=1)`

All ops should be seeded. Under minimal rules, **a single mutation event changes at most 1–2 lanes**.

---

## 13. Tempo, swing and density summary

| Style | BPM | Swing (MPC %) | Density (events per bar, all lanes) | Jitter | Evidence |
|---|---|---|---|---|---|
| Detroit minimal (Hood/Bell) | 128–135 | 50–56 | 12–24 | <2 ms | S tempo/feel, I numbers |
| Plastikman / M_nus | 120–130 (*Consumed* about 110) | 58 ("909 shuffle 3") or manual | 10–40 (32nd rolls) | hand nudges | S |
| Dub techno | 110–125 | 50–53 | 10–20 + echo ghosts | <2 ms | S tempo/swing |
| Clicks & cuts | 110–130 | 50 | 6–40 (bursty) | 0, or drifting lane | I |
| Microhouse | 115–130 | 56–62 | 20–35 small events | ±5–8 | S tempo |
| Perlon / Villalobos | 118–129 | 54–60 | 20–35 | ±5–15 (perc late) | S tempo (Dexter 129) |
| Rominimal | 120–126 | 55–62 | 18–30, low velocity | ±3–6 | I |
| Minimal deep tech | 120–126 | 54–60 | 20–30 | clap +5–10 | S tempo |
| Berlin minimal | 124–130 | 50–56 | 16–28 | <3 | I |
| Japanese minimal | 125–132 | 50–54 | 14–24 | <2 | I |
| Polymetric (Monolake/KR) | 125–135 | 50 + nudged lane | 16–30 | one lane +10–25 | S/I |
| UK minimal / bass | 128–140 | 58–66 | 18–30 | snare +5–10 | I |

---

## 14. Preset proposals

**Generator conventions**
- `probmap` lists **one value per step of `loop_steps`**, so it is not always 16 values.
- Resolution notation:
  - `1/16T` = 16th triplet
  - `1/8T` = 8th triplet
  - `1/16Q` = 16th quintuplet
  - `1/32`
- Velocity is 0–1, and `accent_steps` are 0-indexed.
- `drift` takes `none` / `white` / `pink` / `brown`.
- The `cond` field follows the Pullup Selecta convention `n:m` (play on the n-th of every m loops) and appears only in notes.

### 14.1 Detroit minimal

```yaml
name: "Axis Tick"
family: "Detroit minimal techno (Hood)"
tempo_hint: 132
swing: 52
bars_before_mutation: 16
mutation_rate: 0.15
lanes:
  - role: Kick
    generator: "fixed('x...x...x...x...x...x...x...x...')"
    resolution: "1/16"
    loop_steps: 32
    density: 1.0
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.9, spread: 0.03, accent_steps: [0, 16]}
    microtiming_ms: {jitter: 0.5, drift: "none"}
    ratchet_prob: 0.0
    notes: "32-step loop with two Kick slices round-robin per bar = Hood's alternating high/low kick pitch (sourced). Never mutates."
  - role: Hat
    generator: "fixed('..x...x...x...x.')"
    resolution: "1/16"
    loop_steps: 16
    density: 1.0
    prob_floor_ceiling: [0.95, 1.0]
    velocity: {mean: 0.75, spread: 0.05, accent_steps: [2, 10]}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.0
    notes: "Ticking offbeat. Mutation target = slice decay walk (Daniel Bell's close/open hat trick)."
  - role: Hat
    generator: "probmap([0.6,0.15,0,0.15,0.6,0.15,0,0.15,0.6,0.15,0,0.15,0.6,0.15,0,0.15])"
    resolution: "1/16"
    loop_steps: 16
    density: 0.4
    prob_floor_ceiling: [0.0, 0.8]
    velocity: {mean: 0.35, spread: 0.1, accent_steps: []}
    microtiming_ms: {jitter: 1.5, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Quiet 16th ticker that surfaces and recedes; floor 0 lets it vanish for 16 bars."
  - role: Rim
    generator: "fixed('....x.......x...')"
    resolution: "1/16"
    loop_steps: 16
    density: 0.6
    prob_floor_ceiling: [0.0, 1.0]
    velocity: {mean: 0.6, spread: 0.08, accent_steps: [12]}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.0
    notes: "Backbeat rim that is either fully present or absent for long stretches (mute-style mutation, not per-hit randomness)."
  - role: Tom/Bell
    generator: "fixed('x..x..x.........')"
    resolution: "1/16"
    loop_steps: 16
    density: 0.5
    prob_floor_ceiling: [0.0, 1.0]
    velocity: {mean: 0.55, spread: 0.1, accent_steps: [0]}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.0
    notes: "Ride/transition slot: at mutation boundaries this lane enters for 1-2 bars (Hood uses rides for transitions)."
```

### 14.2 Plastikman

```yaml
name: "Spastik Lattice"
family: "Plastikman / M_nus percussive"
tempo_hint: 127
swing: 50
bars_before_mutation: 4
mutation_rate: 0.3
lanes:
  - role: Kick
    generator: "fixed('x...x...x...x...')"
    resolution: "1/16"
    loop_steps: 16
    density: 1.0
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.85, spread: 0.02, accent_steps: [0]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Quarter kick; real track filters its lows in bars 1-2 of 4 (sourced) -> use a thinner Kick slice for cond 1:4,2:4."
  - role: Snare
    generator: "probmap([1,1,1,1,1,0.85,1,1,1,1,1,1,1,0.85,1,1,1,1,1,1,1,0.85,1,1,1,1,1,1,1,0.85,1,1])"
    resolution: "1/32"
    loop_steps: 32
    density: 0.9
    prob_floor_ceiling: [0.7, 1.0]
    velocity: {mean: 0.45, spread: 0.05, accent_steps: [0, 16]}
    microtiming_ms: {jitter: 0.5, drift: "none"}
    ratchet_prob: 0.0
    notes: "Continuous 32nd roll; steps 5 and 21 get nudge +40 ticks (sourced 'delayed sixth 32nd'); cond 3:4 adds extra 32nd after downbeat."
  - role: Hat
    generator: "fixed('xxxx')"
    resolution: "1/16"
    loop_steps: 4
    density: 1.0
    prob_floor_ceiling: [0.9, 1.0]
    velocity: {mean: 0.55, spread: 0.18, accent_steps: [0]}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.0
    notes: "Quarter-bar hat loop with velocity random (sourced); step 3 nudged late to lock to the delayed snare 32nd."
  - role: Texture
    generator: "fixed('.......x.......x')"
    resolution: "1/16"
    loop_steps: 16
    density: 0.5
    prob_floor_ceiling: [0.3, 0.8]
    velocity: {mean: 0.3, spread: 0.1, accent_steps: []}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Stands in for the reversed open hat just before each half-bar (sourced); quiet (-36 dB in the original)."
  - role: Tom/Bell
    generator: "fixed('...............................x................................')"
    resolution: "1/16"
    loop_steps: 64
    density: 1.0
    prob_floor_ceiling: [0.8, 1.0]
    velocity: {mean: 0.5, spread: 0.05, accent_steps: []}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.0
    notes: "Ride fill at end of bar 2 of 4 (sourced); place hit at step 31 of 64-step loop."
```

```yaml
name: "Consumed Feedback"
family: "Plastikman (Consumed era)"
tempo_hint: 112
swing: 58
bars_before_mutation: 16
mutation_rate: 0.1
lanes:
  - role: Kick
    generator: "fixed('x.......x.......')"
    resolution: "1/16"
    loop_steps: 16
    density: 1.0
    prob_floor_ceiling: [0.9, 1.0]
    velocity: {mean: 0.7, spread: 0.05, accent_steps: [0]}
    microtiming_ms: {jitter: 2, drift: "brown"}
    ratchet_prob: 0.0
    notes: "Soft sub thud, half-time weight; brown drift = hardware clock wander Hawtin values (sourced)."
  - role: Rim
    generator: "euclid(3,8,rot=1)"
    resolution: "1/16"
    loop_steps: 8
    density: 0.7
    prob_floor_ceiling: [0.4, 0.9]
    velocity: {mean: 0.45, spread: 0.15, accent_steps: [1]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.12
    notes: "Tiny rims; ratchets set to 1/8T spacing emulate the triplet-delay throws (sourced)."
  - role: Tom/Bell
    generator: "euclid(2,5,rot=0)"
    resolution: "1/16"
    loop_steps: 5
    density: 0.6
    prob_floor_ceiling: [0.3, 0.8]
    velocity: {mean: 0.4, spread: 0.12, accent_steps: [0]}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Five-step cycle, as in Hawtin's 'cyclical five-note patterns' (sourced)."
  - role: Hat
    generator: "probmap([0.5,0.1,0.4,0.1,0.5,0.1,0.4,0.1,0.5,0.1,0.4,0.1])"
    resolution: "1/16"
    loop_steps: 12
    density: 0.35
    prob_floor_ceiling: [0.1, 0.6]
    velocity: {mean: 0.3, spread: 0.12, accent_steps: []}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.0
    notes: "12-step hat cycle (the '12-note patterns', sourced) phasing against 16."
  - role: Texture
    generator: "fixed('x...............................................')"
    resolution: "1/16"
    loop_steps: 48
    density: 0.5
    prob_floor_ceiling: [0.2, 0.6]
    velocity: {mean: 0.35, spread: 0.15, accent_steps: []}
    microtiming_ms: {jitter: 10, drift: "brown"}
    ratchet_prob: 0.0
    notes: "Rare long noise swell, the 'feedback' atmosphere; 3-bar cycle."
```

### 14.3 Dub techno

```yaml
name: "Chain Reaction Hiss"
family: "Basic Channel / Chain Reaction dub techno"
tempo_hint: 122
swing: 51
bars_before_mutation: 32
mutation_rate: 0.1
lanes:
  - role: Kick
    generator: "fixed('x...x...x...x...')"
    resolution: "1/16"
    loop_steps: 16
    density: 1.0
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.8, spread: 0.02, accent_steps: [0]}
    microtiming_ms: {jitter: 0.5, drift: "none"}
    ratchet_prob: 0.0
    notes: "Round, soft kick; pick the lowest-centroid Kick slice."
  - role: Hat
    generator: "fixed('..x...x...x...x.')"
    resolution: "1/16"
    loop_steps: 16
    density: 1.0
    prob_floor_ceiling: [0.95, 1.0]
    velocity: {mean: 0.6, spread: 0.04, accent_steps: []}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.0
    notes: "Off-beat open hat, low-cut (sourced). Choose longest-decay Hat slice."
  - role: Hat
    generator: "probmap([0,0,0,0,0,0.7,0,0,0,0.3,0,0,0,0.7,0,0.3])"
    resolution: "1/16"
    loop_steps: 16
    density: 0.5
    prob_floor_ceiling: [0.2, 0.8]
    velocity: {mean: 0.22, spread: 0.06, accent_steps: []}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.0
    notes: "'Echo ghosts' = dotted-8th (+3 step) repeats of the offbeat hat at ~35% velocity; fakes delay feedback without FX (inferred)."
  - role: Rim
    generator: "fixed('............x...................')"
    resolution: "1/16"
    loop_steps: 32
    density: 0.5
    prob_floor_ceiling: [0.3, 0.7]
    velocity: {mean: 0.45, spread: 0.08, accent_steps: []}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.0
    notes: "Rim on beat 4 every other bar ('snare on every other downbeat', adapted from source)."
  - role: Shaker
    generator: "probmap([0.3,0.5,0.3,0.5,0.3,0.5,0.3,0.5,0.3,0.5,0.3,0.5,0.3,0.5,0.3,0.5])"
    resolution: "1/16"
    loop_steps: 16
    density: 0.4
    prob_floor_ceiling: [0.1, 0.6]
    velocity: {mean: 0.2, spread: 0.08, accent_steps: []}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Hiss bed. Very quiet: you feel it more than hear it."
  - role: Texture
    generator: "fixed('x...............................................................')"
    resolution: "1/16"
    loop_steps: 64
    density: 0.3
    prob_floor_ceiling: [0.1, 0.4]
    velocity: {mean: 0.3, spread: 0.1, accent_steps: []}
    microtiming_ms: {jitter: 15, drift: "brown"}
    ratchet_prob: 0.0
    notes: "One vinyl/noise swell per 4 bars at most; the 'thawing ice' atmosphere."
```

### 14.4 Clicks & cuts

```yaml
name: "Data Bits"
family: "Clicks & cuts / Raster-Noton"
tempo_hint: 126
swing: 50
bars_before_mutation: 8
mutation_rate: 0.4
lanes:
  - role: Kick
    generator: "probmap([1,0,0,0,0,0,0,0,0.9,0,0,0.5,0,0,0,0])"
    resolution: "1/16"
    loop_steps: 16
    density: 0.6
    prob_floor_ceiling: [0.5, 1.0]
    velocity: {mean: 0.8, spread: 0.0, accent_steps: []}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Sine-blip kick, sparse and not 4/4; zero jitter = hyper-grid. Gate kick slice to <80 ms."
  - role: Rim
    generator: "fixed('x.x.xx.x.x.xx.x.')"
    resolution: "1/16"
    loop_steps: 16
    density: 0.8
    prob_floor_ceiling: [0.6, 1.0]
    velocity: {mean: 0.7, spread: 0.0, accent_steps: []}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.15
    notes: "Binary 'data' click pattern; flat velocity: dynamics come from on/off only. Mutation op = bit flip. Slice gate 5-15 ms."
  - role: Hat
    generator: "euclid(5,16,rot=3)"
    resolution: "1/32"
    loop_steps: 16
    density: 0.5
    prob_floor_ceiling: [0.3, 0.9]
    velocity: {mean: 0.5, spread: 0.0, accent_steps: []}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.25
    notes: "32nd-grid click bursts (half-bar cycle); ratchets = digital stutter."
  - role: Tom/Bell
    generator: "euclid(3,15,rot=0)"
    resolution: "1/16"
    loop_steps: 15
    density: 0.7
    prob_floor_ceiling: [0.5, 1.0]
    velocity: {mean: 0.55, spread: 0.0, accent_steps: []}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "15-step loop drifts one 16th per bar against the kick: the 'unsynchronised' lane Nicolai prefers (sourced), done on-grid."
  - role: Texture
    generator: "probmap([0,0,0,0,0,0.2,0,0,0,0,0,0,0,0.2,0,0])"
    resolution: "1/16"
    loop_steps: 16
    density: 0.15
    prob_floor_ceiling: [0.0, 0.3]
    velocity: {mean: 0.45, spread: 0.0, accent_steps: []}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.3
    notes: "Static bursts gated ~10 ms; 'failure as material' (sourced aesthetic)."
```

### 14.5 Microhouse

```yaml
name: "Radio Collage"
family: "Microhouse (Akufen / Isolée)"
tempo_hint: 124
swing: 59
bars_before_mutation: 4
mutation_rate: 0.35
lanes:
  - role: Kick
    generator: "fixed('x...x...x...x...')"
    resolution: "1/16"
    loop_steps: 16
    density: 1.0
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.85, spread: 0.04, accent_steps: [0]}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.0
    notes: "Short dry kick; ideally a 'door slam / footstep' field-recorded slice (Akufen's layering, sourced)."
  - role: Snare
    generator: "fixed('............x...')"
    resolution: "1/16"
    loop_steps: 16
    density: 0.8
    prob_floor_ceiling: [0.6, 1.0]
    velocity: {mean: 0.6, spread: 0.1, accent_steps: []}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Clap/snare on beat 4 only: a lighter, more 'micro' backbeat."
  - role: Hat
    generator: "fixed('..x...x...x...x.')"
    resolution: "1/16"
    loop_steps: 16
    density: 1.0
    prob_floor_ceiling: [0.85, 1.0]
    velocity: {mean: 0.6, spread: 0.08, accent_steps: [6, 14]}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Swung house offbeat."
  - role: Shaker
    generator: "probmap([0.5,0.8,0.4,0.9,0.5,0.8,0.4,0.9,0.5,0.8,0.4,0.9,0.5,0.8,0.4,0.9])"
    resolution: "1/16"
    loop_steps: 16
    density: 0.65
    prob_floor_ceiling: [0.4, 0.9]
    velocity: {mean: 0.4, spread: 0.2, accent_steps: [3, 11]}
    microtiming_ms: {jitter: 4, drift: "pink"}
    ratchet_prob: 0.05
    notes: "Swing applies here; wide velocity."
  - role: Rim
    generator: "probmap([0.1,0,0.35,0,0,0.3,0,0.2,0,0.35,0,0,0.3,0,0.2,0])"
    resolution: "1/16"
    loop_steps: 16
    density: 0.3
    prob_floor_ceiling: [0.1, 0.6]
    velocity: {mean: 0.5, spread: 0.25, accent_steps: []}
    microtiming_ms: {jitter: 7, drift: "white"}
    ratchet_prob: 0.08
    notes: "Collage micro-hits: RANDOM slice per hit from Rim pool ('fractions of seconds' radio cuts, sourced)."
  - role: Tom/Bell
    generator: "probmap([0,0.25,0,0,0.3,0,0,0.25,0,0,0,0.3,0,0.25,0,0])"
    resolution: "1/16"
    loop_steps: 16
    density: 0.25
    prob_floor_ceiling: [0.05, 0.5]
    velocity: {mean: 0.45, spread: 0.25, accent_steps: []}
    microtiming_ms: {jitter: 7, drift: "white"}
    ratchet_prob: 0.0
    notes: "Second collage pool; 'never static, always moving' (sourced)."
```

### 14.6 Perlon / Villalobos

```yaml
name: "Second Kick Dance"
family: "Perlon / Villalobos minimal house"
tempo_hint: 126
swing: 56
bars_before_mutation: 8
mutation_rate: 0.25
lanes:
  - role: Kick
    generator: "fixed('x...x...x...x...')"
    resolution: "1/16"
    loop_steps: 16
    density: 1.0
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.75, spread: 0.03, accent_steps: [0]}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.0
    notes: "Soft warm electro-ish kick (Dexter, sourced)."
  - role: Kick
    generator: "probmap([0,0,0,0,0,0,0,0.6,0,0.5,0,0,0,0,0,0.4])"
    resolution: "1/16"
    loop_steps: 16
    density: 0.4
    prob_floor_ceiling: [0.0, 0.8]
    velocity: {mean: 0.55, spread: 0.12, accent_steps: []}
    microtiming_ms: {jitter: 4, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Second, higher-pitched kick playing around the downbeats, appearing for sections only (sourced)."
  - role: Tom/Bell
    generator: "fixed('x..x..x...x.x...')"
    resolution: "1/16"
    loop_steps: 16
    density: 0.75
    prob_floor_ceiling: [0.5, 0.95]
    velocity: {mean: 0.5, spread: 0.25, accent_steps: [0, 6, 12]}
    microtiming_ms: {jitter: 6, drift: "pink"}
    ratchet_prob: 0.03
    notes: "Tresillo (3-3-2) + answer = Latin conga lineage (Villalobos as child conga player, sourced; pattern inferred). Nudge +8 ms late."
  - role: Tom/Bell
    generator: "euclid(5,12,rot=2)"
    resolution: "1/16T"
    loop_steps: 12
    density: 0.5
    prob_floor_ceiling: [0.2, 0.7]
    velocity: {mean: 0.35, spread: 0.2, accent_steps: [0]}
    microtiming_ms: {jitter: 5, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Triplet bongo line = 6-against-4 / 'trio' feel (Villalobos mentions trio & waltz meters, sourced)."
  - role: Shaker
    generator: "probmap([0.9,0.4,0.6,0.5,0.9,0.4,0.6,0.5,0.9,0.4,0.6,0.5,0.9,0.4,0.6,0.5])"
    resolution: "1/16"
    loop_steps: 16
    density: 0.65
    prob_floor_ceiling: [0.4, 0.9]
    velocity: {mean: 0.35, spread: 0.2, accent_steps: [0, 4, 8, 12]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.04
    notes: "Micro-percussion shakers (sourced); nudge -3 ms early to push."
  - role: Snare
    generator: "fixed('....x.......x...')"
    resolution: "1/16"
    loop_steps: 16
    density: 0.4
    prob_floor_ceiling: [0.0, 0.8]
    velocity: {mean: 0.5, spread: 0.1, accent_steps: []}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Distorted claps that enter and leave by section (sourced)."
```

### 14.7 Rominimal

```yaml
name: "Sunwaves Surface"
family: "Romanian minimal (rominimal)"
tempo_hint: 123
swing: 58
bars_before_mutation: 8
mutation_rate: 0.3
lanes:
  - role: Kick
    generator: "probmap([1,0,0,0,1,0,0,0,0.92,0,0,0,1,0,0,0.08])"
    resolution: "1/16"
    loop_steps: 16
    density: 1.0
    prob_floor_ceiling: [0.9, 1.0]
    velocity: {mean: 0.85, spread: 0.03, accent_steps: [0]}
    microtiming_ms: {jitter: 0.5, drift: "none"}
    ratchet_prob: 0.0
    notes: "Occasional dropped beat 3 (one-bar breath) and rare 'a-1' pickup (inferred idiom)."
  - role: Shaker
    generator: "probmap([0.5,0.6,0.7,0.95,0.5,0.6,0.7,0.95,0.5,0.6,0.7,0.95,0.5,0.6,0.7,0.95])"
    resolution: "1/16"
    loop_steps: 16
    density: 0.75
    prob_floor_ceiling: [0.55, 1.0]
    velocity: {mean: 0.38, spread: 0.12, accent_steps: [3, 7, 11, 15]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.03
    notes: "Rolling shaker backbone, velocity ramps into each offbeat-adjacent 16th."
  - role: Hat
    generator: "probmap([0,0,0.7,0,0,0,1,0,0,0,0.7,0,0,0,1,0])"
    resolution: "1/16"
    loop_steps: 16
    density: 0.85
    prob_floor_ceiling: [0.5, 1.0]
    velocity: {mean: 0.5, spread: 0.08, accent_steps: [6, 14]}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Offbeat hat that thins on beats 1 and 3."
  - role: Rim
    generator: "fixed('......x..x....x.....x..x.....x..')"
    resolution: "1/16"
    loop_steps: 32
    density: 0.7
    prob_floor_ceiling: [0.3, 0.85]
    velocity: {mean: 0.42, spread: 0.12, accent_steps: [6]}
    microtiming_ms: {jitter: 4, drift: "pink"}
    ratchet_prob: 0.04
    notes: "2-bar call/response rim phrase; surfaces and submerges via prob ceiling walk (inferred core idiom)."
  - role: Tom/Bell
    generator: "euclid(3,9,rot=0)"
    resolution: "1/16T"
    loop_steps: 9
    density: 0.6
    prob_floor_ceiling: [0.2, 0.75]
    velocity: {mean: 0.35, spread: 0.15, accent_steps: [0]}
    microtiming_ms: {jitter: 4, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Triplet woodblock against straight 16ths, 9-step cycle phases slowly."
  - role: Snare
    generator: "fixed('............x...')"
    resolution: "1/16"
    loop_steps: 16
    density: 0.35
    prob_floor_ceiling: [0.1, 0.6]
    velocity: {mean: 0.45, spread: 0.1, accent_steps: []}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Sparse clap on 4 only."
```

### 14.8 Minimal deep tech

```yaml
name: "Reset Groove"
family: "Minimal deep tech"
tempo_hint: 124
swing: 56
bars_before_mutation: 8
mutation_rate: 0.35
lanes:
  - role: Kick
    generator: "fixed('x...x...x...x...')"
    resolution: "1/16"
    loop_steps: 16
    density: 1.0
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.9, spread: 0.02, accent_steps: [0]}
    microtiming_ms: {jitter: 0.5, drift: "none"}
    ratchet_prob: 0.0
    notes: "Punchy short centred kick (sourced). Mutation: 1-bar kick mute every 16 bars p 0.5 (kickless reset, sourced)."
  - role: Snare
    generator: "fixed('....x.......x...')"
    resolution: "1/16"
    loop_steps: 16
    density: 1.0
    prob_floor_ceiling: [0.9, 1.0]
    velocity: {mean: 0.6, spread: 0.1, accent_steps: [12]}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Soft clap on 2 & 4, nudged +6 ms (off-grid nudging, sourced)."
  - role: Hat
    generator: "fixed('..x...x...x...x.')"
    resolution: "1/16"
    loop_steps: 16
    density: 1.0
    prob_floor_ceiling: [0.95, 1.0]
    velocity: {mean: 0.6, spread: 0.06, accent_steps: []}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.0
    notes: "Straight offbeat 909-style hat (sourced)."
  - role: Shaker
    generator: "probmap([0.7,0.5,0.8,0.5,0.7,0.5,0.8,0.5,0.7,0.5,0.8,0.5,0.7,0.5,0.8,0.5])"
    resolution: "1/16"
    loop_steps: 16
    density: 0.6
    prob_floor_ceiling: [0.4, 0.9]
    velocity: {mean: 0.35, spread: 0.12, accent_steps: [2, 10]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.04
    notes: "Forward momentum layer."
  - role: Rim
    generator: "euclid(3,16,rot=3)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.6
    prob_floor_ceiling: [0.4, 0.9]
    velocity: {mean: 0.5, spread: 0.15, accent_steps: []}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.05
    notes: "Knocks/clunks around the straight hats (sourced); mutation op rotate +/-1 every 4 bars ('shift positions', sourced)."
  - role: Texture
    generator: "fixed('...........x..................x.................')"
    resolution: "1/16"
    loop_steps: 48
    density: 0.8
    prob_floor_ceiling: [0.5, 0.9]
    velocity: {mean: 0.4, spread: 0.1, accent_steps: []}
    microtiming_ms: {jitter: 5, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Two white-noise hits in a 3-bar sequence: odd phrasing (MusicRadar recipe, sourced)."
```

### 14.9 Berlin minimal

```yaml
name: "Ping Pong Click"
family: "Berlin minimal (M_nus era)"
tempo_hint: 127
swing: 53
bars_before_mutation: 8
mutation_rate: 0.25
lanes:
  - role: Kick
    generator: "fixed('x...x...x...x...')"
    resolution: "1/16"
    loop_steps: 16
    density: 1.0
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.85, spread: 0.02, accent_steps: [0]}
    microtiming_ms: {jitter: 0.5, drift: "none"}
    ratchet_prob: 0.0
    notes: "Clicky tight kick."
  - role: Rim
    generator: "fixed('..x..x....x..x..')"
    resolution: "1/16"
    loop_steps: 16
    density: 0.9
    prob_floor_ceiling: [0.7, 1.0]
    velocity: {mean: 0.6, spread: 0.05, accent_steps: [2, 10]}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.06
    notes: "The bouncy syncopated hook; pan alternation recommended (inferred)."
  - role: Hat
    generator: "probmap([0.4,0.3,1,0.3,0.4,0.3,1,0.3,0.4,0.3,1,0.3,0.4,0.3,1,0.3])"
    resolution: "1/16"
    loop_steps: 16
    density: 0.6
    prob_floor_ceiling: [0.3, 1.0]
    velocity: {mean: 0.45, spread: 0.15, accent_steps: [2, 6, 10, 14]}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.03
    notes: "Clicky 16ths with offbeat certainty; mutation = decay walk."
  - role: Snare
    generator: "fixed('....x.......x...')"
    resolution: "1/16"
    loop_steps: 16
    density: 0.7
    prob_floor_ceiling: [0.5, 1.0]
    velocity: {mean: 0.55, spread: 0.05, accent_steps: []}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.0
    notes: "Small clap."
  - role: Tom/Bell
    generator: "euclid(2,7,rot=1)"
    resolution: "1/16"
    loop_steps: 7
    density: 0.4
    prob_floor_ceiling: [0.2, 0.6]
    velocity: {mean: 0.4, spread: 0.1, accent_steps: []}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.0
    notes: "7-step ping against the hook."
```

### 14.10 Japanese minimal

```yaml
name: "Quiet Intensity"
family: "Japanese minimal"
tempo_hint: 129
swing: 52
bars_before_mutation: 32
mutation_rate: 0.1
lanes:
  - role: Kick
    generator: "fixed('x...x...x...x...')"
    resolution: "1/16"
    loop_steps: 16
    density: 1.0
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.8, spread: 0.01, accent_steps: [0]}
    microtiming_ms: {jitter: 0.3, drift: "none"}
    ratchet_prob: 0.0
    notes: "Light, precise."
  - role: Hat
    generator: "fixed('.xx..xx..xx..xx.')"
    resolution: "1/16"
    loop_steps: 16
    density: 1.0
    prob_floor_ceiling: [0.9, 1.0]
    velocity: {mean: 0.45, spread: 0.04, accent_steps: [2, 6, 10, 14]}
    microtiming_ms: {jitter: 0.5, drift: "none"}
    ratchet_prob: 0.0
    notes: "Tight hat pair, finely graded accents ('mechanically well-produced', sourced)."
  - role: Tom/Bell
    generator: "euclid(3,7,rot=0)"
    resolution: "1/16"
    loop_steps: 7
    density: 0.7
    prob_floor_ceiling: [0.5, 0.9]
    velocity: {mean: 0.35, spread: 0.05, accent_steps: [0]}
    microtiming_ms: {jitter: 0.5, drift: "none"}
    ratchet_prob: 0.0
    notes: "Quiet metallic bell on a 7-cycle."
  - role: Rim
    generator: "probmap([0.9,0,0.4,0,0])"
    resolution: "1/16"
    loop_steps: 5
    density: 0.5
    prob_floor_ceiling: [0.3, 0.8]
    velocity: {mean: 0.38, spread: 0.05, accent_steps: []}
    microtiming_ms: {jitter: 0.5, drift: "none"}
    ratchet_prob: 0.0
    notes: "5-cycle rim; 5x7x16 = elongated groove that never literally repeats for 35 bars."
  - role: Texture
    generator: "fixed('................................................x...............')"
    resolution: "1/16"
    loop_steps: 64
    density: 0.5
    prob_floor_ceiling: [0.2, 0.5]
    velocity: {mean: 0.3, spread: 0.05, accent_steps: []}
    microtiming_ms: {jitter: 5, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Delicate ambience swell."
```

### 14.11 Polymetric techno

```yaml
name: "Prime Lattice"
family: "Polymetric techno (Monolake)"
tempo_hint: 130
swing: 50
bars_before_mutation: 16
mutation_rate: 0.12
lanes:
  - role: Kick
    generator: "fixed('x...x...x...x...')"
    resolution: "1/16"
    loop_steps: 16
    density: 1.0
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.85, spread: 0.02, accent_steps: [0]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Totally straight anchor (Henke's 'totally straight 16th grooves', sourced)."
  - role: Hat
    generator: "fixed('xxxxxxxxxxxxxxxx')"
    resolution: "1/16"
    loop_steps: 16
    density: 1.0
    prob_floor_ceiling: [0.85, 1.0]
    velocity: {mean: 0.5, spread: 0.08, accent_steps: [2, 6, 10, 14]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Straight 16ths; velocity LFO over 7 bars recommended."
  - role: Rim
    generator: "fixed('x..')"
    resolution: "1/16"
    loop_steps: 3
    density: 0.85
    prob_floor_ceiling: [0.6, 1.0]
    velocity: {mean: 0.55, spread: 0.1, accent_steps: [0]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Dotted-8th cycle (3 vs 16) realigns every 3 bars."
  - role: Tom/Bell
    generator: "euclid(2,5,rot=1)"
    resolution: "1/16"
    loop_steps: 5
    density: 0.7
    prob_floor_ceiling: [0.4, 0.9]
    velocity: {mean: 0.45, spread: 0.2, accent_steps: [1]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.05
    notes: "5-cycle bell; 3x5x16 -> 15-bar macro-cycle."
  - role: Shaker
    generator: "euclid(3,7,rot=2)"
    resolution: "1/16"
    loop_steps: 7
    density: 0.6
    prob_floor_ceiling: [0.3, 0.8]
    velocity: {mean: 0.4, spread: 0.1, accent_steps: []}
    microtiming_ms: {jitter: 18, drift: "brown"}
    ratchet_prob: 0.0
    notes: "The deliberately 'off-grid' layer (sourced contrast idea): large brown drift."
  - role: Texture
    generator: "fixed('x...........................................')"
    resolution: "1/16"
    loop_steps: 44
    density: 0.5
    prob_floor_ceiling: [0.2, 0.6]
    velocity: {mean: 0.4, spread: 0.15, accent_steps: []}
    microtiming_ms: {jitter: 4, drift: "pink"}
    ratchet_prob: 0.0
    notes: "11-beat noise burst cycle."
```

```yaml
name: "Carved Break"
family: "Polymetric / broken techno (Kangding Ray)"
tempo_hint: 128
swing: 50
bars_before_mutation: 8
mutation_rate: 0.2
lanes:
  - role: Kick
    generator: "probmap([1,0,0,0,0,0,1,0,0,0,0.9,0,0,0,0.15,0])"
    resolution: "1/16"
    loop_steps: 16
    density: 0.8
    prob_floor_ceiling: [0.8, 1.0]
    velocity: {mean: 0.9, spread: 0.05, accent_steps: [0]}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.02
    notes: "Broken, displaced kick (inferred); 'subtractive, carving' (sourced) -> mutation ops drop-only."
  - role: Snare
    generator: "fixed('........x.......')"
    resolution: "1/16"
    loop_steps: 16
    density: 1.0
    prob_floor_ceiling: [0.9, 1.0]
    velocity: {mean: 0.85, spread: 0.05, accent_steps: [8]}
    microtiming_ms: {jitter: 2, drift: "none"}
    ratchet_prob: 0.0
    notes: "Heavy half-time snare on 3."
  - role: Hat
    generator: "fixed('x.x.x.x.x.x.x.x.')"
    resolution: "1/16"
    loop_steps: 16
    density: 0.9
    prob_floor_ceiling: [0.7, 1.0]
    velocity: {mean: 0.55, spread: 0.15, accent_steps: [0, 8]}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.05
    notes: "Noisy 8ths; choose a dirty Hat slice ('dirt and textures', sourced)."
  - role: Rim
    generator: "euclid(2,5,rot=0)"
    resolution: "1/16"
    loop_steps: 5
    density: 0.6
    prob_floor_ceiling: [0.3, 0.9]
    velocity: {mean: 0.5, spread: 0.2, accent_steps: []}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.05
    notes: "5-cycle against broken kick."
  - role: Texture
    generator: "probmap([0,0,0,0,0,0,0,0,0,0,0,0,0,0,0.25,0])"
    resolution: "1/16"
    loop_steps: 16
    density: 0.2
    prob_floor_ceiling: [0.0, 0.3]
    velocity: {mean: 0.5, spread: 0.2, accent_steps: []}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.2
    notes: "Rare noise stab before the bar line."
```

### 14.12 UK minimal / bass crossover

```yaml
name: "Hessle Tumble"
family: "UK minimal / bass crossover"
tempo_hint: 132
swing: 62
bars_before_mutation: 4
mutation_rate: 0.3
lanes:
  - role: Kick
    generator: "probmap([1,0,0,0,0,0,0.9,0,0,0,0.85,0,0.5,0,0,0])"
    resolution: "1/16"
    loop_steps: 16
    density: 0.8
    prob_floor_ceiling: [0.6, 1.0]
    velocity: {mean: 0.9, spread: 0.05, accent_steps: [0]}
    microtiming_ms: {jitter: 1, drift: "none"}
    ratchet_prob: 0.04
    notes: "2-step / clustered kicks (sourced 'clustered kicks'); never 4/4."
  - role: Snare
    generator: "probmap([0,0,0,0,1,0,0,0,0,0,0,0,1,0,0.5,0])"
    resolution: "1/16"
    loop_steps: 16
    density: 0.85
    prob_floor_ceiling: [0.7, 1.0]
    velocity: {mean: 0.75, spread: 0.12, accent_steps: [4, 12]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.03
    notes: "Clustered claps; +6 ms late garage pocket."
  - role: Hat
    generator: "probmap([0.3,0.8,1,0.3,0.3,0.8,1,0.5,0.3,0.8,1,0.3,0.6,0.8,1,0.3])"
    resolution: "1/16"
    loop_steps: 16
    density: 0.65
    prob_floor_ceiling: [0.4, 1.0]
    velocity: {mean: 0.5, spread: 0.2, accent_steps: [2, 6, 10, 14]}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.06
    notes: "Chattering swung hats (sourced 'chatter')."
  - role: Tom/Bell
    generator: "euclid(4,6,rot=1)"
    resolution: "1/8T"
    loop_steps: 6
    density: 0.6
    prob_floor_ceiling: [0.3, 0.85]
    velocity: {mean: 0.55, spread: 0.2, accent_steps: [0]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.0
    notes: "'Tumbling percussion' in triplets (sourced descriptor)."
  - role: Rim
    generator: "probmap([0.15,0,0,0,0,0,0,0.15,0,0,0,0,0,0,0,0.15])"
    resolution: "1/16"
    loop_steps: 16
    density: 0.15
    prob_floor_ceiling: [0.0, 0.4]
    velocity: {mean: 0.55, spread: 0.15, accent_steps: []}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.1
    notes: "'Surprise left turn' hits; engine also applies 1-bar full-kit pause p 0.08 per 8 bars (sourced: drums 'pause at odd moments')."
```

### 14.13 Hybrid: field-recording minimal (house style for this product)

```yaml
name: "Field Minimal Drift"
family: "Microhouse x rominimal (field-recording native)"
tempo_hint: 122
swing: 57
bars_before_mutation: 8
mutation_rate: 0.3
lanes:
  - role: Kick
    generator: "fixed('x...x...x...x...')"
    resolution: "1/16"
    loop_steps: 16
    density: 1.0
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.85, spread: 0.03, accent_steps: [0]}
    microtiming_ms: {jitter: 0.5, drift: "none"}
    ratchet_prob: 0.0
    notes: "Anchor; Villalobos' 'static rhythmical construction' (sourced)."
  - role: Shaker
    generator: "probmap([0.6,0.5,0.8,0.7,0.6,0.5,0.8,0.7,0.6,0.5,0.8,0.7,0.6,0.5,0.8,0.7])"
    resolution: "1/16"
    loop_steps: 16
    density: 0.65
    prob_floor_ceiling: [0.4, 0.95]
    velocity: {mean: 0.35, spread: 0.15, accent_steps: [2, 6, 10, 14]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.03
    notes: "Rolling field-recorded shaker bed (leaves, gravel)."
  - role: Rim
    generator: "euclid(5,16,rot=3)"
    resolution: "1/16"
    loop_steps: 15
    density: 0.5
    prob_floor_ceiling: [0.25, 0.8]
    velocity: {mean: 0.45, spread: 0.2, accent_steps: []}
    microtiming_ms: {jitter: 5, drift: "pink"}
    ratchet_prob: 0.04
    notes: "15-step loop of a 16-step euclid (truncated) = slow slip; random slice per hit (Akufen collage, sourced)."
  - role: Tom/Bell
    generator: "euclid(3,8,rot=2)"
    resolution: "1/16T"
    loop_steps: 8
    density: 0.45
    prob_floor_ceiling: [0.15, 0.7]
    velocity: {mean: 0.38, spread: 0.2, accent_steps: [0]}
    microtiming_ms: {jitter: 5, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Triplet wood/bell answers."
  - role: Hat
    generator: "fixed('..x...x...x...x.')"
    resolution: "1/16"
    loop_steps: 16
    density: 0.9
    prob_floor_ceiling: [0.6, 1.0]
    velocity: {mean: 0.5, spread: 0.1, accent_steps: []}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Offbeat, with decay-walk mutation (Daniel Bell, sourced)."
  - role: Texture
    generator: "fixed('..........x.....................x...............')"
    resolution: "1/16"
    loop_steps: 48
    density: 0.6
    prob_floor_ceiling: [0.3, 0.7]
    velocity: {mean: 0.35, spread: 0.12, accent_steps: []}
    microtiming_ms: {jitter: 8, drift: "pink"}
    ratchet_prob: 0.0
    notes: "3-bar sparse noise accents (MusicRadar recipe, sourced)."
```

---

## 15. Open questions and things to verify by ear
1. **909 shuffle 3 → %.** Unverified. Measure from a 909 recording, or from a Roland TR-09/TR-8S 909-mode export, before finalising "Consumed Feedback". [I]
2. **Rominimal specifics** (tempo, dropped kicks, triplet perc) are inferred from repertoire, not documented in interviews. Validate against tracks by Rhadoo, Petre Inspirescu and Raresh (e.g. the [a:rpia:r] catalogue). [I]
3. **Japanese minimal** has little rhythm-specific sourcing. The descriptors come from DJ Mag and are aesthetic, not technical. [S/I]
4. **Danielsen et al.** make the point that level and attack shift perceived timing, so we should consider **auto-compensating nudge from the slice's attack time**. Slow-attack field-recording slices will otherwise feel late. [S/I]
5. **Mark Butler, *Unlocking the Groove* (2006).** The canonical academic text on EDM meter and ambiguity ([review](https://wayneandwax.com/academic/mts-butler-unlocking-groove.pdf)). I could only access a review. Butler stresses that EDM "relies on ambiguity", with listeners actively "metering". That supports polymetric perc lanes as an idiomatic, not academic, device. [S]

## Sources consulted
- RBMA, "The Making of Minimal Nation" — https://daily.redbullmusicacademy.com/2019/05/robert-hood-minimal-nation-track-by-track
- 15 Questions, Daniel Bell — https://15questions.net/interview/daniel-bell-dbx-cybersonik-about-early-inspiration-detroit-90s-and-less-more/
- Sound On Sound, Classic Tracks: Plastikman 'Consumed' — https://www.soundonsound.com/techniques/classic-tracks-plastikman-consumed
- MusicRadar, Hawtin on *Sheet One* — https://www.musicradar.com/news/tech/classic-album-richie-hawtin-on-plastikmans-sheet-one-633433
- Attack, Spastik-style percussive techno — https://www.attackmagazine.com/technique/beat-dissected/spastik-style-percussive-techno/
- Attack, Sub Zero minimal techno — https://www.attackmagazine.com/technique/beat-dissected/sub-zero-minimal-techno/
- Attack, Basic Channel-style dub techno — https://www.attackmagazine.com/technique/beat-dissected/basic-channel-style-dub-techno/
- Attack, Roger Linn on swing — https://www.attackmagazine.com/features/interview/roger-linn-swing-groove-magic-mpc-timing/
- Attack, DAW & drum machine swing — https://www.attackmagazine.com/technique/passing-notes/daw-drum-machine-swing/
- Attack, The Breakdown: Villalobos "Dexter" — https://www.attackmagazine.com/technique/the-breakdown/ricardo-villalobos-dexter/
- RBMA, Villalobos interview — https://daily.redbullmusicacademy.com/2012/11/ricardo-villalobos-interview
- Wikipedia: Microhouse, Dub techno, Perlon
- Ableton, Akufen interview — https://www.ableton.com/en/blog/akufen/
- Cascone, "The Aesthetics of Failure" — https://asmir.info/lib/Aesthetics%20of%20Failure.htm
- Sound On Sound, Alva Noto — https://www.soundonsound.com/people/alva-noto
- CDM, Robert Henke conversation — https://cdm.link/2010/02/25/a-conversation-with-robert-henke-silence-technology-and-process/
- The Quietus and RBMA, Kangding Ray — https://thequietus.com/?p=16880 , https://daily.redbullmusicacademy.com/2015/12/kangding-ray-interview
- The Quietus, Pearson Sound — https://thequietus.com/?p=9942
- Bleep, Livity Sound spotlight — https://bleep.com/livity-sound-label-spotlight
- Beatportal, "The New Rise of Minimal" — https://www.beatportal.com/features/minimal-techno-romanian-berlin-bar25-paris/
- DJ Mag, Japan's techno underground — https://djmag.com/content/meet-artists-shaping-japan%E2%80%99s-vital-techno-underground
- MusicRadar, minimal drum groove; minimal beginner's guide
- Samplesound, Minimal deep tech guide
- Danielsen et al., "Shaping rhythm: timing and sound in five groove-based genres", *Popular Music* (2023) — https://www.cambridge.org/core/product/BBC410F9849DB982AEBFACEA14D38F32/core-reader
- Review of Butler, *Unlocking the Groove* — https://wayneandwax.com/academic/mts-butler-unlocking-groove.pdf
- Elektronauts swing thread (forum, weak evidence)
