# Rock / Bass: Sources and Datasets

## Real-Player Datasets Covering Rock/Bass (from `_datasets/datasets.jsonl`)

1. **The Lucerne Groove Library (2026 Expansion)** (`https://osf.io/sfwcg/`): 444 eight-bar Western popular music excerpts pairing drum patterns with simultaneous bass lines across pop, rock, funk, disco, soul and R&B, transcribed from audio by hand with manual microtiming onset measurements into MIDI/WAV/Reaper files; licence `not stated` on OSF.
2. **IDMT-SMT-Bass-Single-Track Dataset** (`https://zenodo.org/records/7544099`): 17 live-played electric bass lines across popular styles with aligned note onset and offset, pitch, string and fret, five plucking styles and six expression annotations; `Creative Commons Attribution Non Commercial No Derivatives 4.0 International`.
3. **IDMT-SMT-Bass Dataset (Single Notes)** (`https://zenodo.org/records/7188892`): about 4,300 live-recorded isolated electric bass single notes across fingerstyle, pick, muted and slap techniques, useful for timbre and articulation rather than continuous grooves; `Creative Commons Attribution Non Commercial No Derivatives 4.0 International`.
4. **MedleyDB 1.0 and 2.0** (`https://medleydb.weebly.com/description.html`): real studio multitrack audio stems including rock electric bass, with no symbolic MIDI; `Each song in MedleyDB is available under a Creative Commons Attribution - NonCommercial - ShareAlike license, which allows the release of the audio and annotations for noncommercial purposes.`
5. **MoisesDB** (`https://github.com/moises-ai/moises-db`): 240 real studio multitrack songs across 12 genres including rock, with isolated bass audio stems and no symbolic MIDI; `MoisesDB is distributed under the Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International License (CC BY-NC-SA 4.0).`

*(Note: no open, unquantised live-MIDI rock electric bass corpus with real velocities exists in `_datasets/`. The two IDMT bass sets and the Lucerne library are the closest available material, and the Lucerne bass lines are hand transcriptions rather than captured performance data.)*

## Books, Courses, and References Cited in `playbook.json`

- Ed Friedland, *Hal Leonard Bass Method Complete Edition* (1998)
- Ed Friedland, *Building Walking Bass Lines* (1995)
- Toni Bechtold, Rafael Jerjen, Florian Hoesl, Lorenz Kilchenmann and Olivier Senn, *The Lucerne Groove Library*, Behavior Research Methods (2026)
- Michael Azerrad, *Our Band Could Be Your Life* (2001)
- Andrea Pejrolo and Richard DeRosa, *Acoustic and MIDI Orchestration for the Contemporary Composer* (2017)

## Uncertainties and Gaps

- **No live-MIDI rock bass corpus**: there is no open, commercially usable, unquantised live-MIDI dataset of rock electric bassists. The Lucerne library supplies hand-transcribed bass lines with measured timing, but not raw velocities, and the IDMT sets are short isolated performances.
- **Garage-rock, punk, pop-punk, grunge, hard-rock, half-time rock and southern-rock sections**: no dedicated bass method covers the section behaviour of these idioms. Each card carries an explicit no-dedicated note, and every field resting on it is marked `low`; harmony and skeleton stay `high` only where Friedland supports them directly.
- **Post-rock**: no method or dataset covers post-rock bass pedals. The card is marked `low` for skeleton and sections, and the figures should be treated as a structural starting point rather than a measured idiom.
- **Tuning**: grunge and half-time cards allow down-tuning to D or drop D. The register figures use MIDI 28..50 (E1 to D3) for those cards so the written part stays inside the brief's bass range, with the low D read an octave below the written line when the instrument is tuned down.
