# 04 — Perception, Groove Science and Musicality Constraints

Track 4 of 5 for the stochastic minimal-beat generator built on the Pullup Selecta engine. The engine runs at 840 ticks per quarter note, with 16 pads, per-pad resolution and loop length, and per-step velocity, probability, ratchet, nudge and conditional trigs.

**The question:** what does perception research say about how to keep randomness *musical*, so the output sounds alive and intentional instead of random? Each finding below is turned into a scoring function or a hard constraint the generator can compute.

> Confidence legend used below: **[E]** = directly supported by a cited empirical result; **[D]** = design inference from the literature (reasonable default, should be tuned by ear/A-B testing); **[C]** = contested in the literature, so use with care.

---

## 0. Executive summary

1. **Syncopation helps groove up to a point. Measure it and keep it in the middle band.** Witek et al. (2014) found an inverted U: medium syncopation gave the most wanting-to-move and pleasure, with quadratic fits better than linear ones ([PMC3989225](https://pmc.ncbi.nlm.nih.gov/articles/PMC3989225/)). Matthews et al. (2019) replicated the inverted U for rhythmic complexity with 201 participants ([PMC6328141](https://pmc.ncbi.nlm.nih.gov/articles/PMC6328141)). Senn et al. (2018) did *not* find a quadratic effect in 248 real drum patterns. There, syncopation and density had only small linear effects, while style bias and familiarity mattered much more ([PMC6025871](https://pmc.ncbi.nlm.nih.gov/articles/PMC6025871)). **Engineering takeaway:** treat syncopation as a *bounded target band*, not something to maximise, and remember that reading as "the genre" (familiarity) beats cleverness.
2. **Microtiming does not create groove by itself.** Davies et al. (2013) and Frühauf et al. (2013) found that quantised drums were rated as grooving as much as or more than versions with microtiming. Senn et al. (2016) found that ratings peaked at about 40% of the original human deviations and fell once deviations were exaggerated ([PMC5050221](https://pmc.ncbi.nlm.nih.gov/articles/PMC5050221)). Madison & Sioros (2014) found that microtiming did not predict groove, while density and syncopation did ([PMC4137755](https://pmc.ncbi.nlm.nih.gov/articles/PMC4137755)). **Takeaway:** keep microtiming small, structured (per-lane offsets plus correlated drift) and capped. Never use large white jitter.
3. **If jitter is used, make it correlated (1/f), not white.** Listeners clearly preferred 1/f-humanised versions over white-noise humanisation ([Hennig et al. 2011](https://pmc.ncbi.nlm.nih.gov/articles/PMC3202537)). The exponent is not universal: a later study of 132 hi-hat recordings found DFA α ≈ 0.5 ± 0.1 on average, against α ≈ 0.8–1.1 in Hennig's three drummers ([arXiv 1904.11752](https://arxiv.org/pdf/1904.11752)).
4. **Repetition is what makes variation read as intentional.** EDM sustains interest through long repetition plus layered metrical play: displacement dissonance, 3+3+2 "diatonic" rhythms, and occasional grouping dissonance ([Butler 2001, MTO](https://mtosmt.org/issues/mto.01.7.6/mto.01.7.6.butler.html)). **Takeaway:** sample a stochastic pattern, *lock it*, repeat it for N bars, and mutate only at hypermetric boundaries. Do not re-roll Bernoulli coins every bar on every step.
5. **The anchor layer is sacred.** In club grooves the kick marks the pulse and the offbeat hi-hat alternates with it ("poumtchak"), which drives up-and-down body movement ([Zeiner-Henriksen, *Music Moves*](https://futurelearn.com/info/courses/music-moves/0/steps/12708)). Randomness belongs in the decorative layers.
6. **Control drift with a similarity metric.** Chronotonic distance and swap distance were the best-behaved rhythm distances in Toussaint's comparison ([Toussaint ISMIR 2004](https://www.ee.columbia.edu/~dpwe/ismir2004/CRFILES/paper134.pdf)). Post & Toussaint (2011) found that edit distance tracks perceived rhythmic similarity well. Bound every mutation's distance from the anchor pattern.

---

## 1. Metric hierarchy and metrical weight

### 1.1 Weight tables
Use a Lerdahl–Jackendoff / Longuet-Higgins & Lee (LHL) style hierarchy. For a 4/4 bar at 16 steps:

| step (0-based) | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| LHL weight `L(i)` | 0 | -4 | -3 | -4 | -2 | -4 | -3 | -4 | -1 | -4 | -3 | -4 | -2 | -4 | -3 | -4 |
| Level count `W(i)` (1–5) | 5 | 1 | 2 | 1 | 3 | 1 | 2 | 1 | 4 | 1 | 2 | 1 | 3 | 1 | 2 | 1 |

`W(i) = 5 + L(i)`, normalised as `w(i) = W(i)/5 ∈ [0.2, 1]`.

**Generalising to the engine's tuplet grids.** For a lane with `n` steps per bar, decompose `n` into its prime factors in metrical order: for example 12 = 2·2·3 for 8th-note triplets, 20 = 2·2·5 for quintuplets, 28 = 2·2·7 for septuplets. Step `i` gets the weight `L(i) = -(number of levels at which i is not a multiple of the level's period)`. Compute this once per lane from its `resolution × loop_steps`. **[D]**

**Polymetric lanes** (loop length ≠ bar) need a weight that counts against the *global* bar, not the lane's own loop. Map each step to its absolute tick, `tick = step × ticksPerStep` modulo 3360 ticks per bar, and look up the bar weight at the nearest grid tick. That makes a 12-step loop over 16 steps genuinely land on weak positions half the time, which is the intended "grouping dissonance". **[D]**

### 1.2 Velocity from metric weight
Drummers accent according to the metric hierarchy, and EDM producers program the same way. Rule:

```
vel(i) = v_min + (v_max - v_min) * w(i)^k   +  N(0, σ_v)   (clip 0..1)
```
- Defaults: `k = 0.6` for hats and shakers (gentle, close to a strong/weak alternation), `k = 1.0` for rim, perc and tom (clear hierarchy), kick fixed at `v_max`. **[D]**
- `σ_v` (per-hit random spread) ≤ 0.06 (≈ ±8 MIDI velocity at 2σ). Make the random component 1/f-correlated, like timing (Hennig 2011 found long-range correlations in both timing *and* loudness; the hi-hat study reports DFA on amplitudes too). **[E/D]**
- The *accent pattern* is deterministic and the *noise* is small. Listeners hear the accent structure as the groove's identity. **[D]**

### 1.3 Probability from metric weight (the certainty gradient)
The most important "alive vs random" rule. **Stochasticity must be inversely proportional to metric weight.** A missing downbeat kick is a perceptual catastrophe (the meter collapses). A missing 16th ghost note on step 7 is barely registered, or adds interest.

```
p_floor(i) = p_lo + (p_hi - p_lo) * w(i)^γ          (γ ≈ 1.5)
```
Defaults: kick on steps 0, 8 (and 4, 12 in four-on-the-floor) gets `p ≥ 0.97`. Backbeat clap/snare on 4 and 12 gets `p ≥ 0.9`. Weak-position decorations get `p ∈ [0.15, 0.7]`. This follows from predictive-coding accounts of groove: the meter is the *prior*, and syncopations are prediction errors that are only rewarding when the prior stays intact (Vuust & Witek 2014; Witek 2014 discussion). **[D, grounded in E]**

---

## 2. Syncopation measures, and which one to implement

### 2.1 Longuet-Higgins & Lee (LHL), with the Fitch & Rosenfeld and Witek variants
A syncopation occurs when a note N at weight `L(N)` is followed by a rest (or tied continuation) R at a *stronger* position `L(R) > L(N)` before the next onset:

```
s(N,R) = L(R) - L(N)  if L(R) > L(N), else 0
S_LHL  = Σ s
```
- Matthews et al. (2019) scored their stimuli with Fitch & Rosenfeld's index, which is based on LHL. It correlated r = 0.99 with Povel & Essens C-scores ([PMC6328141](https://pmc.ncbi.nlm.nih.gov/articles/PMC6328141)).
- Witek et al. (2014) used a variant "broadly modelled on that of Longuet-Higgins and Lee" with a flatter meter and **instrument weights**. It counts kick-vs-snare relations, because a kick on a weak position followed by a snare on a strong one is felt differently from a note followed by silence. Their stimulus set spanned index values 0–81 over 2-bar breaks at 120 bpm ([PMC3989225](https://pmc.ncbi.nlm.nih.gov/articles/PMC3989225/)).

**Recommended implementation: multi-stream LHL (W-LHL).**
- Compute per lane with the "rest" defined *per lane*.
- Add cross-lane terms for the kick→snare/clap relation (low → high instrument), weighted `λ_ks = 0.5`.
- Exclude the hat/shaker pulse layer from the syncopation total. In Witek's stimuli the hi-hat kept a constant 8th pulse and the syncopation lived in kick and snare. Senn 2018 likewise computed syncopation only on bass drum and snare/toms ([PMC6025871](https://pmc.ncbi.nlm.nih.gov/articles/PMC6025871)).
- Weight lanes by role: kick 1.0, snare/clap 0.8, rim 0.5, tom/bell 0.5, shaker 0.2, hat 0.2, texture 0.

**Normalisation (essential for a target in [0, 1]).** At start-up, enumerate all 2^16 = 65,536 one-bar 16-step patterns. Store `S_max(k)` = maximum LHL for each onset count k. Then:
```
syn_norm(lane) = S_LHL(lane) / S_max(k_lane)
syn_bar        = Σ_role ω_role · syn_norm(lane) / Σ ω_role
```
Normalising per onset count stops the score from simply tracking density. Senn 2018 found syncopation and density correlated at r = 0.50. **[E/D]**

### 2.2 WNBD (Weighted Note-to-Beat Distance; Gómez, Melvin, Rappaport & Toussaint 2005)
WNBD was proposed as an improvement over Keith's combinatorial measure and Toussaint's group-theoretic measure ([Bridges 2005](https://archive.bridgesmathart.org/2005/bridges2005-73.html)). For each onset x at distance T(x) from the nearest beat, measured as a fraction of the beat (0..0.5):
```
D(x) = 0               if x is on a beat
     = 1/T(x)          if x ends before or on the next beat
     = 2/T(x)          if x crosses the next beat (i.e. the next onset is beyond the next beat)
WNBD = Σ D(x) / n_onsets
```
- **Use:** cheap, works on *any* grid including quintuplets and septuplets, because it only needs distance to the beat. It is therefore the recommended **secondary measure for tuplet lanes**, where LHL tables are awkward. **[D]**
- Gómez et al. (2007, J. New Music Research, "Mathematical measures of syncopation") compared LHL, WNBD, Keith, Toussaint off-beatness and Pressing measures. They found LHL and WNBD correlated well with human judgments of metric complexity (from the Povel & Essens/Shmulevich data), while off-beatness and Keith were weaker. *(From memory of the paper; the conclusion matches its common citation. Verify before publishing.)* **[C]**

### 2.3 Keith's measure
Keith (1991) classifies each onset as hesitation, anticipation or syncopation (weights 1, 2, 3) for power-of-two durations. It is not well defined for the engine's tuplet grids. **Do not implement** except for diagnostics. **[D]**

### 2.4 Toussaint's off-beatness
Off-beatness counts onsets at positions that lie on *no* regular sub-polygon of the n-gon. For n = 12 these are positions {1, 5, 7, 11}, the positions coprime to n. For n = 16 they are the odd positions. It is fast and useful for **triplet/12-step lanes** (African bell patterns), but it is a weak general predictor. **Use it as a constraint for Tom/Bell lanes on ternary grids**: off-beatness 1–3 gives the "bell timeline" feel. **[D]**

### 2.5 Target band
- Witek et al. had medium syncopation maximise both ratings, with low > high for wanting to move. Matthews et al. had medium maximise both ratings, with very large quadratic terms for rhythm. Sioros et al. (2014) found moderate syncopation placed at phrase boundaries beat both density increases and maximal syncopation: effect size vs quantised was 0.60 for 8D/8A transformations vs 0.44 for MaxSync and about 0.21–0.23 for density controls ([PMC4165312](https://pmc.ncbi.nlm.nih.gov/articles/PMC4165312)).
- **Default target band:** `syn_bar ∈ [0.20, 0.45]` (normalised W-LHL) for "sweet-spot" groove. Reject bars `> 0.60`, and do not allow two consecutive bars `> 0.45`. Minimal techno lives at the low end (0.05–0.25), with interest moved into timbre and polymeter. **[D]**
- **Caveat [C]:** Senn 2018 (real-world drum patterns, 665 listeners) found only weak linear effects of syncopation (R² ≈ 0.01) and no inverted U, while style bias and familiarity were 10–15× stronger. The band is therefore a guard rail, not a groove generator. Genre-typical templates matter more.

---

## 3. Complexity, entropy and expectation (IDyOM-style)

### 3.1 What the literature says
- Predictive-coding accounts (Vuust & Witek 2014) treat groove as the pleasure of *resolvable* prediction error against a stable metrical model. The inverted U follows: no error = boring, unresolvable error = meter loss.
- IDyOM (Pearce 2005/2018) models expectation as variable-order Markov prediction, giving **information content** `IC = −log2 P(event | context)` and **entropy** `H = −Σ P log2 P` of the predictive distribution.
- Cheung et al. (2019, *Current Biology*), on chords: pleasure was highest for *low uncertainty + high surprise* or *high uncertainty + low surprise*, an interaction rather than a single optimum. Gold et al. (2019, *J. Neurosci.*), on melodies: liking peaked at intermediate IC and entropy. *(Cited from memory; the shape of the effect is well established.)* **[C/E]**
- **Takeaway:** the generator should keep **context uncertainty low** (stable, repeated patterns) and spend surprise sparingly. Then occasional high-IC events are rewarding. If the whole pattern is high-entropy, every event should be low-IC, which means even and regular.

### 3.2 Computable measures

**(a) Pattern entropy, cheap.** For each lane, per bar position i with trigger probability p_i:
```
H_lane = (1/n) Σ_i h(p_i),  h(p) = −p log2 p − (1−p) log2(1−p)    ∈ [0,1]
H_bar  = Σ ω_role H_lane / Σ ω_role
```
This is the *a-priori* randomness the user hears over many bars. Weight it by `(1 − w(i))` so strong positions are pushed toward certainty, i.e. *metric-weighted entropy*:
```
H_mw = (1/n) Σ_i (1 − w(i)) h(p_i)       # entropy is "allowed" on weak positions
H_strong = (1/n_s) Σ_{i: w(i)≥0.6} h(p_i) # must stay low (< 0.15)
```

**(b) Realised IC, IDyOM-lite.** Keep a running per-lane model `P(onset at i | metric position, previous 2 steps, same step last bar)` with Laplace or PPM smoothing over the last 8–16 bars. For each generated bar compute `IC_mean` and `IC_peak`. Rules:
- `IC_mean` must lie in the target band (normalise by log2 of the alphabet; for binary onset streams max = 1 bit per step, but in practice IC values above 3 bits mark a strong surprise when probabilities are extreme).
- Allow at most **2 high-IC events (IC > 2.5 bits) per bar across all lanes**, and preferentially place them in the **last beat of a 4- or 8-bar phrase**, where Sioros 2014 found syncopation at phrase boundaries most effective. **[D/E]**

**(c) Inter-bar novelty.** Hamming or swap distance between consecutive *realised* bars, averaged over lanes. A good minimal groove has small, nonzero novelty: mean realised bar-to-bar Hamming of 0.5–2 onsets per 16 steps across *all* lanes combined. **[D]**

### 3.3 Locking: the single biggest "alive vs random" lever
Re-sampling every step's Bernoulli coin every bar produces maximal realised novelty and *no learnable pattern*, which reads as random. Butler's account of EDM is about long repetition that allows *reinterpretation*. Patterns repeated for minutes let listeners re-hear accents and alignments ([Butler 2001](https://mtosmt.org/issues/mto.01.7.6/mto.01.7.6.butler.html)). Margulis (2013, *Empirical Studies of the Arts*) found that unfamiliar music manipulated to contain more repetition was rated as more enjoyable and more likely to be composed by a human *(from memory)*. **[E/C]**

**Rule:** Realise a bar from probabilities with a seeded RNG, then **hold that realisation for `bars_before_mutation` bars**. Allow only a bounded "flicker" layer: steps with `w(i) ≤ 0.2` on decorative lanes may re-roll every bar. Implement it with the engine's seeded humanise, using `seed = hash(patternSeed, phraseIndex)` instead of `hash(barIndex)`. Conditional trigs (1:2, 3:4, fill, ¬pre) produce *structured* variation that listeners parse as intention, so prefer them over raw probability for any step with `w(i) ≥ 0.4`.

---

## 4. Microtiming

### 4.1 Evidence
| Study | Finding |
|---|---|
| Davies et al. 2013 (Music Perception) | Large microtiming deviations went with low groove ratings. Quantised versions were rated highest ([summary in Senn 2016](https://pmc.ncbi.nlm.nih.gov/articles/PMC5050221)). |
| Frühauf, Kopiez & Platz 2013 | A 120 bpm rock pattern with max 25 ms displacement lowered groove significantly vs quantised (same source). |
| Senn et al. 2016 | Expert swing/funk recordings scaled from quantised to 2× deviations. Quantised and original were rated similarly. Peak at about −60% (about 40% of the original deviations). Experts were irritated from +40%, non-experts from +80% (same source). |
| Madison & Sioros 2014 | Microtiming had no significant beta for groove. Density and 8th/16th onsets predicted groove ([PMC4137755](https://pmc.ncbi.nlm.nih.gov/articles/PMC4137755)). |
| Senn 2018 | Residual microtiming had no effect in 248 patterns ([PMC6025871](https://pmc.ncbi.nlm.nih.gov/articles/PMC6025871)). |
| Hofmann, Wesolowski & Goebl 2017 | Listeners preferred ensemble asynchronies reduced to < ~19 ms over both the original and fully quantised timing. Drummers' hi-hats led by up to ~26 ms ([PMC5706983](https://pmc.ncbi.nlm.nih.gov/articles/PMC5706983)). |
| Butterfield 2010 (via Senn 2016) | Listeners could not reliably detect participatory-discrepancy deviations up to ~30 ms. |
| Datseris et al. 2019 (Sci. Rep.) | Swing feel in jazz did not depend on microtiming deviations of the soloist ([PMC6934603](https://pmc.ncbi.nlm.nih.gov/articles/PMC6934603)). |
| Hennig et al. 2011 | Long-range correlated (1/f) deviations in drumming. Listeners clearly preferred 1/f humanisation over white humanisation ([PMC3202537](https://pmc.ncbi.nlm.nih.gov/articles/PMC3202537)). |
| Hi-hat DFA study (132 recordings) | α = 0.5 ± 0.1 across samples. Hennig's 3 drummers had α ≈ 0.8–1.1. Not universal: it depends on the performance ([arXiv 1904.11752](https://arxiv.org/pdf/1904.11752)). |

**Synthesis.** Microtiming is *permissible, not generative*. Small, correlated, role-consistent deviations are neutral to slightly positive. Large or white deviations are harmful.

### 4.2 Engineering model
Total offset for an event on lane ℓ:
```
Δt = μ_ℓ                     # constant per-lane "feel" offset (nudge), e.g. snare +6 ms laid back
   + s_ℓ(i)                  # deterministic per-step groove template offset (incl. swing)
   + A_ℓ · x_ℓ[n]            # correlated drift: x = unit-variance pink (1/f^β, β≈0.8) series, per lane
   + B_ℓ · ε[n]              # tiny white jitter, ε ~ N(0,1)
clip |Δt| ≤ Δmax(T)
```
- `Δmax(T) = min(20 ms, 0.15 · IOI16(T))`, where `IOI16 = 15000/T` ms. At 124 bpm that gives 121 ms → 18 ms cap. At 140 bpm: 107 ms → 16 ms. Anchored to Frühauf's 25 ms (harmful) and Hofmann's < 19 ms preference. **[E/D]**
- Defaults: kick `A = 0, B = 0` (the kick is the clock), hat `A = 3 ms, B = 1.5 ms`, shaker `A = 4, B = 2`, rim/perc `A = 3, B = 2`, snare `μ = +0…+8 ms`, `A = 2`.
- **Pink drift** comes from Voss-McCartney with 8 rows, or by filtering white noise with a 3-pole 1/f approximation. Advance one sample *per event*. Reset the phase at phrase starts so drift cannot accumulate across mutations.
- **Lanes must not drift together.** Use independent noise per lane, except Hat/Shaker, which may share 50% of their drift (one "hand").
- **Systematic > random.** Prefer constant per-lane offsets (μ) and per-step templates (s) to noise. This is the "participatory discrepancy" that survives in the data, while noise is what Davies and Frühauf penalised.
- Tick conversion (engine at 840 PPQ): `ticks = ms · T · 840 / 60000 = ms · T · 0.014`. At 124 bpm, 1 tick ≈ 0.576 ms, so 3 ms ≈ 5 ticks and 18 ms ≈ 31 ticks.

### 4.3 Perceptual onset of field-recording slices (often bigger than any jitter)
Field-recorded slices have soft, irregular attacks. Danielsen et al. (2019, JEP:HPP, "Where is the beat in that note?") showed that slow-attack and longer sounds are perceived *later* and with a *wider* beat bin *(from memory)*. A slice whose energy peak sits 25 ms after its sample start will sound late however precise the sequencer is. **Rule:** the analyser should store the onset-to-perceptual-centre offset (the time from the start to when the envelope reaches about 50% of its peak). The engine pre-compensates by triggering early by that amount, capped at 30 ms. Do this *before* adding any humanise. **[D]**

---

## 5. Swing

- Friberg & Sundström (2002, *Music Perception* 19(3)) measured jazz drummers' ride cymbal patterns. Swing ratios were high (about 3:1 or more) at slow tempi and fell toward 1:1 at fast tempi. The short note stayed roughly constant, around 100 ms, from medium tempi up. At medium tempi drummers' ratios exceeded 2:1 while soloists were below 2:1. Soloists were late on the downbeat and synchronised on the upbeat ([KTH summary](https://www.speech.kth.se/music/performance/Texts/ensemble_swing.htm)). *(The exact numbers are from the paper as commonly cited; the KTH page confirms the qualitative pattern.)* Honing & de Haas (2008) found less strict tempo dependence in their drummers.
- Express swing as the MPC-style percentage `S = 100 · r/(1+r)`: 50 = straight, 60 ≈ 1.5:1, 66.7 = triplet 2:1, 75 = 3:1.
- EDM, house and minimal use far lighter 16th-note swing than jazz 8th-note swing. Typical programmed values are 52–62% (convention, not a perception study). **[D]**
- **Tempo-dependent swing cap** (adapted from the roughly constant short-note duration): the swung short 16th must be ≥ 0.75 × straight 16th at T ≥ 120 bpm. That gives
  short = 2·(1 − S/100) straight-16ths ≥ 0.75 gives `S_max = 100·(1 − 0.75/2) = 62.5%` for 16th swing. Above 135 bpm, cap at 58%. Below 100 bpm, allow up to 66%. **[D]**
- Apply swing as a deterministic template (`s_ℓ(i)` above), *per lane*. Hats and shakers swing; the kick stays straight, or swings only on off-16ths if it has any. Differential swing between lanes (hat at 58%, shaker at 54%) is a known source of "flam-y" liveliness, but keep the difference ≤ 6 percentage points. **[D]**

---

## 6. Repetition, variation and form (EDM/minimal)

- **Butler:** EDM interest comes from *metrical dissonance* over a stable pulse. **Displacement dissonance** means a layer shifted by an 8th, as in "Cups" (Underworld), labelled D8+1. **Grouping dissonance** (3 vs 4, 3 vs 5) is *relatively rare*. **Diatonic/asymmetric rhythms** (3+3+2) sit over even pulses ([Butler 2001](https://mtosmt.org/issues/mto.01.7.6/mto.01.7.6.butler.html)). Patterns repeat for very long spans, as in "Moaner", where patterns repeat for about 7½ minutes, so change can be tiny and still be heard.
- **Zeiner-Henriksen:** kick on the beats with hi-hat on the offbeats ("poumtchak") sets the pulse and invites up-and-down movement. A third layer (cymbal) adds "friction" by occasionally reinforcing downbeats ([Music Moves](https://futurelearn.com/info/courses/music-moves/0/steps/12708)). Snare pickups before downbeats build expectation.
- **Hypermeter:** mutate at 4-, 8- or 16-bar boundaries. Put fills and syncopated pickups in the final beat or bar of the phrase (Sioros 2014: phrase-final anticipation is effective).

**Variation budget per phrase (default):**
- Each phrase boundary: at most `M` lane mutations (M = 1 for minimal, 2 for sweet-spot).
- Each mutation: swap distance ≤ 2 *or* Hamming ≤ 2 for that lane.
- Cumulative drift from the anchor ≤ `D_max`. When it is exceeded, the next mutation must *reduce* distance to the anchor ("elastic return"). This gives an A–A′–A″–A shape that reads as development rather than wandering. **[D]**

---

## 7. Pattern similarity metrics for drift control

The best rhythm distances in Toussaint's comparison were **chronotonic** and **swap** distance. Chronotonic gave the clearest clustering, swap the simplest graphs; both fit perfectly for binary and ternary families ([Toussaint 2004](https://www.ee.columbia.edu/~dpwe/ismir2004/CRFILES/paper134.pdf)). Post & Toussaint (2011) reported that edit distance correlates well with human similarity judgments ([AAWM](https://oldaawmjournal.iftawm.org/articles/2011b/Toussaint_AAWM_Vol_1_2.pdf)).

| Metric | Definition | Use |
|---|---|---|
| Hamming | `Σ|a_i − b_i|` | Fast, good for density-changing edits. |
| Swap | Minimum adjacent 1↔0 swaps. For equal onset counts k, it is `Σ_j |pos_a[j] − pos_b[j]|` (sorted positions), O(n). | "How far did notes slide": the main drift budget. |
| Generalised edit | Insert/delete cost 1, shift by one step cost 1 (= swap); unequal counts allowed | Total mutation distance when onsets are added or dropped. |
| Chronotonic | Kolmogorov distance between IOI-step functions, `∫|f_a − f_b|` | Perceptual "feel" change. Weights long-IOI changes more. Use it to verify that a mutation did not reshape the groove. |
| Weighted edit (proposed) | Edit cost × metric weight of the position touched: `cost = Σ (1 + 2·w(i))` | Changes on strong beats count up to 3×. **[D]** |

**Rule:** score each candidate mutation by `d = weighted_edit(candidate, anchor)`. Accept if `d ≤ D_max(preset)` and the bar-level syncopation and entropy stay in band. Otherwise resample, with up to 32 tries, then fall back to the previous pattern.

---

## 8. Inter-stream relationships

- **Interlocking / complementarity:** kick and hat alternation (poumtchak) is the canonical minimal relation. Pressing's (2002) "Black Atlantic rhythm" describes groove arising from interlocking parts with distinct roles. Measure **complementarity**: the fraction of 16th positions with exactly one of {Kick, Hat} sounding. For poumtchak this is about 1.0 at the 8th level.
- **Masking:** simultaneous low-frequency events mask each other. A kick and a low tom, or a kick and a low "Tom/Bell" field slice, on the same step blur the kick transient. **Rule:** forbid Tom/Bell with a spectral centroid < 250 Hz on kick steps. Duck hat velocity by 15–25% on kick steps if it lands there (perceived loudness is otherwise exaggerated and smears the pulse). **[D]**
- **Avoidance rule for decorative lanes:** a decorative onset (rim, perc, shaker accent) should not coincide with the backbeat snare/clap more than 25% of the time. Coincidence reads as flam or doubling, not a new voice. **[D]**
- **Cross-lane syncopation** (Witek's instrument-weighted index): a kick on a weak position immediately before a snare on a strong one is perceived as syncopation even with no rest. Include it in W-LHL (§2.1).
- **Density budget:** groove rises with event density and fast metrical levels (Madison & Sioros 2014: density β ≈ 0.4–0.5; 8th/16th onsets positive). Minimal style deliberately limits density. **Budget:** total onsets per bar summed across lanes in [10, 28] for minimal at 16ths. Hat/shaker supply most of them; at most 6 per bar for Rim + Tom/Bell + Texture combined. **[D/E]**
- **Polymeter:** Butler notes grouping dissonance is *rare* in EDM, so treat it as spice. At most 2 lanes may have loop lengths that do not divide 16. Those lanes must be decorative (Rim, Tom/Bell, Shaker, Texture). The LCM with 16 must be ≤ 80 steps (5 bars), e.g. 12 → 48, 10 → 80, 5 → 80. Avoid 7 → 112 or 9 → 144 unless the preset is explicitly "drift". **[D]**

---

## 9. Composite fitness function

Each candidate bar (or each phrase-boundary mutation) is scored:

```
F = w_s · G(syn_bar;  μ_s, σ_s)
  + w_h · G(H_mw;     μ_h, σ_h)
  + w_d · G(d_anchor; 0,   D_max/2)
  + w_c · complementarity(Kick,Hat)
  − P_hard
G(x; μ, σ) = exp(−(x−μ)² / (2σ²))
P_hard = ∞ if any hard rule violated (downbeat kick missing, |Δt| > Δmax, H_strong > 0.15, onsets out of budget, mask collision)
```
Defaults: `w_s = 0.35, w_h = 0.25, w_d = 0.25, w_c = 0.15`, `σ_s = 0.12`, `σ_h = 0.12`. Generate K = 16–32 candidates with the seeded RNG and pick the max-F candidate, or softmax-sample with temperature 0.1 for extra unpredictability. The cost is trivial (16-step bitmasks).

---

## 10. Generator rulebook

1. **Downbeat anchor.** Kick on step 0 of every bar: `p ≥ 0.97`, with no conditional trig that removes it except an explicit "drop" fill at most once per 16 bars. *Source: predictive coding / meter as prior (Vuust & Witek 2014); Zeiner-Henriksen kick as pulse marker.*
2. **Certainty gradient.** `p_floor(i) = p_lo + (p_hi − p_lo)·w(i)^1.5`. Metric-weighted strong-position entropy `H_strong = mean h(p_i) for w(i) ≥ 0.6` must be < 0.15. *Source: §1.3, §3.2; inverted U (Witek 2014; Matthews 2019).*
3. **Syncopation band.** Normalised multi-stream LHL `syn_bar ∈ [0.20, 0.45]` for groove presets and [0.05, 0.25] for minimal presets. Hard reject > 0.60; never two consecutive bars > 0.45. *Source: Witek 2014; Matthews 2019; Sioros 2014 (MaxSync < moderate).*
4. **Normalise syncopation by onset count.** `syn_norm = S_LHL / S_max(k)`, with `S_max(k)` from an exhaustive 2^16 table, so syncopation does not track density. *Source: Senn 2018 (r = 0.50 between syncopation and density).*
5. **Use WNBD on tuplet lanes.** For 5-, 7- or 12-step-per-beat grids use `WNBD = Σ D(x)/n` with `D = 1/T` or `2/T`. Target WNBD ≤ 1.5 for decorative lanes and ≤ 0.5 for the kick. *Source: Gómez et al. 2005.*
6. **Syncopate at phrase ends.** High-IC or syncopated events (IC > 2.5 bits, or anticipations of the next downbeat) at most 2 per bar, biased with ×3 probability into the last beat of 4- and 8-bar phrases. *Source: Sioros et al. 2014 (phrase-final anticipation effect sizes about 0.6).*
7. **Lock, then mutate.** Realise the stochastic pattern with `seed = hash(patternSeed, phraseIndex)` and hold it for `bars_before_mutation` bars (4, 8 or 16). Only steps with `w ≤ 0.2` on Hat, Shaker and Texture may re-roll per bar. *Source: Butler 2001 (repetition enables reinterpretation); Margulis 2013.*
8. **Bounded mutation.** Each mutation must keep weighted edit distance to the *anchor* pattern `d ≤ D_max`. Defaults: D_max = 3 for minimal, 5 for sweet-spot, 8 for "anchored chaos". Per-mutation swap ≤ 2 per lane. *Source: Toussaint 2004 (swap/chronotonic); Post & Toussaint 2011 (edit distance ≈ perceived similarity).*
9. **Elastic return.** If cumulative drift exceeds `0.75·D_max`, the next mutation must reduce `d_anchor`. Return fully to the anchor at least every 32 bars (A–A′–A″–A). *Source: design inference from EDM form (Butler).*
10. **Mutation budget.** At most 1 lane (minimal) or 2 lanes (groove) mutate per phrase boundary. The kick mutates at most once per 16 bars and only on weak steps. *Source: Butler (layered additive change).*
11. **Velocity follows meter.** `vel = v_min + (v_max − v_min)·w(i)^k`, with k = 0.6 for hat/shaker and 1.0 for rim/perc. Random part σ ≤ 0.06, 1/f-correlated. *Source: metric hierarchy (LHL); Hennig 2011 (correlated loudness fluctuations).*
12. **Microtiming cap.** `|Δt| ≤ min(20 ms, 0.15·15000/T ms)`, i.e. 18 ms at 124 bpm (≈ 31 ticks at 840 PPQ). *Source: Frühauf 2013 (25 ms harmful); Hofmann 2017 (< 19 ms preferred); Senn 2016 (exaggeration hurts).*
13. **Microtiming is mostly systematic.** Constant per-lane offsets μ and per-step templates carry at least 60% of the timing variance. Random parts are pink (β ≈ 0.8, i.e. DFA α ≈ 0.9) with amplitude hat ≤ 3 ms, shaker ≤ 4 ms, kick = 0. White jitter ≤ 2 ms. *Source: Hennig 2011 (1/f preferred over white); arXiv 1904.11752 (α is performance-dependent); Senn 2016 (optimum ≈ 40% of human deviation).*
14. **The kick is the clock.** No random microtiming on the kick. All other lanes reference it. *Source: Zeiner-Henriksen; Hofmann 2017 (asynchrony ≤ 19 ms between parts).*
15. **P-centre compensation first.** Pre-trigger each field-recording slice by its onset-to-perceptual-centre offset (≤ 30 ms), measured by the analyser, before adding any humanise. *Source: Danielsen et al. 2019 (attack/duration shift perceived beat position).*
16. **Swing cap by tempo.** 16th swing `S ≤ 66%` below 100 bpm, `≤ 62%` at 100–135 bpm, `≤ 58%` above 135 bpm. Kick straight. Lane swing differences ≤ 6 points. *Source: Friberg & Sundström 2002 (short-note duration roughly constant, ratio falls with tempo).*
17. **Interlock kick and hat.** In poumtchak-family presets, Kick/Hat complementarity at the 8th level must be ≥ 0.85. Hat velocity is ducked 20% on kick-coincident steps. *Source: Zeiner-Henriksen (kick/offbeat-hat alternation drives movement).*
18. **Masking guard.** Never place a Tom/Bell or Texture slice with spectral centroid < 250 Hz on a kick step. Decorative-lane coincidence with the backbeat ≤ 25% of its onsets. *Source: psychoacoustic masking; design inference.*
19. **Density budget.** Total onsets per bar 10–28 at 16ths. Rim + Tom/Bell + Texture ≤ 6 per bar. Texture ≤ 1 per bar on average (sparse accents), and only on positions with `w ≤ 0.4` or as a phrase-start downbeat wash. *Source: Madison & Sioros 2014 (density raises groove); minimal-genre constraint.*
20. **Polymeter rules.** At most 2 lanes with a loop length not dividing 16. They must be decorative. LCM(loop, 16) ≤ 80 steps unless the preset is tagged "drift". *Source: Butler 2001 (grouping dissonance rare, displacement common).*
21. **Displacement over grouping.** Prefer mutations that rotate a decorative lane by ±1 or ±2 steps (displacement dissonance, D16±1/D8±1) over changes in loop length. *Source: Butler 2001 ("Cups" D8+1).*
22. **Diatonic/even pairing.** Allow at most one lane with a 3+3+2 (or 3+3+3+3+4 over 16) "diatonic" timeline, over an even hat or kick pulse. *Source: Butler 2001 (asymmetric patterns over even pulses).*
23. **Ratchets are weak-beat ornaments.** `ratchet_prob ≤ 0.08`, only on steps with `w ≤ 0.4`, at most 1 ratchet per lane per bar, decaying velocity (×0.7 per sub-hit). A ratchet counts as an IC event under rule 6. *Source: design inference from the IC budget.*
24. **Best-of-K selection.** Generate K = 24 seeded candidates per mutation and keep max F (§9) or softmax-sample with τ = 0.1. Fall back to the previous pattern if none satisfy the hard rules. *Source: design.*
25. **Familiarity beats cleverness.** Each preset starts from a genre-typical anchor template (four-on-floor, poumtchak, broken 2-step, etc.), and stochasticity decorates it. *Source: Senn 2018 (style bias and familiarity R² ≈ 0.15, roughly 10× syncopation/density).*

---

## 11. Presets designed around perceptual targets

Notes on the schema: `swing` is the MPC percentage (50 = straight). `prob_floor_ceiling` is the range that the certainty gradient (rule 2) maps onto, from the weakest to the strongest metric position. `accent_steps` are 0-based steps of the lane's loop. `generator` names are proposed algorithm identifiers for Track 1–3 implementations.

### 11.1 Metronome Heart — low syncopation, high (structured) microtiming
```yaml
name: "Metronome Heart"
family: "low syncopation, high microtiming"
tempo_hint: 122
swing: 54
bars_before_mutation: 8
mutation_rate: 0.15
target: {syncopation: 0.10, entropy: 0.20, max_swap_distance: 2}
lanes:
  - role: Kick
    generator: "fixed_template:four_on_floor"
    resolution: "1/16"
    loop_steps: 16
    density: 0.25
    prob_floor_ceiling: [0.97, 1.0]
    velocity: {mean: 0.92, spread: 0.02, accent_steps: [0, 4, 8, 12]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "The clock. Zero jitter so all other lanes' deviations are heard relative to it (rule 14)."
  - role: Hat
    generator: "offbeat_pulse+ghost_16ths"
    resolution: "1/16"
    loop_steps: 16
    density: 0.55
    prob_floor_ceiling: [0.35, 1.0]
    velocity: {mean: 0.6, spread: 0.06, accent_steps: [2, 6, 10, 14]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.02
    notes: "Offbeats locked; ghost 16ths probabilistic. Pink drift at full allowed amplitude carries the 'alive' feel while syncopation stays near zero (Hennig 2011)."
  - role: Shaker
    generator: "straight_16ths_metric_velocity"
    resolution: "1/16"
    loop_steps: 16
    density: 0.8
    prob_floor_ceiling: [0.6, 1.0]
    velocity: {mean: 0.45, spread: 0.05, accent_steps: [0, 4, 8, 12]}
    microtiming_ms: {jitter: 4, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Independent pink drift from hat gives a two-hand micro-flam texture; velocity k=0.6 metric shaping."
  - role: Rim
    generator: "backbeat_with_laidback_offset"
    resolution: "1/16"
    loop_steps: 16
    density: 0.125
    prob_floor_ceiling: [0.2, 0.95]
    velocity: {mean: 0.7, spread: 0.05, accent_steps: [4, 12]}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Constant +8 ms laid-back offset (systematic microtiming, rule 13) — the main 'feel' carrier."
```

### 11.2 Sweet Spot — medium syncopation, moderate entropy
```yaml
name: "Sweet Spot"
family: "inverted-U optimum groove"
tempo_hint: 124
swing: 56
bars_before_mutation: 4
mutation_rate: 0.35
target: {syncopation: 0.35, entropy: 0.40, max_swap_distance: 4}
lanes:
  - role: Kick
    generator: "four_on_floor+weak_pickups"
    resolution: "1/16"
    loop_steps: 16
    density: 0.31
    prob_floor_ceiling: [0.15, 1.0]
    velocity: {mean: 0.9, spread: 0.03, accent_steps: [0, 4, 8, 12]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Downbeats locked; 1 extra pickup on steps 3/7/11/15 drawn per phrase to create kick→snare cross-stream syncopation (Witek's instrument-weighted index)."
  - role: Snare
    generator: "backbeat+anticipation_at_phrase_end"
    resolution: "1/16"
    loop_steps: 16
    density: 0.15
    prob_floor_ceiling: [0.1, 0.95]
    velocity: {mean: 0.8, spread: 0.05, accent_steps: [4, 12]}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.03
    notes: "Phrase-final anticipations (Sioros 2014: moderate, boundary-placed syncopation beats max syncopation)."
  - role: Hat
    generator: "euclidean(7,16)+offbeat_lock"
    resolution: "1/16"
    loop_steps: 16
    density: 0.45
    prob_floor_ceiling: [0.3, 1.0]
    velocity: {mean: 0.6, spread: 0.05, accent_steps: [2, 6, 10, 14]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.04
    notes: "Pulse layer excluded from syncopation score (as in Witek/Senn); carries density."
  - role: Rim
    generator: "markov_order2_metric_context"
    resolution: "1/16"
    loop_steps: 16
    density: 0.2
    prob_floor_ceiling: [0.15, 0.8]
    velocity: {mean: 0.65, spread: 0.08, accent_steps: [3, 10]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.05
    notes: "Main syncopation contributor; mutation target #1. Weighted edit distance to anchor <= 4."
  - role: Texture
    generator: "sparse_phrase_accent"
    resolution: "1/4"
    loop_steps: 16
    density: 0.04
    prob_floor_ceiling: [0.0, 0.5]
    velocity: {mean: 0.5, spread: 0.1, accent_steps: [0]}
    microtiming_ms: {jitter: 5, drift: "white"}
    ratchet_prob: 0.0
    notes: "At most one wash per 4-bar phrase, on phrase downbeat — marks hypermeter."
```

### 11.3 Anchored Chaos — maximum entropy, anchored meter
```yaml
name: "Anchored Chaos"
family: "max entropy but anchored"
tempo_hint: 128
swing: 52
bars_before_mutation: 2
mutation_rate: 0.7
target: {syncopation: 0.45, entropy: 0.75, max_swap_distance: 8}
lanes:
  - role: Kick
    generator: "fixed_template:four_on_floor"
    resolution: "1/16"
    loop_steps: 16
    density: 0.25
    prob_floor_ceiling: [0.98, 1.0]
    velocity: {mean: 0.95, spread: 0.0, accent_steps: [0, 4, 8, 12]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Zero entropy anchor: all the randomness above it stays parseable because the prior never breaks (rule 1, predictive coding)."
  - role: Hat
    generator: "offbeat_lock"
    resolution: "1/8"
    loop_steps: 8
    density: 0.5
    prob_floor_ceiling: [0.95, 1.0]
    velocity: {mean: 0.65, spread: 0.03, accent_steps: [1, 3, 5, 7]}
    microtiming_ms: {jitter: 1, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Second anchor (poumtchak). Kick+hat give complementarity 1.0."
  - role: Rim
    generator: "bernoulli_weak_positions_reroll"
    resolution: "1/16"
    loop_steps: 16
    density: 0.35
    prob_floor_ceiling: [0.3, 0.6]
    velocity: {mean: 0.55, spread: 0.12, accent_steps: []}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.08
    notes: "Probabilities near 0.5 maximise h(p); only allowed because strong positions are forbidden to this lane (H_strong stays < 0.15)."
  - role: Tom/Bell
    generator: "random_walk_pitchclass+euclid_rotate"
    resolution: "1/16T"
    loop_steps: 12
    density: 0.3
    prob_floor_ceiling: [0.25, 0.7]
    velocity: {mean: 0.55, spread: 0.12, accent_steps: [0, 7]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.05
    notes: "Ternary grid against binary anchors; WNBD <= 1.5 enforced. Loop 12 over 16 → LCM 48 (3 bars), within rule 20."
  - role: Shaker
    generator: "bernoulli_flicker"
    resolution: "1/16"
    loop_steps: 16
    density: 0.5
    prob_floor_ceiling: [0.4, 0.6]
    velocity: {mean: 0.4, spread: 0.1, accent_steps: []}
    microtiming_ms: {jitter: 4, drift: "pink"}
    ratchet_prob: 0.02
    notes: "Allowed to re-roll every bar (weak-position flicker layer, rule 7)."
```

### 11.4 Poumtchak Minimal — minimal entropy, long repetition
```yaml
name: "Poumtchak Minimal"
family: "low entropy, high repetition, timbral motion"
tempo_hint: 126
swing: 53
bars_before_mutation: 16
mutation_rate: 0.1
target: {syncopation: 0.08, entropy: 0.12, max_swap_distance: 2}
lanes:
  - role: Kick
    generator: "fixed_template:four_on_floor"
    resolution: "1/16"
    loop_steps: 16
    density: 0.25
    prob_floor_ceiling: [0.99, 1.0]
    velocity: {mean: 0.95, spread: 0.01, accent_steps: [0, 4, 8, 12]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "'Poum'."
  - role: Hat
    generator: "offbeat_lock"
    resolution: "1/16"
    loop_steps: 16
    density: 0.25
    prob_floor_ceiling: [0.97, 1.0]
    velocity: {mean: 0.7, spread: 0.04, accent_steps: [2, 6, 10, 14]}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.0
    notes: "'Tchak'. Complementarity 1.0 with kick (Zeiner-Henriksen)."
  - role: Shaker
    generator: "16ths_metric_velocity_slow_sample_rotation"
    resolution: "1/16"
    loop_steps: 16
    density: 0.75
    prob_floor_ceiling: [0.7, 1.0]
    velocity: {mean: 0.35, spread: 0.04, accent_steps: [0, 8]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Variation comes from cycling between analyser 'Shaker' slices every 8 bars, not rhythm — Butler's 'Moaner' principle: fixed rhythm, moving timbre."
  - role: Rim
    generator: "single_displaced_hit"
    resolution: "1/16"
    loop_steps: 16
    density: 0.0625
    prob_floor_ceiling: [0.5, 0.95]
    velocity: {mean: 0.7, spread: 0.03, accent_steps: [11]}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.0
    notes: "One hit per bar; mutation only rotates it by ±1 step (displacement dissonance, rule 21)."
```

### 11.5 Polymeter Drift — grouping dissonance as the variation engine
```yaml
name: "Polymeter Drift"
family: "low per-bar entropy, high long-scale novelty"
tempo_hint: 120
swing: 55
bars_before_mutation: 8
mutation_rate: 0.2
target: {syncopation: 0.30, entropy: 0.25, max_swap_distance: 3}
lanes:
  - role: Kick
    generator: "two_step_or_four_floor_template"
    resolution: "1/16"
    loop_steps: 16
    density: 0.25
    prob_floor_ceiling: [0.3, 1.0]
    velocity: {mean: 0.9, spread: 0.03, accent_steps: [0, 8]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Stable 16-step frame."
  - role: Hat
    generator: "offbeat_lock+ghost"
    resolution: "1/16"
    loop_steps: 16
    density: 0.4
    prob_floor_ceiling: [0.3, 1.0]
    velocity: {mean: 0.6, spread: 0.05, accent_steps: [2, 6, 10, 14]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.02
    notes: "Second frame layer."
  - role: Rim
    generator: "euclidean(3,10)"
    resolution: "1/16"
    loop_steps: 10
    density: 0.3
    prob_floor_ceiling: [0.8, 1.0]
    velocity: {mean: 0.65, spread: 0.05, accent_steps: [0]}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Deterministic inside its loop (high p) so the polymeter itself is the variation; LCM(10,16)=80 = 5 bars."
  - role: Tom/Bell
    generator: "euclidean(5,12)"
    resolution: "1/16"
    loop_steps: 12
    density: 0.42
    prob_floor_ceiling: [0.6, 1.0]
    velocity: {mean: 0.55, spread: 0.06, accent_steps: [0, 5]}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Second (and last, rule 20) polymetric lane; LCM 48. Metric weight evaluated on global bar so velocities shift as it rotates."
  - role: Texture
    generator: "sparse_phrase_accent"
    resolution: "1/4"
    loop_steps: 16
    density: 0.03
    prob_floor_ceiling: [0.0, 0.4]
    velocity: {mean: 0.45, spread: 0.1, accent_steps: [0]}
    microtiming_ms: {jitter: 4, drift: "white"}
    ratchet_prob: 0.0
    notes: "Fires on the bar where Rim and Tom loops realign (every 240 steps grand cycle) — marks the cycle."
```

### 11.6 Three-Three-Two — diatonic timeline over an even pulse
```yaml
name: "Three-Three-Two"
family: "medium syncopation via asymmetric timeline"
tempo_hint: 118
swing: 57
bars_before_mutation: 4
mutation_rate: 0.3
target: {syncopation: 0.40, entropy: 0.30, max_swap_distance: 4}
lanes:
  - role: Kick
    generator: "tresillo_3_3_2_with_downbeat_lock"
    resolution: "1/16"
    loop_steps: 16
    density: 0.19
    prob_floor_ceiling: [0.4, 1.0]
    velocity: {mean: 0.9, spread: 0.03, accent_steps: [0, 6, 12]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "3+3+2 at 8th level (steps 0,6,12 at 16ths = 3+3+2 of 8ths scaled) — Butler's asymmetric 'diatonic' pattern, rule 22."
  - role: Hat
    generator: "even_8ths"
    resolution: "1/8"
    loop_steps: 8
    density: 1.0
    prob_floor_ceiling: [0.85, 1.0]
    velocity: {mean: 0.55, spread: 0.05, accent_steps: [1, 3, 5, 7]}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.02
    notes: "Even pulse against which 3+3+2 reads as syncopation rather than a new meter."
  - role: Snare
    generator: "backbeat_sparse"
    resolution: "1/16"
    loop_steps: 32
    density: 0.06
    prob_floor_ceiling: [0.2, 0.95]
    velocity: {mean: 0.75, spread: 0.05, accent_steps: [12, 28]}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.02
    notes: "2-bar loop, half-time feel; cross-stream syncopation with kick pickups."
  - role: Shaker
    generator: "16ths_metric_velocity"
    resolution: "1/16"
    loop_steps: 16
    density: 0.6
    prob_floor_ceiling: [0.4, 0.95]
    velocity: {mean: 0.35, spread: 0.06, accent_steps: [0, 3, 6, 10, 12]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.02
    notes: "Accents echo the 3+3+2+3+3+2 grouping softly; mutation rotates accents only."
```

### 11.7 Broken Swing — swung, broken 2-step at the sweet spot
```yaml
name: "Broken Swing"
family: "medium syncopation, strong swing, moderate entropy"
tempo_hint: 132
swing: 60
bars_before_mutation: 4
mutation_rate: 0.4
target: {syncopation: 0.42, entropy: 0.40, max_swap_distance: 5}
lanes:
  - role: Kick
    generator: "two_step_markov_weak_only"
    resolution: "1/16"
    loop_steps: 32
    density: 0.12
    prob_floor_ceiling: [0.1, 1.0]
    velocity: {mean: 0.9, spread: 0.03, accent_steps: [0, 16]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Downbeats of each bar locked, rest is a 2-bar Markov figure, mutated only at weak steps."
  - role: Snare
    generator: "backbeat_locked"
    resolution: "1/16"
    loop_steps: 16
    density: 0.125
    prob_floor_ceiling: [0.9, 1.0]
    velocity: {mean: 0.85, spread: 0.03, accent_steps: [4, 12]}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Second anchor for broken kick; +5 ms laid-back offset."
  - role: Hat
    generator: "16ths_swung_metric_velocity"
    resolution: "1/16"
    loop_steps: 16
    density: 0.7
    prob_floor_ceiling: [0.35, 1.0]
    velocity: {mean: 0.55, spread: 0.06, accent_steps: [0, 2, 4, 6, 8, 10, 12, 14]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.04
    notes: "Swing 60% is under the 62% cap for 100–135 bpm (rule 16); kick stays straight."
  - role: Rim
    generator: "markov_order2_metric_context"
    resolution: "1/16"
    loop_steps: 16
    density: 0.18
    prob_floor_ceiling: [0.15, 0.75]
    velocity: {mean: 0.6, spread: 0.08, accent_steps: [7, 14]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.06
    notes: "Swing 56% (4 points less than hat, rule 16) for differential-swing liveliness."
  - role: Texture
    generator: "sparse_phrase_accent"
    resolution: "1/4"
    loop_steps: 16
    density: 0.03
    prob_floor_ceiling: [0.0, 0.4]
    velocity: {mean: 0.4, spread: 0.1, accent_steps: [0]}
    microtiming_ms: {jitter: 4, drift: "white"}
    ratchet_prob: 0.0
    notes: "Phrase-start accent only."
```

### 11.8 Dust Pulse — sparse, low density, high timbral/velocity variance
```yaml
name: "Dust Pulse"
family: "low density, low syncopation, high velocity/timbre variance"
tempo_hint: 112
swing: 55
bars_before_mutation: 8
mutation_rate: 0.25
target: {syncopation: 0.18, entropy: 0.30, max_swap_distance: 3}
lanes:
  - role: Kick
    generator: "half_time_template"
    resolution: "1/16"
    loop_steps: 32
    density: 0.06
    prob_floor_ceiling: [0.3, 1.0]
    velocity: {mean: 0.9, spread: 0.04, accent_steps: [0, 16]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Sparse anchor; low density means each event's timbre carries the interest."
  - role: Hat
    generator: "euclidean(5,16)_rotating_per_phrase"
    resolution: "1/16"
    loop_steps: 16
    density: 0.31
    prob_floor_ceiling: [0.4, 1.0]
    velocity: {mean: 0.5, spread: 0.12, accent_steps: [2, 10]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.03
    notes: "Wide velocity spread acceptable at low density; rotation = displacement mutation."
  - role: Rim
    generator: "single_displaced_hit"
    resolution: "1/16"
    loop_steps: 16
    density: 0.0625
    prob_floor_ceiling: [0.5, 0.9]
    velocity: {mean: 0.7, spread: 0.06, accent_steps: [12]}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Backbeat substitute; +6 ms laid back."
  - role: Tom/Bell
    generator: "call_response_2bar"
    resolution: "1/8T"
    loop_steps: 12
    density: 0.17
    prob_floor_ceiling: [0.2, 0.8]
    velocity: {mean: 0.55, spread: 0.1, accent_steps: [0, 7]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Ternary bell answering in bar 2; off-beatness 1–2 (Toussaint) for a timeline feel."
  - role: Texture
    generator: "sparse_phrase_accent"
    resolution: "1/4"
    loop_steps: 32
    density: 0.06
    prob_floor_ceiling: [0.0, 0.6]
    velocity: {mean: 0.5, spread: 0.12, accent_steps: [0]}
    microtiming_ms: {jitter: 5, drift: "white"}
    ratchet_prob: 0.0
    notes: "Field-recording wash up to once per 2 bars — sparse accent, never on kick-masked low band (rule 18)."
```

---

## 12. Open questions and validation plan

- **The inverted U is not universal** (Senn 2018). Validate the band in rule 3 with listening tests on *field-recording* timbres. Texture-rich, soft-attack sounds may shift the optimum toward lower syncopation, because blurred onsets already add uncertainty (Danielsen 2019).
- **Microtiming exponent:** expose β (0.5–1.2) as a hidden parameter and A/B-test it. The data say "correlated > white", not a specific β.
- **IDyOM-lite thresholds** (2.5 bits and so on) are design defaults and need calibration on generated corpora: log IC distributions and compare with listener "random vs alive" judgments.
- **Items cited from memory** (verify before external publication): Gómez et al. 2007 comparison results; Friberg & Sundström exact ratio values; Cheung 2019 / Gold 2019; Margulis 2013; Danielsen 2019; Pressing 2002.

## Sources (accessed Dec 2026)
- Witek et al. 2014, *Syncopation, body-movement and pleasure in groove music*, PLoS ONE — https://pmc.ncbi.nlm.nih.gov/articles/PMC3989225/
- Matthews et al. 2019, *The sensation of groove is affected by the interaction of rhythmic and harmonic complexity*, PLoS ONE — https://pmc.ncbi.nlm.nih.gov/articles/PMC6328141
- Senn et al. 2016, *Experimental investigation of microtiming and groove* (Frontiers) — https://pmc.ncbi.nlm.nih.gov/articles/PMC5050221
- Senn et al. 2018, *Groove in drum patterns as a function of both rhythmic properties and listeners' attitudes*, PLoS ONE — https://pmc.ncbi.nlm.nih.gov/articles/PMC6025871
- Madison & Sioros 2014, Frontiers — https://pmc.ncbi.nlm.nih.gov/articles/PMC4137755
- Sioros et al. 2014, *Syncopation creates the sensation of groove in synthesized music examples* — https://pmc.ncbi.nlm.nih.gov/articles/PMC4165312
- Hennig et al. 2011, *The nature and perception of fluctuations in human musical rhythms*, PLoS ONE — https://pmc.ncbi.nlm.nih.gov/articles/PMC3202537
- *Rushing or Dragging? ... Correlated Fluctuations in Hi-Hat Timing and Dynamics* — https://arxiv.org/pdf/1904.11752
- Hofmann, Wesolowski & Goebl 2017, JNMR — https://pmc.ncbi.nlm.nih.gov/articles/PMC5706983
- Datseris et al. 2019, *Microtiming deviations and swing feel in jazz*, Sci. Rep. — https://pmc.ncbi.nlm.nih.gov/articles/PMC6934603
- Friberg & Sundström 2002 (KTH summary) — https://www.speech.kth.se/music/performance/Texts/ensemble_swing.htm
- Gómez, Melvin, Rappaport & Toussaint 2005, Bridges — https://archive.bridgesmathart.org/2005/bridges2005-73.html
- Toussaint 2004, *A comparison of rhythmic similarity measures*, ISMIR — https://www.ee.columbia.edu/~dpwe/ismir2004/CRFILES/paper134.pdf
- Post & Toussaint 2011, AAWM — https://oldaawmjournal.iftawm.org/articles/2011b/Toussaint_AAWM_Vol_1_2.pdf
- Butler 2001, *Turning the Beat Around*, MTO 7.6 — https://mtosmt.org/issues/mto.01.7.6/mto.01.7.6.butler.html ; Butler 2006, *Unlocking the Groove* (Indiana UP)
- Zeiner-Henriksen, *Music Moves* groove analysis — https://futurelearn.com/info/courses/music-moves/0/steps/12708 ; Zeiner-Henriksen 2010 PhD *The "PoumTchak" Pattern* (Univ. Oslo)
