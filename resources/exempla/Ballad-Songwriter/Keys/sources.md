# Ballad-Songwriter / Keys: Sources and Datasets

## Real-Player Datasets Covering Ballad-Songwriter/Keys (from `_datasets/datasets.jsonl`)

1. **ATEPP (Automatically Transcribed Expressive Piano Performance)** (`https://zenodo.org/records/6927429`): 11,674 performances, about 1,000 hours, 49 pianists, 25 classical composers; transcribed by an algorithm from real piano audio; timing left unquantised; velocities are not real. Licence quoted from the row: "Creative Commons Attribution 4.0 International". The row marks commercial use as unclear because the MIDI files transcribe copyrighted commercial recordings.
2. **ASAP (Aligned Scores and Performances)** (`https://github.com/fosfrancesco/asap-dataset`): 1,067 MIDI performances (about 92 hours) aligned to 222 to 236 Western classical scores. Licence quoted from the row: "The dataset is made available under a Creative Commons Attribution Non-Commercial Share-Alike 4.0 (CC BY-NC-SA 4.0) license." Notes were played live on a MIDI instrument (Disklavier performances), timing unquantised, velocities real.
3. **Aria-MIDI** (`https://github.com/loubbrad/aria-midi`): 1,186,253 MIDI files (about 100,629 hours) of solo piano across genres including pop; transcribed by an algorithm from real solo-piano audio; timing left unquantised; velocities are not real. Licence quoted from the row: "Aria-MIDI is distributed with the CC-BY-NC-SA 4.0 license."
4. **MedleyDB 1.0 and 2.0** (`https://medleydb.weebly.com/description.html`): 196 multitrack songs with isolated studio stems, including piano and electric piano; played live in professional studios, no symbolic MIDI, so any note data has to be measured from the audio. Licence quoted from the row: "Each song in MedleyDB is available under a Creative Commons Attribution - NonCommercial - ShareAlike license, which allows the release of the audio and annotations for noncommercial purposes."

None of the four is a ballad-songwriter keyboard dataset: ATEPP and ASAP are classical piano, Aria-MIDI is unlabelled solo piano at scale, and MedleyDB is real band audio without MIDI. They support register and dynamic evidence for the piano, which is how they are cited in the cards, and nothing more.

## Books, Courses and References Cited in `playbook.json`

- Mark Harrison, *The Pop Piano Book* (1998)
- Jimmy Kachulis, *The Songwriter's Workshop: Harmony* (2004)
- Andrea Pejrolo and Richard DeRosa, *Acoustic and MIDI Orchestration for the Contemporary Composer* (2017)

## Uncertainties and Gaps

- **No ballad comping dataset.** Aria-MIDI contains pop solo piano, but it is not annotated by style, so no card claims it for comping rhythm; the card cites it for register only.
- **Classical piano is not ballad piano.** ATEPP and ASAP measure the piano's sustain, register and velocity behaviour on classical repertoire. They support `register` and `dynamics`, not the ballad comping figure, which is why `skeleton` rests on Harrison instead.
- **MedleyDB is audio only.** It shows how loud a piano sits against a voice in a real mix, so it is cited for `interplay`; it cannot show which inversion the player chose.
- **Few method books separate ballad from pop.** Harrison covers ballad comping, broken chords and voicings in one book, so the 6/8, waltz, folk and chamber-pop cards split the same evidence and several fields are `medium`.
- **Chamber-pop and folk** have no dedicated keyboard method; `variation` is `low` for both, and the cards carry a `No dedicated ... found` entry saying so.
- **Tempo ranges** are typical ranges from the reference recordings, not measurements.
