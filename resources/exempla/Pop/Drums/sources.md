# Pop / Drums: Sources and Datasets

## Real-Player Datasets Covering Pop/Drums (from `_datasets/datasets.jsonl`)

1. **The Lucerne Groove Library (2026 Expansion)** (`https://osf.io/sfwcg/`): 444 eight-bar popular music drum and bass excerpts transcribed from audio by hand with manual microtiming onset measurements; licence `not stated` on OSF.
2. **Lucerne Groove Research Library (Original 250 Drum Beats)** (`https://www.grooveresearch.ch/`): 250 eight-bar pop/rock/funk/soul/disco drum patterns transcribed from audio by hand with manual LARA timing measurements (~3 ms accuracy); strictly non-commercial / academic copyright terms.
3. **Drum Groove Timing Corpora** (`https://osf.io/3sejt/`): Compiled onset timing tables from The Loop Loft (real studio drum audio with automatic onset detection), Lucerne Groove Research Library (human annotation), and Groove MIDI Dataset (live e-kit MIDI); CC-By Attribution 4.0 International.
4. **MDB Drums** (`https://github.com/CarlSouthall/MDBDrums`): 23 studio acoustic drum multitracks from MedleyDB (including pop/rock/disco/funk) with semi-automatic and manually verified onset and technique subclass annotations; CC BY-NC-SA 4.0.
5. **IDMT-SMT-Drums Dataset** (`https://zenodo.org/records/7544164`): RealDrum acoustic kit loops plus WaveDrum/TechnoDrum loops with manual kick/snare/hi-hat onset annotations; CC BY-NC-ND 4.0.
6. **ADTOF** (`https://github.com/MZehren/ADTOF`): 359 hours of real-world music with crowdsourced human drum transcriptions (automatically cleansed, 5 classes, no velocities); CC BY-NC-SA 4.0.
7. **STAR Drums** (`https://zenodo.org/records/15690078`): Automatically separated and transcribed real recordings resynthesized across 18 drum classes with estimated velocities; BSD 3-Clause for annotations/code, mixed CC licences for audio.
8. **MedleyDB 1.0 and 2.0** (`https://medleydb.weebly.com/description.html`): Real studio multitrack audio stems across pop and other genres (no symbolic MIDI; audio stems suitable for onset measurement); CC BY-NC-SA 4.0.
9. **MoisesDB** (`https://github.com/moises-ai/moises-db`): 240 real studio multitrack songs across 12 genres including pop (isolated drum audio stems, no symbolic MIDI); CC BY-NC-SA 4.0.

*(Note: Groove MIDI Dataset and E-GMD also cover Pop drums and are already in use in Kantus, so they are skipped in `_datasets/` per brief.)*

## Books, Courses, and References Cited in `playbook.json`

- Tommy Igoe, *Groove Essentials 1.0* (2006)
- Rick Snoman, *Dance Music Manual* (4th ed., 2019)
- Mark Butler, *Unlocking the Groove: Rhythm, Meter, and Musical Design in Electronic Dance Music* (2006)
- Bobby Owsinski, *The Mixing Engineer's Handbook* (2017)
- Mike Senior, *Mixing Secrets for the Small Studio* (2018)
- Mark Vail, *The Synthesizer: A Comprehensive Guide to Understanding, Programming, Playing, and Recording the Ultimate Electronic Music Instrument* (2014)
- Andrea Pejrolo and Richard DeRosa, *Acoustic and MIDI Orchestration for the Contemporary Composer* (2017)
- John Seabrook, *The Song Machine: Inside the Hit Factory* (2015)
- Olivier Senn, Lorenz Kilchenmann, Toni Bechtold, and Florian Hoesl, *Groove in drum patterns as a function of both rhythmic properties and listeners' attitudes*, PLOS ONE (2018)

## Uncertainties and Gaps

- **K-pop, J-pop, and City-pop**: No dedicated real-player open MIDI dataset or English-language drum method book specifically covers modern K-pop, J-pop, or 1980s Tokyo city-pop drum grooves. The cards carry explicit no-dedicated notes, and every field that rests on one is marked `low`; fields still supported by general pop or production methods stay at `medium`.
- **Real velocity measurement**: Among commercially permissive datasets covering Pop/Drums (`Drum Groove Timing Corpora`), onset timing is provided without raw acoustic velocity curves.
