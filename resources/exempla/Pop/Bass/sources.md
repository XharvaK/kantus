# Pop / Bass: Sources and Datasets

## Real-Player Datasets Covering Pop/Bass (from `_datasets/datasets.jsonl`)

1. **The Lucerne Groove Library (2026 Expansion)** (`https://osf.io/sfwcg/`): 444 eight-bar Western popular music excerpts pairing drum patterns with simultaneous bass lines (including pop, rock, funk, disco, soul, R&B), hand-transcribed with manual onset timing measurements into MIDI/WAV/RPP; licence `not stated` on OSF.
2. **IDMT-SMT-Bass-Single-Track Dataset** (`https://zenodo.org/records/7544099`): 17 live-played electric bass lines across multiple popular styles with aligned note onset/offset, pitch, string/fret, 5 plucking styles, and 6 expression annotations; CC BY-NC-ND 4.0.
3. **IDMT-SMT-Bass Dataset (Single Notes)** (`https://zenodo.org/records/7188892`): ~4,300 live-recorded isolated electric bass single notes across fingerstyle, pick, muted, slap-thumb, slap-pluck, and expression techniques (timbre/articulation reference, not continuous grooves); CC BY-NC-ND 4.0.
4. **MedleyDB 1.0 and 2.0** (`https://medleydb.weebly.com/description.html`): Real studio multitrack audio stems including pop electric bass stems (no symbolic MIDI; audio stems suitable for pitch/onset analysis); CC BY-NC-SA 4.0.
5. **MoisesDB** (`https://github.com/moises-ai/moises-db`): 240 real studio multitrack songs across 12 genres including pop (isolated bass audio stems, no symbolic MIDI); CC BY-NC-SA 4.0.

## Books, Courses, and References Cited in `playbook.json`

- Ed Friedland, *Hal Leonard Bass Method Complete Edition* (1998)
- Ed Friedland, *Slap Bass* (1996)
- Rick Snoman, *Dance Music Manual* (4th ed., 2019)
- Mark Butler, *Unlocking the Groove* (2006)
- Mark Vail, *The Synthesizer* (2014)
- Mark Harrison, *The Pop Piano Book* (1995)
- Mike Senior, *Mixing Secrets for the Small Studio* (2018)
- Andrea Pejrolo and Richard DeRosa, *Acoustic and MIDI Orchestration for the Contemporary Composer* (2017)
- Toni A. Bechtold, Rafael Jerjen, Florian Hoesl, Lorenz Kilchenmann, and Olivier Senn, *The Lucerne Groove Library*, Behavior Research Methods (2026)

## Uncertainties and Gaps

- **No open live-MIDI pop electric bass corpus with real velocities**: There is currently no commercially usable, unquantised live-MIDI dataset of real human electric bassists playing modern pop, 80s pop, K-pop, J-pop, or city-pop.
- **K-pop, J-pop, and City-pop**: Dedicated English-language bass method books for these three idioms are sparse; confidence is marked `medium` or `low` where textbook grounding is indirect.
