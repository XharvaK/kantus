# Work with Magenta players

A Magenta player is a track whose part an AI model plays. It hears the rest of the song and follows the chord track.

**Three ways to a part:**

- **Written:** `live.write` makes the part for a section, the cycle or a range in the background, faster than playing it. This is the normal way for you.
- **Live:** `live.set` with `live: true` lets the player play along while the song runs. `live.keepLast` keeps what it just played. Two players can play live at once. The others wait.
- **Jam:** with the song stopped, `live.jam` lets players answer what Doc plays. `live.jamKeep` keeps the last seconds of it.

And what is in the song already can be played again: `live.playAs` turns a hum into a saxophone, a beatbox into a drum kit or a MIDI piano into a string quartet, with the same notes and timing.

Every part is a take on the player's track. A new one goes beside the old ones and never over them.

## Steps

1. `live.status`: which players there are, their styles, and whether Magenta is ready. If it isn't, set everything up anyway and say that the sound comes later.
2. Add who is missing: `live.create` for one player, `live.band` for several.
3. Say how to play, in words, with `style`. Then, if needed, the three controls that matter, one or two at a time and in small steps:
   - `follow`: how closely it answers what it hears.
   - `styleAmount`: how firmly it keeps to its style.
   - `variation`: how much it strays.
4. Choose whom it hears with `listensTo`. An empty list is the whole song and nearly always right. A bass that hears only the drums locks tighter.
5. For another style in one section, or a rest, use `live.sectionStyle`, or `live.arrange` for many at once.
6. `live.write` with `changed: true` writes just the bars that no longer fit, for one player or for all of them. A player that `live.band` made has written its part already.

## Good to know

- **Two versions to compare:** two `live.write` calls for the same place, each with its own `style`. The player's own style stays as it is.
- **A part that is not right:** change one thing in the style and write it again. The same words give a new idea too.
- **Who plays where:** `track.rest` silences any track in a section, recordings included, and a player then rests there too.
- **Another instrument, the same notes:** `live.playAs` with `as`: the instrument first, then how it is played ("cello, warm and slow"). The new track has that name, and the old regions fall silent unless `keepOriginal` is true. If it wanders off the tune, ask again with `closeness` near 0.8.
- **Notes from a part:** `live.toMidi`, for another instrument or to edit single notes.
- **A part that must stay exactly like this:** `live.freeze`.
- A player that is frozen, or rests in a section, writes nothing there.
