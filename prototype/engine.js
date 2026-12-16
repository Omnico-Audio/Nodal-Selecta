// ---------------------------------------------------------------------------
// Stochastic minimal engine (prototype). Pure functions of (seed, preset, macros):
// every random decision hashes (seed, lane, bar, step, purpose), so any bar
// renders the same however playback reaches it.
// ---------------------------------------------------------------------------
const TPB = 840, BAR = 3360;
const ROLES = ['Kick', 'Snare', 'Hat', 'Rim', 'Tom/Bell', 'Shaker', 'Texture'];
const ORNAMENT_ROLES = new Set(['Hat', 'Shaker', 'Texture']);
const P = { FIRE: 1, VEL: 2, TIME: 3, RAT: 4, SEL: 5, MUT: 6, MISC: 7, PITCH: 8, MEM: 9, PINK: 10, CHAOS: 11, SYNC: 12 };

function mix(h) { h ^= h >>> 16; h = Math.imul(h, 0x85ebca6b); h ^= h >>> 13; h = Math.imul(h, 0xc2b2ae35); h ^= h >>> 16; return h >>> 0; }
function R(...xs) { let h = 0x811c9dc5; for (const x of xs) h = (mix(h ^ (x | 0)) + 0x9e3779b9) | 0; return mix(h) / 4294967296; }
function gauss(...xs) { const u = Math.max(1e-9, R(...xs, 1)), v = R(...xs, 2); return Math.sqrt(-2 * Math.log(u)) * Math.cos(6.2831853 * v); }
const clamp = (x, a, b) => Math.max(a, Math.min(b, x));

function bjorklund(k, n) {
  if (k <= 0) return Array(n).fill(0);
  if (k >= n) return Array(n).fill(1);
  const counts = [], rem = [k]; let div = n - k, lv = 0;
  for (;;) { counts.push(Math.floor(div / rem[lv])); rem.push(div % rem[lv]); div = rem[lv]; lv++; if (rem[lv] <= 1) break; }
  counts.push(div);
  const out = [];
  const build = l => { if (l === -1) out.push(0); else if (l === -2) out.push(1); else { for (let i = 0; i < counts[l]; i++) build(l - 1); if (rem[l] !== 0) build(l - 2); } };
  build(lv);
  const i = out.indexOf(1); return out.slice(i).concat(out.slice(0, i));
}
const rotate = (a, r) => { const n = a.length; r = ((r % n) + n) % n; return a.slice(r).concat(a.slice(0, r)); };

// Metric weight of a tick inside the bar (1 = bar downbeat ... 0.1 = finest subdivisions).
function weight(t) {
  t = ((t % BAR) + BAR) % BAR;
  if (t === 0) return 1; if (t % 1680 === 0) return 0.8; if (t % 840 === 0) return 0.6;
  if (t % 420 === 0) return 0.4; if (t % 210 === 0) return 0.2; return 0.1;
}

function patToPP(s) {
  const pp = [], gf = [];
  for (const c of s) {
    if (c === 'x') { pp.push(1); gf.push(0); }
    else if (c === 'o') { pp.push(1); gf.push(1); }
    else if (c === '?') { pp.push(0.5); gf.push(0); }
    else if (c >= '1' && c <= '9') { pp.push((+c) / 10); gf.push(0); }
    else { pp.push(0); gf.push(0); }
  }
  return { pp, gf };
}
const CLAVES = { son: 'x..x..x...x.x...', rumba: 'x..x...x..x.x...', bossa: 'x..x..x...x..x..', gahu: 'x..x..x...x...x.' };
const CLAVE_ORDER = ['son', 'rumba', 'bossa', 'gahu'];

// Every preset starts at its most minimal: density 0, few off-beat extras, no ornaments, main slices only,
// rare Texture and a steadier memory. The user builds complexity up from here.
const DEFAULT_MACROS = { density: 0, complexity: 0.25, mutation: 0.5, memory: -0.25, memLen: 4, dynamics: 0.5, feel: 0.5, ornament: 0, texture: 0.25, variety: 0 };
const PRESET_START = ['density', 'complexity', 'ornament', 'texture', 'variety']; // reset to the minimal start on every preset load

