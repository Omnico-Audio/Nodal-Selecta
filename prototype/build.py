"""Assemble prototype/index.html from index.src.html, presets.js, engine.js and app.js."""
import pathlib
d = pathlib.Path(__file__).resolve().parent
s = (d / 'index.src.html').read_text()
for tag, f in (('/*PRESETS*/', 'presets.js'), ('/*ENGINE*/', 'engine.js'), ('/*APP*/', 'app.js')):
    s = s.replace(tag, (d / f).read_text())
(d / 'index.html').write_text(s)
print('index.html', len(s), 'bytes')
