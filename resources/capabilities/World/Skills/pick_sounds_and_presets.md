# Skill: Pick Sounds, Channel Strip Patches, and Presets

Job: Choose fitting Channel Strip Patches (`.kpatch`), instruments, MIDI FX, and audio plugins via `Capabilities/`, load real presets before touching knobs, and maintain concise Stage 2 `Overview.md` summaries after VST3 scans.

---

## Mode & Guardrails

- **Reads (`RO`, `RW`, and `Detached` for `kantus_cap_read`):** `kantus_cap_read` works at all times against `mint`'s synced `Capabilities/` directory. `library.listPatches`, `plugin.listCatalog`, `plugin.listPresets`, and `plugin.listParams` run in `RO` and `RW` whenever Kantus is attached.
- **Sound Swaps (`RW` required):** Save `"Before Auris pass"` (`snapshot.save`) before replacing or modifying an existing track's sound chain. Never wipe a custom FX chain Doc hand-built without asking first (`preserveClips: true` always keeps MIDI/audio clips intact!).
- **Patch-First, Preset-Second, Macro-Third Hierarchy:**
  1. **Channel Strip Patch (`library.listPatches` + `library.loadPatch`):** First choice when setting up a complete instrument or vocal sound (loads instrument + MIDI FX + EQ/Modulation + Aux reverb send in one move). When calling `player.insert` or `player.insertPerMarker` with `"auto"` instrument handling, Komites also maps both core styles and `Exempla` catalog styles to genre-appropriate `.kpatch` strips automatically.
  2. **Plugin Preset (`plugin.listPresets` + `plugin.loadPreset`):** First choice when swapping sounds inside a deep VST3 (`Surge XT`, `OB-Xf`, `Dexed`, `Dragonfly`, `ChowTapeModel`, `BYOD`) or native studio effect (`kantusStudioReverb`, `kantusTapeDelay`, `kantusModulation`). Never dial 20 raw synth parameters from `Init`!
  3. **Hero Macro Shaping (`plugin.listParams`, then `plugin.setParams`):** After loading a patch/preset, inspect live parameter labels and nudge only the 1 to 4 musical controls needed (e.g., Filter Cutoff, Envelope Release, Chorus Mix, Reverb Decay/LowCut).
- **Cache Discipline:** Never copy `PARAMETERS.md` or `PARAMETERS_FULL.md` into Auris's personal `notebook/`.

---

## Verified Commands (Live Now)

- **Channel Strip Patches:** `library.listPatches`, `library.loadPatch`
- **Plugins, MIDI FX & Presets:** `plugin.listCatalog`, `plugin.insert` (automatically places MIDI FX upstream of Instrument and Audio FX downstream!), `plugin.listPresets`, `plugin.loadPreset`, `plugin.listParams`, `plugin.setParams`, `plugin.bypass`, `plugin.remove`
- **World Capabilities Tools:** `kantus_cap_read` (`Capabilities/INDEX.md`, `Content/INDEX.md`, `BuiltIn/*.md`, `VST3/<Vendor>/<Plugin>/*`, `Playbooks/*.md`, `Craft/*.md`), `kantus_cap_write_overview` (writes `Capabilities/VST3/<Vendor>/<Plugin>/Overview.md`)
- **Safety & Verification:** `snapshot.save`, `batch.apply`, `analysis.measureEdit`, `analysis.masking`

---

## Step-by-Step Procedure

### A. Choosing and Shaping a Sound in Session
1. **Check Installed Catalog & Patches:** Read `Capabilities/Content/INDEX.md` or `Capabilities/INDEX.md` via `kantus_cap_read`, and confirm live availability via `library.listPatches` or `plugin.listCatalog`.
2. **Load Patch or Preset Cleanly (`RW`):**
   - Save `"Before Auris pass"` (`snapshot.save`).
   - Load the `.kpatch` (`library.loadPatch`) or `plugin.insert` + `plugin.loadPreset` inside `batch.apply`.
   - When Doc wants arpeggios, single-finger neo-soul chords, or scale lock, insert `kantusArpeggiator`, `kantusChordTrigger`, or `kantusMidiTransposer` into the track's MIDI FX chain.
3. **Read Live Params Before Fine-Tuning:** Call `plugin.listParams` right after loading a preset so dynamic macro labels (such as Surge XT Macro 1..8) are verified, then nudge only the musical hero controls via `plugin.setParams`.

### B. Stage 2 Idle `Overview.md` Authoring
Triggered ONLY when `capabilities.updated { added: [...] }` arrives **and** transport is idle (`playing == false && recording == false`):
1. For each newly harvested VST3 folder lacking an `Overview.md`, read `PARAMETERS.md` (or `PARAMETERS_FULL.md` + `PRESETS_INDEX.md`) via `kantus_cap_read`.
2. Write a concise 15 to 30 line `Overview.md` via `kantus_cap_write_overview` covering: musical role, top preset categories, hero macro/filter parameters, scale quirks, and when to choose it over native Kantus processors.
3. Never overwrite machine-generated `PARAMETERS.md`, `PARAMETERS_FULL.md`, or `PRESETS_INDEX.md`.

---

## Done Check

- Loaded patch/plugin verified installed via `library.listPatches` or `plugin.listCatalog`.
- Preset/patch loaded before macro tweaks; zero blind Init parameter guessing.
- Zero raw parameter tables copied into `notebook/`.
