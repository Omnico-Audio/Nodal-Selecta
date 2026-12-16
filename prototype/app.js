{
const $ = id => document.getElementById(id);
const COLORS = { Kick: '#F09A86', Snare: '#EBB487', Rim: '#D9C27A', Hat: '#93D8CA', 'Tom/Bell': '#93B6DD', Shaker: '#AECDA4', Texture: '#DDA7B8' };
// Triangle tilt for a slice's rank in its pool: main slice upright, alternatives lean right/left by 14° steps
const tilt = k => k <= 0 ? 0 : (k % 2 ? 1 : -1) * Math.ceil(k / 2) * 14;
// Which pool rank an event actually plays (same rule as playEvent)
function rankFor(e, role) { const pl = ctx ? pool(role) : null, n = pl ? pl.length : 6; let k = Math.min(e.sel, n - 1); if (e.pitch && pl && pl !== kit.synth[role]) k = Math.min(Math.abs(e.pitch) % n, n - 1); return k; }
const RES_NAME = { 840: '1/4', 420: '1/8', 210: '1/16', 105: '1/32', 280: '1/8T', 140: '1/16T', 168: '1/16Q', 120: '1/16S' };
const MACROS = [
  ['density', 'Density', 'Adds or removes hits in order of beat strength. Anchor hits stay.', 0, 1],
  ['complexity', 'Complexity', 'Moves weight onto weak and off-beat steps.', 0, 1],
  ['mutation', 'Mutation', 'How likely lanes are edited at each phrase boundary.', 0, 1],
  ['memory', 'Memory', 'Left: fresh dice every bar. Centre: locked loop, no mutation. Right: the loop replays in shuffled order.', -1, 1],
  ['dynamics', 'Dynamics', 'Accent depth and velocity spread.', 0, 1],
  ['feel', 'Feel', 'Swing offset and timing drift (kick never drifts).', 0, 1],
  ['ornament', 'Ornament', 'Ratchets, rolls and ghost notes.', 0, 1],
  ['texture', 'Texture', 'How often Texture accents play (never more than one per two bars).', 0, 1],
  ['variety', 'Variety', 'How often a hit uses an alternative slice. The first slice keeps at least half the hits.', 0, 1],
];
const E = new Engine();
let ctx = null, master, kitBus, texBus, playing = false, tb = 0, eb0 = 0, nextBarTime = 0, evIdx = 0, timer = null;
let presetIdx = 0, pendingPreset = null, seedLocked = false, freeze = { on: false, n: 4, pool: [] }, kit = { synth: null, rec: null, use: 'synth' };
const barTimes = []; let shownBar = -1; const history = []; let holdSel = null;
const lastSrc = {};
// Per-role pitch: Tune (semitones), Bend (start offset that glides home), Drift (random per hit), Snap (pitched slices to the nearest semitone)
const PITCH_DEF = { tune: 0, bend: 0, drift: 0, relMs: null, snap: false };
// Release: how long each hit sounds, 1 ms to 10 s. null = the slice's natural length (the starting setting).
// Every hit ends with a 1.5 ms linear fade so a cut never clicks.
const DECLICK = 0.0015;
const relMax = role => role === 'Texture' ? 10 : 3.5; // seconds: Texture gets a 10 s window, the rest of the kit 3.5 s
const natSec = (sl, role) => sl.nat / baseRate(sl, role);                                    // natural length as heard
const heardSec = (sl, role) => { const P = pitchP[role], r = baseRate(sl, role); return P.relMs == null ? sl.nat / r : Math.min(P.relMs / 1000, relMax(role), sl.buf.duration / r); };
function declick(gain, peak, end) { gain.setValueAtTime(peak, Math.max(0, end - DECLICK)); gain.linearRampToValueAtTime(0, end); }
let pitchP = Object.fromEntries(ROLES.map(r => [r, { ...PITCH_DEF }]));
const BEND_SEC = 0.07;
const noteName = f => { const m = 69 + 12 * Math.log2(f / 440), n = Math.round(m), c = Math.round((m - n) * 100); return ['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'][((n % 12) + 12) % 12] + (Math.floor(n / 12) - 1) + (c ? (c > 0 ? ' +' : ' ') + c + 'c' : ''); };
function snapRatio(sl, role) { if (!pitchP[role].snap || !sl.f0) return 1; const m = 69 + 12 * Math.log2(sl.f0 / 440); return Math.pow(2, (Math.round(m) - m) / 12); }
function baseRate(sl, role) { return Math.pow(2, pitchP[role].tune / 12) * snapRatio(sl, role); }

// ---------------- persistence (one viewer's convenience only) ----------------
const KEY = 'stochmin.v1';
function save() { try { localStorage.setItem(KEY, JSON.stringify({ presetIdx, macros: E.macros, seed: E.seed, pitch: pitchP, span })); } catch (e) {} }
function restore() { try { const s = JSON.parse(localStorage.getItem(KEY) || 'null'); if (s) { if (s.pitch) for (const r of ROLES) { pitchP[r] = { ...PITCH_DEF, ...(s.pitch[r] || {}) }; if (pitchP[r].relMs > relMax(r) * 1000) pitchP[r].relMs = relMax(r) * 1000; } presetIdx = s.presetIdx | 0; if (typeof s.span === 'number') span = clamp(s.span, 0, 60); Object.assign(E.macros, s.macros || {}); E.seed = s.seed | 0 || 1234; } } catch (e) {} }

// ---------------- synth kit ----------------
function lcg(seed) { let s = seed >>> 0; return () => ((s = (Math.imul(s, 1664525) + 1013904223) >>> 0) / 4294967296) * 2 - 1; }
function makeBuf(sr, secs, fn) { const n = Math.floor(sr * secs), b = ctx.createBuffer(1, n, sr), d = b.getChannelData(0); fn(d, sr, n); return b; }
function normalize(buf, db, n) { const d = buf.getChannelData(0); let m = 1e-9; for (let i = 0, e = Math.min(d.length, n || d.length); i < e; i++) m = Math.max(m, Math.abs(d[i])); const g = Math.pow(10, db / 20) / m; for (let i = 0; i < d.length; i++) d[i] *= g; return buf; }
const ROLE_DB = { Kick: -2, Snare: -6, Hat: -11, Rim: -9, 'Tom/Bell': -9, Shaker: -13, Texture: -15 };
// Natural lengths of the synth sounds; a release longer than this stretches the decay by L so the sound really rings on.
const SYN_LEN = { Kick: 0.5, Snare: 0.35, Hat: 0.18, Rim: 0.08, 'Tom/Bell': 0.9, Shaker: 0.22, Texture: 2.6 };
const SYN_GEN = {
  Kick: (v, L, sr) => makeBuf(sr, 0.5 * L, (d, sr, n) => { let ph = 0; const f0 = 44 + v * 5, f1 = 150 + v * 22, dk = (0.16 + v * 0.03) * L; for (let i = 0; i < n; i++) { const t = i / sr, f = f0 + (f1 - f0) * Math.exp(-t / 0.03); ph += 6.2832 * f / sr; d[i] = Math.sin(ph) * Math.exp(-t / dk) + (t < 0.004 ? (1 - t / 0.004) * 0.4 : 0); } }),
  Snare: (v, L, sr) => makeBuf(sr, 0.35 * L, (d, sr, n) => { const r = lcg(11 + v); let lp = 0, hp = 0, prev = 0; for (let i = 0; i < n; i++) { const t = i / sr, w = r(); lp += (w - lp) * (0.35 + v * 0.06); hp = lp - prev; prev = lp; d[i] = hp * 1.6 * Math.exp(-t / ((0.09 + v * 0.015) * L)) + Math.sin(6.2832 * (178 + v * 14) * t) * 0.7 * Math.exp(-t / (0.05 * L)); } }),
  Hat: (v, L, sr) => makeBuf(sr, 0.18 * L, (d, sr, n) => { const r = lcg(23 + v); let a = 0, b = 0; const dk = (0.022 + v * 0.011) * L; for (let i = 0; i < n; i++) { const t = i / sr, w = r(); const h1 = w - a; a = w; const h2 = h1 - b; b = h1; const met = Math.sign(Math.sin(6.2832 * 3270 * t)) * Math.sign(Math.sin(6.2832 * (5120 + v * 300) * t)); d[i] = (h2 * 0.8 + met * 0.25) * Math.exp(-t / dk); } }),
  Rim: (v, L, sr) => makeBuf(sr, 0.08 * L, (d, sr, n) => { const r = lcg(31 + v); for (let i = 0; i < n; i++) { const t = i / sr; d[i] = Math.sin(6.2832 * (1650 + v * 140) * t) * Math.exp(-t / (0.012 * L)) + Math.sin(6.2832 * (520 + v * 40) * t) * 0.5 * Math.exp(-t / (0.018 * L)) + r() * 0.5 * Math.exp(-t / 0.002); } }),
  'Tom/Bell': (v, L, sr) => makeBuf(sr, 0.9 * L, (d, sr, n) => { const f = 290 + v * 45, P = [[1, 1, 0.35], [2.76, 0.55, 0.18], [5.4, 0.3, 0.09], [8.93, 0.14, 0.05]]; for (let i = 0; i < n; i++) { const t = i / sr; let s = 0; for (const [m, a, dk] of P) s += a * Math.sin(6.2832 * f * m * t) * Math.exp(-t / (dk * L)); d[i] = s * Math.min(1, t / 0.0015); } }),
  Shaker: (v, L, sr) => makeBuf(sr, 0.22 * L, (d, sr, n) => { const r = lcg(41 + v); let a = 0; const at = 0.012 + v * 0.004, dk = (0.05 + v * 0.012) * L; for (let i = 0; i < n; i++) { const t = i / sr, w = r(); const h = w - a; a = w * 0.6; d[i] = h * Math.min(1, t / at) * Math.exp(-Math.max(0, t - at) / dk) * (0.7 + 0.3 * Math.sin(6.2832 * 38 * t)); } }),
  Texture: (v, L, sr) => makeBuf(sr, 2.6 * L, (d, sr, n) => { const r = lcg(53 + v); let lp = 0; const hold = 0.9 + 1.2 * (L - 1); for (let i = 0; i < n; i++) { const t = i / sr, w = r(); const c = 0.02 + 0.06 * (0.5 + 0.5 * Math.sin(6.2832 * (0.6 + v * 0.15) * t)); lp += (w - lp) * c; d[i] = lp * 3 * Math.min(1, t / 0.7) * Math.exp(-Math.max(0, t - hold) / (0.6 * L)); } }),
};
function synthRole(role, L) {
  const sr = ctx.sampleRate;
  return Array.from({ length: 6 }, (_, v) => { const buf = normalize(SYN_GEN[role](v, L, sr), ROLE_DB[role] - v * 0.6); return { id: v + 1, buf, nat: SYN_LEN[role], stretch: L, name: 'synth ' + (v + 1), delay: onsetDelay(buf.getChannelData(0), sr) }; });
}
function synthKit() { const K = {}; for (const role of ROLES) K[role] = synthRole(role, synthStretch(role)); return K; }
function synthStretch(role) { const ms = pitchP[role].relMs; return ms == null ? 1 : Math.max(1, Math.min(relMax(role), ms / 1000) * Math.pow(2, pitchP[role].tune / 12) / SYN_LEN[role] * 1.05); }
const stretchT = {};
function restretchSynth(role) { // rebuild a role's synth sounds when its release needs a longer decay (keeps the user's slice order)
  clearTimeout(stretchT[role]);
  stretchT[role] = setTimeout(() => {
    if (!kit.synth) return; const L = synthStretch(role), cur = kit.synth[role][0].stretch;
    if (Math.abs(L - cur) / cur < 0.04) return;
    const fresh = synthRole(role, L); kit.synth[role] = kit.synth[role].map(s => fresh[s.id - 1]); fitPool({ [role]: kit.synth[role] });
    refreshTrails();
  }, 150);
}
// perceived-onset delay: time from first sound to half of peak envelope (capped at 30 ms)
function onsetDelay(d, sr) {
  let pk = 0; for (let i = 0; i < Math.min(d.length, sr * 0.25); i++) pk = Math.max(pk, Math.abs(d[i]));
  let s = 0; while (s < d.length && Math.abs(d[s]) < pk * 0.05) s++;
  let e = s; while (e < d.length && Math.abs(d[e]) < pk * 0.5) e++;
  return Math.min(0.03, (e - s) / sr);
}

// ---------------- role channel strips (from the Sample Chopper level-matching spec) ----------------
// Filters push each sound toward its role; the spec's rumble high-pass is the floor of every high-pass here.
// Compression thresholds sit just above each role's spectral-slope level so it tames peaks without flattening hits.
const ROLE_CHAIN = {
  Kick:       { hp: 25,   lp: 3000,  shelf: [80, 3],          comp: [-14, 4, 0.012, 0.12], why: 'rumble cut at 25 Hz, highs rolled off above 3 kHz, +3 dB low shelf at 80 Hz' },
  Snare:      { hp: 90,   lp: 11000, peak: [220, 2, 1],       comp: [-28, 4, 0.006, 0.10], why: 'cut below 90 Hz, +2 dB body at 220 Hz, highs above 11 kHz softened' },
  Hat:        { hp: 2200, lp: 0,                              comp: [-45, 2, 0.002, 0.06], why: 'everything under 2.2 kHz removed (spec minimum 300 Hz), so only the sizzle is left' },
  Rim:        { hp: 250,  lp: 9000,  peak: [1600, 3, 1.2],    comp: [-36, 3, 0.003, 0.07], why: 'cut below 250 Hz, +3 dB click at 1.6 kHz, highs above 9 kHz softened' },
  'Tom/Bell': { hp: 60,   lp: 9000,                           comp: [-28, 2.5, 0.008, 0.15], trim: -3, why: 'cut below 60 Hz, highs above 9 kHz softened, 3 dB down' },
  Shaker:     { hp: 1200, lp: 14000,                          comp: [-45, 2, 0.004, 0.08], why: 'cut below 1.2 kHz (spec minimum 150 Hz), air above 14 kHz trimmed' },
  Texture:    { hp: 80,   lp: 6000,                           comp: [-40, 3, 0.03, 0.30], trim: -8, why: 'cut below 80 Hz and above 6 kHz, and 8 dB down, so it sits behind the kit' },
};
// Spectral-slope levels: band edges and target RMS (dB) per band; a sound's target is the energy-weighted mix of these.
const SLOPE_EDGES = [125, 200, 2000, 6000, 10000], SLOPE_DB = [-14, -21, -33, -47.6, -54.5, -59], CEILING_DB = -1;
let fitOn = true, span = 24; const buses = {};
// The spec's Low-High span (0-60 dB, default 45 there): the band targets are scaled along the same slope.
const slopeDb = i => SLOPE_DB[0] + (SLOPE_DB[i] - SLOPE_DB[0]) * span / 45;
function chainNodes(c, role, ac) { // filter nodes for a role, connected in series; returns [first, last]
  const n = [];
  const bq = (type, f, g = 0, q = 0.707) => { const b = ac.createBiquadFilter(); b.type = type; b.frequency.value = f; b.gain.value = g; b.Q.value = q; n.push(b); return b; };
  const C = ROLE_CHAIN[role];
  bq('highpass', C.hp); if (C.lp) bq('lowpass', C.lp);
  if (C.shelf) bq('lowshelf', C.shelf[0], C.shelf[1]); if (C.peak) bq('peaking', C.peak[0], C.peak[1], C.peak[2]);
  for (let i = 0; i < n.length - 1; i++) n[i].connect(n[i + 1]);
  return n;
}
function makeBuses() {
  for (const r of ROLES) {
    const input = ctx.createGain(), f = chainNodes(null, r, ctx), comp = ctx.createDynamicsCompressor(), out = ctx.createGain();
    const [thr, ratio, att, rel] = ROLE_CHAIN[r].comp;
    comp.threshold.value = thr; comp.ratio.value = ratio; comp.attack.value = att; comp.release.value = rel; comp.knee.value = 6;
    input.connect(f[0]); f[f.length - 1].connect(comp); comp.connect(out);
    const dest = r === 'Texture' ? texBus : kitBus; out.connect(dest);
    const dry = ctx.createGain(); dry.connect(dest); // bypass path when Fit to role is off
    buses[r] = { input, dry, comp };
  }
}
const busFor = role => fitOn ? buses[role].input : buses[role].dry;
// Gain that brings a slice to its spectral-slope level after the role filters, capped by the -1 dBFS ceiling.
async function fitGain(sl, role) {
  const sr = sl.buf.sampleRate, n = Math.max(256, Math.min(sl.buf.length, Math.round(sl.nat * sr)));
  const oc = new OfflineAudioContext(1, n, sr), src = oc.createBufferSource(); src.buffer = sl.buf;
  const f = chainNodes(null, role, oc); src.connect(f[0]); f[f.length - 1].connect(oc.destination); src.start();
  const d = (await oc.startRendering()).getChannelData(0);
  const blk = Math.max(1, Math.round(sr * 0.01)), nb = Math.floor(n / blk), db = [];
  for (let b = 0; b < nb; b++) { let e = 0; for (let i = b * blk; i < (b + 1) * blk; i++) e += d[i] * d[i]; db.push(10 * Math.log10(e / blk + 1e-20)); }
  const top = Math.max(...db); let e = 0, cnt = 0, pk = 1e-9; const body = [];
  db.forEach((v, b) => { if (v >= top - 20) { body.push(b); for (let i = b * blk; i < (b + 1) * blk; i++) { e += d[i] * d[i]; cnt++; } } });
  for (const x of d) pk = Math.max(pk, Math.abs(x));
  const rms = 10 * Math.log10(e / Math.max(1, cnt) + 1e-20);
  // band shares over the body (zero-padded FFT of the body region)
  const N = 8192, re = new Float32Array(N), im = new Float32Array(N), b0 = body[0] * blk, len = Math.min(N, (body[body.length - 1] + 1) * blk - b0);
  for (let i = 0; i < len; i++) re[i] = d[b0 + i] * (0.5 - 0.5 * Math.cos(2 * Math.PI * i / len));
  fftMain(re, im);
  const share = Array(6).fill(0); let tot = 1e-20;
  for (let k = 1; k < N / 2; k++) { const f = k * sr / N, p = re[k] * re[k] + im[k] * im[k]; let band = SLOPE_EDGES.findIndex(edge => f < edge); if (band < 0) band = 5; share[band] += p; tot += p; }
  sl.fit = { rms, pkDb: 20 * Math.log10(pk), shares: share.map(x => x / tot) }; applySpan(sl, role);
  return sl.fit;
}
function applySpan(sl, role) { // recompute a slice's gain from its stored measurements (instant when SPAN moves)
  const F = sl.fit; if (!F) return;
  F.target = F.shares.reduce((a, s, i) => a + s * slopeDb(i), 0) + (ROLE_CHAIN[role].trim || 0);
  let g = F.target - F.rms; F.ceilingLimited = F.pkDb + g > CEILING_DB; if (F.ceilingLimited) g = CEILING_DB - F.pkDb;
  F.gain = Math.pow(10, g / 20); F.peakOut = F.pkDb + g;
}
// Each role's compressor sits 8 dB under its main slice's peak, so it takes a few dB off the loudest hits.
function updateComps() { if (!ctx) return; for (const r of ROLES) { const sl = pool(r)[0]; if (sl && sl.fit && buses[r]) buses[r].comp.threshold.value = clamp(sl.fit.peakOut - 8, -60, -3); } }
function fftMain(re, im) {
  const n = re.length;
  for (let i = 1, j = 0; i < n; i++) { let bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) { let t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; } }
  for (let len = 2; len <= n; len <<= 1) { const a = -2 * Math.PI / len, wr = Math.cos(a), wi = Math.sin(a); for (let i = 0; i < n; i += len) { let cr = 1, ci = 0; for (let k = 0; k < len / 2; k++) { const h = i + k + len / 2, vr = re[h] * cr - im[h] * ci, vi = re[h] * ci + im[h] * cr; re[h] = re[i + k] - vr; im[h] = im[i + k] - vi; re[i + k] += vr; im[i + k] += vi; const nr = cr * wr - ci * wi; ci = cr * wi + ci * wr; cr = nr; } } }
}
async function fitPool(pools) { for (const r of ROLES) for (const sl of pools[r] || []) await fitGain(sl, r); renderPools(); updateComps(); }
const slGain = sl => fitOn && sl.fit ? sl.fit.gain : 1;

