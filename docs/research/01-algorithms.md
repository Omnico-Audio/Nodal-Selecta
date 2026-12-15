# 01 — Algorithmic Generators for Stochastic Minimal Beats

Track 1 of 5. Scope: the maths behind generative and stochastic rhythm, mapped onto the existing "Pullup Selecta" engine (16 pads, 840 PPQ, per-pad resolution incl. tuplets, per-pad loop length, per-step velocity / probability / ratchet / nudge / conditional trigs, groove templates, seeded humanize). Percussion only: Kick, Snare, Hat, Rim, Tom/Bell, Shaker, plus Texture for sparse noise accents and swells. Tone is excluded.

---

## 0. Architecture principles (read first)

### 0.1 Generators write proposals, the engine plays steps
Every generator described below should output the same thing, a **per-lane step proposal** that maps directly onto the existing step data model:

```
struct StepProposal {
    float gateProb;     // 0..1  -> step probability (or a hard gate if 1.0)
    float velocity;     // 0..1
    int   nudgeTicks;   // microtiming, in 840-PPQ ticks
    uint8 ratchet;      // 1 = none, 2..4 = repeats
    uint8 condition;    // optional conditional trig (e.g. 1:2, 3:4, FILL, !PRE)
    bool  accent;
};
```

Generators therefore never trigger audio directly. They **render a bar (or phrase) of steps** that the existing sequencer plays. Benefits:
- The user can see what the generator made, and can freeze it to a normal editable pattern ("Print to pads").
- Probability, ratchets, conditional trigs and humanize remain one code path.
- Recall is exact, because the rendered pattern is a pure function of (seed, params, bar index).

### 0.2 Grid arithmetic at 840 PPQ
840 = 2^3 x 3 x 5 x 7, so all the tuplet grids are integer:

| Resolution | Steps / beat | Ticks / step |
|---|---|---|
| 1/8 | 2 | 420 |
| 1/16 | 4 | 210 |
| 1/16T (sextuplet) | 6 | 140 |
| 1/16 quintuplet | 5 | 168 |
| 1/16 septuplet | 7 | 120 |
| 1/32 | 8 | 105 |
| 1/32T | 12 | 70 |

Microtiming conversion: `ticks = ms * bpm * 840 / 60000`. At 124 BPM, 1 tick is about 0.576 ms, so +/-3 ms is about +/-5 ticks. That is fine enough for humanize. Clamp the nudge to less than half a step to keep step order intact.

### 0.3 Determinism: use a counter-based RNG, never a running RNG
This is the most important implementation rule. A DAW loops, scrubs and bounces offline. If the generator pulls numbers from a stateful `std::mt19937` as it plays, bar 17 sounds different depending on where playback started. Instead, derive every random number from a hash of its coordinates:

```
u64 rnd(u64 seed, u32 lane, u32 bar, u32 step, u32 stream) // SplitMix64/PCG-hash of the tuple
```

- `stream` separates uses (gate, velocity, nudge, ratchet, mutation, chaos). Changing the velocity spread then does not reshuffle which steps fire.
- Bar N is computable directly. Evolving processes (walks, CA, Markov, mutation) are re-simulated from bar 0, or from a cached checkpoint every 16 or 32 bars. They are cheap: about 16 steps x 16 lanes per bar.
- The preset stores `masterSeed` plus a per-lane `laneSeed` offset, so re-rolling one lane does not change the others. Use "Lock/dice" buttons per lane.
- A "Variation" knob should be the seed index of a small, browsable set (Variation 1..64), not an opaque 64-bit number.

### 0.4 Structure vs randomness
Minimal techno, minimal house and microhouse work because an **invariant skeleton** (kick grid, clap or rim backbeat) sits under **low-amplitude, high-frequency variation** (hats, shakers, ghost rims, microtiming). Design rule: every preset has at least one "anchor" lane with mutation close to 0. Randomness goes into velocity, microtiming and the weak metric positions first, and into the gates of strong positions last.

---

## 1. Euclidean / Bjorklund rhythms