class Engine {
  constructor() {
    this.seed = 1234; this.salt = 0; this.macros = { ...DEFAULT_MACROS };
    this.locks = {}; this.mutes = new Set(); this.solos = new Set();
    this.overrides = []; this.forced = []; this.hold = null; this.fillBar = -1;
    this.bpm = 124; this.swing = 54;
  }
  load(preset) {
    this.preset = preset;
    this.lanes = preset.lanes.map((l, i) => ({ ...l, i }));
    this.bpm = preset.bpm; this.swing = preset.swing;
    this.locks = {}; this.mutes = new Set(); this.solos = new Set(); this.overrides = []; this.forced = []; this.hold = null;
    this.reset();
  }
  reset() { this.S = []; this.cache = new Map(); this.memo = new Map(); }
  invalidateFrom(b) { for (const k of [...this.cache.keys()]) if (k >= b) this.cache.delete(k); this.memo = new Map(); }
  swingCap() { return this.bpm < 100 ? 66 : this.bpm <= 135 ? 62 : 58; }
  swingEff() { return Math.min(this.swing + (this.macros.feel - 0.5) * 8, this.swingCap()); }
  mutEff() {
    const m = this.macros.memory; const lockF = m > -0.08 && m < 0.08 ? 0 : 1; // centre detent = locked
    return clamp(this.preset.mut * this.macros.mutation * 2, 0, 1) * lockF;
  }