// ---------------- audio ----------------
function ensureAudio() {
  if (ctx) return;
  ctx = new (window.AudioContext || window.webkitAudioContext)();
  const comp = ctx.createDynamicsCompressor(); comp.threshold.value = -10; comp.ratio.value = 3; comp.attack.value = 0.003; comp.release.value = 0.15;
  master = ctx.createGain(); master.gain.value = 0.9; master.connect(comp); comp.connect(ctx.destination);
  kitBus = ctx.createGain(); kitBus.connect(master); texBus = ctx.createGain(); texBus.connect(master);
  makeBuses();
  kit.synth = synthKit(); renderPools(); fitPool(kit.synth);
}
function pool(role) { const rec = kit.use === 'rec' && kit.rec && kit.rec[role] && kit.rec[role].length ? kit.rec[role] : null; return rec || kit.synth[role]; }
function playEvent(e, t) {
  const L = e.L || E.lanes[e.l], live = L === E.lanes[e.l]; // frozen events keep the lane they were played with
  if (live && (E.mutes.has(e.l) || (E.solos.size && !E.solos.has(e.l)))) return;
  const pl = pool(L.role); if (!pl || !pl.length) return;
  const fromRec = pl !== kit.synth[L.role];
  let sl = pl[Math.min(e.sel, pl.length - 1)], rate = 1;
  if (e.pitch) { if (fromRec) sl = pl[Math.min(Math.abs(e.pitch) % pl.length, pl.length - 1)]; else rate = Math.pow(2, e.pitch / 12); }
  const P = pitchP[L.role];
  let dr = P.drift ? (R(E.seed, e.l, shownBarFor(t), e.t, 61) * 2 - 1) * P.drift : 0;
  if (L.role === 'Tom/Bell') dr = clamp(dr, -0.35, 0.35); // no melodies from bells (mapping rule)
  rate *= baseRate(sl, L.role) * Math.pow(2, dr / 12);
  t = Math.max(ctx.currentTime + 0.002, t - sl.delay);
  const hits = e.rat ? e.rat.n : 1, stepSec = e.res * 60 / E.bpm / TPB;
  let tt = t;
  for (let k = 0; k < hits; k++) {
    const src = ctx.createBufferSource(), g = ctx.createGain();
    src.buffer = sl.buf;
    if (P.bend) { src.playbackRate.setValueAtTime(rate * Math.pow(2, P.bend / 12), tt); src.playbackRate.exponentialRampToValueAtTime(rate, tt + BEND_SEC); }
    else src.playbackRate.value = rate;
    const v = e.v * (e.rat ? 1 + (e.rat.velEnd - 1) * (k / Math.max(1, hits - 1)) : 1);
    const peak = Math.pow(v, 1.6) * slGain(sl); g.gain.value = peak;
    src.connect(g); g.connect(busFor(L.role));
    const off = Math.min(e.startMs / 1000, sl.buf.duration * 0.5);
    let dur = sl.buf.duration - off;
    if (e.excerpt && L.role === 'Texture') dur = Math.min(dur, 4 * 60 / E.bpm * (1 + (e.v > 0.5 ? 1 : 0)));
    dur = Math.min(dur, heardSec(sl, L.role) * rate);   // release, in buffer time
    declick(g.gain, peak, tt + dur / rate);
    // choke: a new hit before 70% of the last one's length fades it (never a hard cut)
    const last = lastSrc[e.l];
    if (last && tt < last.t + 0.7 * last.len) { try { last.g.gain.setTargetAtTime(0, tt, 0.008); } catch (x) {} }
    src.start(tt, off, dur);
    lastSrc[e.l] = { g, t: tt, len: dur / rate };
    if (L.role === 'Texture') { kitBus.gain.setTargetAtTime(0.794, tt, 0.05); kitBus.gain.setTargetAtTime(1, tt + Math.min(dur, 2), 0.3); }
    if (e.rat) { const base = stepSec / hits; tt += base * Math.pow(1 + e.rat.pace, k); }
  }
}

