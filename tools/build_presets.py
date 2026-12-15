"""Nodal Selecta: translate the merged preset bank (presets/preset-bank.yaml) into presets/presets.json
and prototype/presets.js.

Translate the merged preset bank into one generator grammar the prototype runs.

Grammar (per lane `g`):
  pat    {t:'pat', s}          x=hit, o=ghost hit, ?=p0.5, 1-9 = p0.1..0.9, .=rest
  prob   {t:'prob', v:[...]}   per-step probability
  metric {t:'metric', d, sync} probability from metric weight (d=density, sync=weak-step bias)
  reg    {t:'reg', id, len, taps:[..], p}  shared Turing-style register, lane reads taps (OR)
  ca     {t:'ca', rule, init, every, xor?}  cellular automaton, one generation per `every` bars
  hawkes {t:'hawkes', p0, a, tau, max}     self-exciting clusters
  pois   {t:'pois', rate, gap, slots}      rare events: mean `rate` per bar, min `gap` bars, on `slots`
  markov {t:'markov', learn, temp}         position-conditioned, damped after a hit
  not    {t:'not', of, take}               plays the complement of lane `of` (interlock)
  tihai  {t:'tihai', p, phrase}            phrase-end triple figure landing on the next downbeat
  alt    {t:'alt', of}                     plays pulses where lane `of` doesn't (alternation)
Lane mods: anchor, ghost, nudge(ms), rotEvery(bars), drift(ticks/bar), lens+lensEvery, cond[[step,a,b]],
  notPrevStep, rep{n,pace,velEnd}, rotWalk{mu,sigma,theta}, kWalk{lo,hi}, swingT[3 ratios], morph(bars),
  pitch[semitones], akufen, khali{bar,of,mult}, fill[bars], excerpt, drunk, dice:'pass'
"""
import yaml, json, re, math, pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent

SRC = ROOT / 'presets' / 'preset-bank.yaml'
RES = {'1/4': 840, '1/8': 420, '1/16': 210, '1/32': 105, '1/8T': 280, '1/16T': 140,
       '1/16Q': 168, '1/20': 168, '1/28': 120}


