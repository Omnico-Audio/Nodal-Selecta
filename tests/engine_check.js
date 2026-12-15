// Renders 64 bars of every preset and checks the rulebook guarantees.
// Run: node tests/engine_check.js   (exits 1 on any failure)
const fs = require('fs'), path = require('path');
const dir = path.join(__dirname, '..', 'prototype');
eval(fs.readFileSync(path.join(dir, 'presets.js'), 'utf8') + fs.readFileSync(path.join(dir, 'engine.js'), 'utf8') +
  ';globalThis.Engine = Engine; globalThis.PRESETS = PRESETS;');

const N = 64, rows = [], fails = [];
for (const p of PRESETS) {
  const E = new Engine(); E.load(p);
  let on = 0, syn = 0, maxSync = 0, kick1 = 0, tex = 0, texBars = [];
  for (let b = 0; b < N; b++) {
    const r = E.render(b);
    on += r.onsets; syn += r.sync; maxSync = Math.max(maxSync, r.sync);
    if (r.events.some(e => E.lanes[e.l].role === 'Kick' && e.t === 0)) kick1++;
    const t = r.events.filter(e => E.lanes[e.l].role === 'Texture').length;
    tex += t; if (t) texBars.push(b);
  }
  // Determinism: a fresh engine renders a late bar identically
  const F = new Engine(); F.load(p);
  const det = JSON.stringify(E.render(40).events) === JSON.stringify(F.render(40).events);
  if (!det) fails.push(`${p.name}: bar 40 differs between engines`);
  if (maxSync > 0.6) fails.push(`${p.name}: syncopation ${maxSync.toFixed(2)} above the 0.60 reject line`);
  for (let k = 1; k < texBars.length; k++) if (texBars[k] - texBars[k - 1] < 2) { fails.push(`${p.name}: Texture in consecutive bars ${texBars[k - 1]} and ${texBars[k]}`); break; }
  rows.push([p.name.slice(0, 28).padEnd(28), (on / N).toFixed(1).padStart(5), (syn / N).toFixed(2), maxSync.toFixed(2), (kick1 / N).toFixed(2), (tex / N).toFixed(2), det ? 'ok' : 'FAIL'].join('  '));
}
console.log('preset                        hits  sync  max   kick1 tex/bar det');
console.log(rows.join('\n'));
if (fails.length) { console.error('\nFAILED:\n' + fails.join('\n')); process.exit(1); }
console.log(`\nAll ${PRESETS.length} presets pass.`);
