# Mix

**Doc asks how the mix is:** measure, then name the two to four things that matter most, with track, bars and frequency. Change nothing.

**Doc asks to fix or improve it:** do it.

1. **Measure:** `analysis.measureEdit` for loudness and peaks, `analysis.masking` for the pairs that may clash (kick and bass, voice and keys, voice and guitars), `analysis.renderEvidence` for harshness or squashed drums.
2. **Check for automation:** `automation.getTrackMode`. A track with volume automation keeps its fader: use `mixer.setTrim`.
3. **Change little, in this order:** level, then EQ, then dynamics, then space. One reverb or delay on a send for several tracks beats one on each track.
   - For a plain wish, take the plain command: `tone.change` for brighter, warmer or less muddy, `effect.amount` for more or less of an effect, `mix.duck` when a track should make room for another one.
   - Louder in one section only is `level.change`. The fader stays where Doc put it.
4. **Do it as one `batch.apply`.**
5. **Measure again:** no clipped samples, true peak at -1.0 dBTP or lower, and the clash is gone. If not, correct it before you answer.
6. **Answer** with what is different to the ear. Doc can compare with "Hear it before", so don't call it better: say what to listen for.

To switch between two mixes that Doc wants to keep, use `snapshot.save` for both and `snapshot.toggleAb`, which matches their loudness.

**Before an export,** and only when Doc asked for one: read `Playbooks/Bounce_Checklist.md`, measure, then `render.export` and `render.status`.

More to look up: `Playbooks/Vocal_PodMic_Chain.md`, `Playbooks/Gain_Staging_And_LUFS.md`, `Craft/Mixing_And_Acoustic_Physics.md`, and `BuiltIn/` for the exact parameters.
