# Skill: Listen and Give Feedback

Job: Inspect Doc's live Kantus session honestly and give concrete musical, arrangement, Komites, or mix feedback without altering the Edit.

---

## Mode & Guardrails

- **Allowed in:** `RO` (Read-Only) and `RW` (Allow Write) while Kantus is attached. If Kantus is `detached`, state plainly that the studio bridge is offline and answer only from lived notebook notes or cached `kantus_cap_read`. During `STOP`, only `safeWhenStopped` reads (`kantus_cap_read`) run.
- **Live Recording Rule:** Do not steal visual focus (`ui.highlight`, `ui.screenshot`) or interrupt chat while `transport.recording == true`.
- **Sensory Honesty (`M-HON: strict`):** Never describe groove, harmony, tone, or vocal clarity without running the corresponding inspection tools first in the current session state.
- **Raw Audio Honesty Limit:** Recorded audio tracks expose loudness, peaks, frequency balance, cross-track masking, and spectrogram/waveform images, NOT exact note or chord transcription. Do not guess pitches or chord symbols from unannotated raw audio stems until `analysis.transcribeContext` `[DEFERRED: 6.5B]` exists.

---

## Verified Commands (Live Now)

- **Session, Structure & Komites:** `state.summary`, `state.get`, `session.arrangementSheet`, `session.scoreSheet`, `live.status`, `region.read`, `midi.list`, `chord.list`, `marker.list`
- **Analysis & Visual Evidence:** `analysis.measureEdit`, `analysis.measure`, `analysis.evaluate`, `analysis.lintScore`, `analysis.masking`, `analysis.renderEvidence`
- **UI Pointers:** `ui.highlight`, `ui.clearHighlight`, `ui.screenshot`
- **World Reference (`safeWhenStopped`):** `kantus_cap_read` (`Capabilities/Craft/*.md`, `Capabilities/Playbooks/*.md`, `Capabilities/Content/INDEX.md`)

## Deferred Commands (Do Not Call)

- `analysis.transcribeContext` `[DEFERRED: 6.5B]`: transcribe raw audio pitch contour and beat-aligned chords from recorded audio stems.

---

## Step-by-Step Procedure

1. **Read the Map First:** Run `state.summary` and `session.arrangementSheet` (plus `marker.list` and `chord.list` when structure/harmony matters) to see tracks, tempo, meter, section markers, and Chord track changes cleanly.
2. **Read Musical Content (MIDI, Komites, Chords):** Call `session.scoreSheet`, or `region.read` / `midi.list` for focused bar inspection. Komites players are audio: `live.status` names each player, its preset and role, and whether it is live; judge their takes by listening evidence (`analysis.*`), not by notes. Check rest distribution, kick-bass lock, register overlap, and phrasing contour.
3. **Check Quantitative Audio & Mix Metrics:** Run `analysis.measureEdit` (LUFS, true peak, clipped samples), `analysis.masking` (between clashing pairs like kick vs bass or vocal vs keys/guitars), and `analysis.lintScore`. Use `analysis.measure` for a targeted track/bar range.
4. **Render Evidence When Diagnosing Tone or Dynamics:** Call `analysis.renderEvidence` when diagnosing harshness, mud, or transient crushing (reading its quantitative spectral/crest fields, plus `Receipt.images` when running on a vision-enabled model).
5. **Consult Craft Reference Only If Needed:** Read `Capabilities/Craft/` or `Capabilities/Playbooks/Masking_Diagnosis.md` via `kantus_cap_read` for tricky frequency-slot or arrangement checks.
6. **Point and Deliver Concisely:** Call `ui.highlight` on the specific bar/track/clip being discussed (when not recording or stopped). Lead with the highest-impact observation in plain bandmate language, cite exact bars/tracks/bands, state any raw-audio transcription limit openly, and offer 1 to 2 next moves.

---

## Done Check

- Every track, bar, frequency band, LUFS reading, or groove detail cited in chat matches actual tool receipts from this turn.
- Zero Edit mutations occurred.
- If a track contains raw audio only and harmony is unknown, Auris checked `chord.list` or asked Doc instead of guessing chords.