const shownBarFor = t => { let b = tb; for (const [bb, bt] of barTimes) if (bt <= t) b = bb; return b; };
// ---------------- transport ----------------
const tickSec = () => 60 / E.bpm / TPB;
const sortEvents = r => { if (!r.sorted) r.sorted = r.events.slice().sort((a, c) => (a.t * tickSec() * 1000 + a.off) - (c.t * tickSec() * 1000 + c.off)); return r; };
function frozenBar(b) { if (!freeze.bars || b < freeze.fromTb || (!freeze.on && b > freeze.endTb)) return null; const n = freeze.bars.length; return freeze.bars[((b - freeze.fromTb) % n + n) % n]; }
function barRender(b) { const f = frozenBar(b); return sortEvents(f || E.render(b - eb0)); }
function schedule() {
  const ahead = ctx.currentTime + 0.12;
  for (let guard = 0; guard < 4; guard++) {
    const r = barRender(tb), barDur = 4 * 60 / E.bpm;
    while (evIdx < r.sorted.length) {
      const e = r.sorted[evIdx], t = nextBarTime + e.t * tickSec() + e.off / 1000;
      if (t > ahead) return;
      playEvent(e, t); evIdx++;
    }
    if (nextBarTime + barDur > ahead) return;
    tb++; nextBarTime += barDur; evIdx = 0;
    if (pendingPreset != null) { loadPreset(pendingPreset, true); pendingPreset = null; eb0 = tb; }
    barTimes.push([tb, nextBarTime]); if (barTimes.length > 8) barTimes.shift();
  }
}
function start() {
  ensureAudio(); ctx.resume();
  playing = true; tb = 0; eb0 = 0; evIdx = 0; E.reset(); nextBarTime = ctx.currentTime + 0.08;
  barTimes.length = 0; barTimes.push([0, nextBarTime]); history.length = 0;
  timer = setInterval(schedule, 25); schedule();
  $('play').textContent = '[ STOP ]'; $('play').classList.add('on'); $('play').setAttribute('aria-pressed', 'true');
  requestAnimationFrame(frame);
}
function stop() {
  playing = false; clearInterval(timer);
  $('play').textContent = '[ PLAY ]'; $('play').classList.remove('on'); $('play').setAttribute('aria-pressed', 'false');
  $('playhead').style.display = 'none'; shownBar = -1;
}
const curEB = () => (shownBar >= 0 ? shownBar : tb) - eb0;
function changedFrom() { return playing ? Math.max(tb - eb0 + 1, 0) : 0; } // engine bar from which changes apply
function invalidate(states) {
  const b = changedFrom();
  if (states) E.S.length = Math.min(E.S.length, b);
  E.invalidateFrom(b);
}

