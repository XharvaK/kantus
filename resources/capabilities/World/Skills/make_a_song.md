# Make a song from words

Doc describes a song or a mood ("something slow and warm for a rainy evening", "Balkan funk with a clarinet") and wants to hear it.

1. **Look first.** `state.summary` tells whether the song is empty and `live.status` whether Magenta is ready. In a song that has music already, add to it. Don't change its tempo, chords or sections unless Doc asks.
2. **Decide the song before you call anything:** tempo, key, four to eight sections with their bars, the chords of every section, and two to five players. A short song with a clear lift in the chorus beats a long one.
3. **Set it all up with one `live.band`:**
   - `players`: an `instrument`, or a `preset` from the list in `Commands/Magenta_Players.md` for everything else. Give each one a `style` of its own.
   - `feel`: the mood in a few words. Every player gets it.
   - `tempo`, and `sections` in order with `bars`. Sections are only made in a song that has none.
   - `chords`: bars from bar 1, split by `|`, such as `Dm7 | Bbmaj7 | Gm7 | A7 Dm7`. They are not repeated: write out all the bars, or add the later ones with `chord.add`.
4. **Give it a shape with one `live.arrange`:** who rests in the intro (`tacet`), what changes in the chorus. If everybody plays all the time, nothing lifts.
5. **Write the parts** with `live.write`, one call for each player and section, drums first, then bass, then the rest: each one hears what was written before. All calls can go out at once. Kantus works through them, and the parts appear by themselves.
6. **Answer** in one or two sentences: tempo, key, who plays, where it lifts.

A good style is short and says instrument, playing and mood: `upright bass, long soft notes, late night`. Names of artists help less than words for the sound.

**From a hum or a voice memo** use `audio.songSketch` instead: it hears the tempo, the key and the chords, and builds the players around the tune.