  // ---------------- state (patterns that evolve bar to bar) ----------------
  initLane(l) {
    const g = l.g, st = { len: l.len, rot: 0, k: 0, walk: 0, pp: null, gf: null, anchor: null, ca: null, clave: 0 };
    if (g.t === 'pat') Object.assign(st, patToPP(g.s));
    else if (g.t === 'prob') { st.pp = g.v.slice(); st.gf = g.v.map(() => 0); }
    else if (g.t === 'metric') {
      const res = l.res; st.pp = []; st.gf = [];
      for (let i = 0; i < l.len; i++) {
        const w = weight(i * res), base = (1 - g.sync) * w + g.sync * (1 - w) * 0.8;
        st.pp.push(clamp(g.d * 1.7 * base + (w >= 0.6 ? 0.25 * (1 - g.sync) : 0), 0, 1)); st.gf.push(0);
      }
    } else if (g.t === 'ca') {
      st.ca = g.init === 'seed' ? Array.from({ length: l.len }, (_, i) => R(this.seed, l.i, i, P.MISC) < 0.4 ? 1 : 0) : patToPP(g.init).pp.map(x => x > 0 ? 1 : 0);
      st.pp = st.ca.slice(); st.gf = st.pp.map(() => 0);
    }
    if (l.clave) st.clave = 0;
    if (l.kWalk) { st.k = st.pp.filter(x => x > 0.5).length; st.baseRot = 0; }
    if (st.pp) st.anchor = st.pp.slice();
    return st;
  }
  initRegs() {
    const regs = {};
    for (const l of this.lanes) if (l.g.t === 'reg' && !regs[l.g.id]) {
      regs[l.g.id] = Array.from({ length: l.g.len }, (_, i) => R(this.seed, l.g.id.charCodeAt(0), i, P.MISC) < 0.45 ? 1 : 0);
      if (!regs[l.g.id].some(x => x)) regs[l.g.id][0] = 1;
    }
    return regs;
  }
  state(b) {
    if (!this.S.length) this.S.push({ lanes: this.lanes.map(l => this.initLane(l)), regs: this.initRegs(), changed: [], note: '' });
    while (this.S.length <= b) this.S.push(this.step(this.S[this.S.length - 1], this.S.length));
    return this.S[b];
  }
  mutable(l) { return ['pat', 'prob', 'metric'].includes(l.g.t) && !l.anchor && !l.lens; }
  step(prev, b) {
    const s = { lanes: prev.lanes.map(x => ({ ...x })), regs: { ...prev.regs }, changed: [], note: '' };
    const every = this.preset.every, mut = this.mutEff();
    const phraseEdge = b % every === 0;
    this.lanes.forEach((l, i) => {
      const st = s.lanes[i];
      if (this.locks[i] != null && b >= this.locks[i].bar) { s.lanes[i] = this.locks[i].st; return; }
      if (l.rotWalk && phraseEdge) {
        const w = l.rotWalk; st.walk = st.walk + w.theta * (w.mu - st.walk) + w.sigma * gauss(this.seed, i, b, P.MISC) * mut * 2;
        const r = Math.round(st.walk); if (r !== st.rot) { st.rot = r; s.changed.push([i, 'rotate']); }
      }
      if (l.kWalk && phraseEdge && R(this.seed, i, b, P.MUT, 3) < mut + 0.2) {
        const k = clamp(st.k + (R(this.seed, i, b, P.MUT, 4) < 0.5 ? -1 : 1), l.kWalk.lo, l.kWalk.hi);
        if (k !== st.k) { st.k = k; st.pp = rotate(bjorklund(k, l.len), -4); st.gf = st.pp.map(() => 0); s.changed.push([i, 'pulses ' + k]); }
      }
      if (l.g.t === 'ca' && b % l.g.every === 0) {
        const n = st.ca.length, rule = l.g.rule, nx = [];
        for (let j = 0; j < n; j++) { const c = (st.ca[(j - 1 + n) % n] << 2) | (st.ca[j] << 1) | st.ca[(j + 1) % n]; nx.push((rule >> c) & 1); }
        let stuck = nx.every(x => x === 0) || nx.every(x => x === 1) || nx.join('') === st.ca.join('');
        if (stuck && l.g.rule !== 184) for (let j = 0; j < n; j++) nx[j] = R(this.seed, i, b, j, P.MISC) < 0.35 ? 1 : 0;
        st.ca = nx;
        let pp = nx.slice(); if (l.g.xor) { const m = patToPP(l.g.xor).pp; pp = pp.map((x, j) => (x ^ (m[j] > 0 ? 1 : 0))); }
        st.pp = pp; st.gf = pp.map(() => 0); s.changed.push([i, 'generation']);
      }
      if (l.clave && phraseEdge && R(this.seed, i, b, P.MUT, 5) < mut) {
        const c = clamp(st.clave + (R(this.seed, i, b, P.MUT, 6) < 0.5 ? -1 : 1), 0, 3);
        if (c !== st.clave) { st.clave = c; st.pp = patToPP(CLAVES[CLAVE_ORDER[c]]).pp; s.changed.push([i, CLAVE_ORDER[c] + ' clave']); }
      }
    });
    if (phraseEdge) for (const id in s.regs) if (R(this.seed, id.charCodeAt(0), b, P.MUT) < mut) {
      const r = s.regs[id].slice(), j = Math.floor(R(this.seed, id.charCodeAt(0), b, P.MUT, 1) * r.length); r[j] ^= 1;
      if (!r.some(x => x)) r[j] = 1; s.regs[id] = r;
      this.lanes.forEach((l, i) => { if (l.g.t === 'reg' && l.g.id === id) s.changed.push([i, 'register bit']); });
    }
    // anchored mutation: 1-2 lanes, small edit, bounded drift from the anchor
    const forced = this.forced.find(f => f.bar === b);
    if ((b > 0 && phraseEdge && R(this.seed, b, P.MUT) < mut) || forced) {
      const cand = this.lanes.filter((l, i) => this.mutable(l) && this.locks[i] == null);
      if (cand.length) {
        const n = forced ? cand.length : (R(this.seed, b, P.MUT, 2) < 0.35 ? 2 : 1);
        const pick = forced ? cand : cand.slice().sort((a, c) => R(this.seed, b, a.i, P.MUT) - R(this.seed, b, c.i, P.MUT)).slice(0, n);
        for (const l of pick) {
          const reps = forced ? 3 : 1;
          for (let r = 0; r < reps; r++) {
            const res = this.mutateLane(l, s.lanes[l.i], b, (forced ? forced.salt : 0) + r);
            if (res) s.changed.push([l.i, res]);
          }
        }
      }
    }
    for (const o of this.overrides) if (o.bar === b) {
      const st = s.lanes[o.lane]; st.pp = o.pp.slice(); st.gf = o.gf.slice(); st.anchor = o.pp.slice(); st.rot = 0; s.changed.push([o.lane, 'committed']);
    }
    s.note = s.changed.map(([i, t]) => this.lanes[i].role + ': ' + t).join(' · ');
    return s;
  }
  drift(st) { let d = 0; for (let j = 0; j < st.pp.length; j++) { const a = st.anchor[j] >= 0.5, c = st.pp[j] >= 0.5; if (a !== c) d += 1; else if (Math.abs(st.pp[j] - st.anchor[j]) > 0.15) d += 0.5; } return d; }
  mutateLane(l, st0, b, salt) {
    const st = st0; st.pp = st.pp.slice(); st.gf = st.gf.slice();
    const limit = l.maxDrift || (ORNAMENT_ROLES.has(l.role) ? 5 : 3), n = st.pp.length;
    const r = (k) => R(this.seed, l.i, b, P.MUT, 10 + k + salt * 17);
    const d0 = this.drift(st);
    if (d0 > 0.75 * limit) { // pull back toward the anchor
      const diff = []; for (let j = 0; j < n; j++) if (Math.abs(st.pp[j] - st.anchor[j]) > 0.15) diff.push(j);
      if (diff.length) { const j = diff[Math.floor(r(1) * diff.length)]; st.pp[j] = st.anchor[j]; st.gf[j] = 0; return 'back toward anchor'; }
    }
    for (let tries = 0; tries < 8; tries++) {
      const op = r(2 + tries * 3), j = Math.floor(r(3 + tries * 3) * n), w = weight(j * l.res);
      const pp = st.pp.slice(), gf = st.gf.slice(); let name;
      if (op < 0.3 && pp[j] > 0.5 && w < 0.6) { // shift a hit one step
        const k = (j + (r(4 + tries) < 0.5 ? -1 : 1) + n) % n; if (pp[k] > 0.2 || weight(k * l.res) >= 1) continue;
        pp[k] = pp[j]; pp[j] = 0; name = 'shifted a hit';
      } else if (op < 0.55 && pp[j] < 0.1 && w <= 0.4) { pp[j] = 0.35 + r(5) * 0.2; gf[j] = 1; name = 'added a ghost'; }
      else if (op < 0.75 && pp[j] > 0 && w <= 0.4) { pp[j] = 0; gf[j] = 0; name = 'removed a weak hit'; }
      else if (pp[j] > 0 && w < 1) { pp[j] = clamp(pp[j] + (r(6) < 0.5 ? -0.25 : 0.25), 0.1, 1); name = 'changed a chance'; }
      else continue;
      const trial = { ...st, pp, gf }; if (this.drift(trial) > limit) continue;
      st.pp = pp; st.gf = gf; return name;
    }
    return null;
  }