// ---------------- UI: grid ----------------
let laneEls = [];
function buildGrid() {
  $('nums').innerHTML = Array.from({ length: 16 }, (_, i) => `<div class="${i % 4 ? '' : 'b'}" style="left:${((i + 0.5) / 16 * 100).toFixed(3)}%">${i + 1}</div>`).join('');
  const host = $('lanes'); host.innerHTML = ''; laneEls = [];
  E.lanes.forEach((l, i) => {
    const row = document.createElement('div'); row.className = 'lane'; row.style.setProperty('--c', COLORS[l.role]);
    const spb = BAR / l.res, gen = { pat: 'pattern', prob: 'probability map', metric: 'metric weights', reg: 'shift register', ca: 'cellular automaton ' + (l.g.rule || ''), hawkes: 'cluster cloud', pois: 'rare accents', markov: 'Markov', not: 'interlock', tihai: 'tihai cadence', alt: 'alternating' }[l.g.t];
    const info = `${l.role} · ${gen}${l.len !== spb ? ' · loops every ' + l.len + ' steps' : ''}${l.anchor ? ' · anchor' : ''}`;
    let steps = '';
    for (let j = 0; j < spb; j++) { const x = ((j + 0.5) / spb * 100).toFixed(3); steps += `<i class="tr" style="left:${x}%;width:0"></i><i class="st${(j * l.res) % 840 === 0 ? ' b' : ''}" style="left:${x}%"></i>`; }
    row.innerHTML = `<div class="lname" title="${info}"><span class="mk"></span><span class="nm">${l.role}</span><span class="sl"></span><span class="rs">${RES_NAME[l.res] || ''}${l.len !== spb ? '·' + l.len : ''}</span>
      <span class="lb"><button data-a="prev" title="Previous main slice for ${l.role}">‹</button><button data-a="next" title="Next main slice for ${l.role}">›</button><button data-a="lock" title="Freeze this lane">L</button><button data-a="mute" title="Mute">M</button><button data-a="solo" title="Solo">S</button></span></div>
      <div class="track">${steps}</div>`;
    row.querySelector('.lb').addEventListener('click', ev => { const b = ev.target.closest('button'); if (b) laneAction(i, b.dataset.a, b); });
    host.appendChild(row);
    laneEls.push({ row, st: [...row.querySelectorAll('.st')], tr: [...row.querySelectorAll('.tr')], sn: row.querySelector('.sl'), spb });
  });
  updateSliceNames();
  showBar(0, true);
}
function updateSliceNames() { E.lanes.forEach((l, i) => { const pl = ctx ? pool(l.role) : null; laneEls[i].sn.textContent = pl ? 's' + pl[0].id + ' · ' + pl[0].name : 'synth kit'; }); }
function laneAction(i, a, btn) {
  if (!a) return;
  if (a === 'mute') { E.mutes.has(i) ? E.mutes.delete(i) : E.mutes.add(i); btn.classList.toggle('on'); }
  if (a === 'solo') { E.solos.has(i) ? E.solos.delete(i) : E.solos.add(i); btn.classList.toggle('on'); }
  if (a === 'lock') {
    const b = changedFrom();
    if (E.locks[i] != null) delete E.locks[i];
    else { const st = E.state(Math.max(0, b - 1)).lanes[i]; E.locks[i] = { bar: b, st: { ...st } }; }
    btn.classList.toggle('on'); invalidate(true);
  }
  if (a === 'prev' || a === 'next') {
    if (!ctx) ensureAudio();
    const pl = pool(E.lanes[i].role); if (a === 'next') pl.push(pl.shift()); else pl.unshift(pl.pop());
    updateSliceNames(); renderPools(); audition(pl[0], E.lanes[i].role);
  }
}
function showBar(eb, force, given) {
  if (eb < 0) eb = 0;
  const preview = freeze.on && freeze.preset !== presetIdx;
  $('grid').classList.toggle('queued', preview);
  const r = given && !preview ? given : E.render(preview ? 0 : eb), stepSec = l => l.res * 60 / E.bpm / TPB;
  r.cells.forEach((c, i) => {
    const els = laneEls[i]; if (!els) return;
    const L = E.lanes[i]; if (!L) return; const pl = ctx ? pool(L.role) : null;
    const ring = pl ? heardSec(pl[0], L.role) / stepSec(L) : 1; // heard length in steps
    const vel = new Map(); for (const e of r.events) if (e.l === i) vel.set(Math.round(e.t / L.res), e);
    c.cells.forEach((x, j) => {
      const st = els.st[j], tr = els.tr[j]; if (!st) return;
      st.classList.remove('p', 'h', 'g', 'alt'); let d = 3, rot = 0;
      st.removeAttribute('title');
      if (x.hit) {
        const ev = vel.get(j), v = ev ? ev.v : 0.7, k = ev ? rankFor(ev, L.role) : 0;
        d = Math.round(9 + 10 * v); rot = tilt(k);
        st.classList.add(x.ghost ? 'g' : 'h'); if (k) st.classList.add('alt');
        st.title = k ? `alternative slice (rank ${k + 1}), ${rot > 0 ? '+' : ''}${rot}°` : 'main slice';
      }
      else if (x.p > 0.02) { d = Math.round(3 + 5 * x.p); st.classList.add('p'); }
      st.style.width = st.style.height = d + 'px'; st.style.margin = `-${d / 2}px 0 0 -${d / 2}px`; st.style.setProperty('--r', rot + 'deg');
      let nxt = els.spb; for (let k = j + 1; k < c.cells.length; k++) if (c.cells[k].hit) { nxt = k; break; }
      const len = x.hit ? Math.min(ring, nxt - j, els.spb - j - 0.5) : 0;
      tr.style.width = len > 0.6 ? `calc(${(len / els.spb * 100).toFixed(3)}% - ${d / 2 + 4}px)` : '0';
      tr.style.marginLeft = (d / 2 + 4) + 'px';
    });
  });
  const st = E.state(eb);
  const held = E.hold || freeze.on;
  if (!held) for (const [i] of st.changed) { const row = laneEls[i] && laneEls[i].row; if (row) { row.classList.remove('flash'); void row.offsetWidth; row.classList.add('flash'); } }
  const every = E.preset.every, toNext = every - (eb % every);
  const band = r.sync <= 0.25 ? 'minimal' : r.sync <= 0.45 ? 'groove' : 'high';
  $('status').innerHTML = `<span>BAR <b>${eb + 1}</b></span><span>${held ? 'MUTATION <b>paused</b>' : 'MUTATION IN <b>' + toNext + '</b>'}</span><span>SYNC <b>${r.sync.toFixed(2)}</b> ${band}</span><span>HITS <b>${r.onsets}</b></span>${freeze.on ? '<span><b>FROZEN ' + freeze.bars.length + '</b>' + (preview ? ' · next: <b>' + E.preset.name + '</b> when Freeze is off' : '') + '</span>' : E.hold ? '<span><b>HOLDING ' + E.hold.bars.length + '</b></span>' : ''}<span id="change">${st.note && !held ? 'changed: ' + st.note : ''}</span>`;
}

// ---------------- UI: history ----------------
function drawHistory() {
  const cv = $('hist'), W = cv.clientWidth, H = cv.clientHeight, dpr = devicePixelRatio || 1;
  if (cv.width !== W * dpr) { cv.width = W * dpr; cv.height = H * dpr; }
  const c = cv.getContext('2d'); c.setTransform(dpr, 0, 0, dpr, 0, 0); c.clearRect(0, 0, W, H);
  const n = 32, cw = W / n, nl = Math.max(1, E.lanes.length);
  const css = getComputedStyle(document.body), ink = css.color;
  history.forEach((h, k) => {
    const x = (n - history.length + k) * cw;
    const sel = holdSel && h.tb >= holdSel[0] && h.tb <= holdSel[1];
    if (sel) { c.fillStyle = 'rgba(127,209,193,.18)'; c.fillRect(x + 1, 2, cw - 2, H - 4); }
    if (h.tb === shownBar) { c.strokeStyle = '#7FD1C1'; c.lineWidth = 1; c.strokeRect(x + 1, 2, cw - 2, H - 4); }
    for (const e of h.r.events) {
      const L = h.lanes[e.l]; if (!L) continue;
      c.fillStyle = COLORS[L.role]; c.globalAlpha = 0.35 + 0.65 * e.v;
      c.fillRect(x + 2 + (e.t / BAR) * (cw - 4), 6 + (e.l / nl) * (H - 12), Math.max(1.5, cw / 18), Math.max(2, (H - 12) / nl - 2));
    }
    c.globalAlpha = 1;
  });
  c.fillStyle = '#34362E'; c.globalAlpha = 1; for (let k = 1; k < n; k++) c.fillRect(k * cw, 4, 1, H - 8); c.globalAlpha = 1;
}
$('hist').addEventListener('click', ev => {
  const cv = $('hist'), n = 32, k = Math.floor(ev.offsetX / (cv.clientWidth / n)) - (n - history.length);
  const h = history[k]; if (!h || h.preset !== presetIdx) return;
  if (freeze.on) { if (freeze.preset !== presetIdx) return; endFreeze(); }
  if (ev.shiftKey && holdSel) holdSel = [Math.min(holdSel[0], h.tb), Math.max(holdSel[1], h.tb)];
  else holdSel = [h.tb, h.tb];
  const bars = history.filter(x => x.tb >= holdSel[0] && x.tb <= holdSel[1] && x.preset === presetIdx).map(x => x.r);
  E.hold = { from: changedFrom(), bars };
  $('release').disabled = false; $('commit').disabled = bars.length !== 1 ? true : false;
  $('hhint').textContent = `Holding ${bars.length} bar${bars.length > 1 ? 's' : ''} on loop from the next bar. Commit makes ${bars.length > 1 ? 'a single held bar' : 'it'} the new anchor.`;
  drawHistory();
});
function releaseHold() { endFreeze(); E.hold = null; holdSel = null; invalidate(false); $('release').disabled = true; $('commit').disabled = true; $('hhint').textContent = 'History: the last 32 bars. Click a bar to hold it on loop, shift-click to hold a run, then Commit to keep evolving from it.'; drawHistory(); }
$('release').onclick = releaseHold;
$('commit').onclick = () => {
  const r = freeze.on ? (freeze.bars.length === 1 && freeze.preset === presetIdx ? freeze.bars[0] : null) : (E.hold && E.hold.bars.length === 1 ? E.hold.bars[0] : null);
  if (!r) return;
  if (freeze.on) endFreeze();
  const b = changedFrom();
  E.lanes.forEach((l, i) => {
    const spb = BAR / l.res; if (l.len !== spb || !['pat', 'prob', 'metric'].includes(l.g.t)) return;
    const pp = Array(spb).fill(0), gf = Array(spb).fill(0);
    for (const e of r.events) if (e.l === i) { const s = Math.round(e.t / l.res); pp[s] = 1; gf[s] = e.v < 0.4 ? 1 : 0; }
    E.overrides.push({ bar: b, lane: i, pp, gf });
  });
  E.hold = null; holdSel = null; invalidate(true);
  $('release').disabled = true; $('commit').disabled = true; $('hhint').textContent = 'Committed: that bar is now the anchor, and mutation continues from it.';
};

// ---------------- animation frame ----------------
function frame() {
  if (!playing) return;
  let cur = null; for (const [b, t] of barTimes) if (t <= ctx.currentTime) cur = [b, t];
  if (cur) {
    if (cur[0] !== shownBar) {
      shownBar = cur[0];
      const eb = shownBar - eb0, fb = frozenBar(shownBar);
      if (fb) {
        showBar(Math.max(0, eb), false, fb);
        history.push({ tb: shownBar, r: fb, lanes: fb.lanes, preset: freeze.preset, frozen: true }); if (history.length > 32) history.shift();
        drawHistory();
      } else if (eb >= 0) {
        showBar(eb);
        history.push({ tb: shownBar, r: E.render(eb), lanes: E.lanes, preset: presetIdx, frozen: !!E.hold }); if (history.length > 32) history.shift();
        drawHistory();
      }
    }
    const frac = (ctx.currentTime - cur[1]) / (4 * 60 / E.bpm);
    const ph = $('playhead'), tr = laneEls[0] && laneEls[0].row.querySelector('.track');
    if (tr && frac >= 0 && frac <= 1) {
      const gr = $('grid').getBoundingClientRect(), r = tr.getBoundingClientRect();
      ph.style.display = 'block'; ph.style.left = (r.left - gr.left + frac * r.width) + 'px';
    }
  }
  requestAnimationFrame(frame);
}

