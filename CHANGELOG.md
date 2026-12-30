# Changelog

## 0.10 — snapshots, undo, MIDI drag-out and the shared engine (2026-12-31)

A new plugin, "Nodal Selecta 0.10", which installs beside 0.9. With nothing new switched on, all 52 presets play the same notes and the same audio as 0.9.

- **Start here:** eight presets that groove straight away. The preset menu still opens every preset bare, at Density 0.
- **Undo and Redo** for knobs, presets, step changes, locks, mutes, Shuffle, Remix and Commit.
- **Snapshots and morph:** eight snapshots that arrive on the next bar or phrase, a morph that drops the quietest hits first, and Hold to change.
- **Phrase length (off by default):** mutations wait for an 8, 16 or 32-bar line.
- **Drag MIDI out:** the last 1, 4, 8 or 16 bars as you heard them. Each role has its own MIDI note, channel and velocity. The notes are the same as before until you change them.
- **Duck output** for sidechaining a bass to the kick, even when the kick is muted. Role mutes, Kick only and MIDI learn.
- **Club Pass** on the Kit tab: punch, sub, a synth layer, tuning to a key and levelling by the hit. All off by default.
- **Floor meter**, which reads the groove and never changes it.
- Lock, Mute and Solo are written out, step actions have buttons, and idle text is brighter.
- **Audio Unit for Logic, CLAP, and Intel Macs** in the same download.

**Fixed**

- Reopening a project reset Density, Complexity, Ornament, Texture, Variety and Swing.
- Commits, locks, mutes, solos, Shuffle and Remix were not saved with the project.
- Saving a project while its recording was missing or still loading lost the recording for good.
- Bars you looped back to kept playing with the settings from their first pass.
- Loops that wrapped inside an audio block could skip a bar, and a DAW count-in before bar 1 could crash the plugin.
- A preset brought in mid-song could play differently after reopening.
- Swing arrived late when a preset change was bounced faster than real time.

## 0.9 — 17 rate ratios (2026-12-23)

A new plugin, "Nodal Selecta 0.9", which installs beside 0.8.

- RATE now has 17 ratios of the DAW's tempo: 9/1, 8/1 ... 2/1, 1/1, 1/2 ... 1/9 (1/1 is the default). All stay locked to the DAW's bars.
- SWING moves to the Macros tab, as the fifth control in the second row, to make room for the ratios.
- No hover descriptions on the kit rows' TUNE, BEND, SLOPE, DRIFT and GAIN.
- Windows (x64) download: GitHub now builds, tests and checks a Windows version (VST3 and Standalone) beside the Mac one, and each preview release carries both zips.
- A user manual (`docs/MANUAL.md`), also included in the download: every control, the seed and how to use it, recordings and the sample editor, outputs, what is saved, and troubleshooting.

## 0.8 — separate outputs (2026-12-20)

A new plugin, "Nodal Selecta 0.8", which installs beside 0.7.

- Separate outputs: besides the main mix, the plugin has one output per role (Kick, Snare, Hat, Rim, Tom/Bell, Shaker, Texture), so each can go to its own track in the DAW for its own effects, levels and recording. Each output carries the role after its Fit to role filters and compressor, before the master compressor. The main output keeps the full mix, so mute it (or turn it down) when using the separate outputs. The Standalone has the main output only.

## 0.7 — recent recordings, step menu, hit lights, hover help (2026-12-20)

A new plugin, "Nodal Selecta 0.7", which installs beside 0.6.

