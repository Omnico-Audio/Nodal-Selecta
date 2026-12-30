# Nodal Selecta — User Manual

*For version 0.10. Nodal Selecta is a drum sequencer plugin (VST3, Audio Unit, CLAP and a Standalone app) for Mac and Windows by Omnico Audio.*

Nodal Selecta plays minimal, evolving percussion. You don't place notes: you choose a preset, shape it with a handful of macros, and Nodal keeps generating variations around it, bar after bar. It plays its own synth drum kit, or a kit sliced automatically from any long recording you drop in. Percussion only: no bass, no melody.

---

## Contents

1. [Installing](#1-installing)
2. [The window at a glance](#2-the-window-at-a-glance)
3. [Playing: transport and Rate](#3-playing-transport-and-rate)
4. [Presets](#4-presets)
5. [The seed](#5-the-seed)
6. [Shuffle, Remix, Random, Fill and Hold](#6-shuffle-remix-random-fill-and-hold)
7. [The grid](#7-the-grid)
8. [History, Freeze, Hold and Commit](#8-history-freeze-hold-and-commit)
9. [Macros](#9-macros)
10. [The kit](#10-the-kit)
11. [Recordings](#11-recordings)
12. [The sample editor](#12-the-sample-editor)
13. [Fit to role](#13-fit-to-role)
14. [Outputs: main, separate, duck and MIDI](#14-outputs-main-separate-duck-and-midi)
15. [Start here, Perform, Undo and Club Pass](#15-start-here-perform-undo-and-club-pass)
16. [Window size and tabs](#16-window-size-and-tabs)
17. [What is saved, and where](#17-what-is-saved-and-where)
18. [Keyboard and mouse reference](#18-keyboard-and-mouse-reference)
19. [Troubleshooting](#19-troubleshooting)

---

## 1. Installing

Nodal Selecta runs on Apple Silicon and Intel Macs with macOS 12 or later, and on 64-bit Windows. It comes as a VST3, a CLAP, an Audio Unit (Mac, for Logic) and a Standalone.

**Mac**

1. Download the macOS zip for the version you want from the project's Releases page and unzip it.
2. Copy `Nodal Selecta 0.10.vst3` to `~/Library/Audio/Plug-Ins/VST3/`. For Logic, copy `Nodal Selecta 0.10.component` to `~/Library/Audio/Plug-Ins/Components/`. For a DAW that loads CLAP, the `.clap` goes in `~/Library/Audio/Plug-Ins/CLAP/`. The Standalone `.app` can go anywhere.
3. The download isn't signed by Apple yet, so macOS blocks it the first time. Run this once in Terminal:
   ```
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"Nodal Selecta 0.10.vst3"
   ```
   Do the same for each of the others you installed, using wherever you put it.
4. Rescan plugins in your DAW. Nodal appears as an instrument from Omnico Audio.

**Windows**

1. Download the Windows zip and unzip it.
2. Copy the `Nodal Selecta 0.10.vst3` folder to `C:\Program Files\Common Files\VST3\`. The Standalone `.exe` can go anywhere.
3. Rescan plugins in your DAW. The download isn't signed yet, so Windows may warn the first time you open the Standalone: choose More info, then Run anyway.

Each version has its own name and ID (Nodal Selecta 0.9, 0.10, ...), so versions install side by side and old projects keep the version they were made with.

You only need one format per DAW.

---

## 2. The window at a glance

From top to bottom:

- **Top bar.** Logo, version, **RATE** (in a DAW) or **[ PLAY ]** and tempo (Standalone), **SEED**, **[Lock seed]**, **[Freeze]** with **1x / 4x / 16x**.
- **Preset row.** ‹ preset › and its family, and how often it mutates; **[Shuffle] [Remix] [Random] [Fill] [Hold: temp]**.
- **Status line.** The bar number, bars until the next mutation, how syncopated the bar is, the number of hits, Frozen, the next preset, and what just changed. When stopped, it also shows the host, sample rate and block size.
- **Grid.** One row per lane, 16 steps per bar, with the playhead.
- **History.** The last 32 bars, with **[Release]** and **[Commit]**.
- **Tabs: START HERE | MACROS | PERFORM | KIT**, **[Undo]** and **[Redo]**, and **SIZE**.

Hover over most controls for a description.

---

## 3. Playing: transport and Rate

**In a DAW, the DAW is the transport.** Start and stop your DAW and Nodal starts and stops with it, always in time with the DAW's bars. The plugin has no Play button of its own, and it never takes the keyboard, so Space always goes to your DAW.

**RATE** sets Nodal's speed as a ratio of the DAW's tempo:

| Faster | Normal | Slower |
| --- | --- | --- |
| 9/1, 8/1, 7/1, 6/1, 5/1, 4/1, 3/1, 2/1 | 1/1 (default) | 1/2, 1/3, 1/4, 1/5, 1/6, 1/7, 1/8, 1/9 |

Nodal scales the DAW's position rather than running its own clock, so it stays locked: at 1/3, one Nodal bar lasts three DAW bars, counted from the start of the song. Stopping, jumping and restarting always land in the same place. The status line shows the resulting BPM.

**In the Standalone,** **[ PLAY ]** (or Space) starts and stops Nodal's own clock, and the tempo is set next to it.

---

## 4. Presets

There are 52 presets in eight banks:

| Bank | Presets | Character |
| --- | --- | --- |
| A · Anchored Minimal | 7 | Steady four-on-the-floor minimal with small, careful variations |
| B · Micro & Romanian | 7 | Microhouse and rominimal: skippy, rolling, detailed |
| C · Clicks & Cuts | 6 | Glitch and clicks: short sounds, chopped patterns |
| D · Polymeter & Phase | 8 | Lanes of different lengths drifting against each other |
| E · Timelines & Interlock | 7 | Bell timelines, claves and interlocking parts from world traditions |
| F · Broken & Swung | 5 | Broken beat and swing |
| G · Generative Engines | 8 | Pattern machines: cellular automata, shift registers, probability fields |
| H · Sparse & Chaos | 4 | Very sparse, or deliberately unstable |

Use ‹ and › or the menu to change preset. A new preset starts at the next bar line. While Freeze is on, the new preset waits and starts when Freeze is turned off.

**Every preset starts minimal.** Loading a preset resets the macros to its starting point: Density 0, Complexity 25%, Mutation 50%, Memory leaning towards locked, Variety 0, Ornament 0 and so on. You hear the bare skeleton first, then build it up yourself.

The line next to the preset name shows its bank, family, how many bars pass between mutations, and how strong its mutations are.

---

## 5. The seed

### What the seed does

The **SEED** is the starting number for every "random" choice Nodal makes: which optional hits play, how each mutation changes the pattern, which alternative slice plays, the small timing and pitch drift, and so on.

Nothing in Nodal is truly random. Every choice is worked out from the seed together with the bar, the lane and the step. So:

- **The same seed and settings always play the same way.** With the same preset and macros, a seed plays the same pattern and evolves in exactly the same way, bar for bar: after reopening the project, or on another computer.
- **A different seed gives a different take on the same preset.** The style stays (same kick placement, same feel, same kinds of mutation), but the details change: which hats drop in, which ghost notes appear, how bar 17 differs from bar 1.

The seed is saved with your project, and it's a parameter your DAW can automate.

### The buttons around it

| Button | What it does |
| --- | --- |
| **[Random]** | Picks a new seed: a new take on the preset. With Lock seed on, it re-rolls only the chance-based hits instead. |
| **[Lock seed]** | Keeps the seed, so Random leaves the underlying patterns alone. |
| **[Shuffle]** | Keeps the seed and re-rolls the chance-based hits. |
| **[Remix]** | Forces one strong mutation of every free lane at the next bar. |

### How to use the seed

1. **Hunt for a take you like.** Choose a preset, set the macros, then press **[Random]** until the groove clicks.
2. **Keep it.** Write down the seed number. With the same preset and macros, it plays the same pattern and evolves the same way every time, so you can return to it in another project.
3. **Vary it without losing it.** Turn on **[Lock seed]**, then use **[Random]** or **[Shuffle]**. Only the chance-based hits change; the core pattern stays.
4. **Change seeds as part of the arrangement.** Automate the seed in your DAW, for example one seed for the verse and another for the chorus. The groove changes on cue and plays back identically every time. Draw the automation as steps, not ramps: every number in between is a different take.
5. **Combine it with Freeze and Commit.** The seed keeps a whole evolving performance. When one particular bar matters most, use Freeze or Commit (section 8).

To change the number by hand, drag up or down on it. For an exact value, use the seed parameter or its automation lane in your DAW.

---

## 6. Shuffle, Remix, Random, Fill and Hold

| Button | What it does |
| --- | --- |
| **[Shuffle]** | New dice for the chance-based hits, same patterns |
| **[Remix]** | A strong mutation of every free (unlocked) lane at the next bar |
| **[Random]** | A new seed (see section 5) |
| **[Fill]** | Plays a fill on the next bar |
| **[Hold: temp]** | Hold the button down to hear a fresh, highly varied take; let go to return to where you were |

---

## 7. The grid

Each row is a **lane**: one role (Kick, Snare, Hat, Rim, Tom/Bell, Shaker or Texture) playing its own pattern. A preset can have more than one lane for the same role. Columns are the 16 steps of the bar; some lanes use other resolutions or lengths (for example 1/16T, or 12 steps against 16), shown next to the role name.

**Reading it:**

- **Triangle size** is velocity.
- **Upright triangle:** the role's main slice. **Tilted triangle:** an alternative slice (the tilt shows which one).
- **Faint small triangles:** the chance that a step plays.
- **Dotted trail:** how long the sound rings.
- The thin line is the playhead.

**Lane buttons** (left side of each row):

| Button | What it does |
| --- | --- |
| ‹ › | Make the previous or next slice the role's main sample |
| **L** | Lock: the lane stops mutating and keeps its current pattern |
| **M** | Mute the lane |
| **S** | Solo the lane |

**Mouse on the steps:**

- **Drag up or down** on a lane to change that role's release (Shift for fine steps). A readout shows the value.
- **Scroll** over a lane to bend it, one semitone per notch.
- **Double-click** a lane to return its release to natural.
- **Right-click a step** for the step menu:
  - **Mute this step:** silent in every bar, drawn as an outline so you can see what would play.
  - **Ghost this step:** plays quietly.
  - **Delete this step:** hidden and silent.
  - **Clear this step**, **Clear every step in this lane**, **Clear every step change**.
  - **Natural release** for that role.

Changed steps are marked with a small **x** (muted), **g** (ghost) or **-** (deleted). Step changes apply in every bar, are saved with the project, and are cleared when you change preset.

---

## 8. History, Freeze, Hold and Commit

### History

The strip shows the last 32 bars, each as a miniature of its hits. The bar playing now is outlined.

### Freeze

**[Freeze]** loops the last **1, 4 or 16 bars** you heard (choose with **1x / 4x / 16x**) until you press it again, much like Lock seed holds until pressed again.

- Before you press Freeze, a faint bracket in the history shows which bars it would catch.
- While frozen, the looped bars are tinted and the bar playing now is outlined, so the strip loops with the music instead of filling up with repeats.
- Changing preset while frozen queues the new preset; it starts when Freeze is turned off.
- Mutation shows as "paused" in the status line.

### Hold and Commit

- **Click a bar** in the history to hold it on loop from the next bar. **Shift-click** another bar to hold the run between them.
- **[Release]** lets go: the live pattern returns at the next bar.
- **[Commit]** (with one bar held) makes that bar the new anchor. Nodal carries on evolving from it rather than from the preset's original pattern.

---

## 9. Macros

The **MACROS** tab.

| Macro | What it does |
| --- | --- |
| **DENSITY** | How many hits play. At 0% you hear the preset's bare skeleton: its anchor hits and little else. Turning it up lets the optional hits play more often, and above about 60% adds extra hits in the gaps. |
| **COMPLEXITY** | Where the hits fall. Low keeps them on the strong beats (1, 2, 3, 4): plain and steady. High moves the chances towards off-beats and in-between 16ths, for more syncopation and push. A bar that gets too syncopated is re-rolled, so it never falls apart. |
| **MUTATION** | How much the pattern changes over time. Every few bars (set by the preset) some hits move, appear or drop out. 50% is the preset's own amount, 100% is double, 0% never changes. Mutations stay close to the anchor pattern, and locked lanes never change. |
| **MEMORY** | How much it repeats itself. Left (fresh): new variations keep coming. Centre (LOCKED): the current pattern loops exactly and mutation stops. Right (shuffle): bars you've already heard come back in a new order. **LOOP** (1, 2, 3, 4, 5, 7 or 8 bars) sets how many bars it remembers. |
| **VARIETY** | How often an alternative slice plays instead of the main one (the tilted triangles). At 0% every hit uses the main sample. |
| **DYNAMICS** | How much loudness varies between hits: accents on strong beats and quieter in-between hits. |
| **FEEL** | Human timing. Hits lean slightly ahead of or behind the grid (kicks and anchor hits stay put), and swing gets a little stronger. Capped so it stays tight at fast tempos. |
| **ORNAMENT** | Decoration: ghost notes, flams and ratchets (quick repeats of a hit). |
| **TEXTURE** | How often the Texture sound plays: at most once every two bars. It dips the rest of the kit slightly while it sounds. |
| **SWING** | Delays every second 16th. 50% is straight; around 58% is a classic shuffle. Capped at fast tempos. |

**Using the macro controls:** drag left/right or up/down (they don't jump to where you click), hold Shift for fine steps, scroll to nudge, and double-click to return to the preset's starting value. All macros are automatable.

---

## 10. The kit

The **KIT** tab.

### Kit source

- **[Synth kit]:** built-in synthesized drums, 6 variations per role, so Variety is audible before you load anything.
- **[From recording]:** the kit sliced from your recording (section 11).
- **[+ Load recording]**, **[Recent]** and **[Refresh sample set]** are covered in section 11.
- **[Fit to role]** and **SPAN** are covered in section 13.

### Roles

Seven roles: **Kick, Snare, Hat, Rim, Tom/Bell, Shaker, Texture.** Each row shows the role's colour square, its slices and its controls.

- **Slice numbers.** The highlighted number is the main sample. Small triangles show each slice's tilt, matching the grid.
  - **Click** to hear a slice.
  - **Right-click** to make it the main sample.
  - **Double-click** to open it in the sample editor (section 12).
- **Hit lights.** The role's square pulses each time the role plays, and the number of the slice that played lights up in the role's colour.

### Role controls

| Control | What it does |
| --- | --- |
| **TUNE** | Pitch of every slice in the role, up to ±60 semitones. The drag sticks briefly at each octave, marked with small notches. |
| **BEND** | Each hit starts this many semitones away and glides back to its pitch: positive for drops, negative for rises. Up to ±60, with octave notches. |
| **SLOPE** | How long the bend takes to glide back, from 5 ms to 4 s (70 ms by default). |
| **DRIFT** | A small random pitch change on every hit, so repeats don't sound identical. Bells are held to a narrow range so they never form a melody. Set by the seed, like everything else. |
| **GAIN** | The role's level, from −24 to +12 dB, on top of Fit to role. |
| **[Snap]** | Snap pitched slices to the nearest semitone, using the pitch the analyser measured. |

The role's **release** is in the sample editor (the R of the envelope) and on the grid (drag a lane).

---

## 11. Recordings

### Loading

Drop a long recording on the window, or use **[+ Load recording]**. WAV, AIFF, FLAC, MP3 and OGG work, up to about 30 minutes; field recordings, sessions and found sound all work.

The analyser (shared with Pullup Selecta) runs in the background. It finds the individual sounds, classifies them (low hits, snare-like hits, high hits, clicks, tonal hits, shakers, textures) and ranks up to 32 candidates for each role. The kit uses the best 8 per role. Tonal sounds are left out, because Nodal plays percussion only. The status line shows how many sounds it found and how they were classified.

Some recordings have few sounds for a role, for example only two kicks in a field recording full of rustle. Then that role reuses the closest sounds it has, and its alternatives may sound alike.

### Recent

**[Recent]** lists the recordings you've used, with when, the sample set and how many slices you edited. Choosing one brings the kit back exactly as it was, without analysing again. Dropping the same file again does the same.

The list and every analysis are kept on your Mac, outside the project (in `~/Library/Application Support/Omnico Audio/Nodal Selecta`). So if the DAW quits before you save, your recording, sample set and edits are still there in Recent. Recordings that have been moved or deleted show as unavailable. **Clear this list** empties it.

### Refresh sample set

**[Refresh sample set]** picks a fresh 8 sounds per role from the same recording, without analysing it again. Set 1 is the analyser's best 8; each refresh draws a new 8 from the top 32, leaning towards better matches. Slice numbers are their rank, so **14** is the 14th-best match for that role.

- Slices you've edited stay in the set.
- Roles with 8 or fewer matches keep the same sounds; the status line names them.
- The current set is saved with the project and in Recent.

### Keep the recording where it is

The project remembers where the recording is, not its audio. If you move or rename the file, Nodal can't reload it and says so on the Kit tab. Put it back and reopen the project. Your sample set and edits stay in the project until then, even if you save it.

---

## 12. The sample editor

**Double-click any slice number** on the Kit tab to open it. One slice is open at a time, and it uses the space of the other role rows, so the window doesn't grow. Double-click another number to switch; **[Close]** brings the rows back.

### Header

The role and slice, where it starts in the recording (and how far you've moved it), and:

| Button | What it does |
| --- | --- |
| **‹ hit / hit ›** | Move the start to the previous or next sound the analyser found |
| **[Reverse]** | Play the slice backwards (its natural length) |
| **[Reset]** | Back to the slice as the analyser made it |
| **[Make main]** | Make this slice the role's main sample |
| **[Play]** | Hear it |
| **[Close]** | Close the editor |

### Waveform

- Shows about 2 seconds of the recording around the slice, even in a long file. **Scroll** to zoom between 0.25 and 8 seconds.
- The coloured region is what you hear; the dotted line is the slice's natural length; small ticks along the bottom are the sounds the analyser found.
- **Drag the waveform** to move the slice's start through the recording, up to 8 seconds either way. The start follows the mouse and clicks into place at each detected sound. Hold **Shift** to move freely and finely.

### Envelope (AHDSR)

Handles on the waveform, and matching controls underneath:

| Control | What it does |
| --- | --- |
| **ATTACK** | Fade the slice in over this time (0 keeps its own attack) |
| **HOLD** | Stay at full level this long after the attack |
| **DECAY** | Then fall to the sustain level over this time (off = no decay stage) |
| **SUSTAIN** | The level after the decay |
| **RELEASE** | How long each hit of the role sounds, ending with a short fade so it never clicks. Shared by all of the role's slices; also set by dragging a lane in the grid. Double-click for the natural length. Up to 3.5 s (Texture 10 s). |

Attack, hold, decay and sustain belong to each slice. Release belongs to the role.

### Filter

Choose **Off, HP, BP, LP** or **Peak**, then set **FREQ**, **Q** and **GAIN**. The curve shows the response. For HP, BP and LP, GAIN is the level after the filter; for Peak, it's the boost or cut.

### What happens to edits

Every change rebuilds the slice and swaps it into the kit straight away. Edits are saved with the project and in Recent. Synth sounds can be edited too, except for moving the start. Loading a different recording clears the recording's edits.

---

## 13. Fit to role

**[Fit to role]** (on by default) makes each role sound like its job, whatever the recording:

- **Filters** per role: for example, kicks lose the hiss above 3 kHz and gain a little weight at 80 Hz; hats lose everything below 2.2 kHz.
- **Levels** from the spectral balance of each slice, so low, heavy roles sit lower and small, bright roles don't vanish, all under a −1 dBFS ceiling.
- **Compression** per role, tuned to its level.

**SPAN** sets how far apart the roles' levels sit. Lower is flatter (hats and shakers closer in level to the kick); higher is more spread. 24 dB is the default.

GAIN on each role is applied on top.

---

## 14. Outputs: main, separate, duck and MIDI

### Main output

The full mix of every role, through a gentle master compressor.

### Separate outputs

The plugin also has **one output per role**: Kick, Snare, Hat, Rim, Tom/Bell, Shaker and Texture. Each carries the role after its Fit to role filters and compressor, before the master compressor.

In Ableton: create an audio track per role, set **Audio From** to the Nodal track, choose the role in the second menu, and set Monitor to In (or arm it to record). The main output still carries the full mix, so mute or turn down Nodal's own track when you use the separate outputs.

The Standalone has the main output only.

### Duck output

The last output, **Duck**, starts off. Turn it on in your DAW and send it to the sidechain input of a compressor on your bass. It pulses with every kick, even when the kick is muted. **DUCK OUTPUT** on the Perform tab chooses between a short key signal, for a sidechain, and an envelope, for DAWs that can modulate from audio.

### MIDI out

Every hit is also sent as a MIDI note with the hit's velocity. Unless you change it, everything is on **channel 10** with these notes:

| Role | Note |
| --- | --- |
| Kick | 36 (C1) |
| Rim | 37 (side stick) |
| Snare | 38 |
| Hat | 42 (closed hat) |
| Tom/Bell | 47 |
| Shaker | 82 |
| Texture | 49 (crash) |

Record it on another MIDI track (in Ableton, set the MIDI track's **MIDI From** to the Nodal track and arm it), or use it to play other instruments.

On the Perform tab, each role has its own note, channel and velocity, and switches for its MIDI and its sound. **Set for...** fills in the notes for a drum machine; nothing changes until you pick one. **[Internal sounds]** off makes Nodal a sequencer only.

**DRAG MIDI** drops the last 1, 4, 8 or 16 bars onto a MIDI track exactly as you heard them, swing and feel included. It writes at the DAW's tempo whatever Rate is set to.

---

## 15. Start here, Perform, Undo and Club Pass

Everything in this section starts off or empty. Until you use it, Nodal plays as it always has.

### Start here

Eight presets that groove straight away, because they open with Density already up. The preset menu still opens every preset bare, at Density 0.

### Undo

**[Undo]** and **[Redo]** cover knobs, presets, seed, step changes, locks, mutes, solos, Shuffle, Remix and Commit. Hover to see what will be undone.

### Snapshots

Turn on **[Store]** and click a number to save the preset, seed, macros, swing, role mutes and role levels. Click the number later to bring it all back. **CHANGES HAPPEN** decides whether snapshots and presets arrive on the next bar or the next phrase. Step changes, locks and commits are not part of a snapshot.

### Morph and Hold

**MORPH TO** picks a snapshot, and the slider moves towards it from what the knobs say now. The quietest hits leave first, and the kick changes hands only on a bar line. **[Hold to change]** goes all the way for as long as you hold it and returns on the next bar. **[Keep the change]** while holding makes it stay.

### Phrase length

Off by default, so each preset mutates in its own time. At 8, 16 or 32 bars, mutations wait for the phrase line, and lanes of uneven length start together there. **UNEVEN LOOPS** decides what such a lane does at the end of the phrase. Lanes driven by cellular automata keep changing every bar, because that is how they work.

### Mutes and controllers

**MUTE** silences a whole role at once, straight away, and stays on when the preset changes. **[Kick only]** mutes the rest. **[Learn a control]** binds a knob, fader or pad on your controller to any macro, mute, level or the morph.

### Floor meter

Reads each bar that played: how clearly it marks the beat, how syncopated it is, and how busy the hats are. It only reports. It never changes the pattern.

### Club Pass (Kit tab)

- **PUNCH** sharpens the attack of every sound but Texture.
- **SUB UNDER KICK** adds a short sine under the kick.
- **SYNTH LAYER** puts Nodal's own kick and snare under the ones from your recording.
- **KEY** tunes the kick and toms to the nearest note of a key. Sounds with no clear pitch are left alone, which includes some of the synth kicks, because their pitch falls quickly.
- **[Level by the hit]** sets levels by each sound's loudest moment. It needs Fit to role on.

### Automation and bouncing

Macros are read once a bar, just before it starts, so move them a little ahead of the bar line. Role mutes, Morph and Hold act on every hit.

---

## 16. Window size and tabs

- **START HERE | MACROS | PERFORM | KIT** switch the lower half. The window changes height with the tab.
- **SIZE** sets 60%, 75%, 90%, 100% or 125%, or drag the bottom-right corner. The first time Nodal opens, it sizes itself to at most 80% of your screen's height.
- Size and tab are saved with the project.

---

## 17. What is saved, and where

**In your project:** every parameter (preset, seed, macros, rate, kit settings, Fit, SPAN, Freeze length), the recording's location and its analysis, the sample set, slice order, slice edits, grid step changes, lane locks, mutes and solos, commits, Shuffle and Remix, the 8 snapshots, MIDI notes, learned controls, window size and tab.

**On your Mac, outside the project** (`~/Library/Application Support/Omnico Audio/Nodal Selecta`): the Recent list (each recording with its sample set and edits) and a cache of analyses (the newest 24), so loading a recording again is instant.

**Not saved:** the audio of your recording, and which history bars you were holding.

---

## 18. Keyboard and mouse reference

**Keyboard (Standalone only; in a DAW every key goes to the DAW):**

| Key | Action |
| --- | --- |
| Space | Play / stop |
| ← → | Previous / next preset |
| F | Freeze |

**Mouse:**

| Where | Action | Result |
| --- | --- | --- |
| Any control | Drag | Change it (Shift = fine) |
| Any control | Double-click | Reset |
| Any control | Scroll | Nudge |
| Grid lane | Drag | Release |
| Grid lane | Scroll | Bend |
| Grid lane | Double-click | Natural release |
| Grid step | Click | Show its buttons under the grid (mute, ghost, delete, clear) |
| Grid step | Right-click | The same as a menu |
| History bar | Click / Shift-click | Hold one bar / a run |
| Slice number | Click | Hear it |
| Slice number | Right-click | Make it the main sample |
| Slice number | Double-click | Open the sample editor |
| Editor waveform | Drag | Move the start |
| Editor waveform | Scroll | Zoom |
| Editor handles | Drag | Attack, hold, decay and sustain, release |

---

## 19. Troubleshooting

**The plugin doesn't appear in my DAW.** Check it's in `~/Library/Audio/Plug-Ins/VST3/`, run the `xattr` command from section 1, then do a full rescan (in Ableton, hold Option and click Rescan). In Ableton, also turn on "Use VST3 Plug-in System Folders". Logic Pro needs the `.component`, in `~/Library/Audio/Plug-Ins/Components/`.

**No sound.** In a DAW, Nodal plays only while the DAW's transport runs. If the status line says "Waiting for audio from the host", the DAW isn't running the plugin: check its audio engine is on and the track is active. The status line also shows the host, sample rate, block size and how many audio blocks have arrived, which helps track down host problems.

**Space starts Nodal instead of my DAW.** This was fixed in 0.6: the plugin never takes the keyboard in a DAW.

**My recording is gone after reopening a project.** The file was probably moved or renamed: put it back, or use **[Recent]**. If the DAW quit before you saved, **[Recent]** still has the recording with its sample set and edits.

**A role's alternatives all sound the same.** The recording has few sounds of that kind (the status line shows the counts). Try **[Refresh sample set]**, edit a slice's start in the sample editor, or use a recording with more of that kind of sound.

**The same project plays differently.** Check the seed, preset and macros match (section 5). In 0.9, reopening a project reset Density, Complexity, Ornament, Texture, Variety and Swing; 0.10 keeps them.
