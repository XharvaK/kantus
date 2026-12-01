# Metal / Guitar: Sources and Datasets

## Real-Player Datasets Covering Metal/Guitar (from `_datasets/datasets.jsonl`)

1. **EGDB (Electric Guitar Database)** (`https://ss12f32v.github.io/Guitar-Transcription/`). Created by Yu-Hua Chen, Wen-Yi Hsiao, Tsu-Kuang Hsieh, Jyh-Shing Roger Jang and Yi-Hsuan Yang (Taiwan AI Labs, Academia Sinica, NTU), 2022. Size: 240 performed tablatures, 118 minutes per tone (6 amp renders, about 11.8 hours of audio). Genres: Rock, Pop, Metal; covers Rock/Guitar, Pop/Guitar and Metal/Guitar.
   - How the notes were made: played live on a hexaphonic electric guitar to a click track; automatic per-string onset detection was manually checked on all 240 recordings.
   - Timing is left as played (unquantised). Velocities are not real (the dataset carries note onsets and pitches, not measured dynamics).
   - Licence: `not stated` on the official page (quoted verbatim from `datasets.jsonl`). Commercial use is unknown and derived statistics need licence verification before commercial use.
   - What it supports here: the riff skeletons, string crossing and the fact that the lines are played by a human guitarist. It does not carry chord voicings, amp settings or velocities, so it does not support the dynamics field.

No other row in `datasets.jsonl` has `Metal/Guitar` in its `covers` list. MoisesDB covers Metal/Bass and the Lucerne and ADTOF corpora cover Metal/Drums, but neither covers this folder.

## Books, Methods and Recordings Cited in `playbook.json`

- Troy Stetina, *Speed Mechanics for Lead Guitar* (1992): right-hand control, alternate picking and palm-mute precision.
- Robert Walser, *Running with the Devil: Power, Gender, and Madness in Heavy Metal Music* (1993): power-chord construction and the harmonic language of the genre.
- Ian Christe, *Sound of the Beast: The Complete Headbanging History of Heavy Metal* (2003): style history and section shapes.
- Albert Mudrian, *Choosing Death: The Improbable History of Death Metal and Grindcore* (2004): the sludge/doom and death-metal intersection.
- Daniel Ekeroth, *Swedish Death Metal* (2008): death and black-metal guitar context.
- Keith Kahn-Harris, *Extreme Metal: Music and Culture on the Edge* (2007): the hardcore/metalcore and black-metal context.
- Jeff Wagner, *Mean Deviation: Four Decades of Progressive Heavy Metal* (2010): odd-meter and progressive-metal riff practice.
- Mike Senior, *Mixing Secrets for the Small Studio* (2018): gated and distorted guitar sound on record.

The recordings named in each card are the listening references, not transcriptions. No source audio, MIDI or note data is shipped with this folder.

## Uncertainties and Gaps

- **No dedicated guitar method for doom-metal, sludge, djent or nu-metal.** Those cards rest on the recordings named in the cards plus Walser, Mudrian, Wagner and Senior; their sections, harmony and interplay fields are marked `medium` or `low` accordingly.
- **EGDB is genre-level, not subgenre-level.** It covers Metal as one label and does not label doom, thrash, death, black, power, metalcore, djent, nu or progressive metal separately. The riff shapes here are drawn from the style descriptions in `genre.md` and the named recordings, not from an EGDB subgenre split.
- **No measured velocities.** EGDB has real onsets but no velocity annotation. The velocity lanes in `figures.md` are structural accents for Kantus, not measurements. Real feel still has to come from recordings.
- **Tunings.** Drop C, drop B, C standard and E standard are the usual working assumptions; a specific band may use another tuning. The register lines give the written MIDI range, not the sounding pitch after a drop tuning.
- **Odd meters.** The 4+4+6, 4+4+6+4+4 and 6+6+6+8 groupings are the brief's and `genre.md`'s, not a transcription of any one recording. The djent card keeps the 4/4 bar and describes the 3+3+3+3+4 motif inside it, as `genre.md` does.
- **Chord qualities in the 8-bar charts.** The guitar lane uses root-fifth power chords throughout, so the chart's major and minor qualities are carried by the bass, keys and vocal rather than by the guitar. This is deliberate and matches the genre's practice.
