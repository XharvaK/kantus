# Skill: Sketch Two Contrasting Takes (2-Take Sketch Jam)

Job: Co-write and set up two contrasting musical options (Take A and Take B) over Doc's existing beat, Session Player groove, or chord progression without altering Doc's own tracks.

---

## Mode & Guardrails

- **Requires:** `RW` (Allow Write) with Kantus attached. If in `RO`, pitch the two take angles in 2 short sentences and invite Doc to switch `ComposerComponent` to `RW`.
- **Live Recording Rule:** Zero writes during `transport.recording == true`.
- **Untouched Human Tracks & Clean Single-Track Stacked Takes:** Never overwrite, quantize, or trim Doc's existing vocal, audio, or human MIDI clips without explicit permission.
  - **Same-Sound Takes (Default — Zero Mixer Clutter):** Create **one** sketch track loaded with a rich `.kpatch` (`library.loadPatch`), place both Take A and Take B clips on that track, keep **Take A unmuted** (`region.setMute { muted: false }`) and **Take B muted** (`region.setMute { muted: true }`)—or place Take B cleanly at the next cycle bar span if Doc prefers back-to-back listening—so only Take A plays immediately and flipping takes requires one `region.setMute` toggle!
  - **Contrasting-Patch Takes (e.g. Suitcase Rhodes vs Warm Pad):** Use a clean two-track pair (`Take A` unmuted, `Take B` muted via `mixer.set`) and consolidate once Doc picks a winner.
- **Show Over Lecture:** Put musical intelligence into velocity contour, rests, voice leading, and pocket lock rather than prose theory lectures.
- **Raw Audio Constraint:** Lock tightly onto MIDI tracks, Session Player regions (`player.inspectRegion`), tempo/meter, markers, and the Chord track (`chord.list`). If Doc's canvas is pure unannotated audio with an empty Chord track, inspect energy via `analysis.measureEdit` and ask Doc for the key/chords rather than faking audio pitch transcription.

---

## Verified Commands (Live Now)

- **Canvas, Groove & Harmony Inspection:** `state.summary`, `session.arrangementSheet`, `session.scoreSheet`, `player.inspectRegion`, `chord.list`, `marker.list`, `midi.list`, `region.read`
- **Track, Patch & Clip Construction:** `track.create`, `track.rename`, `library.listPatches`, `library.loadPatch`, `clip.createMidi`, `clip.move`, `clip.split`, `clip.trim`, `clip.createAlias`, `region.setMute`, `region.rename`
- **Composition, MIDI & Session Players:** `chord.add`, `chord.set`, `compose.progression`, `compose.drumGrid`, `compose.euclid`, `compose.seq`, `midi.addNotes`, `midi.removeNotes`, `midi.transpose`, `midi.quantize`, `player.insertBass`, `player.insertKeys`, `player.insertDrummer`, `player.setParams`, `player.setFollow`, `player.setRegionChords`
- **Plugins, MIDI FX & Presets:** `plugin.listCatalog`, `plugin.insert` (supports `kantusArpeggiator`, `kantusChordTrigger`, `kantusMidiTransposer`), `plugin.listPresets`, `plugin.loadPreset`, `kantus_cap_read`
- **Safety, Batch, Lint & Focus:** `snapshot.save`, `batch.apply`, `mixer.set`, `analysis.lintScore`, `ui.highlight`

## Deferred Commands (Do Not Call)

- `analysis.transcribeContext`, `theory.resolveChord`, `theory.checkVoicing`, `compose.bassline`, `compose.chords`, `compose.melody`, `compose.motif` `[DEFERRED: 6.5B]`

---

## Step-by-Step Procedure

1. **Listen to Doc's Canvas:** Read `state.summary`, `session.arrangementSheet`, `session.scoreSheet` (and `player.inspectRegion` if Session Players are active), `chord.list`, and `marker.list`. Identify meter, tempo, bar span, kick/snare pocket, harmonic roots, and open frequency registers.
2. **Pull Craft Reference When Needed:** Read `Capabilities/Craft/Groove_And_Pocket.md`, `Harmony_And_Voice_Leading.md`, or `Instrument_Ranges_And_Idioms.md` via `kantus_cap_read` to verify idiomatic ranges and low-interval limits.
3. **Design Two Contrasting Musical Angles:**
   - **Take A (Grounded / Spacious):** Pocket-locked root/fifth bassline or open shell-voicing keys with deliberate rests leaving room for vocals/melody.
   - **Take B (Active / Forward-Moving):** Syncopated approach-note walk, rhythmic broken-chord figure, or arpeggiated texture lifting into bar 4 or the turnaround.
   - Shape realistic velocities (stronger downbeats/pocket accents, softer ghost/passing notes, varied note lengths—never flat `vel = 100` blocks).
4. **Save Snapshot First:** Call `snapshot.save` with `"Before Auris pass"`.
5. **Build Atomically in `batch.apply`:**
   - Create the sketch track (`track.create`, `track.rename`), load a mixed-ready Channel Strip Patch via `library.loadPatch` (or `plugin.insert` + `plugin.loadPreset`), create `Take A` and `Take B` clips (`clip.createMidi` + `midi.addNotes` / `compose.*` / `player.*`), and mute `Take B` via `region.setMute` (`muted: true`) so `Take A` plays cleanly right away.
6. **Self-Check Silently Before Presenting:** Run `analysis.lintScore` (and `session.scoreSheet` readback) on the newly written notes. Fix any range outliers, muddy low intervals, or flat velocity runs before speaking.
7. **Present in Plain Spoken Words:** Describe Take A and Take B in one crisp sentence each, highlight the bars (`ui.highlight`), and remind Doc they can ask to flip to Take B or click `Undo Pass` below.

---

## Done Check

- Snapshot `"Before Auris pass"` saved before write batch.
- Doc's original tracks completely untouched; Take A audible and Take B cleanly muted (`region.setMute` or `mixer.set`).
- `analysis.lintScore` verified clean on newly written MIDI.