**How it works.** E(k,n) spreads k onsets as evenly as possible over n steps. Toussaint showed that Bjorklund's algorithm, built from the structure of Euclid's GCD algorithm and originally written for neutron-accelerator timing, generates a large share of traditional world rhythms ([Toussaint, *The Euclidean Algorithm Generates Traditional Musical Rhythms*](https://cgm.cs.mcgill.ca/~godfried/publications/banff.pdf); see also [Demaine et al., *The distance geometry of music*](https://users.monash.edu/~davidwo/papers/Demaine-etal-Rhythm-CGTA.pdf)). The algorithm starts with k "1" groups and n-k "0" groups, repeatedly appends remainder groups to the leading groups, and stops when the remainder has one group or fewer. A cheaper equivalent is Bresenham's line algorithm, `onset(i) = ((i*k) % n) < k`. It produces the **same necklace but a different rotation**. I checked E(5,8): Bjorklund gives `x.xx.xx.` and Bresenham gives `x.x.xx.x`. Pick one canonical form so that the rotation knobs match the textbook patterns.

Selected canonical examples from Toussaint (Bjorklund form):

| E(k,n) | Pattern | Tradition |
|---|---|---|
| E(3,8) | `x..x..x.` | Cuban tresillo / habanera |
| E(5,8) | `x.xx.xx.` | Cuban cinquillo |
| E(5,12) | `x..x.x..x.x.` | Venda clapping song |
| E(7,12) | `x.xx.x.xx.x.` | Ashanti / West African bell |
| E(5,16) | `x..x..x..x..x...` | Bossa nova necklace |
| E(7,16) | `x..x.x.x..x.x.x.` | Samba necklace |
| E(4,9) | `x.x.x.x..` | Turkish aksak |

**Rotation.** `rot` shifts the necklace start, giving the same spacing at a different phase. E(3,8) with rot=2 or 3 is the classic minimal "skippy" off-kick hat or rim. Rotation is the single most musical knob after k, and a random walk over rotation (section 6) is a very effective, non-destructive evolution.

**Euclid with probability.** Keep the Euclidean onsets as the *skeleton* at `p_on` (e.g. 0.9–1.0) and give the *complement* (the rest positions) a low `p_off` (e.g. 0.0–0.15) for ghost notes. A refinement weights `p_off` by distance to the nearest onset, or by metric weight (section 2), so ghosts appear where they make sense.

**Nested / layered Euclid.**
- *Accent Euclid:* a second E(a,k) over the k onsets picks which onsets are accented. Example: E(2,5) accents over E(5,16) gives an internal 3+2 feel.
- *Complement lane:* NOT E(k,n) on a second pad gives an interlocking call-and-response, e.g. hat = complement of a rim.
- *Polymeter:* E(3,7) on loop length 7 against a 16-step kick drifts phase every bar and resolves after lcm(7,16) = 112 steps (7 bars). This maps directly to the per-pad row loop length.
- *Tuplets:* E(5,12) or E(7,12) on 1/16T grids give swung or triplet bell lines with no swing setting at all.

**Character.** Even, balanced, "African/Latin bell" logic. Strong groove and low entropy. At low k it is very minimal, and it becomes over-regular if every lane is Euclidean on the same n.

**Knobs.** `steps n` (= loop length), `hits k`, `rotation`, `p_on`, `p_ghost`, `accent pattern (a)`, `invert`.

**Determinism.** The pattern itself is deterministic. Only the probabilistic gates use `rnd(seed,lane,bar,step,GATE)`.

**Evolution.** Per phrase, step k by +/-1 or rotation by +/-1 with small probability, and mean-revert to the home value (section 6.2). Changing k by 1 alters only about 1–2 onset positions in Bjorklund form, so the move is musically small. Changing n is disruptive and should not be done automatically.

---

## 2. Metric-weight / indispensability maps (the core "density" engine)

**How it works.** Assign each step a weight that reflects its metrical importance. For a 16-step 4/4 bar, a simple hierarchical weight (count of levels where the step is on a boundary) is:

```
step:   0  1  2  3  4  5  6  7  8  9 10 11 12 13 14 15
weight: 4  0  1  0  2  0  1  0  3  0  1  0  2  0  1  0
```

A density knob `d` then picks the steps whose weight-rank falls within the top `d*n`, or gives each step `p = sigmoid((w_norm - (1-d)) * sharpness)`. Clarence Barlow's **indispensability function** (1978) is the refined version. It works on a metric tree of prime subdivisions (2s and 3s), gives every position a unique rank from 0 to n-1, "indicating how important the acoustic presence of an event at this position is for the meter to be recognized," and handles 3-based meters and tuplets correctly ([arXiv 2502.07966](https://arxiv.org/html/2502.07966v2); Barlow, [*Quantification of Harmony and Metre*](https://www.mat.ucsb.edu/Publications/Quantification_of_Harmony_and_Metre.pdf)). Sioros and Guedes' **kin.rhythmicator** builds a real-time generator on this idea, with user controls for event density per bar, amount of variation, syncopation, metrical strength and meter ([NIME 2011](https://nime.org/proc/nime2011_sioros/)).

**Syncopation control.** Invert or rotate the weights for a chosen fraction of hits, or move an onset from a strong step to the preceding weak step (anticipation). The Longuet-Higgins and Lee syncopation measure gives a numeric "syncopation" target that a generator can steer toward.

**Character.** Musically "correct" density. At low density only the downbeats sound, and as density rises the pattern fills hierarchically: 8ths, then 16ths. It is the natural generator for hats and shakers, where density is the main control.

**Knobs.** `density`, `syncopation`, `variation` (amount of randomness around the deterministic ranking), `meter/subdivision` (derived from the pad's resolution), `accent threshold`.

**Determinism and evolution.** Deterministic ranking plus seeded tie-breaking. To evolve, drift density with a bounded pink or OU walk. Because the ranking is fixed, notes are **added and removed in a consistent order**, so density changes sound like a drummer opening up rather than random reshuffling. This is the key property for "evolves without becoming noise."

---

## 3. Topographic maps — Mutable Instruments Grids

**How it works** (verified from the Grids [manual](https://pichenette.readthedocs.io/en/latest/modules/grids/manual/) and `pattern_generator.cc` in the [eurorack repo](https://github.com/pichenettes/eurorack/blob/master/grids/pattern_generator.cc)):
- A **5x5 grid of nodes**. Each node stores, for each of 3 instruments (BD/SD/HH) x 32 steps, a byte "level," which is effectively a per-step priority or probability.
- X and Y (0–255) select a cell: `i = x>>6, j = y>>6`. The four corner nodes are **bilinearly interpolated** (`U8Mix(U8Mix(a,b,x<<2), U8Mix(c,d,x<<2), y<<2)`).
- **Fill/density** per channel: `threshold = ~density` (255 - density), and a hit fires when `level > threshold`. Raising density therefore admits lower-priority steps in a fixed order, which is the same principle as section 2, but the order is learned per style.
- **Chaos:** at step 0 of each pattern, each part gets `perturbation = rand_byte * randomness` (scaled), which is added to the level (saturating). Each bar thus brings a random per-instrument "lift" that adds ghost notes and rolls. Chaos is disabled when the swing option is on.
- **Accent:** a hit with `level > 192` also sets the accent bit.
- The manual says the map was "obtained through machine learning techniques" from "a large collection of electronic music tracks and drum loops," "spatially organized and compressed into a 2-dimensional map."
- Grids also has a **Euclidean mode** (lengths 1–32 from a precomputed LUT; accent output on each cycle start).

**Mapping to this product.** Build our own node tables for 7 percussion roles (Kick, Snare, Hat, Rim, Tom/Bell, Shaker, Texture). Do not copy MI's tables: the Grids firmware is from Émilie Gillet's open-source repo, so check its licence (the older AVR modules are reported to be GPLv3) before reusing any data. Author the nodes from a curated set of minimal patterns (microhouse, minimal techno, dub techno, Romanian minimal, UK garage-skip, Afro-minimal). For each style, the node byte for each step = how strongly that step belongs to the style, e.g. the frequency of that onset across loops of the style, scaled to 0–255. Arrange styles on X = "straight → broken/syncopated" and Y = "sparse/dubby → busy/tribal" so the map reads intuitively. Per-pad resolution means a lane can sample the map at 16, 12 (triplet) or 32 steps. Store node rows at 96 sub-steps (lcm of 16, 12, 32) and resample.

**Character.** The most "producer-friendly" stochastic engine: always genre-plausible, continuous morphing, and density sounds hierarchical.

**Knobs.** `Map X`, `Map Y`, per-lane `Fill`, global `Chaos`, `Accent threshold`. A global `Morph` macro can automate an X/Y path.

**Determinism.** Map lookups are pure. Chaos uses `rnd(seed, lane, bar, 0, CHAOS)`.

**Evolution.** Slow pink-noise drift of X/Y within a radius (e.g. 0.08) around the preset location. Chaos is per bar but bounded. Every 8 or 16 bars, optionally allow a "fill bar" with chaos x2.

---

## 4. Shift-register generators — Music Thing Turing Machine

**How it works.** A circular shift register (16 bits on the Mk2; length switch 2, 3, 4, 5, 6, 8, 12, 16). Each clock rotates the register by one. The bit coming round from the end is **written back either unchanged or flipped**, depending on the big knob ([Sound On Sound review](https://www.soundonsound.com/reviews/music-thing-modular-turing-machine-mkii); [O_C Hemisphere "Shift Register"](https://www.github.com/Chysn/O_C-HemisphereSuite/wiki/Shift-Register-(formerly-Turing))). The knob positions are:
- 12 o'clock: fully random, constantly refreshing.
- Fully clockwise: locked loop.
- Between those: the sequence "slips," with notes replaced one at a time, faster toward the centre.
- Fully anticlockwise: locked again, but the fed-back bit is inverted every pass, so the loop is **double length** (5 → 10).

The **Pulses expander** derives gates from individual bits 1–7 plus OR-combinations 1|2, 2|4, 4|7 and 1|2|4|7. The 8-bit window gives a "voltage" (here: velocity).

**Mapping to a drum lane.**
- Gate = a chosen bit, or an OR/AND of bits. OR raises density and AND thins it, so the bit mask is a density control.
- Velocity = the 8-bit window value / 255, optionally compressed into `[vmin, vmax]`.
- Multiple lanes can tap **different bits of the same register**. They are then rhythmically correlated, being delayed copies of each other: an echo or canon effect that sounds organic and "related." That is a big win for minimal.
- Length = the pad's loop length. Odd lengths (5, 7, 12) against a 16-step kick give polymeter.

**Character.** "Locked but alive." In the lock zone the result is a repeating, slightly odd loop. Near lock it is a loop that mutates one step at a time, the perfect minimal-techno evolution model.

**Knobs.** `Change` (bipolar: −1 = locked inverted/double, 0 = random, +1 = locked), `Length`, `Bit tap / mask`, `Velocity range`, `Write` (manually force 1/0 on next pass), `Seed` (initial register).

**Determinism.** Initial register = `hash(seed, lane)`. The flip decision = `rnd(seed, lane, absoluteStep, FLIP) < p_flip`. The state at bar N is reconstructed by simulation from step 0. That is cheap: it is just bit ops.

**Evolution.** Built in: `p_flip` *is* the mutation rate. Map `mutation_rate` 0..1 to `p_flip` 0..0.5 with a curve (most musical range: 0.01–0.08 per step). Add "bars_before_mutation" as a gate: flipping is only allowed on the first pass of each N-bar block, so the loop repeats N times exactly and then changes.

---

## 5. Markov chains

### 5.1 Step-to-step
**How it works.** The state is the recent history of a lane (e.g. the last 1–3 steps as hit/rest, or hit-with-velocity-class). The transition matrix `P(next | state)` is either learned from a seed pattern or corpus, or drawn by the user. Plain order-1 hit/rest chains lose metrical position and sound aimless. Always **condition on step position** too, i.e. `P(hit | position mod beat, previous k steps)`. That is a "position-conditioned" or variable-order Markov model, and it is equivalent to a small table of `[stepsPerBeat][2^order]` probabilities.

**Character.** Learned "style" continuations: plausible local idioms, such as a hat that tends to double before the snare. Higher orders reproduce the source and lower orders wander.

**Knobs.** `Order` (1–3), `Temperature` (sharpen or flatten the probabilities: `p' = p^(1/T)` then renormalize), `Source` (the pattern it learned from: "learn from current pattern"), `Density bias`.

### 5.2 Bar-to-bar (phrase grammar)
**How it works.** The states are whole-bar variants of a lane or a full kit: A, A', B, Fill, Drop. The transition matrix is, for example:

```
      A    A'   B    Fill Drop
A    .60  .25  .10  .00  .05
A'   .50  .30  .15  .05  .00
B    .40  .20  .30  .10  .00
Fill .90  .00  .10  .00  .00
Drop .70  .30  .00  .00  .00
```

Combine it with a **phrase clock** that forces "Fill" only on bar 4/8/16 (position-conditioned again), and forces "A" on phrase bar 1. This gives the long-form evolution that per-step randomness cannot.

**Determinism.** The chain path is simulated from bar 0 with `rnd(seed, lane, bar, 0, MARKOV)`. Cache it.

**Evolution without noise.** Keep the variants close: A' = A with 1–2 Hamming edits (section 11). A high self-transition probability (> 0.5) for the main groove is the "stickiness" knob.

---

## 6. Random walks, Brownian motion, Ornstein–Uhlenbeck

### 6.1 Discrete random walk
**How it works.** Per bar (or per step), a parameter moves by +/-delta with probability p, with **reflecting** or **wrapping** bounds. Targets: Euclidean rotation (wrap), Euclidean k (reflect within [kmin, kmax]), Grids X/Y, density, accent position, filter/decay macro (if exposed), nudge offset.

### 6.2 Mean-reverting (OU) walk — preferred
`x[t+1] = x[t] + theta*(mu - x[t]) + sigma*N(0,1)`. The parameter wanders but is pulled back to home `mu` (the preset value). `theta` is the "elasticity" knob: 0 is a free Brownian walk that eventually goes anywhere, and 0.3 is tight. **This is the main antidote to "becomes noise over time."** Free Brownian motion has variance growing linearly with time, so after 200 bars a free walk has left the style. OU has a stationary variance of `sigma^2 / (2*theta)` (continuous approximation), so the drift is bounded forever.

**Character.** Slow, organic, "the drummer drifts and comes back."

**Knobs.** `Target param`, `Step size sigma`, `Elasticity theta`, `Rate` (per step / bar / phrase), `Bounds`.

### 6.3 Drunk walk on the step pointer
Another use: the *playhead* of a lane does a weighted walk (+1 with p=0.85, 0 with p=0.05 for a repeat, +2 with p=0.1 for a skip). This creates stutters and skips while still using the lane's own material. Keep it on hats and shakers only.

---

## 7. 1/f (pink) noise for velocity and microtiming

**Why.** Hennig et al. (PLoS ONE 2011) found that human drummers' timing deviations are **long-range correlated (1/f^β-type)**, not white. Listeners **preferred** pieces humanized with long-range correlated fluctuations over white-noise humanization, and judged them *more precise*. The authors note that standard software humanizers are "essentially random number generators" producing uncorrelated deviations ([PMC3202537](https://pmc.ncbi.nlm.nih.gov/articles/PMC3202537)). They also found **no universal exponent**: β varies by player and task. So expose a "colour" knob (β from 0 = white to 2 = Brownian, default about 1) rather than hard-coding pink. A follow-up on hi-hat timing and dynamics questions "universality" further ([arXiv 1904.11752](https://arxiv.org/pdf/1904.11752)), which supports per-lane colour.

**How it works (Voss–McCartney).** Sum N (e.g. 8) random sources. Source j is updated every 2^j steps, so the low octaves change rarely and the high ones often. The sum has an approximately 1/f spectrum. For variable β, use a one-pole-filtered white noise blend, or precompute a spectrally-shaped sequence per seed (FFT with `|X(f)| ~ f^(-β/2)`, then IFFT) over e.g. 4096 steps and index it by absolute step. That is trivially deterministic.

**Mapping.**
- `nudge = jitter_ms * pink(lane, absStep)` plus a separate **per-lane constant offset** (laid-back snare +4 ms, pushed hat −2 ms). The offset is "feel" and the pink part is "life."
- Correlate lanes partially: `pink_lane = a*pink_global + (1-a)*pink_own`. A real drummer drifts as a whole, so `a` is about 0.5.
- Velocity: `v = base + spread * pink(...)`, plus accent structure. Velocity matters more than timing in minimal hats.

**Knobs.** `Jitter ms`, `Colour β` (white ↔ pink ↔ brown), `Ensemble coupling a`, `Push/Pull offset`.

---

## 8. Point processes on a grid: Bernoulli/Poisson, exponential, Gaussian, Hawkes

**Bernoulli per step = discrete Poisson process.** An independent probability p per step gives `Binomial(n,p)` hits per bar, approaching Poisson(λ = n·p) for small p. Inter-onset intervals are **geometric**, the discrete exponential. This is the "maximum entropy" texture: good for Texture swells and sparse shaker grains, bad for anything metrical. Always multiply p by a metric-weight curve (section 2) unless the goal is deliberate a-metric sparkle.

**Exponential IOIs.** Instead of per-step coins, draw the next gap `g ~ Exp(λ)` (in steps), quantize it (`ceil`), and schedule. With a minimum gap `gmin` (a refractory period) this avoids clumps. Excellent for Texture: "a swell roughly every 6 bars, never closer than 2."

**Xenakis.** In *Achorripsis* and the ST pieces, Xenakis specified **densities and distributions rather than notes**. Event counts per time cell follow a Poisson law, and the onsets within a cell follow exponential inter-onset times (Formalized Music, ch. I; [Gibson 2022](https://dspace.uevora.pt/rdpc/bitstream/10174/34491/1/GIBSON%2C%20Beno%C3%AEt.%20%282022%29.%20The%20Use%20of%20Stochastic%20Distributions%20in%20the%20Instrumental%20Works%20of%20Iannis%20Xenakis%20-%20Between%20Chance%20and%20Intuition.pdf); [MIT OCW lecture by Ariza](https://ocw.mit.edu/courses/21m-542-interdisciplinary-approaches-to-musical-time-january-iap-2010/338aff91a50cf939d7857fe9ac4aec13_MIT21M_542IAP10_c8_ariza.pdf), which describes the mean density per movement in events per unit of time, followed by start-time computation). In *Achorripsis*, the cells of a time x timbre matrix get 0, 1, 2, 3... events by Poisson frequencies (from my reading of Formalized Music; verify the exact λ if quoting). Product mapping is a **"Cloud" lane mode**: a phrase is split into cells (1 bar x role), the event count per cell is ~Poisson(λ·density), and the positions inside the cell are drawn uniformly or metric-weighted.

**Xenakis sieves.** Also worth including as a deterministic tool: unions and intersections of residue classes `(modulus, residue)`, e.g. `(3,0) ∪ (8,5)` on a 24-step loop. Sieves are a superset of Euclidean and polymetric patterns. They let a power user type a formula, and they mutate cleanly by changing one residue.

**Gaussian.** Use for **nudge around an anchor** (not for gates). Truncate at +/-2σ and clamp to less than half a step.

**Hawkes (self-exciting) process.** Each hit temporarily raises the probability of the next steps: `p[i] = p0 + Σ α·exp(-(i-j)/τ)` over recent hits j. This produces *clusters* (ghost-note flurries, shaker bursts) separated by space, which is very "field-recording percussion." Cap the cluster size.

**Knobs.** `Rate λ`, `Min gap`, `Cluster α / decay τ`, `Metric bias`, `Distribution` (uniform / exp / Gaussian).

---

## 9. Cellular automata

### 9.1 Elementary (1D, Wolfram rules)
**How it works.** A row of n cells (= the lane's steps, wrap-around) evolves one generation per bar (or per phrase). Each new cell = `rule >> (left<<2 | self<<1 | right) & 1` ([Elementary CA](https://mathworld.wolfram.com/ElementaryCellularAutomaton.html)). Rule behaviour for rhythm:
- **Rule 184** ("traffic"): conserves the number of 1s, and hits move right when there is space. Density is preserved and the pattern slides and regularizes. **Best rule for minimal evolution.**
- **Rule 90 / 150**: additive, self-similar (Sierpinski), periodic for many seeds. Gives structured "breathing."
- **Rule 30**: chaotic. Use only for Texture or as a random source.
- **Rule 110**: complex gliders. Interesting on 32-step lanes.
- **Rules 0, 255** and many class-1 rules die or saturate. Avoid them, or detect the condition and reseed.

**Musical safeguards.** Apply the CA to an **overlay mask** (XOR with the anchor, or AND with a metric-weight allow-list), not to the raw pattern. Detect an all-0 or all-1 row, or a short cycle, and reseed from `hash(seed, generation)`. Limit Hamming change per generation (if a generation changes more than m cells, take only the first m changes in metric-weight order).

### 9.2 Game of Life on the step grid
Rows = lanes (up to 16 pads), columns = steps (16), toroidal. One generation per bar. Life on a 16x16 torus usually decays to still lifes, blinkers or gliders within about 100 generations. **Gliders are rhythmic phase-shifters**, and blinkers alternate 2-bar patterns, which is cute but hard to control. It is better as a "Chaos/Ornament" source feeding the probability of a lane than as a gate generator. Provide a "Life" mutation mode on a 2–4 lane subset (hats/shakers/rims).

**Knobs.** `Rule` (curated list: 184, 90, 150, 30, 110, 54), `Generations per bar`, `Mask mode` (XOR anchor / AND weights / raw), `Reseed on stagnation`.

**Determinism.** Initial row = the lane pattern or `hash(seed)`. Generation g is a pure function of g; checkpoint every 32 generations.

---

## 10. L-systems and grammar-based rhythm

**L-systems.** Rewriting rules applied in parallel. Example: `A → AB, B → A` from axiom A gives the **Fibonacci word** `ABAABABAABAAB...`. Read A = hit + rest (2 steps) and B = hit (1 step), or A = hit and B = rest. The result is quasi-periodic: never exactly repeating, yet strongly ordered, and the onsets are evenly spread at golden-ratio density. That is good for long Texture or Tom/Bell lines that should not loop obviously. Truncate the string at the lane length, or let it run across bars (indexed by absolute step), which gives "never the same bar, never random."

**Stochastic subdivision grammar (more useful).** Generate bar → beats → sub-beats top-down:

```
BAR  → BEAT BEAT BEAT BEAT
BEAT → x . . .  (p=.35) | x . x . (p=.25) | . . x . (p=.2) | x . . x (p=.1) | . x . x (p=.1)
```

The rule weights are per role and per style. The grammar guarantees metrical coherence (decisions happen at beat level) while giving choice. Mutation is "re-expand one non-terminal" per bar, so only one beat changes. That is the most controllable mutation model of all.

**Knobs.** `Rule set` (style), `Depth`, `Re-expansion rate` (= mutation), `Beat lock mask`.

---

## 11. Genetic / evolutionary mutation

**How it works.** A genome = a lane's steps (gate, velocity class, nudge class), or the full kit. Mutation operators, ordered from gentlest to strongest:
1. Velocity tweak.
2. Nudge tweak.
3. **Shift an onset +/-1 step** (preserves the count; the most musical operator).
4. Swap two adjacent steps.
5. Rotate the whole lane by +/-1.
6. Add or remove a ghost on a weak step.
7. Add or remove a hit on a strong step.
8. Crossover with a sibling bar or preset (beat-aligned cut points only).

A fitness function makes it "evolutionary" rather than a random walk. Combine:
- Distance to the anchor pattern (penalize > D).
- Density target.
- Syncopation target (Longuet-Higgins–Lee or weighted note-to-beat distance).
- Inter-lane constraints: no kick and Tom/Bell on the same step, hats avoid snare steps, maximum simultaneous hits.
- Optionally an "evenness" measure (distance to the Euclidean pattern of the same k).

**For a live plugin, skip populations.** Use a **(1+λ) evolution strategy per mutation event**: generate λ = 8 mutants of the current bar and pick the best by fitness, with a seeded tiebreak. This is cheap and deterministic. Interactive evolution ("like/dislike" buttons that adjust fitness weights or pin the current genome as the new anchor) is a great UX hook.

**Evolution without noise.**
- **Anchor + elastic return:** each mutation is accepted only if `HammingDistance(candidate, anchor) <= maxDrift`. With probability `r_return` per phrase, revert one mutated step back to the anchor.
- **Protected steps:** downbeats of anchor lanes are immutable.
- **Mutation budget:** at most m edits per bar per lane. Default 1 edit every 4 bars for anchors, 1–2 per bar for hats.

---

## 12. Other useful approaches

- **Phase / "Reich" drift:** one lane's nudge increases by a constant per bar until it has moved a full step, then the step index shifts. That gives slow phasing between two identical patterns. Very minimal; use it for Rim or Bell.
- **Polymeter from loop lengths:** lane lengths 16 / 12 / 7 / 5 cycle at lcm (= 1680 steps for those four) and sound generative with zero randomness. A "Prime lengths" macro is cheap and effective.
- **Permutation:** shuffle the order of the beat-cells within a bar (Grayscale Permutation-style), with seeded permutations and keeping cell 1 fixed.
- **Necklace / interval-vector browsing:** enumerate all rhythms with k onsets in n steps up to rotation, and rank them by evenness or syncopation. That gives a navigable "rhythm space" slider.
- **Density conductor (macro):** a phrase-level envelope (e.g. 16 or 32 bars: build, peak, break) multiplies all lanes' density and chaos. This gives arrangement-like shape on top of any generator, and is a strong v1 candidate.
- **Conditional trigs as stochastic structure:** the existing `1:2`, `3:4`, `FILL`, `PRE/NEI` conditions are a deterministic, recallable alternative to probability. Generators can emit them, e.g. "hit on bar 4 of 4" rather than "25% every bar," which sounds intentional rather than random.

---

## 13. Guidance: "stochastic but not noise"

1. **Separate skeleton from ornament per lane.** Skeleton uses deterministic generators (Euclid, map threshold, locked Turing). Ornament uses probability (ghosts, ratchets, Texture).
2. **Randomness budget by metric weight.** Strong steps get low randomness and weak steps get high randomness.
3. **Mutation is quantized in time.** Mutate on bar or phrase boundaries (`bars_before_mutation`). Repetition before change is what makes the change audible as development.
4. **Mean-revert everything** (OU walks, Hamming drift limits, elastic return).
5. **Correlate the lanes.** Shared seeds, a shared register (Turing taps), shared pink-noise components, a shared density conductor.
6. **Prefer conditional trigs to low probabilities** for rare events (once per 4 or 8 bars).
7. **Repeat the seeded bar.** A "Repeat" control (e.g. "each generated bar plays 2x") halves the perceived entropy for free.
8. **Constrain the Texture lane:** maximum 1 event per bar, a minimum gap, preferably on bar or phrase boundaries or "after the drop."

---

## 14. Pseudocode sketches (C++-oriented) for the 5 most useful generators

### 14.1 Counter-based RNG (shared foundation)
```cpp
static inline uint64_t mix64(uint64_t z) {            // SplitMix64 finaliser
    z += 0x9E3779B97F4A7C15ull;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}
enum Stream : uint32_t { GATE=1, VEL, NUDGE, RATCHET, MUTATE, CHAOS, MARKOV, FLIP };
inline float urand(uint64_t seed, uint32_t lane, uint32_t bar, uint32_t step, Stream s) {
    uint64_t h = mix64(seed ^ mix64(((uint64_t)lane << 48) ^ ((uint64_t)bar << 20) ^ ((uint64_t)step << 4) ^ s));
    return (h >> 40) * (1.0f / 16777216.0f);          // 24-bit float in [0,1)
}
```

### 14.2 Euclid with rotation, probability and accents
```cpp
std::vector<uint8_t> bjorklund(int k, int n) {         // canonical Toussaint form
    if (k <= 0) return std::vector<uint8_t>(n, 0);
    if (k >= n) return std::vector<uint8_t>(n, 1);
    std::vector<std::vector<uint8_t>> a(k, {1}), b(n - k, {0});
    while (b.size() > 1) {
        size_t m = std::min(a.size(), b.size());
        std::vector<std::vector<uint8_t>> na(m), rest;
        for (size_t i = 0; i < m; ++i) { na[i] = a[i]; na[i].insert(na[i].end(), b[i].begin(), b[i].end()); }
        if (a.size() > m) rest.assign(a.begin() + m, a.end()); else rest.assign(b.begin() + m, b.end());
        a = std::move(na); b = std::move(rest);
    }
    std::vector<uint8_t> out; for (auto& g : a) out.insert(out.end(), g.begin(), g.end());
    for (auto& g : b) out.insert(out.end(), g.begin(), g.end());
    return out;
}

void renderEuclid(const EuclidParams& p, uint64_t seed, int lane, int bar, StepProposal* out) {
    auto pat    = bjorklund(p.k, p.n);
    auto accPat = bjorklund(p.accentK, p.k);           // which onsets are accented
    int onsetIdx = 0;
    for (int i = 0; i < p.n; ++i) {
        int src = (i + p.rotation) % p.n;               // rotate the necklace
        bool on = pat[src];
        out[i].gateProb = on ? p.pOn : p.pGhost * metricWeightNorm(i, p.n);
        out[i].accent   = on && accPat[(onsetIdx) % p.k];
        if (on) ++onsetIdx;
        out[i].velocity = out[i].accent ? p.velAccent : (on ? p.velMain : p.velGhost);
    }
}
```

### 14.3 Topographic map (Grids-style) with chaos
```cpp
struct MapNode { uint8_t level[kRoles][96]; };        // 96 = lcm(16,12,32) sub-steps
MapNode nodes[5][5];

uint8_t readMap(int role, int sub, float x, float y) { // x,y in [0,1]
    float fx = x * 4.f, fy = y * 4.f;
    int i = std::min(int(fx), 3), j = std::min(int(fy), 3);
    float tx = fx - i, ty = fy - j;
    auto L = [&](int a, int b) { return float(nodes[a][b].level[role][sub]); };
    float top = juce::jmap(tx, L(i, j),   L(i+1, j));
    float bot = juce::jmap(tx, L(i, j+1), L(i+1, j+1));
    return uint8_t(juce::jmap(ty, top, bot));
}

void renderMap(const MapLane& L, const Global& g, uint64_t seed, int lane, int bar, StepProposal* out) {
    float chaos = urand(seed, lane, bar, 0, CHAOS) * g.chaos * 255.f * 0.25f; // per-bar lift
    float threshold = 255.f * (1.f - L.fill);
    for (int i = 0; i < L.steps; ++i) {
        int sub = i * 96 / L.steps;
        float lvl = std::min(255.f, readMap(L.role, sub, g.x, g.y) + chaos);
        bool hit  = lvl > threshold;
        // soft edge: steps just below threshold become low-probability ghosts
        out[i].gateProb = hit ? 1.f : std::max(0.f, 1.f - (threshold - lvl) / L.softness) * L.ghostAmt;
        out[i].accent   = lvl > L.accentThreshold;     // e.g. 192
        out[i].velocity = juce::jmap(lvl / 255.f, L.velMin, L.velMax);
    }
}
```

### 14.4 Turing-style shift register with taps
```cpp
struct Turing { uint32_t reg; int len; };

// Reconstruct state at absolute step s by simulation (cache checkpoints every 512 steps).
void turingStep(Turing& t, float change /* -1..1 */, uint64_t seed, int lane, uint32_t absStep, bool mutateWindowOpen) {
    uint32_t last = (t.reg >> (t.len - 1)) & 1u;
    float pFlip = 0.5f * (1.f - std::abs(change));      // 0 at the locked ends, 0.5 at centre
    pFlip = pFlip * pFlip * 2.f;                        // musical curve: fine control near lock
    bool flip = mutateWindowOpen && urand(seed, lane, absStep / 16, absStep % 16, FLIP) < pFlip;
    if (change <= -0.98f) flip = true;                  // inverted lock -> double-length loop
    uint32_t in = last ^ (flip ? 1u : 0u);
    t.reg = ((t.reg << 1) | in) & ((1u << t.len) - 1u);
}

StepProposal turingOut(const Turing& t, uint8_t tapMask, bool useAnd, float vMin, float vMax) {
    uint32_t taps = t.reg & tapMask;
    bool gate = useAnd ? (taps == tapMask) : (taps != 0);
    float v = float(t.reg & 0xFF) / 255.f;
    return { gate ? 1.f : 0.f, juce::jmap(v, vMin, vMax), 0, 1, 0, v > 0.75f };
}
// Multiple lanes share one Turing reg with different tapMasks -> correlated canon-like parts.
```

### 14.5 Anchored mutation (bar-level evolution) — (1+λ) with drift limit
```cpp
Pattern evolveBar(const Pattern& current, const Pattern& anchor, const MutParams& m,
                  uint64_t seed, int lane, int bar) {
    if (bar % m.barsBeforeMutation != 0) return current;          // repeat, then change
    if (urand(seed, lane, bar, 0, MUTATE) > m.rate) return current;
    Pattern best = current; float bestScore = -1e9f;
    for (int c = 0; c < m.lambda; ++c) {                            // lambda ~ 8 candidates
        Pattern cand = current;
        int nOps = 1 + int(urand(seed, lane, bar, 100 + c, MUTATE) * m.maxEditsPerBar);
        for (int e = 0; e < nOps; ++e)
            applyOp(cand, pickOp(m.opWeights, urand(seed, lane, bar, 200 + c*8 + e, MUTATE)),
                    seed, lane, bar, c*8 + e);                      // shift/swap/ghost/vel...
        if (hamming(cand, anchor) > m.maxDrift) continue;           // elastic leash
        if (violatesProtected(cand, anchor, m.protectMask)) continue;
        float s = -m.wDensity * std::abs(density(cand) - m.targetDensity)
                  -m.wSync    * std::abs(syncopation(cand) - m.targetSync)
                  -m.wAnchor  * hamming(cand, anchor)
                  + 1e-3f * urand(seed, lane, bar, 300 + c, MUTATE); // seeded tiebreak
        if (s > bestScore) { bestScore = s; best = cand; }
    }
    if (urand(seed, lane, bar, 1, MUTATE) < m.returnProb) revertOneStepToward(best, anchor, seed, lane, bar);
    return best;
}
// Render bar N: start from anchor at bar 0 and fold evolveBar over bars (checkpoint every 32 bars).
```

### 14.6 Pink noise for nudge / velocity (Voss–McCartney, deterministic by absolute step)
```cpp
float pink(uint64_t seed, int lane, uint32_t absStep, int octaves = 8) {
    float sum = 0.f;
    for (int j = 0; j < octaves; ++j) {
        uint32_t block = absStep >> j;                  // source j changes every 2^j steps
        sum += urand(seed, lane, block, j, NUDGE) * 2.f - 1.f;
    }
    return sum / std::sqrt(float(octaves));             // roughly unit-ish; normalise empirically
}
int nudgeTicks(const Humanize& h, float bpm, uint64_t seed, int lane, uint32_t absStep, int stepTicks) {
    float shared = pink(seed, 999, absStep), own = pink(seed, lane, absStep);
    float ms = h.offsetMs + h.jitterMs * (h.coupling * shared + (1.f - h.coupling) * own);
    int t = int(std::lround(ms * bpm * 840.f / 60000.f));
    return juce::jlimit(-stepTicks / 2 + 1, stepTicks / 2 - 1, t);
}
```
(Aligning the blocks per octave with `absStep >> j` is a simplified, stateless Voss variant. It is deterministic and scrub-safe.)

---

## 15. Knob summary per generator (for UI planning)

| Generator | Primary knobs | Evolution control |
|---|---|---|
| Euclid | k, n, rotation, p_on, p_ghost, accentK | walk on rotation / k (OU) |
| Metric map | density, syncopation, variation | pink drift of density |
| Grids-map | X, Y, fill/lane, chaos, accent thr | X/Y drift radius, fill-bar every N |
| Turing | change (bipolar), length, tap mask, vel range | change = p_flip, gated per N bars |
| Markov step | order, temperature, source | temperature, relearn |
| Markov bar | variant set, stickiness, phrase len | built-in |
| Walk / OU | target, sigma, theta, rate | built-in |
| Pink humanize | jitter ms, colour β, coupling, offset | n/a (continuous) |
| Poisson / Hawkes | λ, min gap, cluster α/τ, metric bias | λ via conductor |
| CA | rule, gen/bar, mask mode | built-in + reseed |
| Grammar | style rules, re-expand rate, beat lock | re-expand rate |
| Evolutionary | rate, max drift, edits/bar, targets | built-in |

---

## 16. Preset proposals

```yaml
name: "Bossa Dust"
family: "Euclidean"
tempo_hint: 122
swing: 54
bars_before_mutation: 8
mutation_rate: 0.15
lanes:
  - role: Kick
    generator: "euclid(4,16,rot=0)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.25
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.9, spread: 0.04, accent_steps: [0]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Immutable four-floor anchor; everything else breathes around it."
  - role: Rim
    generator: "euclid(5,16,rot=3) + ghost(p=0.08, metric)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.31
    prob_floor_ceiling: [0.85, 1.0]
    velocity: {mean: 0.7, spread: 0.12, accent_steps: [3, 11]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.02
    notes: "Bossa-nova necklace (Toussaint E(5,16)) rotated off the kick; OU walk on rotation +/-1 every 8 bars."
  - role: Hat
    generator: "metricmap(density=0.55, sync=0.2)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.55
    prob_floor_ceiling: [0.5, 1.0]
    velocity: {mean: 0.55, spread: 0.2, accent_steps: [2, 6, 10, 14]}
    microtiming_ms: {jitter: 4, drift: "pink"}
    ratchet_prob: 0.04
    notes: "Offbeat-first fill order; pink velocity gives the 'played' feel."
  - role: Shaker
    generator: "euclid(7,12,rot=0) p_on=0.7"
    resolution: "1/16T"
    loop_steps: 12
    density: 0.58
    prob_floor_ceiling: [0.4, 0.8]
    velocity: {mean: 0.4, spread: 0.15, accent_steps: [0, 6]}
    microtiming_ms: {jitter: 5, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Ashanti bell timeline E(7,12) on triplet grid adds 3-against-4 lilt without a swing setting."
```

```yaml
name: "Turing Rims"
family: "Turing"
tempo_hint: 126
swing: 52
bars_before_mutation: 4
mutation_rate: 0.08
lanes:
  - role: Kick
    generator: "euclid(4,16,rot=0)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.25
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.92, spread: 0.03, accent_steps: [0, 8]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Anchor."
  - role: Rim
    generator: "turing(len=16, change=+0.85, taps=bit0|bit3)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.35
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.65, spread: 0.2, accent_steps: []}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.03
    notes: "Near-locked register: a loop that slips one step every few bars. Velocity from 8-bit window."
  - role: Tom/Bell
    generator: "turing(shared=Rim, taps=bit5&bit6)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.12
    prob_floor_ceiling: [0.8, 1.0]
    velocity: {mean: 0.55, spread: 0.15, accent_steps: []}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Same register, later bits with AND: a sparse delayed 'echo' of the rim line, so the two are related."
  - role: Hat
    generator: "turing(shared=Rim, taps=bit1|bit2|bit4)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.6
    prob_floor_ceiling: [0.6, 1.0]
    velocity: {mean: 0.45, spread: 0.25, accent_steps: [2, 6, 10, 14]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.05
    notes: "OR of three taps = dense, correlated hat bed; mutation only on bar 1 of each 4-bar block."
```

```yaml
name: "Topo Minimal 1"
family: "Grids-map"
tempo_hint: 124
swing: 56
bars_before_mutation: 4
mutation_rate: 0.2
lanes:
  - role: Kick
    generator: "map(x=0.15, y=0.25, fill=0.35)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.35
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.9, spread: 0.05, accent_steps: [0, 8]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Low fill on a straight/sparse map region = 4x4 with an occasional extra 16th kick near the bar end."
  - role: Snare
    generator: "map(x=0.15, y=0.25, fill=0.2)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.2
    prob_floor_ceiling: [0.9, 1.0]
    velocity: {mean: 0.7, spread: 0.1, accent_steps: [4, 12]}
    microtiming_ms: {jitter: 4, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Clap/snare on 2 and 4 only at this fill; chaos adds rare ghosts."
  - role: Hat
    generator: "map(x=0.15, y=0.25, fill=0.6, chaos=0.3)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.6
    prob_floor_ceiling: [0.5, 1.0]
    velocity: {mean: 0.5, spread: 0.2, accent_steps: [2, 6, 10, 14]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.06
    notes: "X/Y pink drift radius 0.06; per-bar chaos lift gives Grids-style ghosts and rolls."
  - role: Shaker
    generator: "map(x=0.3, y=0.4, fill=0.45)"
    resolution: "1/32"
    loop_steps: 32
    density: 0.45
    prob_floor_ceiling: [0.3, 0.8]
    velocity: {mean: 0.35, spread: 0.2, accent_steps: []}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Map sampled at 32 sub-steps; slightly offset map location decorrelates from hats."
```

```yaml
name: "Markov Ghost Rims"
family: "Markov"
tempo_hint: 120
swing: 58
bars_before_mutation: 2
mutation_rate: 0.3
lanes:
  - role: Kick
    generator: "euclid(4,16,rot=0)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.25
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.9, spread: 0.04, accent_steps: [0]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Anchor."
  - role: Rim
    generator: "markov(order=2, position_conditioned=true, source='learn:x..x..x...x..x..', temp=0.8)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.3
    prob_floor_ceiling: [0.6, 1.0]
    velocity: {mean: 0.6, spread: 0.25, accent_steps: []}
    microtiming_ms: {jitter: 4, drift: "pink"}
    ratchet_prob: 0.04
    notes: "Learns local idioms from a seed line and continues them; temperature <1 keeps it close to source."
  - role: Hat
    generator: "barmarkov(states=[A,A',B,Fill], stick=0.65, fill_on=[8,16])"
    resolution: "1/16"
    loop_steps: 16
    density: 0.5
    prob_floor_ceiling: [0.6, 1.0]
    velocity: {mean: 0.5, spread: 0.18, accent_steps: [2, 6, 10, 14]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.08
    notes: "Bar-level chain chooses among close variants; fills forced only on phrase ends."
```

```yaml
name: "Fibonacci Bells"
family: "Grammar"
tempo_hint: 118
swing: 50
bars_before_mutation: 16
mutation_rate: 0.05
lanes:
  - role: Kick
    generator: "euclid(3,8,rot=0) @ 1/8"
    resolution: "1/8"
    loop_steps: 8
    density: 0.375
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.88, spread: 0.05, accent_steps: [0]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Tresillo kick: broken, dubby anchor."
  - role: Tom/Bell
    generator: "lsystem(A->AB, B->A; A='x.', B='x'; run_absolute=true)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.62
    prob_floor_ceiling: [0.35, 0.7]
    velocity: {mean: 0.45, spread: 0.2, accent_steps: []}
    microtiming_ms: {jitter: 5, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Fibonacci word indexed by absolute step: quasi-periodic, never loops exactly, never random. Probabilities thin it."
  - role: Rim
    generator: "grammar(style='dub', reexpand_rate=0.1, beat_lock=[0])"
    resolution: "1/16"
    loop_steps: 16
    density: 0.25
    prob_floor_ceiling: [0.8, 1.0]
    velocity: {mean: 0.6, spread: 0.15, accent_steps: [4, 12]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.02
    notes: "Beat-level subdivision grammar; one beat re-expanded at most per mutation."
  - role: Texture
    generator: "poisson(lambda_per_bar=0.15, min_gap_bars=4, align='bar')"
    resolution: "1/4"
    loop_steps: 16
    density: 0.05
    prob_floor_ceiling: [0.0, 1.0]
    velocity: {mean: 0.4, spread: 0.2, accent_steps: []}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Rare noise swells on bar starts, refractory gap keeps them special."
```

```yaml
name: "Rule 184 Shuffle"
family: "CA"
tempo_hint: 128
swing: 53
bars_before_mutation: 2
mutation_rate: 0.5
lanes:
  - role: Kick
    generator: "euclid(4,16,rot=0)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.25
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.92, spread: 0.03, accent_steps: [0, 8]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Anchor."
  - role: Hat
    generator: "ca(rule=184, init='x.xx..x.x..xx.x.', gen_per=2bars, mask=AND(metric>=0), reseed_on_cycle=true)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.44
    prob_floor_ceiling: [0.7, 1.0]
    velocity: {mean: 0.5, spread: 0.2, accent_steps: [2, 6, 10, 14]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.05
    notes: "Rule 184 conserves hit count, so density never drifts; clumps slide and spread like traffic."
  - role: Shaker
    generator: "ca(rule=90, init=seed, gen_per=4bars, mask=XOR(anchor='..x...x...x...x.'))"
    resolution: "1/16"
    loop_steps: 16
    density: 0.35
    prob_floor_ceiling: [0.3, 0.7]
    velocity: {mean: 0.35, spread: 0.15, accent_steps: []}
    microtiming_ms: {jitter: 4, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Self-similar rule 90 overlay on an offbeat anchor; low probabilities blur the CA's edges."
  - role: Rim
    generator: "euclid(3,16,rot=6)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.19
    prob_floor_ceiling: [0.9, 1.0]
    velocity: {mean: 0.62, spread: 0.1, accent_steps: []}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Fixed counterpoint so the CA motion has something to rub against."
```

```yaml
name: "Prime Drift"
family: "Euclidean / Polymeter"
tempo_hint: 125
swing: 50
bars_before_mutation: 8
mutation_rate: 0.1
lanes:
  - role: Kick
    generator: "euclid(4,16,rot=0)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.25
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.9, spread: 0.03, accent_steps: [0]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Anchor."
  - role: Rim
    generator: "euclid(3,7,rot=1)"
    resolution: "1/16"
    loop_steps: 7
    density: 0.43
    prob_floor_ceiling: [0.9, 1.0]
    velocity: {mean: 0.6, spread: 0.1, accent_steps: [0]}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.0
    notes: "7-step loop against 16: realigns every 7 bars; Ruchenitza spacing."
  - role: Tom/Bell
    generator: "euclid(2,5,rot=0)"
    resolution: "1/16"
    loop_steps: 5
    density: 0.4
    prob_floor_ceiling: [0.5, 0.9]
    velocity: {mean: 0.5, spread: 0.15, accent_steps: []}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.0
    notes: "5-step cycle: full alignment of 16/7/5 only every 560 steps (35 bars). Zero randomness needed for 'generative'."
  - role: Hat
    generator: "metricmap(density=0.5, sync=0.1)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.5
    prob_floor_ceiling: [0.6, 1.0]
    velocity: {mean: 0.5, spread: 0.2, accent_steps: [2, 6, 10, 14]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.03
    notes: "Grounds the polymeter in 4/4."
```

```yaml
name: "Cloud Percussion"
family: "Poisson / Hawkes (Xenakis cloud)"
tempo_hint: 112
swing: 50
bars_before_mutation: 1
mutation_rate: 0.6
lanes:
  - role: Kick
    generator: "euclid(3,16,rot=0)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.19
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.85, spread: 0.05, accent_steps: [0]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Sparse broken anchor so the cloud reads as rhythm, not noise."
  - role: Shaker
    generator: "hawkes(p0=0.06, alpha=0.35, tau=1.5steps, max_cluster=5, metric_bias=0.3)"
    resolution: "1/32"
    loop_steps: 32
    density: 0.2
    prob_floor_ceiling: [0.0, 0.9]
    velocity: {mean: 0.35, spread: 0.25, accent_steps: []}
    microtiming_ms: {jitter: 4, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Self-exciting bursts with silence between: field-recording-like grain clusters."
  - role: Tom/Bell
    generator: "poissoncell(lambda=0.6 per bar, positions=metric_weighted)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.05
    prob_floor_ceiling: [0.0, 1.0]
    velocity: {mean: 0.5, spread: 0.25, accent_steps: []}
    microtiming_ms: {jitter: 6, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Achorripsis-style: event COUNT per bar-cell is Poisson, positions drawn within the cell."
  - role: Texture
    generator: "expgap(mean_bars=6, min_gap_bars=3)"
    resolution: "1/4"
    loop_steps: 16
    density: 0.04
    prob_floor_ceiling: [0.0, 1.0]
    velocity: {mean: 0.35, spread: 0.2, accent_steps: []}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Exponential inter-onset swells with refractory period."
```

```yaml
name: "Elastic Evolver"
family: "Evolutionary"
tempo_hint: 126
swing: 55
bars_before_mutation: 4
mutation_rate: 0.35
lanes:
  - role: Kick
    generator: "fixed('x...x...x...x...')"
    resolution: "1/16"
    loop_steps: 16
    density: 0.25
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.9, spread: 0.03, accent_steps: [0]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Protected anchor (mutation off)."
  - role: Snare
    generator: "evolve(anchor='....x.......x...', ops=[shift,ghost,vel], max_drift=2, edits_per_bar=1, return_p=0.3)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.15
    prob_floor_ceiling: [0.85, 1.0]
    velocity: {mean: 0.72, spread: 0.1, accent_steps: [4, 12]}
    microtiming_ms: {jitter: 4, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Backbeat that grows/loses a ghost or anticipation, then snaps back (elastic leash)."
  - role: Hat
    generator: "evolve(anchor='..x...x...x...x.', ops=[ghost,shift,ratchet,vel], max_drift=4, target_density=0.4, target_sync=0.3, lambda=8)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.4
    prob_floor_ceiling: [0.6, 1.0]
    velocity: {mean: 0.5, spread: 0.2, accent_steps: [2, 6, 10, 14]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.05
    notes: "(1+lambda) ES toward a density/syncopation target; never more than 4 steps from the anchor."
  - role: Rim
    generator: "evolve(anchor='euclid(5,16,rot=3)', ops=[shift,swap], max_drift=2)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.31
    prob_floor_ceiling: [0.8, 1.0]
    velocity: {mean: 0.6, spread: 0.15, accent_steps: []}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.02
    notes: "Count-preserving ops only: the rim keeps its density but wanders between necklace rotations."
```

```yaml
name: "Walking Rotations"
family: "Walk"
tempo_hint: 130
swing: 50
bars_before_mutation: 4
mutation_rate: 0.4
lanes:
  - role: Kick
    generator: "euclid(4,16,rot=0)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.25
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.92, spread: 0.03, accent_steps: [0]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Anchor."
  - role: Hat
    generator: "euclid(9,16, rot=ou(mu=2, theta=0.3, sigma=1, wrap))"
    resolution: "1/16"
    loop_steps: 16
    density: 0.56
    prob_floor_ceiling: [0.7, 1.0]
    velocity: {mean: 0.5, spread: 0.18, accent_steps: [2, 10]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.04
    notes: "Same CAR necklace, phase walks around home rotation; groove changes, density never does."
  - role: Rim
    generator: "euclid(k=ou(mu=3, range=[2,5]), 16, rot=4)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.19
    prob_floor_ceiling: [0.9, 1.0]
    velocity: {mean: 0.62, spread: 0.12, accent_steps: []}
    microtiming_ms: {jitter: 2, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Hit count random-walks 2..5 and is pulled back to 3."
  - role: Shaker
    generator: "drunkplayhead(p_adv=0.85, p_repeat=0.05, p_skip=0.10) over euclid(11,16)"
    resolution: "1/16"
    loop_steps: 16
    density: 0.69
    prob_floor_ceiling: [0.4, 0.8]
    velocity: {mean: 0.35, spread: 0.2, accent_steps: []}
    microtiming_ms: {jitter: 4, drift: "pink"}
    ratchet_prob: 0.0
    notes: "Stutters and skips through its own material; reset to step 0 every bar to stay aligned."
```

```yaml
name: "Sieve Minimal"
family: "Xenakis sieve"
tempo_hint: 123
swing: 52
bars_before_mutation: 8
mutation_rate: 0.12
lanes:
  - role: Kick
    generator: "sieve((4,0))"
    resolution: "1/16"
    loop_steps: 16
    density: 0.25
    prob_floor_ceiling: [1.0, 1.0]
    velocity: {mean: 0.9, spread: 0.03, accent_steps: [0]}
    microtiming_ms: {jitter: 0, drift: "none"}
    ratchet_prob: 0.0
    notes: "Four-floor as the trivial sieve."
  - role: Rim
    generator: "sieve((3,1) & (2,1)) | (8,6)"
    resolution: "1/16T"
    loop_steps: 24
    density: 0.25
    prob_floor_ceiling: [0.8, 1.0]
    velocity: {mean: 0.6, spread: 0.12, accent_steps: []}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.02
    notes: "Residue-class logic on a 24-step triplet grid; mutation = change one residue by +/-1."
  - role: Hat
    generator: "sieve((2,1) | (6,0)) with metric velocity"
    resolution: "1/16"
    loop_steps: 16
    density: 0.62
    prob_floor_ceiling: [0.6, 1.0]
    velocity: {mean: 0.5, spread: 0.2, accent_steps: [2, 6, 10, 14]}
    microtiming_ms: {jitter: 3, drift: "pink"}
    ratchet_prob: 0.05
    notes: "Offbeats plus every 6th step = a slowly cycling extra hat against the bar."
```

---

## Sources
- Toussaint, *The Euclidean Algorithm Generates Traditional Musical Rhythms* — https://cgm.cs.mcgill.ca/~godfried/publications/banff.pdf
- Demaine et al., *The distance geometry of music* — https://users.monash.edu/~davidwo/papers/Demaine-etal-Rhythm-CGTA.pdf
- Mutable Instruments Grids manual — https://pichenette.readthedocs.io/en/latest/modules/grids/manual/
- Grids source, `pattern_generator.cc` — https://github.com/pichenettes/eurorack/blob/master/grids/pattern_generator.cc
- Grids drum-map visualisation — https://handeyeco.github.io/mi-grids-viz
- Turing Machine Mk2 review (Sound On Sound) — https://www.soundonsound.com/reviews/music-thing-modular-turing-machine-mkii
- O_C Hemisphere Shift Register (Turing implementation) — https://www.github.com/Chysn/O_C-HemisphereSuite/wiki/Shift-Register-(formerly-Turing)
- Hennig et al., *The nature and perception of fluctuations in human musical rhythms*, PLoS ONE 2011 — https://pmc.ncbi.nlm.nih.gov/articles/PMC3202537
- *Rushing or Dragging? ... Hi-Hat Timing and Dynamics* — https://arxiv.org/pdf/1904.11752
- Sioros & Guedes, kin.rhythmicator (NIME 2011) — https://nime.org/proc/nime2011_sioros/
- Barlow indispensability (via arXiv 2502.07966) — https://arxiv.org/html/2502.07966v2 ; Barlow, *Quantification of Harmony and Metre* — https://www.mat.ucsb.edu/Publications/Quantification_of_Harmony_and_Metre.pdf
- Gibson, *The Use of Stochastic Distributions in the Instrumental Works of Iannis Xenakis* (2022) — link in section 8
- Ariza, MIT 21M.542 lecture on Xenakis / stochastic music — link in section 8
- Elementary cellular automata — https://mathworld.wolfram.com/ElementaryCellularAutomaton.html