  // ---------------- per-bar rendering ----------------
  memKey(l, b, g, stepsPerBar) {
    // returns [barKey, stepKey]: fresh, or a repeat from the memory loop
    const m = this.macros.memory, L = this.macros.memLen;
    let amt = m <= 0 ? 1 + m : 1; // -1 fresh .. 0 locked
    if (!ORNAMENT_ROLES.has(l.role)) amt = 0.5 + 0.5 * amt; // structure lanes hold for the phrase
    if (this.locks[l.i] != null) amt = 1;
    const first = Math.floor(b * BAR / l.res);
    if (l.mem != null && R(this.seed, l.i, g, P.MEM, 3) < l.mem) return [-7, g % l.len];
    if (R(this.seed, l.i, b, g, P.MEM) < amt) {
      let lb = ((b % L) + L) % L;
      if (m > 0 && R(this.seed, b, P.MEM, 5) < m) lb = Math.floor(R(this.seed, b, P.MEM, 6) * L); // reshuffle side
      return [lb + 1000, g - first];
    }
    return [b + this.salt * 100003, g];
  }
  ppAt(l, st, regs, pos) {
    const g = l.g;
    if (g.t === 'reg') { const r = regs[g.id], n = r.length; return g.taps.some(t => r[(pos + t) % n]) ? g.p : 0; }
    if (!st.pp) return 0;
    return st.pp[((pos - st.rot) % st.pp.length + st.pp.length) % st.pp.length];
  }
  texFire(l, b) { // pure, memoised: rare events with a minimum gap in bars
    const key = l.i + ':' + b; if (this.memo.has(key)) return this.memo.get(key);
    let out = -1;
    if (b >= 0) {
      const g = l.g, rate = g.rate * (l.role === 'Texture' ? this.macros.texture * 2 : 1);
      const p = 1 - Math.exp(-rate), gap = Math.max(g.gap, l.role === 'Texture' ? 2 : 0);
      if (R(this.seed, l.i, b, P.FIRE, 99) < p) {
        let ok = true; for (let k = 1; k <= gap; k++) if (this.texFire(l, b - k) >= 0) { ok = false; break; }
        if (ok) {
          const spb = BAR / l.res;
          if (g.slots === 'metric') { // weighted by metric strength
            let best = 0, bw = -1; for (let j = 0; j < spb; j++) { const w = weight(j * l.res) + R(this.seed, l.i, b, j, P.MISC); if (w > bw) { bw = w; best = j; } } out = best;
          } else out = g.slots[Math.floor(R(this.seed, l.i, b, P.MISC, 2) * g.slots.length)] % spb;
        }
      }
    }
    this.memo.set(key, out); return out;
  }
  render(b) {
    if (this.hold) return this.hold.bars[((b - this.hold.from) % this.hold.bars.length + this.hold.bars.length) % this.hold.bars.length];
    if (this.cache.has(b)) return this.cache.get(b);
    if (b > 0 && !this.cache.has(b - 1)) { // bars render in order, so history-dependent rules stay deterministic
      let k = b - 1; while (k > 0 && !this.cache.has(k - 1)) k--;
      for (; k < b; k++) this.render(k);
    }
    let best = null, prevSync = b > 0 && this.cache.has(b - 1) ? this.cache.get(b - 1).sync : 0;
    for (let tryN = 0; tryN < 4; tryN++) {
      const r = this.renderTry(b, tryN);
      if (!best || r.sync < best.sync) best = r;
      if (r.sync <= 0.6 && !(r.sync > 0.45 && prevSync > 0.45)) { best = r; break; }
      best.rerolls = tryN + 1;
    }
    best.bar = b; this.cache.set(b, best); return best;
  }
  renderTry(b, tryN) {
    const S = this.state(b), M = this.macros, ev = [], cells = [], sw = this.swingEff();
    const fired = this.lanes.map(() => new Map());
    const isFill = b === this.fillBar;
    let texUsed = !this.hold && this.cache.has(b - 1) && this.cache.get(b - 1).events.some(x => this.lanes[x.l].role === 'Texture'); // at most one Texture per 2 bars
    const tickMs = 60000 / this.bpm / TPB, cap = Math.min(20, 0.15 * 210 * tickMs);
    for (const l of this.lanes) {
      const st = S.lanes[l.i], spb = BAR / l.res, first = Math.floor(b * BAR / l.res), lc = [];
      let len = l.len; if (l.lens) len = l.lens[Math.floor(b / l.lensEvery) % l.lens.length];
      let phaseRot = 0, phaseOff = 0; if (l.phase) { const tot = b * l.phase; phaseRot = Math.floor(tot / l.res); phaseOff = tot % l.res; }
      const rotE = l.rotEvery ? Math.floor(b / l.rotEvery) : 0;
      const morph = l.morph ? 0.5 - 0.5 * Math.cos(6.2831853 * b / l.morph) : 1;
      let prevHit = false, hawk = [], drunkPos = null, clusters = 0;
      for (let s = 0; s < spb; s++) {
        const g = first + s, tick = s * l.res, w = weight(tick);
        let pos = l.lens ? s % len : g % len;
        if (l.drunk) { if (drunkPos == null) drunkPos = g % len; else { const r = R(this.seed, l.i, b, s, P.MISC); drunkPos = (drunkPos + (r < 0.05 ? 0 : r < 0.15 ? 2 : 1)) % len; } pos = drunkPos; }
        pos = ((pos - phaseRot - rotE) % len + len) % len;
        const [kb, ks] = this.memKey(l, b, g, spb);
        const rr = (p, x = 0) => R(this.seed, l.i, kb, ks, p, x, tryN * 7919);
        let p = 0, ghost = false;
        const gt = l.g.t;
        if (gt === 'pat' || gt === 'prob' || gt === 'metric' || gt === 'ca' || gt === 'reg') {
          p = this.ppAt(l, st, S.regs, l.lens ? pos % st.pp.length : pos); ghost = st.gf ? !!st.gf[((pos - st.rot) % st.gf.length + st.gf.length) % st.gf.length] : false;
          if (l.lens && pos >= len) p = 0;
        } else if (gt === 'markov') {
          const learn = l.g.learn; const lp = learn[pos % learn.length] === 'x';
          p = (lp ? 0.8 : 0.1 * w + 0.04) * (prevHit ? 0.45 : 1) * (0.6 + 0.4 * l.g.temp);
        } else if (gt === 'hawkes') {
          let lam = l.g.p0 * (0.7 + 0.6 * w); for (const h of hawk) lam += l.g.a * Math.exp(-(s - h) / l.g.tau);
          p = clusters >= l.g.max ? 0 : clamp(lam, 0, 0.9);
        } else if (gt === 'pois') { p = this.texFire(l, b) === s ? 1 : 0; }
        else if (gt === 'not') {
          const o = this.lanes[l.g.of], os = S.lanes[o.i], opos = g % o.len;
          const op = this.ppAt(o, os, S.regs, opos), of = fired[o.i].get(tick);
          p = op < 0.5 ? 1 : (!of ? l.g.take : 0);
        } else if (gt === 'alt') { const of = fired[l.g.of].get(tick); p = of ? 0 : 1; }
        else if (gt === 'tihai') {
          const ph = l.g.phrase, k = Math.floor(b / ph), on = q => R(this.seed, l.i, q, P.MISC, 41) < l.g.p;
          if ((b + 1) % ph === 0 && on(k)) p = [4, 5, 6, 9, 10, 11, 14, 15].includes(s) ? 1 : 0;
          if (b % ph === 0 && b > 0 && on(k - 1) && s === 0) p = 1;
        }
        // conditions, fills, khali
        if (l.cond) for (const [cs, a, bb] of l.cond) if (cs === pos) { if (b % bb !== a - 1) p = 0; }
        if (l.khali && b % l.khali.of === l.khali.bar && s > 0) p *= l.khali.mult;
        if (l.fill && (l.fill.includes((b % Math.max(...l.fill)) + 1) || isFill)) {
          if (l.fillPat) { const f = patToPP(l.fillPat); p = f.pp[pos % f.pp.length]; ghost = !!f.gf[pos % f.gf.length]; }
          else if (w <= 0.4) p = Math.max(p, 0.35);
        } else if (isFill && w <= 0.4 && ['Snare', 'Rim', 'Tom/Bell', 'Hat'].includes(l.role)) p = Math.max(p, 0.3);
        if (l.morphDuck) p *= (1 - morph * 0.9);
        if (l.chaos) p = clamp(p + l.chaos * (R(this.seed, l.i, b, P.CHAOS) - 0.5) * (p > 0 ? 1 : 0.6), 0, 1);
        // macros on non-anchor lanes
        const anchor = l.anchor && !(l.role === 'Texture');
        if (!anchor && gt !== 'pois' && gt !== 'tihai' && gt !== 'not' && gt !== 'alt') {
          const d = M.density, c = M.complexity;
          if (p > 0 && p < 1 || (p === 1 && w < 0.6)) p = d < 0.5 ? p * (0.15 + 1.7 * d) : p + (1 - p) * (d - 0.5) * 0.8;
          if (p === 0 && d > 0.6 && w <= 0.4 && gt !== 'reg') p = (d - 0.6) * 0.35 * (c > 0.5 ? 1 - w : w + 0.2);
          if (p > 0) p *= 1 + (c - 0.5) * (w <= 0.2 ? 0.8 : w >= 0.6 ? -0.5 : 0);
          if (l.ghost && p === 0) p = l.ghost * (1 - w) * M.ornament * 2;
          p = Math.min(clamp(p, 0, 1), l.pf[1] > 0 ? Math.max(l.pf[1], 0.05) : 1);
        }
        if (l.role === 'Texture' && gt !== 'pois') p *= M.texture * 2;
        // rulebook guards
        if (l.role === 'Kick' && s === 0 && p > 0 && (l.anchor || l.lockDown)) p = l.anchor ? 1 : Math.max(p, 0.97);
        if (l.notPrevStep) for (const [a, bb] of l.notPrevStep) if (pos === a && fired[l.i].get(bb * l.res)) p = 0;
        let hit = rr(P.FIRE) < p;
        if (hit && l.role === 'Texture') { if (texUsed) hit = false; else texUsed = true; }
        lc.push({ p: clamp(p, 0, 1), hit, ghost });
        prevHit = hit;
        if (!hit) continue;
        if (gt === 'hawkes') { hawk.push(s); clusters = hawk.filter(h => s - h < 4).length; }
        fired[l.i].set(tick, true);
        // velocity: metric shape + spread + accents
        const kExp = ORNAMENT_ROLES.has(l.role) ? 0.6 : 1.0, dyn = M.dynamics * 2;
        let v = l.vel[0] * (0.72 + 0.28 * Math.pow(w, kExp) * dyn);
        v += Math.min(l.vel[1], 0.12) * dyn * (rr(P.VEL) * 2 - 1);
        if (l.acc.includes(pos)) v += 0.12 * dyn;
        if (ghost) v *= 0.45;
        if (l.velMul) v *= l.velMul;
        if (gt === 'tihai') v = s >= 14 || s === 0 ? 0.95 : 0.7;
        v = clamp(v, 0.05, 1);
        // timing (ms offsets) — anchors never jitter
        let off = 0;
        if (l.role !== 'Kick' && tick % 420 === 210 && l.res <= 210) off += (sw / 100 - 0.5) * 420 * tickMs;
        if (l.swingT && (l.res === 280 || l.res === 140)) {
          let tw = l.swingT.slice(); if (tw.reduce((a, x) => a + x, 0) === 100) tw = [0, tw[0], tw[0] + tw[1]];
          const j = g % 3, even = j * 100 / 3, uneven = tw[j]; off += ((uneven - even) * morph / 100) * 3 * l.res * tickMs;
        }
        if (l.nudge) off += l.nudge;
        off += phaseOff * tickMs;
        if (!(l.anchor || l.role === 'Kick')) {
          const feel = M.feel * 2, jit = Math.min(l.jit, 15);
          let dr = 0;
          if (l.drift === 'pink' || l.drift === 'brown') { const o0 = l.drift === 'brown' ? 3 : 0; for (let k = o0; k < o0 + 5; k++) dr += R(this.seed, l.i, g >> k, k, P.PINK) - 0.5; dr = dr / 2.5 * Math.min(jit, 4); }
          const wj = (l.drift === 'white' || !l.drift ? Math.min(jit, 2) : Math.min(jit, 2) * 0.5) * (rr(P.TIME) * 2 - 1);
          off += clamp((dr + wj) * feel, -cap, cap);
          if (l.akufen) off += 0;
        }
        // ratchets / rolls
        let rat = null;
        const rp = l.rat * M.ornament * 2;
        if (l.rep && (!l.repSteps || l.repSteps.includes(pos)) && rr(P.RAT) < (l.repSteps ? 0.6 : Math.max(rp, 0.08) * 1.5)) rat = l.rep;
        else if (rp > 0 && rr(P.RAT) < rp && w < 0.6) rat = { n: 2 + (rr(P.RAT, 1) < 0.3 ? 1 : 0), pace: 0, velEnd: 0.6 };
        // sample choice
        const sel = this.selectSlice(l, pos, w, v, g, b, rr);
        const pitch = l.pitch ? l.pitch[Math.floor(R(this.seed, l.i, tick, P.PITCH) * l.pitch.length)] : 0;
        ev.push({ l: l.i, t: tick, off, v, sel, pitch, rat, res: l.res, startMs: l.akufen ? rr(P.MISC, 3) * 40 : 0, excerpt: !!l.excerpt });
      }
      cells.push({ lane: l.i, spb, cells: lc, len, pos0: first % len });
    }
    // syncopation (Longuet-Higgins & Lee style) on a 16-step grid, Texture excluded
    const W = [0, -4, -3, -4, -2, -4, -3, -4, -1, -4, -3, -4, -2, -4, -3, -4], on = Array(16).fill(0);
    let count = 0;
    for (const e of ev) { const L = this.lanes[e.l]; if (L.role === 'Texture') continue; on[Math.round(e.t / 210) % 16] = 1; count++; }
    let syn = 0, n = 0;
    for (let i = 0; i < 16; i++) if (on[i]) {
      n++; let j = (i + 1) % 16; while (W[j] <= W[i] && j !== i) j = (j + 1) % 16;
      if (j !== i && !on[j]) syn += W[j] - W[i];
    }
    const sync = n ? syn / (4 * n) : 0;
    return { events: ev, cells, sync, onsets: count, state: S, rerolls: 0 };
  }
  selectSlice(l, pos, w, v, g, b, rr) {
    let variety = l.akufen ? 1 : Math.min(this.macros.variety, 0.5);
    if (l.sel === 'fixed' || l.anchor && l.role !== 'Hat') variety = Math.min(variety, 0.05);
    if (rr(P.SEL) >= variety) return 0;
    const pol = l.sel, r = rr(P.SEL, 1);
    if (pol === 'round_robin') return 1 + (g % 6);           // cycles of 7 incl. rank 0
    if (pol === 'by_velocity') return 1 + Math.floor((1 - v) * 6);
    if (pol === 'random_weighted' || l.akufen) return 1 + Math.floor(r * r * 7);
    return w > 0.5 ? 1 : 2 + Math.floor(r * 6);                 // by metric position
  }
}
