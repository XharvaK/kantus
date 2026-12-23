# Make a song from words

Doc describes a song or a mood ("something slow and warm for a rainy evening", "Balkan funk with a clarinet") and wants to hear it.

1. **Look first.** `state.summary` tells whether the song is empty and `live.status` whether Magenta is ready. In a song that has music already, add to it. Don't change its tempo, chords or sections unless Doc asks.
2. **Decide the song before you call anything:** tempo, key, four to eight sections with their bars, the chords of every section, and two to five players. A short song with a clear lift in the chorus beats a long one.
3. **Set it all up with one `live.band`:**
   - `players`: an `instrument`, or a `preset` from the list in `Commands/Magenta_Players.md` for everything else. Give each one a `style` of its own.
   - `feel`: the mood in a few words. Every player gets it.
   - `tempo`, and `sections` in order with `bars`. Sections are only made in a song that has none.
   - `chords`: bars from bar 1, split by `|`, such as `Dm7 | Bbmaj7 | Gm7 | A7 Dm7`. They are not repeated: write out all the bars, or add the later ones with `chord.add`.
4. **Give it a shape with one `live.arrange`,** right after: who rests in the intro (`tacet`), what changes in the chorus. If everybody plays all the time, nothing lifts.
5. **The band writes by itself,** drums first, then bass, then the rest, so each one hears what came before. What you arrange while it writes still counts. Call `live.write` only for one more take of a part.
6. **Answer** in one or two sentences: tempo, key, who plays, where it lifts.

## Changing it afterwards

- **Another key:** `song.transpose`. **Other chords:** `chord.write` over the old ones, or `chord.repeat` for the rest of the song.
- **Longer or shorter:** `bars.insert`, `bars.delete` and `bars.copy`, or the `section.*` commands for whole sections.
- **Something new in the chorus only:** `live.band` with `mode: add` and `onlyIn`, such as claps.
- **The way into a chorus:** `section.leadIn` on the section it leads into: `buildUp: -1` builds up over the two bars before it, `stop: 1` silences the last beat, and `playsThrough` names who plays on, such as the vocals. One or two in a song say more than one before every section.
- **An ending:** `level.fade` over the last four or eight bars.

Then one `live.write` with `changed: true` writes just the bars that no longer fit. Everything else stays as Doc knows it.

A good style is short and says instrument, playing and mood: `upright bass, long soft notes, late night`. Names of artists help less than words for the sound.

**From a hum or a voice memo** use `audio.songSketch` instead: it hears the tempo, the key and the chords, and builds the players around the tune.
