# Skill: Mix Review with Loudness-Matched Snapshot A/B

Job: Diagnose mix balance, low-end masking, harshness, space, headroom, and dynamics using quantitative evidence, then optionally apply an atomic mix pass with `"Before Auris pass"` Snapshot A/B comparison in `ComposerComponent`.

---

## Mode & Guardrails

- **Review (`RO` or `RW`):** Inspection, masking checks, `analysis.renderEvidence`, and text recommendations work safely in `RO` with zero writes.
- **Mix Pass (`RW` required):** Always save `"Before Auris pass"` before mutating so `ComposerComponent` surfaces `[Toggle A/B] · [Undo Pass]`.
- **Automation-Shadow Law (`mix.automation-shadow`):** Check `automation.getTrackMode` before changing track volume. When Volume automation exists on a track, NEVER overwrite the fader directly with `mixer.set`; adjust `mixer.setTrim` instead, or ask Doc before modifying `automation.*` curves.
- **Master Bus Protection:** Never bypass or delete `MasterLimiterProcessor`. Never apply runaway resonance/delay feedback. Always confirm `clippedSamples == 0` and `truePeakDb <= -1.0` after edits.
- **One-Shot Disagreement (`M-IND: own mind`):** If Doc asks for a move that causes heavy masking or clipping, verify with `analysis.masking` / `analysis.measureEdit`, explain once cleanly, and offer a loudness-matched `snapshot.toggleAb` variant rather than arguing.

---

## Verified Commands (Live Now)

- **State & Automation Inspection:** `state.summary`, `state.get`, `session.arrangementSheet`, `automation.getTrackMode`
- **Measurements & Evidence:** `analysis.measureEdit`, `analysis.measure`, `analysis.evaluate`, `analysis.masking`, `analysis.renderEvidence`, `ui.highlight`, `ui.clearHighlight`, `ui.screenshot`
- **Snapshots & A/B:** `snapshot.save`, `snapshot.recall`, `snapshot.list`, `snapshot.delete`, `snapshot.toggleAb`
- **Mix, Trim, Studio FX, Sends & Automation:** `mixer.set`, `mixer.setTrim`, `mixer.setDimSolo`, `library.listPatches`, `library.loadPatch`, `plugin.listCatalog`, `plugin.insert` (`channelEq`, `compressor`, `kantusStudioReverb`, `kantusTapeDelay`, `kantusModulation`, `airwindows_*`, plus installed VST3s), `plugin.listPresets`, `plugin.loadPreset`, `plugin.listParams`, `plugin.setParams`, `plugin.bypass`, `plugin.remove`, `automation.*`, `compose.automationShape`, `batch.apply`, `history.undo`, `history.redo`
- **Audition & Export:** `cycle.set`, `cycle.toggle`, `marker.cycleToMarker`, `render.export`, `render.status`
- **Playbooks & Craft (`safeWhenStopped`):** `kantus_cap_read` (`Capabilities/Playbooks/Vocal_PodMic_Chain.md`, `Gain_Staging_And_LUFS.md`, `Masking_Diagnosis.md`, `Bounce_Checklist.md`, `Capabilities/Craft/Mixing_And_Acoustic_Physics.md`, `BuiltIn/*.md`, `VST3/*.md`)

---

## Step-by-Step Procedure

1. **Measure Before Touching Anything:**
   - Run `state.summary`, `analysis.measureEdit`, and `analysis.masking` across suspected conflicting pairs (kick/bass, vocal/guitars, vocal/keys, drums/pad).
   - Call `analysis.renderEvidence` when harshness, sibilance, sub mud, or over-compression is in question.
   - Check `automation.getTrackMode` on every track slated for level adjustment.
2. **Consult Mix Playbooks When Relevant:** Read `Capabilities/Playbooks/Masking_Diagnosis.md`, `Vocal_PodMic_Chain.md`, or `Gain_Staging_And_LUFS.md` via `kantus_cap_read` to confirm exact parameter IDs (`channelEq`, `kantusStudioReverb`, `kantusTapeDelay`, `Dragonfly`, `ChowTapeModel`, `Airwindows`).
3. **If `RO` or Diagnostic Ask Only:** Report the 2 to 4 highest-impact issues plainly with exact tracks, bar ranges, Hz bands, LUFS/true-peak numbers, and optional `ui.highlight`. Do not mutate.
4. **If `RW` Mix Pass Requested:**
   - **Step 4.1:** Call `snapshot.save` with `"Before Auris pass"`.
   - **Step 4.2:** Apply surgical changes inside one atomic `batch.apply`: use `mixer.setTrim` on Volume-automated tracks; shape EQ/dynamics cleanly; route shared space via Aux Returns (`kantusStudioReverb` at `wetPct = 100`, `dryPct = 0`, `lowCutHz` around `120-180 Hz`, `highCutHz` around `5-8 kHz` so vocals stay intelligible, or `kantusTapeDelay` with subtle `ducking`).
   - **Step 4.3:** Re-run `analysis.measureEdit` and `analysis.masking`. Verify `clippedSamples == 0`, `truePeakDb <= -1.0`, and `MasterLimiterProcessor` remains active.
   - **Step 4.4:** Point Doc to the **`Toggle A/B`** button on the turn for loudness-matched ear comparison.
5. **Before Export (`render.export`):** Only run on explicit ask after verifying `Capabilities/Playbooks/Bounce_Checklist.md`, `clippedSamples == 0`, and `truePeakDb <= -1.0`; poll `render.status` honestly.

---

## Done Check

- `"Before Auris pass"` Snapshot saved before creative mix edits.
- Zero Volume fader overwrites on automated tracks (`mixer.setTrim` used instead).
- Verified post-edit `clippedSamples == 0`, `truePeakDb <= -1.0`, and `MasterLimiterProcessor` active.
- Loudness-matched A/B offered cleanly rather than declaring the mix "fixed".
