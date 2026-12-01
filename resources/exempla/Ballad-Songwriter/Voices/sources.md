# Ballad-Songwriter / Voices: Sources and Datasets

## Real-Player Datasets Covering Ballad-Songwriter/Voices (from `_datasets/datasets.jsonl`)

1. **Dagstuhl ChoirSet (DCS)** (`https://www.audiolabs-erlangen.de/resources/MIR/2020-DagstuhlChoirSet`): 81 takes, 55 minutes 30 seconds, 13 singers in an SATB choir and in quartets, two pieces plus intonation exercises. How the notes were made: "played/sung live a cappella; manual beat annotations plus DTW score-to-performance note alignment and automatic F0". Timing is unquantised; velocities are not real. Licence quoted from the row: "The data provided on this website is licensed under a Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International License." Commercial use is not allowed; derived statistics are publishable for non-commercial research.
2. **Choral Singing Dataset (CSD)** (`https://zenodo.org/records/2649950`): three a cappella SATB pieces sung by 16 singers, 48 individual tracks, about 7 minutes 14 seconds per mix. How the notes were made: "sung live by 16 choir singers; semi-synchronized MIDI, section note .lab annotations, and F0 extraction". Timing is unquantised; velocities are not real. Licence quoted from the row: "Creative Commons Attribution Non Commercial 4.0 International". Commercial use is not allowed; derived statistics are publishable for non-commercial research.

Both rows name `Ballad-Songwriter/Voices` in `covers`, and both are choral or classical repertoire rather than pop backing vocals. They support entry timing, intonation and register, which is how they are cited. They do not measure how a stack of three session singers balances against a lead voice, so `interplay` is never taken from them.

## Books and Teaching Material the Cards Rely On

- Anne Peckham, *The Contemporary Singer: Elements of Vocal Technique* (2000): breathing, vowel shape, entry and cut-off for contemporary backing singing.
- Richard Miller, *The Structure of Singing* (1986): registration and resonance, used for the close-harmony cards.
- Jimmy Kachulis, *The Songwriter's Workshop: Harmony* (2004): how harmony parts are voiced under a lead and where they enter.

## What I Am Unsure About, per Style

- **piano-ballad, acoustic-ballad, ballad-6-8, waltz-3-4, folk-singer-songwriter:** the entry point and vowel are idiomatic from the reference recordings, but no dataset measures the level of a backing stack against a lead. `interplay` is `low` on all five cards, each with a `No dedicated ... found` source saying so.
- **chamber-pop:** the written four-part writing is supported by arranging practice and by DCS for choral entry behaviour, but the balance with a rock-sized rhythm section is not documented. `interplay` is medium.
- **Choral data is not pop data:** DCS and CSD are used for register and entry timing only. Neither supports the ooh vowel, the microphone placement or the number of singers.
- **Choir size:** three to eight voices is a typical session stack, not a measured value.
