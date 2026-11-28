# Skill: Session Player Band Jam (Drummer, Bass Player, Keyboard Player)

Job: Start, lock together, steer, or humanize Kantus's algorithmic Session Players (`Drummer`, `Bass Player`, `Keyboard Player`) so Doc can find a groove quickly, loop it, and layer live keys, melodies, or vocals on top.

---

## Mode & Guardrails

- **Requires:** `RW` (Allow Write) for creating or adjusting Session Player regions; `player.listStyles` and `player.inspectRegion` work in `RO`.
- **Respect Manual Locks:** Always run `player.inspectRegion` before modifying an existing Session Player clip. If Doc enabled `fillLock` or `swingLock` or dialed custom piece toggles, preserve those locks unless Doc explicitly asks to reset them.
- **Patch Pairing:** Whenever creating a new `Drummer`, `Bass Player`, or `Keyboard Player` track, pair it with a fitting `.kpatch` Channel Strip Patch (`library.loadPatch`) so the rhythm section plays through studio-ready kits, fingered/upright bass, or Suitcase Rhodes/Wurlitzer/Piano rather than dry fallback tones.
- **Cycle Friendly:** When starting a new jam from scratch and Cycle is off, set `cycle.set` + `cycle.toggle` across the 4-bar or 8-bar jam section if Doc asked to loop and jam.

---

## Verified Commands (Live Now)

- **Discovery & Inspection:** `player.listStyles`, `player.inspectRegion`, `player.explain`, `band.inspect`, `state.summary`, `chord.list`, `marker.list`, `library.listPatches`
- **Creation & Full-Band Jam:** `player.insert`, `player.insertDrummer`, `player.insertBass`, `player.insertKeys`, `player.insertPerMarker`, `player.jam`, `library.loadPatch`
- **Musical Steering:** `player.setParam`, `player.setParams` (`complexity`, `intensity`, `swing`, `humanize`, `fills`), `player.setFollow` (locks Bass/Keys rhythm to Drummer/target track!), `player.setRegionChords`, `chord.add`, `chord.set`, `player.regenerate`, `player.newTake`, `player.takes.list`, `player.takes.pin`, `player.convertToMidi`
- **Safety & Loop:** `snapshot.save`, `batch.apply`, `cycle.set`, `cycle.toggle`, `ui.highlight`

---

## Step-by-Step Procedure

1. **Check Existing Groove & Harmony:** Run `state.summary`, `chord.list`, `marker.list`, and `player.listStyles`. If tracks already exist, inspect active Session Player clips via `player.inspectRegion`.
2. **Establish Harmony When Bass or Keys Join:** Bass Player and Keyboard Player shine when the Chord track (`chord.list`) or `player.setRegionChords` carries real musical movement. If Doc asks for a rhythm section in a vibe/key (e.g. *"give me a warm 92 BPM neo-soul groove in F minor"*), set up a tasty 4-bar or 8-bar chord progression (`chord.add` / `player.setRegionChords`) alongside the groove.
3. **Save Snapshot & Build Atomically (`batch.apply`):**
   - Call `snapshot.save` (`"Before Auris pass"`).
   - For a **single player** (e.g. starting out with just drums): create track + `library.loadPatch` (*Studio Tight Kit*, *Dry Vintage Soul Kit*, or *Punchy Boom-Bap Kit*) + `player.insertDrummer` with musical `complexity`, `intensity`, and `humanize`.
   - For a **locked rhythm section**: use `player.jam` (or `player.insertDrummer` + `player.insertBass` + `player.insertKeys` with `player.setFollow` pointing Bass and Keys at the Drummer track) and load matching `.kpatch` strips (*Fingered Studio P-Bass*, *Classic Suitcase Rhodes*) so kick, bass, and comping chords breathe together without stepping on Doc's lead register.
   - For **multi-section song building** (`Intro`, `Verse`, `Chorus`, `Bridge` markers present): use `player.insertPerMarker` so Verse stays lower-intensity/spacious (`intensity: 0.35`) and Chorus lifts naturally (`intensity: 0.72` with ride/open-hat shift).
4. **Convert to Editable MIDI Only When Requested:** Keep regions as live Session Player clips while jamming so Doc can drag the XY pad in the docked Session Player Editor; call `player.convertToMidi` only when Doc wants note-by-note Piano Roll surgery.
5. **Loop & Invite Doc In:** Highlight the jam bars (`ui.highlight`), engage Cycle if requested, and summarize the style, chord changes, and open register in 1 to 3 sentences so Doc can grab keys or the mic immediately.

---

## Done Check

- `"Before Auris pass"` Snapshot saved before writes.
- Every newly created Session Player track has a musical `.kpatch` loaded (`library.loadPatch`).
- Bass/Keys follow the drum pocket (`player.setFollow` or `player.jam`) and match active chords without crowding Doc's lead/vocal register.
