# Metal / Drums: Sources and Datasets

## Real-Player Datasets Covering Metal/Drums (from `_datasets/datasets.jsonl`)

1. **The Lucerne Groove Library (2026 Expansion)** (`https://osf.io/sfwcg/`): 444 eight-bar Western popular music drum and bass excerpts, including metal, transcribed from audio by hand with manual microtiming onset measurement and reconstructed MIDI/WAV; Toni Bechtold et al., *Behavior Research Methods*, 2026; licence `not stated` on the OSF node.
2. **Lucerne Groove Research Library (Original 250 Drum Beats)** (`https://www.grooveresearch.ch/`): 250 eight-bar drum patterns from 50 drummers, including metal, transcribed from audio by hand with LARA spectrogram/oscillogram onset measurement (~3 ms); website terms forbid commercial use and redistribution.
3. **Drum Groove Timing Corpora** (`https://osf.io/3sejt/`): compiled onset timing tables from The Loop Loft studio loops, the Lucerne library and Groove MIDI Dataset, with style labels; CC BY 4.0.
4. **ADTOF** (`https://github.com/MZehren/ADTOF`): 359 hours of real-world music, including metal, with crowdsourced human drum charts aligned to recordings and automatically cleansed (5 classes, no velocities); Mickael Zehren et al., ISMIR 2021; CC BY-NC-SA 4.0.
5. **STAR Drums** (`https://zenodo.org/records/15690078`): automatically separated and transcribed real recordings resynthesized across 18 drum classes with estimated velocities; BSD 3-Clause for annotations and code, mixed per-track CC licences for audio.

All five provide drum *structure* for metal. None ships raw acoustic velocity curves, so the figures here describe placement and accent, and the real feel must come from the recordings.

## No-Dedicated Notes Cited in `playbook.json`

These are the exact gaps the cards name, with the styles that rest on them:

- doom-metal: no dedicated doom-metal drum method or dataset found; the half-time feel is drawn from recordings, not a method book.
- sludge: no dedicated sludge drum method or dataset found; the groove is documented in recordings and genre histories.
- black-metal: no dedicated black-metal drum method or dataset found beyond general extreme-metal blast technique; the cold production and wash come from recordings.
- power-metal: no dedicated power-metal drum method or dataset found; the gallop and double-kick vocabulary is covered by general extreme-metal methods.
- djent: no dedicated djent drum method or dataset found; the grouping practice is documented in interviews and recordings, not in a method book.
- nu-metal: no dedicated nu-metal drum method or dataset found; the groove is documented in recordings and genre histories.

## Books, Courses and References Cited in `playbook.json`

- Ian Christe, *Sound of the Beast: The Complete Headbanging History of Heavy Metal* (2003)
- Derek Roddy, *The Evolution of Blast Beats* (2007)
- Jason Bittner, *What Drives the Beat* (2008)
- Mike Portnoy, *Progressive Drum Concepts* (2004)
- Albert Mudrian, *Choosing Death: The Improbable History of Death Metal and Grindcore* (2004)
- Keith Kahn-Harris, *Extreme Metal: Music and Culture on the Edge* (2007)
- Jeff Wagner, *Mean Deviation: Four Decades of Progressive Heavy Metal* (2010)
- Mike Senior, *Mixing Secrets for the Small Studio* (2018)

## Uncertainties and Gaps

- **No dedicated method or dataset for doom-metal, sludge, djent, nu-metal or power-metal drums.** Those cards carry an explicit `No dedicated ... found` source, and every field resting on it is marked `low`. The metal coverage in the Lucerne and ADTOF datasets is genre-level, not subgenre-level, so it supports skeleton at `medium` only.
- **Blast-beat timing.** The open datasets label metal but do not publish blast-beat microtiming separately. Roddy's method supports the pattern; the feel (how far ahead the blast sits) still has to be measured from recordings.
- **Velocity.** ADTOF and the Lucerne corpora carry onsets and dynamics classes, not raw MIDI velocities, and STAR's velocities are estimated. No card claims measured velocities for this genre.
- **Odd meters.** Portnoy's method covers progressive odd-meter playing generally; the 4+4+6, 4+4+6+4+4 and 6+6+6+8 groupings used here are the brief's, not a transcription of any one recording.