def bjork(k, n):
    """Classic Bjorklund (Toussaint 2005); rotated to start on a hit."""
    if k <= 0: return '.' * n
    if k >= n: return 'x' * n
    counts, rem = [], [k]
    divisor, level = n - k, 0
    while True:
        counts.append(divisor // rem[level]); rem.append(divisor % rem[level])
        divisor = rem[level]; level += 1
        if rem[level] <= 1: break
    counts.append(divisor)
    out = []
    def build(lv):
        if lv == -1: out.append('.')
        elif lv == -2: out.append('x')
        else:
            for _ in range(counts[lv]): build(lv - 1)
            if rem[lv] != 0: build(lv - 2)
    build(level)
    s = ''.join(out); i = s.index('x')
    return s[i:] + s[:i]


def eu(k, n, rot=0):
    s = bjork(k, n); rot %= n
    return s[rot:] + s[:rot] if rot else s


def sieve(terms, n):
    return ''.join('x' if any(i % m == r for m, r in terms) else '.' for i in range(n))


def fib_word(n):
    a, b = 'x.', 'x'   # A->AB, B->A with A='x.', B='x'
    A, B = 'A', 'B'
    w = 'A'
    while len(w.replace('A', 'xx').replace('B', 'x')) < n * 2:
        w = ''.join('AB' if c == 'A' else 'A' for c in w)
    s = ''.join(a if c == 'A' else b for c in w)
    return s[:n]


def pat(s): return {'t': 'pat', 's': s}
def prob(v): return {'t': 'prob', 'v': v}
def metric(d, sync=0.0): return {'t': 'metric', 'd': d, 'sync': sync}

FOUR = 'x...x...x...x...'
OFF = '..x...x...x...x.'

# (preset name, lane index) -> dict with 'g' and optional mods / overrides
O = {
 # --- Metronome Heart
 ('Metronome Heart', 0): {'g': pat(FOUR), 'anchor': 1},
 ('Metronome Heart', 1): {'g': pat('..x...x...x...x.'), 'ghost': 0.15},
 ('Metronome Heart', 2): {'g': metric(0.9, 0.0)},
 ('Metronome Heart', 3): {'g': pat('....x.......x...'), 'nudge': 8},
 # --- Poumtchak Minimal
 ('Poumtchak Minimal', 0): {'g': pat(FOUR), 'anchor': 1},
 ('Poumtchak Minimal', 1): {'g': pat(OFF), 'anchor': 1},
 ('Poumtchak Minimal', 2): {'g': metric(0.85, 0.0), 'sel': 'round_robin'},
 ('Poumtchak Minimal', 3): {'g': pat('.......x........')},
 # --- Fourth Iteration
 ('Fourth Iteration', 0): {'g': pat('x...x...x...x.o.'), 'anchor': 1, 'cond': [[14, 4, 4]]},
 ('Fourth Iteration', 1): {'g': pat('...6...x...6....'), 'notPrevStep': [[7, 3]]},
 ('Fourth Iteration', 2): {'g': prob([0.35, 0.35, 1, 0.35, 0.35, 0.35, 1, 0.35, 0.35, 0.35, 1, 0.35, 0.35, 0.35, 1, 0.35]), 'rep': {'n': 2, 'pace': 0, 'velEnd': 0.6}, 'repSteps': [15]},
 ('Fourth Iteration', 3): {'g': pat('x...............'), 'cond': [[0, 1, 8]]},
 # --- Sweet Spot
 ('Sweet Spot', 0): {'g': prob([1, 0, 0, 0, 1, 0, 0, 0.15, 1, 0, 0, 0.2, 1, 0, 0, 0.1]), 'anchor': 1},
 ('Sweet Spot', 1): {'g': pat('....x.......x...'), 'fill': [4], 'fillPat': '....x.......x..o'},
 ('Sweet Spot', 2): {'g': pat(eu(7, 16, 2))},
 ('Sweet Spot', 3): {'g': {'t': 'markov', 'learn': '..x..x....x..x..', 'temp': 0.8}},
 ('Sweet Spot', 4): {'g': {'t': 'pois', 'rate': 0.25, 'gap': 4, 'slots': [0]}},
 # --- Static Party
 ('Static Party (Villalobos-long)', 0): {'g': pat('xxxx'), 'anchor': 1},
 ('Static Party (Villalobos-long)', 1): {'g': prob([0.7, 0.5, 1, 0.5] * 4), 'acc': [2, 6, 10, 14]},
 ('Static Party (Villalobos-long)', 2): {'g': pat('x..x..x...x.x...' + '3..3..3...3.3...'.replace('3', '?')), 'ghost': 0.05, 'pitch': [0, -2, 6]},
 ('Static Party (Villalobos-long)', 3): {'g': {'t': 'pois', 'rate': 0.0625, 'gap': 12, 'slots': [7]}, 'excerpt': 1},
 # --- Flicker
 ('Flicker (Burial/Akufen cut-up)', 0): {'g': pat('x......3..x.....'.replace('3', '?')), 'anchor': 1},
 ('Flicker (Burial/Akufen cut-up)', 1): {'g': pat('....x.......x...'), 'nudge': 11},
 ('Flicker (Burial/Akufen cut-up)', 2): {'g': metric(0.35, 0.6), 'akufen': 1},
 ('Flicker (Burial/Akufen cut-up)', 3): {'g': {'t': 'pois', 'rate': 0.3, 'gap': 4, 'slots': [0]}, 'excerpt': 1},
 # --- Markov Ghost Rims
 ('Markov Ghost Rims', 1): {'g': {'t': 'markov', 'learn': 'x..x..x...x..x..', 'temp': 0.8}},
 ('Markov Ghost Rims', 2): {'g': prob([0.2, 0.3, 1, 0.3] * 4), 'fill': [8, 16]},
 # --- Recurrence Ghosts
 ('Recurrence Ghosts', 0): {'g': pat('x...x...x.x.x...'), 'anchor': 1, 'cond': [[10, 4, 4]]},
 ('Recurrence Ghosts', 1): {'g': prob([0.3, 0.3, 1, 0.3] * 4), 'rep': {'n': 3, 'pace': 0.4, 'velEnd': 0.4}, 'repSteps': [15]},
 ('Recurrence Ghosts', 2): {'g': pat('...x...x.....x..')},
 ('Recurrence Ghosts', 3): {'g': pat('x..x.x.'), 'cond': [[0, 1, 8], [0, 5, 8]]},
 # --- Polymeter Drift
 ('Polymeter Drift', 0): {'g': prob([1, 0, 0, 0, 0.5, 0, 0, 0, 1, 0, 0.5, 0, 0.5, 0, 0, 0]), 'anchor': 1},
 ('Polymeter Drift', 1): {'g': pat(OFF), 'ghost': 0.12},
 ('Polymeter Drift', 2): {'g': pat(eu(3, 10))},
 ('Polymeter Drift', 3): {'g': pat(eu(5, 12))},
 ('Polymeter Drift', 4): {'g': {'t': 'pois', 'rate': 0.25, 'gap': 4, 'slots': [0]}},
 # --- Kitchen
 ('Polymeter 16/12/10 Kitchen', 0): {'g': pat(FOUR), 'anchor': 1},
 ('Polymeter 16/12/10 Kitchen', 1): {'g': pat(eu(3, 12))},
 ('Polymeter 16/12/10 Kitchen', 2): {'g': pat(eu(4, 10)), 'ghost': 0.15},
 ('Polymeter 16/12/10 Kitchen', 3): {'g': pat(OFF)},
 # --- Prime Factor (binary products, precomputed)
 ('Prime Factor', 0): {'g': pat(FOUR), 'anchor': 1},
 ('Prime Factor', 1): {'g': pat(sieve([(3, 2), (7, 0)], 16))},
 ('Prime Factor', 2): {'g': pat(sieve([(5, 3), (7, 3)], 16))},
 ('Prime Factor', 3): {'g': pat(''.join('x' if (i % 9 == 6) and not (i % 5 == 3 or i % 7 == 3) else '.' for i in range(16)))},
 # --- Clapping Phase
 ('Clapping Phase', 0): {'g': pat('xxx.xx.x.xx.'), 'anchor': 1},
 ('Clapping Phase', 1): {'g': pat('xxx.xx.x.xx.'), 'rotEvery': 6},
 ('Clapping Phase', 2): {'g': pat('xxxx'), 'anchor': 1},
 # --- Tape Drift
 ('Tape Drift (continuous phase)', 0): {'g': pat(eu(5, 16)), 'anchor': 1},
 ('Tape Drift (continuous phase)', 1): {'g': pat(eu(5, 16)), 'drift': 6},
 ('Tape Drift (continuous phase)', 2): {'g': pat('xxx6'.replace('6', '?')), 'anchor': 1},
 # --- Additive Woods
 ('Additive Woods', 0): {'g': pat('x.x.x.x.'), 'lens': [3, 4, 5, 6, 7, 8, 7, 6, 5, 4], 'lensEvery': 4, 'pitch': [0, 1, 7]},
 ('Additive Woods', 1): {'g': pat('xxxx'), 'anchor': 1},
 ('Additive Woods', 2): {'g': pat(OFF), 'ghost': 0.2},
 # --- Quintuplet Rain
 ('Quintuplet Rain (5:4)', 0): {'g': pat(eu(3, 5) * 4)},
 ('Quintuplet Rain (5:4)', 1): {'g': pat('xxxx'), 'anchor': 1},
 ('Quintuplet Rain (5:4)', 2): {'g': pat('.?.?.?.?')},
 # --- Standard Bell Ritual
 ('Standard Bell Ritual', 0): {'g': pat('x.x.xx.x.x.x'), 'anchor': 1},
 ('Standard Bell Ritual', 1): {'g': pat('xx8x'.replace('8', '?')), 'anchor': 1},
 ('Standard Bell Ritual', 2): {'g': prob([0.9, 0.5, 0.7] * 4), 'swingT': [27, 33, 40]},
 ('Standard Bell Ritual', 3): {'g': prob(([0, 0.3, 0, 0.3, 0, 0, 0.3, 0, 0.3, 0, 0.3, 0]) * 2), 'pitch': [0, -1, 6]},
 # --- Clave Family Drift
 ('Clave Family Drift', 0): {'g': pat('x..x..x...x.x...'), 'anchor': 1, 'clave': 1},
 ('Clave Family Drift', 1): {'g': pat('x3x3'), 'anchor': 1},
 ('Clave Family Drift', 2): {'g': pat('x.xx.x.xx.x.x.xx'.replace('.', '2'))},
 ('Clave Family Drift', 3): {'g': {'t': 'pois', 'rate': 0.125, 'gap': 8, 'slots': [7]}},
 # --- Kotekan Dishes
 ('Kotekan Dishes', 0): {'g': pat(eu(9, 16, 3)), 'pitch': [0, 2]},
 ('Kotekan Dishes', 1): {'g': {'t': 'not', 'of': 0, 'take': 0.5}},
 ('Kotekan Dishes', 2): {'g': pat('x.x.'), 'anchor': 1},
 # --- Krakeb Ambiguity
 ('Krakeb Ambiguity', 0): {'g': pat('x.ox.ox.ox.o'), 'swingT': [0, 27, 60], 'morph': 16},
 ('Krakeb Ambiguity', 1): {'g': pat('xxxx'), 'anchor': 1},
 ('Krakeb Ambiguity', 2): {'g': pat('????????'), 'morphDuck': 1},
 # --- Tihai
 ('Tihai Cadence Minimal', 0): {'g': pat('xxxx'), 'anchor': 1, 'khali': {'bar': 2, 'of': 4, 'mult': 0.3}},
 ('Tihai Cadence Minimal', 1): {'g': {'t': 'tihai', 'p': 0.3, 'phrase': 4}, 'pitch': [0]},
 ('Tihai Cadence Minimal', 2): {'g': prob([0.4 if c == 'x' else 0 for c in eu(5, 16)])},
 ('Tihai Cadence Minimal', 3): {'g': {'t': 'pois', 'rate': 0.2, 'gap': 4, 'slots': [0]}},
 # --- Three-Three-Two
 ('Three-Three-Two', 0): {'g': pat('x..x..x.x..x..x.'), 'anchor': 1},
 ('Three-Three-Two', 1): {'g': pat('xxxxxxxx')},
 ('Three-Three-Two', 2): {'g': pat('............x.......' + '........x...'.replace('x', '?'))},
 ('Three-Three-Two', 3): {'g': metric(0.8, 0.0)},
 # --- Bossa Dust
 ('Bossa Dust', 1): {'g': pat(eu(5, 16, 3)), 'ghost': 0.08},
 ('Bossa Dust', 2): {'g': metric(0.55, 0.2)},
 ('Bossa Dust', 3): {'g': prob([0.7 if c == 'x' else 0 for c in eu(7, 12)])},
 # --- Broken Swing
 ('Broken Swing', 0): {'g': prob([1, 0, 0, 0, 0, 0, 0, 0.3, 0, 0, 0.7, 0, 0, 0, 0.2, 0] + [1, 0, 0, 0, 0, 0, 0.4, 0, 0, 0, 0.6, 0, 0, 0.3, 0, 0]), 'anchor': 0, 'lockDown': 1},
 ('Broken Swing', 1): {'g': pat('....x.......x...'), 'anchor': 1},
 ('Broken Swing', 2): {'g': metric(0.85, 0.1)},
 ('Broken Swing', 3): {'g': {'t': 'markov', 'learn': '...x..x.x..x...x', 'temp': 0.9}},
 ('Broken Swing', 4): {'g': {'t': 'pois', 'rate': 0.25, 'gap': 4, 'slots': [0]}},
 # --- Dice Measure
 ('Dice Measure', 0): {'g': prob([1, 0.05, 0.1, 0.05] * 4), 'lockDown': 1, 'dice': 'bar'},
 ('Dice Measure', 1): {'g': prob([0.05, 0.1, 0.15, 0.1, 0.9, 0.1, 0.15, 0.1] * 2), 'dice': 'bar'},
 ('Dice Measure', 2): {'g': prob([0.45, 0.45, 0.8, 0.45] * 4)},
 ('Dice Measure', 3): {'g': prob([0.3] * 12), 'dice': 'bar'},
 # --- Deja Vu Coin
 ('Deja Vu Coin', 0): {'g': pat('x.x.x.x.'), 'anchor': 1},
 ('Deja Vu Coin', 1): {'g': {'t': 'alt', 'of': 0}, 'velMul': 0.6},
 ('Deja Vu Coin', 2): {'g': prob([0.65] * 5), 'mem': 0.85},
 ('Deja Vu Coin', 3): {'g': prob([0.4] * 7), 'mem': 1.0},
 # --- Topograph Dust (own map, not Grids data)
 ('Topograph Dust', 0): {'g': prob([1, 0, 0.1, 0, 1, 0, 0.25, 0, 1, 0, 0.15, 0.1, 1, 0, 0.3, 0]), 'anchor': 0, 'lockDown': 1, 'chaos': 0.2},
 ('Topograph Dust', 1): {'g': prob([0, 0.1, 0.2, 0, 0.1, 0.3, 0, 0.45, 0, 0.15, 0.3, 0, 0.6, 0, 0.2, 0.1]), 'chaos': 0.2},
 ('Topograph Dust', 2): {'g': prob([0.2, 0.3, 0.95, 0.3, 0.2, 0.35, 0.95, 0.4, 0.2, 0.3, 0.95, 0.3, 0.25, 0.4, 0.95, 0.5]), 'chaos': 0.2},
 ('Topograph Dust', 3): {'g': {'t': 'pois', 'rate': 0.0625, 'gap': 8, 'slots': [0]}},
 # --- Shift Register Rims
 ('Shift Register Rims', 0): {'g': pat(FOUR), 'anchor': 1},
 ('Shift Register Rims', 1): {'g': {'t': 'reg', 'id': 'A', 'len': 7, 'taps': [1], 'p': 1}},
 ('Shift Register Rims', 2): {'g': {'t': 'reg', 'id': 'A', 'len': 7, 'taps': [2, 4], 'p': 0.8}},
 ('Shift Register Rims', 3): {'g': {'t': 'reg', 'id': 'B', 'len': 5, 'taps': [4], 'p': 1}},
 # --- Pulse Garden
 ('Pulse Garden', 0): {'g': pat(FOUR), 'anchor': 1},
 ('Pulse Garden', 1): {'g': pat(eu(5, 13)), 'rotWalk': {'mu': 0, 'sigma': 0.6, 'theta': 0.3}},
 ('Pulse Garden', 2): {'g': pat(eu(7, 16, 2)), 'rep': {'n': 3, 'pace': -0.3, 'velEnd': 0.5}},
 ('Pulse Garden', 3): {'g': pat(eu(3, 10)), 'pitch': [0, 6]},
 # --- Rule 184
 ('Rule 184 Shuffle', 1): {'g': {'t': 'ca', 'rule': 184, 'init': 'x.xx..x.x..xx.x.', 'every': 2}},
 ('Rule 184 Shuffle', 2): {'g': {'t': 'ca', 'rule': 90, 'init': 'seed', 'every': 4, 'xor': OFF}},
 # --- Elastic Evolver (mutation engine does the evolving)
 ('Elastic Evolver', 0): {'g': pat(FOUR), 'anchor': 1},
 ('Elastic Evolver', 1): {'g': pat('....x.......x...'), 'drift': 0, 'maxDrift': 2},
 ('Elastic Evolver', 2): {'g': pat(OFF), 'maxDrift': 4},
 ('Elastic Evolver', 3): {'g': pat(eu(5, 16, 3)), 'maxDrift': 2},
 # --- Walking Rotations
 ('Walking Rotations', 1): {'g': pat(eu(9, 16)), 'rotWalk': {'mu': 2, 'sigma': 1, 'theta': 0.3}},
 ('Walking Rotations', 2): {'g': pat(eu(3, 16, 4)), 'kWalk': {'lo': 2, 'hi': 5}},
 ('Walking Rotations', 3): {'g': pat(eu(11, 16)), 'drunk': 1},
 # --- Sieve Minimal
 ('Sieve Minimal', 0): {'g': pat(sieve([(4, 0)], 16)), 'anchor': 1},
 ('Sieve Minimal', 1): {'g': pat(''.join('x' if ((i % 3 == 1 and i % 2 == 1) or i % 8 == 6) else '.' for i in range(24)))},
 ('Sieve Minimal', 2): {'g': pat(sieve([(2, 1), (6, 0)], 16))},
 # --- Fibonacci Bells
 ('Fibonacci Bells', 0): {'g': pat(eu(3, 8)), 'anchor': 1},
 ('Fibonacci Bells', 1): {'g': pat(fib_word(64)), 'len': 64, 'pitch': [0, 1, 6]},
 ('Fibonacci Bells', 2): {'g': {'t': 'markov', 'learn': 'x.....x...x.....', 'temp': 0.6}, 'lockDown': 1},
 ('Fibonacci Bells', 3): {'g': {'t': 'pois', 'rate': 0.15, 'gap': 4, 'slots': [0]}},
 # --- Cloud Percussion
 ('Cloud Percussion', 1): {'g': {'t': 'hawkes', 'p0': 0.06, 'a': 0.35, 'tau': 1.5, 'max': 5}},
 ('Cloud Percussion', 2): {'g': {'t': 'pois', 'rate': 0.6, 'gap': 0, 'slots': 'metric'}, 'pitch': [0, -1, 6]},
 ('Cloud Percussion', 3): {'g': {'t': 'pois', 'rate': 0.17, 'gap': 3, 'slots': [0]}},
 # --- Dust Pulse
 ('Dust Pulse', 0): {'g': pat('x...............' + '........x.......'), 'anchor': 1},
 ('Dust Pulse', 1): {'g': pat(eu(5, 16)), 'rotEvery': 8},
 ('Dust Pulse', 2): {'g': pat('...........x....')},
 ('Dust Pulse', 3): {'g': pat('x..x........' + '......x..x..'.replace('x', '?')), 'len': 24, 'pitch': [0, 6]},
 ('Dust Pulse', 4): {'g': {'t': 'pois', 'rate': 0.25, 'gap': 4, 'slots': [0]}},
 # --- Anchored Chaos
 ('Anchored Chaos', 0): {'g': pat(FOUR), 'anchor': 1},
 ('Anchored Chaos', 1): {'g': pat('.x.x.x.x'), 'anchor': 1},
 ('Anchored Chaos', 2): {'g': metric(0.45, 0.9), 'dice': 'pass'},
 ('Anchored Chaos', 3): {'g': pat(eu(5, 12)), 'rotWalk': {'mu': 0, 'sigma': 1.2, 'theta': 0.2}, 'pitch': [0, -1, 6]},
 ('Anchored Chaos', 4): {'g': metric(0.5, 0.6), 'dice': 'pass'},
 # --- Infinity Keeper
 ('Infinity Keeper', 0): {'g': pat(FOUR), 'anchor': 1},
 ('Infinity Keeper', 1): {'g': metric(0.6, 0.3)},
 ('Infinity Keeper', 2): {'g': metric(0.35, 0.5), 'sel': 'random_weighted'},
 ('Infinity Keeper', 3): {'g': {'t': 'pois', 'rate': 0.15, 'gap': 2, 'slots': [0, 8]}},
}


def parse_simple(g):
    m = re.match(r"^fixed\('([x.o?]+)'\)$", g)
    if m: return pat(m.group(1))
    m = re.match(r"^probmap\(\[([0-9., ]+)\]\)$", g)
    if m: return prob([float(x) for x in m.group(1).split(',')])
    m = re.match(r"^euclid\((\d+),\s*(\d+)(?:,\s*rot=(\d+))?\)$", g)
    if m: return pat(eu(int(m.group(1)), int(m.group(2)), int(m.group(3) or 0)))
    return None


def main():
    d = yaml.safe_load(open(SRC))
    out = []
    for p in d['presets']:
        lanes = []
        for i, l in enumerate(p['lanes']):
            o = dict(O.get((p['name'], i), {}))
            g = o.pop('g', None) or parse_simple(str(l['generator']).strip())
            if g is None: raise SystemExit(f"untranslated: {p['name']} {i} {l['generator']}")
            res = RES[str(l['resolution'])]
            if g['t'] == 'pat': L = len(g['s'])
            elif g['t'] == 'prob': L = len(g['v'])
            elif g['t'] == 'reg': L = g['len']
            else: L = int(l['loop_steps'])
            L = o.pop('len', L)
            if g['t'] == 'pat' and len(g['s']) != L: g['s'] = (g['s'] * 8)[:L]
            v = l['velocity']; m = l['microtiming_ms']
            pf = l['prob_floor_ceiling']
            lane = {'role': l['role'], 'res': res, 'len': L, 'g': g,
                    'vel': [round(float(v['mean']), 3), round(float(v['spread']), 3)],
                    'acc': [a for a in v.get('accent_steps', []) if isinstance(a, int)],
                    'jit': float(m.get('jitter', 0)), 'drift': m.get('drift', 'none'),
                    'rat': float(l['ratchet_prob']), 'pf': [float(pf[0]), float(pf[1])],
                    'sel': l.get('sample_selection') or 'auto'}
            if lane['drift'] == 'none': lane['drift'] = None
            # anchor default: a kick lane with a fixed, certain pattern
            if 'anchor' not in o and l['role'] == 'Kick' and i == 0 and g['t'] == 'pat' and set(g['s']) <= {'x', '.'}:
                o['anchor'] = 1
            if 'drift' in o: o['phase'] = o.pop('drift')
            lane.update(o)
            if lane.get('anchor') == 0: lane.pop('anchor')
            lanes.append(lane)
        out.append({'name': p['name'], 'bank': p['bank'], 'family': p['family'], 'bpm': p['tempo_hint'],
                    'swing': p['swing'], 'every': int(p['bars_before_mutation']), 'mut': float(p['mutation_rate']),
                    'lanes': lanes})
    js = 'const PRESETS = ' + json.dumps(out, separators=(',', ':')) + ';\n'
    (ROOT / 'prototype' / 'presets.js').write_text(js)
    (ROOT / 'presets' / 'presets.json').write_text(json.dumps(out, indent=1) + '\n')
    print(len(out), 'presets,', sum(len(p['lanes']) for p in out), 'lanes,', len(js), 'bytes')
    # sanity: verify Bresenham-rotation vs Toussaint examples
    print('E(3,8)', eu(3, 8), 'E(5,8)', eu(5, 8), 'E(7,12)', eu(7, 12), 'E(5,16)', eu(5, 16))


if __name__ == '__main__':
    main()