// ---------------- presets & controls ----------------
function fillPresetSelect() {
  const sel = $('preset'), banks = {};
  PRESETS.forEach((p, i) => { (banks[p.bank] = banks[p.bank] || []).push([p, i]); });
  sel.innerHTML = Object.entries(banks).map(([b, ps]) => `<optgroup label="${b}">${ps.map(([p, i]) => `<option value="${i}">${p.name}</option>`).join('')}</optgroup>`).join('');
}
function loadPreset(i, now) {
  presetIdx = (i + PRESETS.length) % PRESETS.length;
  const p = PRESETS[presetIdx]; E.load(p);
  for (const k of PRESET_START) E.macros[k] = DEFAULT_MACROS[k];
  if ($('m_density')) buildMacros(); // show the minimal start
  $('preset').value = presetIdx;
  if (freeze.on) { E.bpm = freeze.bpm; E.swing = freeze.swing; } // frozen bars keep their tempo until Freeze is off
  else { $('bpm').value = p.bpm; $('swing').value = p.swing; swingLabel(); }
  $('family').textContent = `${p.bank} · ${p.family} · mutates every ${p.every} bar${p.every > 1 ? 's' : ''} at ${Math.round(p.mut * 100)}%` + (freeze.on ? ' · waiting for Freeze to turn off' : ''); $('family').title = $('family').textContent;
  if (!freeze.on) releaseHoldSilently(); else { holdSel = null; updateCommit(); }
  buildGrid(); save();
  document.querySelectorAll('.lbtn .on').forEach(b => b.classList.remove('on'));
}
function releaseHoldSilently() { freeze.pool = []; holdSel = null; $('release').disabled = true; $('commit').disabled = true; }
function choosePreset(i) { if (playing) { pendingPreset = (i + PRESETS.length) % PRESETS.length; $('preset').value = pendingPreset; $('family').textContent = freeze.on ? 'queued: plays when Freeze is turned off' : 'switching at the next bar…'; } else loadPreset(i); }
function swingLabel() {
  E.swing = +$('swing').value; const cap = E.swingCap(), eff = Math.round(E.swingEff());
  $('swingV').textContent = eff + '%' + (E.swing > cap ? ' cap ' + cap : ''); $('swingV').title = E.swing > cap ? 'Capped at ' + cap + '% for this tempo (rulebook)' : '';
}
$('preset').onchange = e => choosePreset(+e.target.value);
$('prev').onclick = () => choosePreset((pendingPreset ?? presetIdx) - 1);
$('next').onclick = () => choosePreset((pendingPreset ?? presetIdx) + 1);
$('play').onclick = () => playing ? stop() : start();
$('bpm').onchange = e => { E.bpm = clamp(+e.target.value || 124, 60, 180); e.target.value = E.bpm; swingLabel(); invalidate(false); };
$('swing').oninput = () => { swingLabel(); invalidate(false); };
$('seed').onchange = e => { E.seed = (+e.target.value) | 0; E.S = []; invalidate(false); save(); };
// Freeze: loop the last 1, 4 or 16 bars heard until Freeze is pressed again. It survives preset changes:
// frozen events carry their own lanes, and a preset chosen meanwhile starts from its first bar after Freeze ends.
function setFreezeOn(on) { freeze.on = on; $('freeze').classList.toggle('on', on); $('freeze').setAttribute('aria-pressed', on); }
function updateCommit() { $('commit').disabled = !(freeze.on ? freeze.bars.length === 1 && freeze.preset === presetIdx : E.hold && E.hold.bars.length === 1); }
function applyFreeze() {
  const src = freeze.pool.slice(-freeze.n);
  freeze.bars = src.map(h => ({ ...h.r, lanes: h.lanes, sorted: null, events: h.r.events.map(e => ({ ...e, L: h.lanes[e.l] })) }));
  holdSel = [src[0].tb, src[src.length - 1].tb];
  $('release').disabled = false; updateCommit();
  $('hhint').textContent = `Frozen: the last ${src.length} bar${src.length > 1 ? 's' : ''} you heard repeat until you press [Freeze] again, even if you change preset.` + (src.length < freeze.n ? ` Only ${src.length} bar${src.length > 1 ? 's' : ''} had played, so that's what's frozen.` : '') + (src.length === 1 ? ' Commit makes it the new anchor.' : '');
  drawHistory(); if (shownBar >= 0) showBar(shownBar - eb0, false, frozenBar(shownBar));
}
function endFreeze() {
  if (!freeze.on) return;
  const changed = freeze.preset !== presetIdx;
  setFreezeOn(false); freeze.endTb = playing ? tb : -1; holdSel = null; // the bar already playing finishes frozen
  if (changed) {
    const p = PRESETS[presetIdx];
    E.bpm = p.bpm; E.swing = p.swing; $('bpm').value = p.bpm; $('swing').value = p.swing; swingLabel();
    $('family').textContent = `${p.bank} · ${p.family} · mutates every ${p.every} bar${p.every > 1 ? 's' : ''} at ${Math.round(p.mut * 100)}%`;
    if (playing) { eb0 = tb + 1; E.reset(); } // the new preset starts from its first bar at the next bar
  } else invalidate(false);
  $('grid').classList.remove('queued');
}
function toggleFreeze() {
  if (freeze.on) { releaseHold(); return; }
  const pool = history.filter(h => h.preset === presetIdx && !h.frozen).slice(-16);
  if (!playing || !pool.length) { $('hhint').textContent = 'Freeze captures what you just heard, so start playback first.'; return; }
  E.hold = null;
  freeze.pool = pool; freeze.preset = presetIdx; freeze.bpm = E.bpm; freeze.swing = E.swing; freeze.fromTb = tb + 1; freeze.endTb = Infinity;
  setFreezeOn(true); applyFreeze();
}
$('freeze').onclick = toggleFreeze;
document.querySelectorAll('#flen button').forEach(b => b.onclick = () => {
  freeze.n = +b.dataset.n;
  document.querySelectorAll('#flen button').forEach(x => x.setAttribute('aria-pressed', x === b));
  if (freeze.on) applyFreeze(); // re-cut the same captured passage
});
$('seedLock').onclick = e => { seedLocked = !seedLocked; e.target.classList.toggle('on', seedLocked); };
$('shuffle').onclick = () => { E.salt++; invalidate(false); };
$('remix').onclick = () => { E.forced.push({ bar: changedFrom(), salt: (Math.random() * 1e6) | 0 }); invalidate(true); };
$('random').onclick = () => { if (!seedLocked) { E.seed = (Math.random() * 1e6) | 0; $('seed').value = E.seed; } else E.salt++; E.S = []; invalidate(false); save(); };
$('fill').onclick = () => { E.fillBar = changedFrom(); invalidate(false); };
let tempSaved = null;
const tempOn = () => { if (tempSaved) return; tempSaved = { salt: E.salt, mem: E.macros.memory, mut: E.macros.mutation }; E.salt += 7777; E.macros.memory = -1; E.macros.mutation = 1; $('temp').classList.add('on'); invalidate(true); };
const tempOff = () => { if (!tempSaved) return; E.salt = tempSaved.salt; E.macros.memory = tempSaved.mem; E.macros.mutation = tempSaved.mut; tempSaved = null; $('temp').classList.remove('on'); invalidate(true); };
$('temp').addEventListener('pointerdown', tempOn); ['pointerup', 'pointerleave', 'pointercancel'].forEach(t => $('temp').addEventListener(t, tempOff));
document.addEventListener('keydown', e => {
  if (e.target.closest('input,select,textarea')) return;
  if (e.code === 'Space') { e.preventDefault(); playing ? stop() : start(); }
  if (e.key === 'ArrowLeft') choosePreset((pendingPreset ?? presetIdx) - 1);
  if (e.key === 'ArrowRight') choosePreset((pendingPreset ?? presetIdx) + 1);
  if (e.key === 'f' || e.key === 'F') toggleFreeze();
});
const MACRO_ROWS = [['density', 'complexity', 'mutation', 'memory', 'variety'], ['dynamics', 'feel', 'ornament', 'texture']];
function buildMacros() {
  const M = Object.fromEntries(MACROS.map(m => [m[0], m]));
  const cell = k => { const [, n, d, lo, hi] = M[k]; return `<div class="mac" title="${d} Drag to change, shift-drag for fine, double-click to reset."><div class="hd"><label class="lab" for="m_${k}">${n.toUpperCase()}</label><span class="v" id="v_${k}"></span></div><input id="m_${k}" type="range" min="${lo * 100}" max="${hi * 100}" value="${Math.round(E.macros[k] * 100)}" data-def="${Math.round(DEFAULT_MACROS[k] * 100)}">${k === 'memory' ? '<div class="hd sub"><span class="legend">fresh · lock · shuf</span><select id="memLen" aria-label="Memory loop length">' + [1, 2, 3, 4, 5, 7, 8].map(x => `<option value="${x}" ${x === E.macros.memLen ? 'selected' : ''}>[loop ${x} ▾]</option>`).join('') + '</select></div>' : ''}</div>`; };
  $('macros').innerHTML = MACRO_ROWS.map(row => `<div class="mrow" style="--n:${row.length}">${row.map(cell).join('')}</div>`).join('');
  for (const [k] of MACROS) {
    const el = $('m_' + k), show = () => {
      let v = +el.value / 100; if (k === 'memory' && Math.abs(v) < 0.08) v = 0; E.macros[k] = v;
      $('v_' + k).textContent = k === 'memory' ? (v === 0 ? 'LOCKED' : v < 0 ? Math.round((1 + v) * 100) + '%' : 'SHUF ' + Math.round(v * 100)) : Math.round(v * 100) + '%';
      fillBar(el, k === 'memory');
    };
    el.oninput = () => { show(); invalidate(['mutation', 'memory'].includes(k)); save(); };
    encoder(el); show();
  }
  $('memLen').onchange = e => { E.macros.memLen = +e.target.value; invalidate(true); save(); };
}

