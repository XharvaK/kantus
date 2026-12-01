# Rock / Drums: Sources and Datasets

## Real-Player Datasets Covering Rock/Drums (from `_datasets/datasets.jsonl`)

1. **The Lucerne Groove Library (2026 Expansion)** (`https://osf.io/sfwcg/`): 444 eight-bar Western popular music excerpts pairing drum patterns with simultaneous bass lines, transcribed from audio by hand with manual microtiming onset measurements into MIDI/WAV/Reaper files; licence `not stated` on OSF.
2. **Lucerne Groove Research Library (Original 250 Drum Beats)** (`https://www.grooveresearch.ch/`): 250 eight-bar pop, rock, funk, soul, disco and jazz drum patterns transcribed from audio by hand with manual LARA onset measurement (~3 ms accuracy) and a 4-level dynamic classification; the site states `The entire contents of this website are protected by copyright.` and makes the material available for academic use.
3. **Drum Groove Timing Corpora** (`https://osf.io/3sejt/`): onset timing tables compiled from The Loop Loft (real studio drum audio with automatic onset detection), the Lucerne library (human annotation) and Groove MIDI Dataset (live e-kit MIDI); `CC-By Attribution 4.0 International`.
4. **MDB Drums** (`https://github.com/CarlSouthall/MDBDrums`): 23 real studio acoustic drum multitracks from MedleyDB with semi-automatic and manually verified onset and technique annotations; `The audio and annotation files are published under a Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International License.`
5. **IDMT-SMT-Drums Dataset** (`https://zenodo.org/records/7544164`): RealDrum acoustic kit loops played live with manual kick, snare and hi-hat onset annotations, plus WaveDrum and TechnoDrum sample loops; `Creative Commons Attribution Non Commercial No Derivatives 4.0 International`.
6. **ADTOF** (`https://github.com/MZehren/ADTOF`): 359 hours of real-world music with crowdsourced human drum transcriptions, automatically cleansed, 5 classes, no velocities; `The content of this repository is licensed under a Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International License.`
7. **STAR Drums** (`https://zenodo.org/records/15690078`): real recordings separated and automatically transcribed, then resynthesized across 18 drum classes with estimated velocities; `BSD 3-Clause "New" or "Revised" License` for annotations and code, mixed licences for audio.
8. **MedleyDB 1.0 and 2.0** (`https://medleydb.weebly.com/description.html`): real studio multitrack audio stems across rock and other genres, with no symbolic MIDI; `Each song in MedleyDB is available under a Creative Commons Attribution - NonCommercial - ShareAlike license, which allows the release of the audio and annotations for noncommercial purposes.`
9. **MoisesDB** (`https://github.com/moises-ai/moises-db`): 240 real studio multitrack songs across 12 genres including rock, with isolated drum audio stems and no symbolic MIDI; `MoisesDB is distributed under the Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International License (CC BY-NC-SA 4.0).`

*(Note: Groove MIDI Dataset and E-GMD also cover rock drums and are already in use in Kantus, so they are skipped in `_datasets/` per the brief.)*

## Books, Courses, and References Cited in `playbook.json`

- Tommy Igoe, *Groove Essentials 1.0* (2006)
- Tommy Igoe, *Groove Essentials 2.0* (2008)
- Jim Riley, *Survival Guide for the Modern Drummer* (2013)
- Bobby Owsinski, *The Mixing Engineer's Handbook* (2017)
- Mike Senior, *Mixing Secrets for the Small Studio* (2018)
- Mark Yarm, *Everybody Loves Our Town: An Oral History of Grunge* (2011)
- Michael Azerrad, *Our Band Could Be Your Life* (2001)
- Toni Bechtold, Rafael Jerjen, Florian Hoesl, Lorenz Kilchenmann and Olivier Senn, *The Lucerne Groove Library*, Behavior Research Methods (2026)
- Olivier Senn, Lorenz Kilchenmann, Toni Bechtold and Florian Hoesl, *Groove in drum patterns as a function of both rhythmic properties and listeners' attitudes*, PLOS ONE (2018)

## Uncertainties and Gaps

- **Garage-rock, pop-punk, grunge and post-rock**: no dedicated drum method covers these four idioms. Each card carries an explicit no-dedicated note where relevant, and every field that rests on it is marked `low`. Grunge and post-rock also rely partly on oral histories and recordings rather than on a playing method, so their section fields stay at `medium` or `low`.
- **Post-rock and half-time placement**: the "backbeat on 3" reading of half-time is a notation choice. Real recordings often place the snare slightly late; the figure here shows the structural position only, and the dataset is the place to measure the microtiming.
- **Real velocity measurement**: MDB Drums, IDMT-SMT-Drums and STAR Drums provide onset and some dynamic labels, but none of the commercially permissive rock datasets supplies full unquantised acoustic velocity curves for every hit. Velocities in the figures are structural accents, not measurements.
- **Tempo and style boundaries**: hard rock, alt-indie-rock and pop-punk overlap by design; the cards are split by arrangement behaviour (riff-locked, dry and melodic, pop section discipline) rather than by a clean historical line.
