# Metal / Voices: Sources and Datasets

## Real-Player Datasets Covering Metal/Voices (from `_datasets/datasets.jsonl`)

No row in `datasets.jsonl` has `Metal/Voices` in its `covers` list. The choir datasets (Dagstuhl ChoirSet and the Choral Singing Dataset) cover Cinematic/Voices and Ballad-Songwriter/Voices only; Saraga covers South-Asian/Voices. None of them records a metal singer, a gang shout or an extreme vocal.

Because there is no dataset for this folder, every card carries an explicit `No dedicated metal vocal transcription dataset found` source. The fields that rest on it (sections, harmony, interplay) are marked `low` on every card. Timing and velocity are not measured for this folder at all.

## Books, Methods and Recordings Cited in `playbook.json`

- Melissa Cross, *The Zen of Screaming* (2005): support for the scream and shout technique, breath support, vowel placement and vocal care. It is a general extreme-vocal method, not a metal style method, so it supports `skeleton` and `setup` at `medium` only.
- Ian Christe, *Sound of the Beast: The Complete Headbanging History of Heavy Metal* (2003): vocal roles and section shapes in doom, thrash, power and nu-metal.
- Albert Mudrian, *Choosing Death: The Improbable History of Death Metal and Grindcore* (2004): death and sludge vocal context.
- Daniel Ekeroth, *Swedish Death Metal* (2008): death and black-metal vocal context.
- Keith Kahn-Harris, *Extreme Metal: Music and Culture on the Edge* (2007): the black-metal, metalcore and djent contexts and the idea of the voice as a timbre.
- Jeff Wagner, *Mean Deviation: Four Decades of Progressive Heavy Metal* (2010): progressive-metal vocal roles and odd-meter phrasing.

The recordings named in each card are listening references, not transcriptions. No source audio, MIDI or note data is shipped with this folder.

## Uncertainties and Gaps

- **No metal vocal dataset at all.** Vowel shapes, entries, cut-offs and breath points are described from the named recordings and from Cross's technique, not measured from a corpus. Every card's sections, harmony and interplay fields are `low`.
- **The voice is not one instrument.** Doom uses a clean baritone or choir, death a guttural growl, black a high shriek, thrash a gang shout and power-metal a classically trained tenor. A single method cannot cover all of them; Cross covers the scream and shout end, not the clean classical end.
- **No measured pitch or timing.** The figures give rhythmic entries, not exact pitches or timings. The register line gives the working MIDI range after octave choice, not a measured tessitura.
- **Choir size and doubling.** The cards describe a small choir or a doubled solo voice; a real record may use a different number of voices, a different vowel or a different room. The figures are structural, not a fixed arrangement.
- **Lyrics and language are out of scope.** The folder describes vowel shape and delivery, not words; no lyrics are quoted or transcribed.