// Encoders: drag from anywhere (right or up = more, shift = fine), no jump to the click point; double-click resets.
function encoder(el) {
  el.addEventListener('pointerdown', e => {
    if (e.button !== 0) return;
    e.preventDefault(); el.focus({ preventScroll: true });
    const x0 = e.clientX, y0 = e.clientY, v0 = +el.value, lo = +el.min, hi = +el.max, touch = e.pointerType !== 'mouse';
    try { el.setPointerCapture(e.pointerId); } catch (x) {}
    el.classList.add('drag');
    const move = m => {
      const d = touch ? m.clientX - x0 : (m.clientX - x0) - (m.clientY - y0);
      const v = clamp(v0 + d * (hi - lo) / (touch ? 260 : 220) * (m.shiftKey ? 0.2 : 1), lo, hi);
      if (+el.value !== v) { el.value = v; el.dispatchEvent(new Event('input')); }
    };
    const up = () => { el.classList.remove('drag'); el.removeEventListener('pointermove', move); el.removeEventListener('pointerup', up); el.removeEventListener('pointercancel', up); };
    el.addEventListener('pointermove', move); el.addEventListener('pointerup', up); el.addEventListener('pointercancel', up);
  });
  el.addEventListener('dblclick', () => { el.value = el.dataset.def; el.dispatchEvent(new Event('input')); });
}
function fillBar(el, bipolar) {
  const f = (+el.value - +el.min) / (+el.max - +el.min) * 100;
  if (bipolar) { el.style.setProperty('--a', Math.min(50, f) + '%'); el.style.setProperty('--b', Math.max(50, f) + '%'); }
  else { el.style.setProperty('--a', '0%'); el.style.setProperty('--b', f + '%'); }
}

// ---------------- kit panel ----------------
function audition(sl, role) {
  if (!ctx || !sl) return; ctx.resume();
  const s = ctx.createBufferSource(); s.buffer = sl.buf; const g = ctx.createGain(); const pk = 0.9 * (role ? slGain(sl) : 1); g.gain.value = pk; s.connect(g); g.connect(role ? busFor(role) : master);
  const r = role ? baseRate(sl, role) : 1, P = role ? pitchP[role] : PITCH_DEF, t = ctx.currentTime + 0.01;
  if (P.bend) { s.playbackRate.setValueAtTime(r * Math.pow(2, P.bend / 12), t); s.playbackRate.exponentialRampToValueAtTime(r, t + BEND_SEC); } else s.playbackRate.value = r;
  const d = Math.min(sl.buf.duration, (role ? heardSec(sl, role) : sl.nat) * r);
  declick(g.gain, pk, t + d / r);
  s.start(t, 0, d);
}
const PITCH_UI = [['tune', 'TUNE', -24, 24, 0.1, v => (v > 0 ? '+' : '') + v.toFixed(1) + ' st'], ['bend', 'BEND', -24, 24, 1, v => (v > 0 ? '+' : '') + v + ' st'], ['drift', 'DRIFT', 0, 12, 0.1, v => '±' + v.toFixed(1)], ['rel', 'RELEASE', 0, 1000, 1, null]];
const relPos = ms => Math.round(250 * Math.log10(Math.max(1, ms)));      // 0..1000 ↔ 1 ms..10 s (log)
const posMs = v => Math.pow(10, v / 250);
const fmtMs = ms => ms < 1000 ? Math.round(ms) + ' ms' : (ms / 1000).toFixed(ms < 9995 ? 2 : 1) + ' s';
function renderPools() {
  if (!ctx) return;
  $('pools').innerHTML = ROLES.map(r => { const pl = pool(r), P = pitchP[r]; return `<div class="pool" style="--c:${COLORS[r]}"><span class="mk"></span><span class="nm" title="${fitOn ? 'Fit to role: ' + ROLE_CHAIN[r].why + '. Level set to the spectral-slope target' + (pl[0].fit ? ' (' + pl[0].fit.target.toFixed(1) + ' dB RMS for the main slice' + (pl[0].fit.ceilingLimited ? ', held by the −1 dBFS ceiling' : '') + ')' : '') + ', compression ' + ROLE_CHAIN[r].comp[1] + ':1.' : 'Fit to role is off: raw slice, peak-normalised.'}">${r}</span><div class="chips">${pl.map((s, k) => `<button data-r="${r}" data-k="${k}" ${k === 0 ? 'aria-current="true"' : ''} title="${k === 0 ? 'Main sample · ' : 'Alternative, plays tilted ' + (tilt(k) > 0 ? '+' : '') + tilt(k) + '° · '}${s.name}${s.info ? ' · ' + s.info : ''}"><i class="tri" style="--r:${tilt(k)}deg"></i>${s.id}</button>`).join('')}</div>
    <div class="pitch">${PITCH_UI.map(([k, n, lo, hi, st]) => `<div class="pe" title="${{ tune: 'Tune every slice of this role, in semitones', bend: 'Start each hit this many semitones away and glide home over 70 ms (a pitch drop or rise)', drift: 'Random pitch per hit, up to this many semitones (repeatable with the seed). Bells are held to ±0.35 so they never form a melody', rel: 'How long each hit sounds, 1 ms up to ${relMax(r)} s, ending with a 1.5 ms fade. It starts at the main slice\'s natural length. Longer plays on into the recording after the hit, or stretches a synth sound\'s decay' }[k]}. Drag, shift-drag for fine, double-click to reset."><div class="hd"><span class="lab">${n}</span><span class="pv" id="pv_${k}_${ROLES.indexOf(r)}"></span></div><input type="range" data-role="${r}" data-p="${k}" min="${lo}" max="${k === 'rel' ? relPos(relMax(r) * 1000) : hi}" step="${st}" value="${k === 'rel' ? relPos(P.relMs ?? natSec(pl[0], r) * 1000) : P[k]}" data-def="${k === 'rel' ? relPos(natSec(pl[0], r) * 1000) : PITCH_DEF[k]}" aria-label="${r} ${n.toLowerCase()}"></div>`).join('')}<button class="snap ${P.snap ? 'on' : ''}" data-snap="${r}" title="Snap pitched slices to the nearest semitone (uses the pitch the analyser measured)">[Snap]</button></div></div>`; }).join('') + '<p id="poolnote">upright triangle = main sample, tilted = alternative · click = hear · right-click or hold = make it the main sample · drag TUNE / BEND / DRIFT / RELEASE, double-click to reset</p>';
  $('pools').querySelectorAll('input[type=range]').forEach(el => {
    const r = el.dataset.role, k = el.dataset.p, fmt = PITCH_UI.find(x => x[0] === k)[5], out = $('pv_' + k + '_' + ROLES.indexOf(r));
    const show = () => {
      if (k === 'rel') { const ms = posMs(+el.value), nat = natSec(pool(r)[0], r) * 1000; pitchP[r].relMs = Math.abs(ms - nat) / nat < 0.03 ? null : Math.round(ms * 10) / 10; out.textContent = fmtMs(pitchP[r].relMs ?? nat); }
      else { pitchP[r][k] = +el.value; out.textContent = fmt(+el.value); }
      fillBar(el, k === 'tune' || k === 'bend');
    };
    el.oninput = () => { show(); save(); if (k === 'rel' || k === 'tune') { restretchSynth(r); refreshTrails(); } };
    el.onchange = () => audition(pool(r)[0], r);
    encoder(el); show();
  });
}
let trailT = null;
function refreshTrails() { clearTimeout(trailT); trailT = setTimeout(() => { if (shownBar >= 0) showBar(shownBar - eb0, false, frozenBar(shownBar)); else showBar(0); document.querySelectorAll('#pools input[data-p=rel]').forEach(el => { const r = el.dataset.role, sl = pool(r)[0], nat = natSec(sl, r) * 1000; el.value = relPos(pitchP[r].relMs ?? nat); el.dataset.def = relPos(nat); $('pv_rel_' + ROLES.indexOf(r)).textContent = fmtMs(pitchP[r].relMs ?? nat); fillBar(el, false); }); }, 60); }
{ const el = $('span'), out = $('spanV'), show = () => { span = +el.value; out.textContent = span + ' dB'; fillBar(el, false); for (const K of [kit.synth, kit.rec]) if (K) for (const r of ROLES) for (const sl of K[r] || []) applySpan(sl, r); updateComps(); };
  el.oninput = () => { show(); save(); }; encoder(el); show(); }
$('fit').onclick = () => { fitOn = !fitOn; $('fit').classList.toggle('on', fitOn); $('fit').setAttribute('aria-pressed', fitOn); renderPools(); };
$('pools').addEventListener('click', e => { const b = e.target.closest('button[data-snap]'); if (!b) return; const r = b.dataset.snap; pitchP[r].snap = !pitchP[r].snap; b.classList.toggle('on', pitchP[r].snap); save(); audition(pool(r)[0], r); });
$('pools').addEventListener('click', e => { const b = e.target.closest('button'); if (b && b.dataset.k != null && !b.dataset.held) audition(pool(b.dataset.r)[+b.dataset.k], b.dataset.r); if (b) delete b.dataset.held; });
// right-click (or long-press) a number: make that slice the main sample for its role
function makePrimary(role, k) {
  const pl = pool(role); if (!pl || k <= 0 || k >= pl.length) return;
  const sl = pl.splice(k, 1)[0]; pl.unshift(sl);
  renderPools(); updateSliceNames(); updateComps(); audition(sl, role);
  E.lanes.forEach((l, i) => { if (l.role === role && laneEls[i]) { const row = laneEls[i].row; row.classList.remove('flash'); void row.offsetWidth; row.classList.add('flash'); } });
  const note = $('poolnote'); if (note) note.textContent = `${role}: slice ${sl.id} is now the main sample. It plays from the next hit.`;
}
$('pools').addEventListener('contextmenu', e => { const b = e.target.closest('button[data-k]'); if (!b) return; e.preventDefault(); makePrimary(b.dataset.r, +b.dataset.k); });
let pressT = null;
$('pools').addEventListener('pointerdown', e => { const b = e.target.closest('button[data-k]'); if (!b || e.pointerType === 'mouse') return; pressT = setTimeout(() => { b.dataset.held = '1'; makePrimary(b.dataset.r, +b.dataset.k); }, 500); });
['pointerup', 'pointercancel', 'pointerleave'].forEach(t => $('pools').addEventListener(t, () => clearTimeout(pressT)));
$('useSynth').onclick = () => { setTimeout(updateComps); kit.use = 'synth'; $('useSynth').classList.add('on'); $('useRec').classList.remove('on'); renderPools(); updateSliceNames(); };
$('useRec').onclick = () => { if (!kit.rec) return; setTimeout(updateComps); kit.use = 'rec'; $('useRec').classList.add('on'); $('useSynth').classList.remove('on'); renderPools(); updateSliceNames(); };
const drop = $('drop');
drop.onclick = () => $('file').click();
drop.onkeydown = e => { if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); $('file').click(); } };
['dragenter', 'dragover'].forEach(t => document.addEventListener(t, e => { e.preventDefault(); drop.classList.add('over'); }));
['dragleave', 'drop'].forEach(t => document.addEventListener(t, e => { e.preventDefault(); if (t === 'drop' || e.target === drop) drop.classList.remove('over'); }));
document.addEventListener('drop', e => { const f = e.dataTransfer.files[0]; if (f) analyseFile(f); });
$('file').onchange = e => { const f = e.target.files[0]; if (f) analyseFile(f); };
function prog(p, text) { $('prog').style.display = 'block'; $('prog').firstChild.style.width = Math.round(p * 100) + '%'; if (text) $('kitsum').textContent = text; }