- Recordings survive a crash. Every analysis is cached, and [Recent] (next to [+ Load recording]) lists the recordings you've used with their sample set and slice edits, kept outside the project. Choosing one, or dropping the same file again, brings the kit back as it was, without analysing again. Opening a saved project no longer re-analyses either.
- Right-click any step in the grid to mute it (shown as an outline), ghost it (plays quietly) or delete it (hidden and silent), in every bar. A small x, g or - marks changed steps. Clear one step, a lane or all of them from the same menu. Step changes are saved with the project and cleared when the preset changes.
- Hit lights: on the Kit tab, a role's square pulses when it plays, and the number of the slice that played lights up in the role's colour.
- History and Freeze: a faint bracket shows which bars 1x, 4x or 16x would catch. While frozen (or holding), the looped bars are tinted and the one playing is outlined, so the strip loops with the music instead of filling up with repeats.
- Hover descriptions are back (they weren't showing at all), with full explanations for every macro, the kit controls, the grid's lane buttons and the sample editor.
- Kit rows: GAIN (the role's level, -24 to +12 dB) replaces RELEASE. RELEASE is now in the sample editor as the R of the envelope, beside attack, hold, decay and sustain, and still on the grid (drag a lane). The editor's TRIM is gone.
- Sample editor: dragging the waveform now moves the start in the same direction as the mouse.
- New logo, with an aquamarine-to-white fade.
- MIDI out: every hit is also sent as a MIDI note on channel 10, using the General MIDI drum map (kick 36, side stick 37, snare 38, closed hat 42, tom 47, shaker 82, crash 49 for Texture), with the hit's velocity. Record it on another MIDI track or use it to play other instruments.

## 0.6 — Rate, refresh sample set, DAW owns the transport (2026-12-19)

A new plugin, "Nodal Selecta 0.6", which installs beside 0.5.

- In a DAW, Nodal now always follows the DAW: its play/stop and its tempo. [ PLAY ], the tempo control and [Follow] are gone from the plugin, so Space and the DAW's transport can't get out of step with it. The Standalone keeps [ PLAY ] and its own tempo.
- RATE replaces the tempo control in the plugin: 1/0.25, 1/0.5, 1/1, 1/2 ... 1/8 of the DAW's tempo. Nodal scales the DAW's beat position, so it stays phase-locked: at 1/3, a Nodal bar lines up with every third DAW bar from the start of the song. The status line shows the resulting BPM.
- [Refresh sample set], next to [+ Load recording], picks a fresh 8 sounds per role from the same recording without analysing it again. The analyser now ranks up to 32 matches per role; set 1 is still the best 8, and later sets draw from the top matches, favouring better ones. Slice numbers are their rank, so 14 is the 14th-best match. The set is saved with your project.
- Inside a DAW, the plugin never takes keyboard focus, so every key, Space included, goes to the DAW.
- TUNE and BEND reach ±60 semitones (5 octaves), with slight notches at every octave: the drag sticks briefly there, and small marks show where they are.
- SLOPE, next to BEND: how long the bend takes to glide home, from 5 ms to 4 s (70 ms as before).
- Sample editor: double-click a slice number on the Kit tab to open it. One slice at a time, in the space the other roles use, so the window doesn't grow.
  - A zoomable view of about 2 s of the recording around the slice (scroll for 0.25 to 8 s), even in a long file. Drag the waveform to move the slice's start, up to 8 s either way; it clicks into the analyser's detected sounds as you pass them (Shift for free and fine). [‹ hit] and [hit ›] jump to the neighbouring sounds.
  - Envelope handles over the waveform: attack, hold, decay with sustain level, and the role's release at the end (the same control as RELEASE). Matching drag values sit underneath.
  - Filter: off, HP, BP, LP or peak, with frequency, Q and gain, and a response curve.
  - Reverse, gain trim (±12 dB on top of Fit to role), Reset, Make main and Play.
  - Edits belong to each slice, are saved with the project, and edited slices stay put through Refresh sample set. Synth sounds can be edited too, apart from moving the start.

## 0.5 — Follow, lane gestures (2026-12-19)

A new plugin, "Nodal Selecta 0.5", which installs beside 0.4. It includes everything in 0.4.2 below.

- [Follow] next to [ PLAY ]: on (the default), Nodal follows your DAW's tempo and play/stop. Off, it runs free at its own tempo with [ PLAY ], whatever the DAW is doing. While following a playing DAW, the tempo control dims and the status line shows the DAW's BPM.
- On the grid, drag a lane up or down to change that sound's release, and scroll over it to bend it. Shift-drag is finer, and double-click or right-click returns the release to natural. A small readout shows the value as you go.
- When stopped, the status line shows the host, sample rate, block size and how many audio blocks the plugin has received, to help track down hosts that play no sound.

## 0.4.2 — smaller window, tabs and size (2026-12-19)

- Macros and Kit are now tabs under the history strip, so only one shows at a time. The window is shorter on the Macros tab.
- SIZE: 60%, 75%, 90%, 100% or 125%, or drag the window's corner. The first time it opens, it fits within 80% of your screen's height. Size and tab are saved with your project.
- The kit list shows even before your DAW starts sending audio, and the status line says so if the host isn't running the plugin.

## 0.4.1 — loads as an instrument in DAWs (2026-12-19)

- The VST3 now has a MIDI input, like Pullup Selecta. Without one, some DAWs (Ableton Live among them) don't list it as an instrument, even though it scans. It ignores incoming notes for now.

## 0.4 — Mac loading fixes (2026-12-19)

- The Mac download is now signed (ad hoc) and keeps its executable files, so macOS and DAWs can load it. The 0.3 download could not be opened.
- New plugin name and ID, "Nodal Selecta 0.4", so DAWs that remember 0.3 failing to load scan it fresh.
- Built for macOS 12 and later.
- Every Mac build is now loaded and tested in pluginval before it is packaged, and each push to phase-1 updates a preview release with a direct download.

## 0.3 — Phase 1, first plugin build (2026-12-15)

- Nodal Selecta is a JUCE plugin: VST3 and Standalone, built for Apple Silicon by GitHub Actions.
- The engine is ported to C++ and renders the same bars as the browser prototype. A test compares 9,984 bars across all 52 presets with fingerprints taken from the prototype.
- Plays in sync with the host transport, or on its own clock with [ PLAY ] or Space when the host is stopped.
- Drop a recording on the window, or use [+ Load recording]. The Sample Chopper analyser runs in the background and builds up to 8 slices per role. The recording and its analysis are saved with the session.
- Everything from the prototype's kit: Synth kit or From recording, Fit to role with SPAN, per-role Tune, Bend, Drift, Release and Snap, click a slice number to hear it and right-click to make it the main sample.
- Freeze 1x / 4x / 16x, history hold and Commit, lane Lock / Mute / Solo, Shuffle, Remix, Random (respects Lock seed), Fill and hold-to-preview.
- All macros, tempo, swing, seed, preset, Freeze, Fit, SPAN and the kit controls are automatable parameters.
- Each version installs beside the last: this build is "Nodal Selecta 0.3".

## 0.2 — Phase 0 prototype (2026-12-15)

- [Fit to role] (on by default): every role plays through a channel strip built on the Sample Chopper level-matching spec.
  - Filters push each sound toward its role, never below the spec's rumble high-pass: Kick 25 Hz high-pass, 3 kHz low-pass, +3 dB at 80 Hz; Snare 90 Hz high-pass, +2 dB at 220 Hz; Hat 2.2 kHz high-pass; Rim 250 Hz high-pass, +3 dB at 1.6 kHz; Tom/Bell 60 Hz high-pass; Shaker 1.2 kHz high-pass; Texture 80 Hz to 6 kHz.
  - Each slice's gain is set to its spectral-slope target (body RMS, energy-weighted band targets) with a −1 dBFS peak ceiling. SPAN (the spec's Low-High span, 0–60 dB) defaults to 24 dB here, because 45 dB left hats about 38 dB under the kick once filtered.
  - Role compressors sit 8 dB under each role's main-slice peak. Texture is trimmed 8 dB and Tom/Bell 3 dB so they sit behind the drums.
- Kit Release per role on a log scale, 1 ms up to 3.5 s (Texture up to 10 s), starting at the main slice's natural length (double-click returns there). Every hit ends with a 1.5 ms linear fade so no cut clicks. Longer releases play on into the recording (slices keep 3.5 s of source after the hit, Texture 10 s) or stretch the synth sound's decay. The grid's dotted trails follow Release and Tune.
- Every preset starts at its most minimal: Density 0, Complexity 25%, Ornament 0, Variety 0 (main slices only) and Texture 25% are reset on each preset load. Memory starts at 75% repeat. Mutation, Memory, Dynamics and Feel keep your settings across presets. Double-click resets a macro to this start.
- [Freeze] loops the last 1, 4 or 16 bars heard until pressed again (or F). The length can be switched while frozen; it re-cuts the same captured passage. Freeze holds through preset changes: the frozen bars keep their own sounds and tempo, the chosen preset shows dimmed in the grid, and it starts from its first bar at the bar after Freeze is turned off. Mutation readouts pause while frozen, and 1x can be committed as the new anchor.
- Named Nodal Selecta.
- Hits are triangles: upright for the main slice, tilted by rank for alternatives (±14° steps). Kit slice numbers show the same tilt.
- Macros are encoders in two full-width rows: drag from anywhere, shift for fine, double-click to reset.
- Per-role controls in the kit: Tune, Bend (glide home over 70 ms), Drift (per hit, seeded; Tom/Bell held to ±0.35 st) and Snap to the nearest semitone.
- The analyser measures each slice's pitch from its strongest partial.
- Right-click (or long-press) a slice number to make it the main sample.
- Matrix Pastel look: monospaced, bracketed controls, pastel rows, aquamarine accent.

## 0.1 — first prototype (2026-12-14)

- 52 presets from five research tracks, translated into one generator grammar.
- Deterministic engine with anchored mutation, Memory and rulebook guards.
- Recording analyser, synth kit, history hold and Commit.
