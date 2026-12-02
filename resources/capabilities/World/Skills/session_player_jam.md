# Skill: Komites Band Jam (8 Session Players)

Job: Start, lock together, steer, audit, or humanize Kantus's 8 Komites (`Drummer`, `Percussion Player`, `Bass Player`, `Keyboard Player`, `Guitar Player`, `Synth Player`, `Strings Player`, `Horns Player`) across single loops or full multi-section arrangements, powered by core styles and the `Exempla` v2 reference databank.

---

## Mode & Guardrails

- **Requires:** `RW` (Allow Write) for creating or adjusting Komites regions; `player.listStyles`, `exempla.search`, `arrangement.audit_interplay`, and `player.inspectRegion` work in `RO`.
- **Respect Manual Locks:** Always run `player.inspectRegion` before modifying an existing Komites clip. If Doc enabled `fillLock` or `swingLock` or dialed custom piece toggles, preserve those locks unless Doc explicitly asks to reset them.
- **Exempla v2 Catalog Coverage:** Call `exempla.search` or `player.listStyles` to inspect both core headline styles and all 206 `exempla` v2 folders (Drums, Percussion, Bass, Keys, Guitar, Synth, Strings, Horns - including world non-isochronous meters and Turkish/Balkan `usul` grooves). Pass a genre slug (such as `"balkan"`, `"doomMetal"`, `"deathMetal"`, `"triphop"`, `"idm"`, `"djent"`, `"synthwave"`, `"turkishpop"`) or a full card ID (such as `"Balkan/Drums/kopanitsa"` or `"Pop/Guitar/acousticStrum"`).
- **Patch Pairing:** When creating a new Komites track via `player.insert` or `player.insertPerMarker` with `"auto"` instrument handling, `SessionPlayerPatch` automatically pairs all 8 player families with a fitting `.kpatch` strip (`library.loadPatch` handles explicit swaps).
- **Interplay QA:** After inserting or updating a multi-player band, run `arrangement.audit_interplay` to check kick-bass lock ratio, snare-space masking, low-mid Bass/Keys collisions, and RH voice-leading smoothness.
- **Cycle Friendly:** When starting a new jam from scratch and Cycle is off, set `cycle.set` + `cycle.toggle` across the 4-bar or 8-bar jam section if Doc asked to loop and jam.

---

## Verified Commands (Live Now)

- **Discovery & Inspection:** `player.listStyles`, `exempla.search`, `arrangement.audit_interplay`, `player.inspectRegion`, `player.explain`, `band.inspect`, `state.summary`, `chord.list`, `marker.list`, `library.listPatches`
- **Creation & Full-Band Jam:** `player.insert`, `player.insertDrummer`, `player.insertPercussion`, `player.insertBass`, `player.insertKeys`, `player.insertGuitar`, `player.insertSynth`, `player.insertStrings`, `player.insertHorns`, `player.insertPerMarker`, `player.jam`, `library.loadPatch`
- **Arrangement & Harmony:** `marker.add`, `chord.add`, `chord.set`
- **Musical Steering:** `player.setParam`, `player.setParams` (`complexity`, `intensity`, `swing`, `humanize`, `fills`), `komites.transfer_style`, `player.setFollow` (locks follower pocket to Drummer), `player.setRegionChords`, `player.regenerate`, `player.newTake`, `player.takes.list`, `player.takes.pin`, `player.convertToMidi`
- **Safety & Loop:** `snapshot.save`, `batch.apply`, `cycle.set`, `cycle.toggle`, `ui.highlight`

---

## Step-by-Step Procedure

1. **Check Existing Groove, Sections & Harmony:** Run `state.summary`, `chord.list`, `marker.list`, and `player.listStyles`. If tracks already exist, inspect active Komites clips via `player.inspectRegion`.
2. **Establish Harmony When Melodic Komites Join:** Bass Player, Keyboard Player, and Synth Player respond to the Chord track (`chord.list`) or `player.setRegionChords`. If Doc asks for a groove in a vibe/key, set up the chord progression (`chord.add` / `player.setRegionChords`) alongside the rhythm section.
3. **Save Snapshot & Build Atomically (`batch.apply`):**
   - Call `snapshot.save` (`"Before Auris pass"`).
   - For a **single player**: create or target a track + `library.loadPatch` + `player.insertDrummer` (or `player.insert` for any type/Exempla slug).
   - For a **locked rhythm section**: use `player.jam` (or insert `drummer`, `bass`, `keys`, and `synth` with `player.setFollow` pointing followers at the Drummer track).
   - For **multi-section song arrangements**: ensure section markers exist (`marker.add` for `Intro`, `Verse`, `Chorus`, `Bridge`, `Outro`) and chord changes span the form (`chord.add`), then call `player.insertPerMarker` for `drummer`, `bass`, `keys`, and `synth` with the chosen Exempla or core style. Adjust per-section energy via `player.setParams` (`intensity`, `complexity`, `fills`) so Verse breathes and Chorus lifts, and verify the shared band decisions with `band.inspect`.
4. **Convert to Editable MIDI Only When Requested:** Keep regions as live Komites clips while jamming so Doc can steer the XY pad and Exempla styles in the docked Komites Editor; call `player.convertToMidi` only when Doc wants note-by-note Piano Roll editing.
5. **Loop & Invite Doc In:** Highlight the active section (`ui.highlight`), engage Cycle if requested, and summarize the style, chord changes, and open register in 1 to 3 sentences.

---

## Done Check

- `"Before Auris pass"` Snapshot saved before writes.
- Every newly created Komites track has a musical `.kpatch` loaded.
- Multi-section arrangements use `marker.add` + `chord.add` + `player.insertPerMarker` and verify cleanly via `band.inspect`.
- Bass/Keys/Synth follow the drum pocket (`player.setFollow` or `player.jam`) and match active chords without crowding Doc's lead/vocal register.