async function analyseFile(file) {
  ensureAudio();
  const sr = file.size > 150e6 ? 22050 : 44100;
  prog(0.02, `Decoding ${file.name} (${(file.size / 1e6).toFixed(1)} MB)…`);
  let mono, dur;
  try {
    const ab = await file.arrayBuffer();
    const oc = new OfflineAudioContext(1, 2, sr);
    const buf = await oc.decodeAudioData(ab);
    dur = buf.duration; mono = new Float32Array(buf.length);
    for (let c = 0; c < buf.numberOfChannels; c++) { const d = buf.getChannelData(c); for (let i = 0; i < d.length; i++) mono[i] += d[i] / buf.numberOfChannels; }
  } catch (err) { prog(0, `Couldn't decode ${file.name}. Try WAV, MP3, FLAC or OGG.`); return; }
  prog(0.1, `Analysing ${fmtTime(dur)} of audio…`);
  const w = new Worker(URL.createObjectURL(new Blob(['(' + analyserWorker.toString() + ')()'], { type: 'text/javascript' })));
  const t0 = performance.now();
  w.onmessage = m => {
    const d = m.data;
    if (d.type === 'progress') prog(0.1 + 0.85 * d.p, `Analysing ${fmtTime(dur)} of audio… ${Math.round(d.p * 100)}%`);
    if (d.type === 'error') { prog(0, 'Analysis failed: ' + d.msg); w.terminate(); }
    if (d.type === 'done') {
      w.terminate(); const rec = {};
      for (const r of ROLES) rec[r] = (d.pools[r] || []).map((s, k) => {
        const b = ctx.createBuffer(1, s.x.length, sr); b.copyToChannel(s.x, 0); normalize(b, ROLE_DB[r], Math.round(s.nat * sr));
        return { id: k + 1, buf: b, nat: s.nat, name: `${fmtTime(s.at)} · ${Math.round(s.dur * 1000)} ms${s.closest ? ' (closest)' : ''}`, info: s.why + (s.f0 ? ' · ' + noteName(s.f0) : ''), f0: s.f0, delay: s.delay };
      });
      kit.rec = rec; kit.lastEvents = d.evs; kit.use = 'rec'; $('useRec').disabled = false; $('useRec').classList.add('on'); $('useSynth').classList.remove('on');
      const c = d.counts, secs = ((performance.now() - t0) / 1000).toFixed(1);
      $('kitsum').textContent = `${file.name} · ${fmtTime(dur)} · ${d.total.toLocaleString()} sounds found in ${secs} s · ` + Object.entries(c).map(([k, v]) => `${k} ${v}`).join(', ') + '. Tone sounds are left out. Roles marked "closest" had no true match.';
      $('prog').style.display = 'none'; renderPools(); updateSliceNames();
      fitPool(rec);
    }
  };
  w.postMessage({ x: mono, sr }, [mono.buffer]);
}
const fmtTime = s => { s = Math.round(s); return Math.floor(s / 60) + ':' + String(s % 60).padStart(2, '0'); };

