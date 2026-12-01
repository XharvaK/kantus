# Metal / Lead: Sources and Datasets

## Real-Player Datasets Covering Metal/Lead (from `_datasets/datasets.jsonl`)

No row in `datasets.jsonl` has `Metal/Lead` in its `covers` list. EGDB covers Metal/Guitar, but its metal material is rhythm-guitar tablature and it does not label lead lines, so it is not counted as a Lead dataset here. The Weimar Jazz Database covers Jazz/Lead only.

Because there is no dataset for this folder, every card carries an explicit `No dedicated metal lead transcription dataset found` source. The field that rests on it (interplay) is marked `low` on every card. Timing and velocity are not measured for this folder at all.

## Books, Methods and Recordings Cited in `playbook.json`

- Troy Stetina, *Speed Mechanics for Lead Guitar* (1992): alternate picking, legato, string crossing, bending and vibrato. This is the only dedicated lead-guitar method cited and it supports `skeleton` and `harmony` at `medium`.
- Robert Walser, *Running with the Devil: Power, Gender, and Madness in Heavy Metal Music* (1993): the harmonic language and the role of the solo in the genre.
- Ian Christe, *Sound of the Beast: The Complete Headbanging History of Heavy Metal* (2003): style history and solo placement.
- Albert Mudrian, *Choosing Death: The Improbable History of Death Metal and Grindcore* (2004): death and sludge lead context.
- Daniel Ekeroth, *Swedish Death Metal* (2008): death and black-metal lead context.
- Keith Kahn-Harris, *Extreme Metal: Music and Culture on the Edge* (2007): extreme-metal context.
- Jeff Wagner, *Mean Deviation: Four Decades of Progressive Heavy Metal* (2010): odd-meter and progressive-metal lead practice.
- Mike Senior, *Mixing Secrets for the Small Studio* (2018): delay, reverb and the lead-guitar mix.

The recordings named in each card are listening references, not transcriptions. No source audio, MIDI or note data is shipped with this folder.

## Uncertainties and Gaps

- **No metal lead dataset.** There is no open corpus of transcribed metal lead guitar. The phrasing, target notes and bends are described from the named recordings and from Stetina's method, not measured. Every card's interplay field is `low`.
- **One method, many styles.** Stetina covers the mechanics of lead playing, not the style-specific language of doom, black, djent or nu-metal. Those cards mark sections and harmony `low` or `medium`; none claims a measured style profile.
- **Bends and vibrato are described, not encoded.** The figure grammar carries pitch and hold, not bend depth or vibrato rate. The cards name the bend target in words; the figures show the target note.
- **Odd meters.** The 4+4+6, 4+4+6+4+4 and 6+6+6+8 groupings are the brief's and `genre.md`'s. The lead lines follow those groupings but are not transcriptions of any recording.
- **The 8-bar test charts.** The lead line leaves out the flat third on the C, G and D bars so no minor third sits over a major chord; the minor quality of the Em bars is carried by the chord itself. This is a deliberate voice-leading choice, not a claim about every metal lead.
