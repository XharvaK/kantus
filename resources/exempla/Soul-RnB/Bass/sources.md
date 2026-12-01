# Soul-RnB / Bass: Sources and Datasets

## Real-Player Datasets Covering Soul-RnB/Bass (from `_datasets/datasets.jsonl`)

1. **The Lucerne Groove Library (2026 Expansion)** (`https://osf.io/sfwcg/`): 444 eight-bar excerpts with simultaneous drum patterns and bass lines, transcribed from audio by hand with manual microtiming onset measurements; the bass lines are expert reconstructions rather than raw MIDI performances; licence `not stated` on the OSF node.
2. **MoisesDB** (`https://github.com/moises-ai/moises-db`): 240 real studio multitrack songs across 12 genres including soul/R&B, with isolated bass audio stems and no symbolic MIDI; CC BY-NC-SA 4.0.

The first gives hand-measured timing and note choice; the second gives real bass audio for onset and pitch measurement. Neither carries symbolic velocity, so velocity here is notation, not measurement.

## Books, Courses and References Cited in `playbook.json`

- Allan Slutsky, *Standing in the Shadows of Motown: The Life and Music of Legendary Bassist James Jamerson* (1989)
- Nick Rosaci, *Soul Fingers: The Music and Life of Legendary Bassist Donald "Duck" Dunn* (Hal Leonard, 2022)
- Zoro, *The Commandments of R&B Drumming: A Comprehensive Guide to Soul, Funk and Hip-Hop* (Alfred, 1998)
- Mark Harrison, *The Pop Piano Book* (1995)
- Mark Harrison, *Modern Pop Keyboard* (Hal Leonard, 2016)
- Mark Levine, *The Jazz Piano Book* (1989)
- Rick Snoman, *Dance Music Manual* (4th ed., 2019)
- Mike Senior, *Mixing Secrets for the Small Studio* (2018)
- Bechtold, Jerjen, Hoesl, Kilchenmann and Senn, *The Lucerne Groove Library*, Behavior Research Methods, 2026
- Hosken, Bechtold, Hoesl, Kilchenmann and Senn, *Drum Groove Corpora*, Empirical Musicology Review, 2022
- Pereira, Araujo, Korzeniowski and Vogl, *MoisesDB: A Dataset for Source Separation Beyond 4-Stems*, ISMIR 2023

## Uncertainties and Gaps

- **Philadelphia, soul-ballad, new jack swing and contemporary R&B bass**: no dedicated bass method or labelled dataset was found for these four. Each card carries an explicit no-dedicated note, and every field that rests on it is marked `low`.
- **Motown and Stax**: the two strongest cards rest on dedicated transcription books (Slutsky for Jamerson, Rosaci for Duck Dunn), which is why `skeleton` and `harmony` are `high` there.
- **Slides and ghost notes**: neither dataset encodes articulation. Slurs written as `~` and dead notes as `x` are idiomatic notation, not measured events.
- **Synth bass doubling**: contemporary and 90s R&B often layer a synth under the electric bass. The figures show one lane; the doubling is a production choice, not a separate figure.