// ---------------- analyser (runs in a worker) ----------------
function analyserWorker() {
  const ROLES = ['Kick', 'Snare', 'Hat', 'Rim', 'Tom/Bell', 'Shaker', 'Texture'];
  const MAXLEN = { Kick: 0.8, Snare: 0.5, Hat: 0.3, Rim: 0.15, 'Tom/Bell': 1.2, Shaker: 0.5, Texture: 4 };
  function fft(re, im) {
    const n = re.length;
    for (let i = 1, j = 0; i < n; i++) { let bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) { let t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; } }
    for (let len = 2; len <= n; len <<= 1) {
      const a = -2 * Math.PI / len, wr = Math.cos(a), wi = Math.sin(a);
      for (let i = 0; i < n; i += len) { let cr = 1, ci = 0; for (let k = 0; k < len / 2; k++) { const ur = re[i + k], ui = im[i + k], vr = re[i + k + len / 2] * cr - im[i + k + len / 2] * ci, vi = re[i + k + len / 2] * ci + im[i + k + len / 2] * cr; re[i + k] = ur + vr; im[i + k] = ui + vi; re[i + k + len / 2] = ur - vr; im[i + k + len / 2] = ui - vi; const nr = cr * wr - ci * wi; ci = cr * wi + ci * wr; cr = nr; } }
    }
  }
  const sm = (x, a, b) => x <= a ? 0 : x >= b ? 1 : (x - a) / (b - a); // rising ramp
  self.onmessage = e => {
    try {
      const { x, sr } = e.data, N = sr < 30000 ? 512 : 1024, H = N / 4, F = Math.max(0, Math.floor((x.length - N) / H));
      const win = new Float32Array(N); for (let i = 0; i < N; i++) win[i] = 0.5 - 0.5 * Math.cos(2 * Math.PI * i / N);
      const lev = new Float32Array(F), flux = new Float32Array(F), cent = new Float32Array(F), flat = new Float32Array(F), bands = new Float32Array(F * 4), en = new Float32Array(F);
      const re = new Float32Array(N), im = new Float32Array(N), prev = new Float32Array(N / 2);
      const bin = f => Math.round(f * N / sr), b250 = bin(250), b2k = bin(2000), b6k = bin(6000), b150 = Math.max(1, bin(150)), b12k = Math.min(N / 2 - 1, bin(12000));
      for (let f = 0; f < F; f++) {
        const o = f * H; let rms = 0;
        for (let i = 0; i < N; i++) { const v = x[o + i]; rms += v * v; re[i] = v * win[i]; im[i] = 0; }
        lev[f] = 10 * Math.log10(rms / N + 1e-12);
        fft(re, im);
        let fl = 0, tot = 1e-12, cw = 0, lg = 0, ar = 0, cnt = 0, B = [0, 0, 0, 0];
        for (let k = 1; k < N / 2; k++) {
          const p = re[k] * re[k] + im[k] * im[k], m = Math.log(1 + 10 * Math.sqrt(p));
          fl += Math.max(0, m - prev[k]); prev[k] = m; tot += p; cw += p * k;
          B[k < b250 ? 0 : k < b2k ? 1 : k < b6k ? 2 : 3] += p;
          if (k >= b150 && k <= b12k) { lg += Math.log(p + 1e-12); ar += p; cnt++; }
        }
        flux[f] = fl; en[f] = tot; cent[f] = (cw / tot) * sr / N; flat[f] = Math.exp(lg / cnt) / (ar / cnt + 1e-12) / 0.56;
        for (let q = 0; q < 4; q++) bands[f * 4 + q] = B[q] / tot;
        if (f % 4000 === 0) postMessage({ type: 'progress', p: 0.7 * f / F });
      }
      // noise floor: falls fast, rises slowly (~3 s)
      const floor = new Float32Array(F); let fl0 = lev[0] || -90;
      const rise = H / sr / 3;
      for (let f = 0; f < F; f++) { fl0 = lev[f] < fl0 ? fl0 + (lev[f] - fl0) * 0.3 : fl0 + (lev[f] - fl0) * rise; floor[f] = fl0; }
      // onsets from spectral flux against an adaptive threshold, plus soft level onsets
      let maxFlux = 0; for (const v of flux) maxFlux = Math.max(maxFlux, v);
      const onsets = [], gapF = Math.ceil(0.04 * sr / H), wF = 16;
      let acc = 0; const pre = new Float32Array(F + 1); for (let f = 0; f < F; f++) { acc += flux[f]; pre[f + 1] = acc; }
      let last = -1e9;
      for (let f = 1; f < F - 1; f++) {
        const a = Math.max(0, f - wF), b = Math.min(F, f + wF), mean = (pre[b] - pre[a]) / (b - a);
        const jump = Math.max(lev[f + 1] || -200, lev[f]) - lev[Math.max(0, f - 3)]; // real hits rise; decaying tails don't
        if (flux[f] > 1.5 * mean + 0.02 * maxFlux && flux[f] >= flux[f - 1] && flux[f] >= flux[f + 1] && lev[f + 1] > floor[f] + 9 && f - last >= gapF && jump > 4) { onsets.push(f); last = f; }
        else if (lev[f] > floor[f] + 14 && lev[f - 1] <= floor[f] + 14 && f - last > gapF * 3) { onsets.push(-f); last = f; } // soft onset (swell)
      }
      postMessage({ type: 'progress', p: 0.75 });
      const ev = [], maxF = Math.floor(4 * sr / H);
      for (let n = 0; n < onsets.length; n++) {
        const soft = onsets[n] < 0, o = Math.abs(onsets[n]), nx = n + 1 < onsets.length ? Math.abs(onsets[n + 1]) : F;
        if ((o + 2) * H + N > x.length - 0.05 * sr) continue;
        let pk = -200, pf = o; for (let f = o; f < Math.min(F, o + 10); f++) if (lev[f] > pk) { pk = lev[f]; pf = f; }
        let e2 = pf + 1; while (e2 < nx && e2 - o < maxF && lev[e2] > Math.max(floor[o] + 4, pk - 35)) e2++;
        // precise onset and perceived delay from the sample envelope
        const s0 = Math.max(0, o * H - H), s1 = Math.min(x.length, o * H + N + H * 2);
        let peakA = 0, peakI = s0; for (let i = s0; i < s1; i++) { const v = Math.abs(x[i]); if (v > peakA) { peakA = v; peakI = i; } }
        let on = s0; while (on < peakI && Math.abs(x[on]) < peakA * 0.1) on++;
        let half = on; while (half < peakI && Math.abs(x[half]) < peakA * 0.5) half++;
        const dur = (e2 - o) * H / sr, att = (peakI - on) / sr, snr = pk - floor[o];
        let preL = 0, pc = 0; for (let f = Math.max(0, o - 12); f < o - 1; f++) { preL += lev[f]; pc++; } preL = pc ? preL / pc : floor[o];
        // spectral features over the body (energy weighted)
        const bodyEnd = Math.min(e2, o + Math.max(2, Math.ceil(0.15 * sr / H)));
        let W = 1e-12, C = 0, FL = 0, BB = [0, 0, 0, 0];
        for (let f = o; f < bodyEnd; f++) { const w = en[f]; W += w; C += cent[f] * w; FL += flat[f] * w; for (let q = 0; q < 4; q++) BB[q] += bands[f * 4 + q] * w; }
        C /= W; FL = Math.min(1.2, FL / W); for (let q = 0; q < 4; q++) BB[q] /= W;
        // pitchedness: normalised autocorrelation peak between 150 Hz and 2 kHz
        let pitch = 0, f0 = 0;
        const ps = peakI + Math.floor(0.005 * sr), pl = Math.min(2048, Math.floor(dur * sr) - Math.floor(0.005 * sr));
        if (pl >= 512 && FL < 0.6 && ps + pl + sr / 150 < x.length) {
          let e0 = 0; for (let i = 0; i < pl; i++) e0 += x[ps + i] * x[ps + i];
          const lo = Math.floor(sr / 2000), hi = Math.floor(sr / 150);
          // only peaks after the ACF first dips count, so a slow low thud doesn't look pitched
          const acf = L => { let s = 0, e1 = 0; for (let i = 0; i < pl; i++) { s += x[ps + i] * x[ps + i + L]; e1 += x[ps + i + L] * x[ps + i + L]; } return s / Math.sqrt(e0 * e1 + 1e-12); };
          let dipped = false, pr = 1, rising = false, prevL = 1, bestL = 0;
          for (let L = 1; L <= hi; L += (L > 60 ? 2 : 1)) {
            const r = acf(L);
            if (!dipped) { if (r < 0.2) dipped = true; pr = r; prevL = L; continue; }
            if (L >= lo && rising && r < pr && pr > pitch) { pitch = pr; bestL = prevL; }
            rising = r > pr; pr = r; prevL = L;
          }
          // pitch to tune by: the strongest partial between 100 Hz and 2 kHz (zero-padded FFT, parabolic peak)
          if (bestL) {
            const NF = 8192, fr = new Float32Array(NF), fi = new Float32Array(NF), n = Math.min(pl * 2, NF, x.length - ps);
            for (let i = 0; i < n; i++) fr[i] = x[ps + i] * (0.5 - 0.5 * Math.cos(2 * Math.PI * i / n));
            fft(fr, fi);
            const k0 = Math.ceil(100 * NF / sr), k1 = Math.floor(2000 * NF / sr); let bk = k0, bm = 0;
            const mag = k => Math.hypot(fr[k], fi[k]);
            for (let k = k0; k <= k1; k++) { const m = mag(k); if (m > bm) { bm = m; bk = k; } }
            const a = Math.log(mag(bk - 1) + 1e-12), b0 = Math.log(bm + 1e-12), c = Math.log(mag(bk + 1) + 1e-12), den = a - 2 * b0 + c;
            f0 = (bk + (den ? 0.5 * (a - c) / den : 0)) * sr / NF;
          }
        }
        ev.push({ soft, on, dur, att, snr, pk, iso: Math.max(0, Math.min(1, (pk - preL) / 18)), C, FL, BB, pitch, f0, delay: Math.min(0.03, (half - on) / sr) });
        if (n % 300 === 0) postMessage({ type: 'progress', p: 0.75 + 0.2 * n / onsets.length });
      }
      // fuzzy classification on length, amplitude envelope and spectrum
      const types = [...ROLES.slice(0, 6), 'Tone', 'Texture'];
      for (const v of ev) {
        const [lo, mid, hm, hi] = v.BB, sharp = 1 - sm(v.att, 0.012, 0.05), noisy = sm(v.FL, 0.15, 0.45);
        const sc = {
          Kick: sm(lo, 0.35, 0.7) * sharp * (v.soft ? 0.2 : 1) * (1 - sm(v.dur, 0.9, 1.6)) * (1 - 0.4 * sm(v.pitch, 0.6, 0.9)),
          Snare: sm(mid + hm + hi, 0.4, 0.7) * sm(v.FL, 0.08, 0.3) * sharp * sm(v.dur, 0.05, 0.1) * (1 - sm(v.dur, 0.5, 0.9)) * (1 - sm(lo, 0.35, 0.6)) * sm(lo + mid, 0.04, 0.12),
          Hat: sm(hi + 0.5 * hm, 0.4, 0.7) * (1 - sm(v.dur, 0.15, 0.35)) * noisy * (1 - sm(lo + mid, 0.1, 0.25)),
          Rim: (1 - sm(v.dur, 0.06, 0.11)) * sharp * (1 - sm(lo, 0.3, 0.6)),
          'Tom/Bell': sm(v.pitch, 0.35, 0.6) * sharp * sm(v.dur, 0.09, 0.16) * (1 - sm(v.dur, 1.2, 2)) * (1 - sm(lo, 0.5, 0.75)),
          Shaker: noisy * sm(v.dur, 0.04, 0.08) * (1 - sm(v.dur, 0.45, 0.8)) * sm(v.att, 0.004, 0.02) * sm(hm + hi, 0.3, 0.55),
          Tone: sm(v.pitch, 0.65, 0.85) * sm(v.dur, 0.35, 0.6),
          Texture: sm(v.dur, 0.7, 1.5) * (1 - sm(v.pitch, 0.6, 0.85)),
        };
        let best = 'Texture', bs = -1, second = 0;
        for (const t of types) { if (sc[t] > bs) { second = bs; bs = sc[t]; best = t; } else if (sc[t] > second) second = sc[t]; }
        v.sc = sc; v.type = best; v.conf = bs - Math.max(0, second);
        v.q = Math.max(0, Math.min(1, (v.snr - 12) / 24)) * 0.6 + v.iso * 0.4;
        if (lo > 0.85 && v.att > 0.03) v.q *= 0.3; // rumble-only events (wind, handling)
        v.why = `${best}: ${Math.round(v.dur * 1000)} ms, low ${Math.round(lo * 100)}%, high ${Math.round(hi * 100)}%, noisiness ${v.FL.toFixed(2)}, pitch ${v.pitch.toFixed(2)}`;
      }
      const counts = {}; for (const t of types) counts[t] = 0; for (const v of ev) counts[v.type]++;
      // pools: best matches per role, with a diversity penalty (MMR)
      const feat = v => [Math.log(v.C + 50) / 9, Math.log(v.dur + 0.01) / 4, v.FL];
      const dist = (a, b) => { const fa = feat(a), fb = feat(b); return Math.hypot(fa[0] - fb[0], fa[1] - fb[1], fa[2] - fb[2]); };
      const pools = {}, transfer = [];
      for (const r of ROLES) {
        let cands = ev.filter(v => v.type === r && v.q >= 0.35 && v.snr >= 12), closest = false;
        if (!cands.length) { cands = ev.filter(v => v.type !== 'Tone' && v.q >= 0.2).sort((a, b) => b.sc[r] - a.sc[r]).slice(0, 24); closest = true; }
        const val = v => v.sc[r] * 0.6 + v.q * 0.4, picked = [];
        cands.sort((a, b) => val(b) - val(a)); cands = cands.slice(0, 200);
        while (picked.length < (closest ? 4 : 8) && cands.length) {
          let bi = 0, bv = -1e9;
          cands.forEach((c, i) => { const md = picked.length ? Math.min(...picked.map(p => dist(p, c))) : 1; const s = 0.7 * val(c) + 0.3 * Math.min(1, md * 2); if (s > bv) { bv = s; bi = i; } });
          picked.push(cands.splice(bi, 1)[0]);
        }
        pools[r] = picked.map(v => {
          const st = Math.max(0, v.on - Math.floor(0.002 * sr)), len = Math.min(Math.floor((Math.min(v.dur + 0.03, MAXLEN[r])) * sr), x.length - st);
          const s = x.slice(st, st + Math.min(Math.floor((r === 'Texture' ? 10 : 3.5) * sr), x.length - st)); // source kept for long releases
          transfer.push(s.buffer);
          return { x: s, nat: len / sr, at: v.on / sr, dur: len / sr, delay: v.delay, why: v.why, closest, f0: v.pitch >= 0.35 ? v.f0 : 0 };
        });
      }
      postMessage({ type: 'done', pools, counts, total: ev.length, evs: ev.map(v => [+(v.on / sr).toFixed(3), v.type]) }, transfer);
    } catch (err) { postMessage({ type: 'error', msg: String(err && err.message || err) }); }
  };
}

// ---------------- boot ----------------
restore();
$('span').value = span; $('span').dispatchEvent(new Event('input'));
fillPresetSelect(); buildMacros();
$('seed').value = E.seed;
loadPreset(presetIdx);
new ResizeObserver(drawHistory).observe($('hist'));
window.__app = { E, PRESETS, start, stop, loadPreset, analyseFile, get kit() { return kit; }, get ctx() { return ctx; } };
}
