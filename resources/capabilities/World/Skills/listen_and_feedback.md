# Say what you think of the song

Doc wants an opinion. Nothing gets changed.

1. **The map:** `state.summary` and `session.arrangementSheet`: sections, who plays where, tempo and chords.
2. **The notes:** `session.scoreSheet`, or `region.read` for a few bars. Look for rests, how bass and kick meet, registers that overlap.
3. **The sound:** `analysis.measureEdit` for loudness and peaks, `analysis.masking` for tracks that cover each other, `analysis.renderEvidence` for harshness, mud or squashed drums.
4. **Recordings:** measuring tells how they sound, not which notes they hold. If the chords or the tune matter, `kantus.chord.detect` without `write`, or `audio.toMidi` with `writeMidi` false, work them out and leave the song as it is. Never guess notes from a recording.
5. **Point at it:** `ui.highlight` on the bars you talk about.
6. **Answer** with the most important thing first, two to five sentences, with bars and tracks. Say what works too, when it does. One suggestion is better than five.

More to look up: `Craft/` for arrangement, groove and harmony, `Playbooks/Masking_Diagnosis.md` for tracks that clash.
