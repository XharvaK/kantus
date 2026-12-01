# Soul-RnB / Drums: Sources and Datasets

## Real-Player Datasets Covering Soul-RnB/Drums (from `_datasets/datasets.jsonl`)

1. **The Lucerne Groove Library (2026 Expansion)** (`https://osf.io/sfwcg/`): 444 eight-bar popular-music drum and bass excerpts transcribed from audio by hand, with manual microtiming onset measurements and style labels including soul/R&B; licence `not stated` on the OSF node.
2. **Lucerne Groove Research Library (Original 250 Drum Beats)** (`https://www.grooveresearch.ch/`): 250 (252 revised) eight-bar drum patterns from 50 drummers across pop, rock, funk, soul, disco, hip-hop, metal and jazz, transcribed from audio by hand with LARA spectrogram/oscillogram onset measurement; strictly non-commercial copyright terms.
3. **Drum Groove Timing Corpora** (`https://osf.io/3sejt/`): compiled onset-timing tables from The Loop Loft studio loops (automatic onset detection on real audio), the Lucerne Groove Research Library (human annotation) and Groove MIDI Dataset (live electronic kit MIDI); CC-By Attribution 4.0 International.

All three are hand-annotated or human-measured timing sources. None carries real acoustic velocity, so velocity remains a notation layer here, not a measurement.

## Books, Courses and References Cited in `playbook.json`

- Zoro, *The Commandments of R&B Drumming: A Comprehensive Guide to Soul, Funk and Hip-Hop* (Alfred, 1998)
- Allan Slutsky, *Standing in the Shadows of Motown: The Life and Music of Legendary Bassist James Jamerson* (1989)
- Nick Rosaci, *Soul Fingers: The Music and Life of Legendary Bassist Donald "Duck" Dunn* (Hal Leonard, 2022)
- Mark Harrison, *The Pop Piano Book* (1995)
- Mark Harrison, *Modern Pop Keyboard* (Hal Leonard, 2016)
- Mark Levine, *The Jazz Piano Book* (1989)
- Rick Snoman, *Dance Music Manual* (4th ed., 2019)
- Mark Vail, *The Synthesizer* (2014)
- Bobby Owsinski, *The Mixing Engineer's Handbook* (2017)
- Mike Senior, *Mixing Secrets for the Small Studio* (2018)
- Olivier Senn, Lorenz Kilchenmann, Toni Bechtold and Florian Hoesl, *Groove in drum patterns as a function of both rhythmic properties and listeners' attitudes*, PLOS ONE 13(6), 2018
- Bechtold, Jerjen, Hoesl, Kilchenmann and Senn, *The Lucerne Groove Library*, Behavior Research Methods, 2026
- Hosken, Bechtold, Hoesl, Kilchenmann and Senn, *Drum Groove Corpora*, Empirical Musicology Review, 2022

## Uncertainties and Gaps

- **Contemporary R&B drums**: no dedicated method book or labelled dataset for the 2010s-and-later atmospheric style was found. The card says so explicitly and marks `sections` and `interplay` `low`; `skeleton` and `dynamics` stay `medium` because the half-time lineage and production texts support them indirectly.
- **Velocities**: the soul/R&B drum datasets measure onset timing, not acoustic velocity. Velocity patterns in `figures.md` are idiomatic structure, not measured performance.
- **Subgenre labels inside the datasets**: the Lucerne corpora label a broad Soul-RnB category, not Motown, Stax, Philly, new jack swing or neo-soul separately. The subgenre split in the cards rests on Zoro's historical chapters and the cited recordings.
- **Philly and new jack swing**: Zoro's book covers both eras as chapters, but no open dataset isolates either groove family, so their `sections` confidence is `medium` rather than `high`.
