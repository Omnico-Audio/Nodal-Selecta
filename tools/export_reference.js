// Exports per-bar fingerprints of the prototype engine for the C++ equivalence test.
// Run: node tools/export_reference.js   (writes tests/reference/fingerprints.json)
// Debug one bar: node tools/export_reference.js <presetIndex> <config> <bar>
const fs = require('fs'), path = require('path');
const dir = path.join(__dirname, '..', 'prototype');
eval(fs.readFileSync(path.join(dir, 'presets.js'), 'utf8') + fs.readFileSync(path.join(dir, 'engine.js'), 'utf8') +
  ';globalThis.Engine = Engine; globalThis.PRESETS = PRESETS; globalThis.DEFAULT_MACROS = DEFAULT_MACROS;');

const BARS = 48;
// Keep in step with configure() in tests/EngineEquivalence.cpp
const CONFIGS = [
  { seed: 1234, macros: {} },
  { seed: 1234, macros: { density: 0.5, complexity: 0.5, mutation: 0.5, memory: -0.5, ornament: 0.5, texture: 0.5, variety: 0.35 } },
  { seed: 99, salt: 1, fillBar: 5, macros: { density: 1, complexity: 0.9, mutation: 1, memory: -1, ornament: 0.8, texture: 0.8, variety: 0.5, dynamics: 0.8, feel: 0.8 } },
  { seed: 7, macros: { density: 0.7, memory: 0.6, memLen: 3, mutation: 0.9 }, forced: [{ bar: 8, salt: 123 }], lock: { lane: 1, bar: 4 } },
];
const q = x => Math.round(x * 1e6);
function barString(r) {
  return r.events.map(e => [e.l, e.t, q(e.off), q(e.v), e.sel, e.pitch, e.rat ? e.rat.n : 0, q(e.startMs)].join(',')).join(';') + '|' + q(r.sync) + '|' + r.onsets;
}
function fnv(s) { let h = 0x811c9dc5; for (let i = 0; i < s.length; i++) { h ^= s.charCodeAt(i); h = Math.imul(h, 0x01000193) >>> 0; } return h.toString(16).padStart(8, '0'); }
function run(pi, ci) {
  const C = CONFIGS[ci], E = new Engine();
  E.load(PRESETS[pi]);
  E.macros = { ...DEFAULT_MACROS, ...C.macros }; E.seed = C.seed; E.salt = C.salt || 0; E.fillBar = C.fillBar ?? -1;
  E.forced = (C.forced || []).slice();
  if (C.lock && C.lock.lane < E.lanes.length) { const st = E.state(C.lock.bar - 1).lanes[C.lock.lane]; E.locks[C.lock.lane] = { bar: C.lock.bar, st: { ...st } }; E.S.length = C.lock.bar; }
  return E;
}
if (process.argv.length > 4) {
  const [pi, ci, b] = process.argv.slice(2).map(Number), E = run(pi, ci);
  for (let k = 0; k <= b; k++) E.render(k);
  console.log(barString(E.render(b)));
  process.exit(0);
}
const out = { bars: BARS, configs: CONFIGS.length, presets: [] };
PRESETS.forEach((p, pi) => {
  const cfg = [];
  for (let ci = 0; ci < CONFIGS.length; ci++) { const E = run(pi, ci); const h = []; for (let b = 0; b < BARS; b++) h.push(fnv(barString(E.render(b)))); cfg.push(h); }
  out.presets.push({ name: p.name, fingerprints: cfg });
});
fs.writeFileSync(path.join(__dirname, '..', 'tests', 'reference', 'fingerprints.json'), JSON.stringify(out));
console.log('wrote', PRESETS.length, 'presets x', CONFIGS.length, 'configs x', BARS, 'bars');
