# Funk / Bass: Sources and Datasets

## Real-Player Datasets Covering Funk/Bass (from `_datasets/datasets.jsonl`)

1. **The Lucerne Groove Library (2026 Expansion)** (`https://osf.io/sfwcg/`): 444 eight-bar popular music drum and bass excerpts transcribed from audio by hand, with manually measured microtiming and reconstructed MIDI, WAV and Reaper files. Licence `not stated` on the OSF node.
2. **IDMT-SMT-Bass-Single-Track Dataset** (`https://zenodo.org/records/7544099`): 17 electric bass lines across several styles, played live on electric bass with aligned manual note, fretboard, plucking-style and expression annotations. CC BY-NC-ND 4.0.
3. **IDMT-SMT-Bass Dataset (Single Notes)** (`https://zenodo.org/records/7188892`): about 4,300 isolated single notes (about 3.6 hours) played live on three four-string basses and a fretless bass; single notes rather than continuous grooves. CC BY-NC-ND 4.0.
4. **MoisesDB** (`https://github.com/moises-ai/moises-db`): 240 real studio multitrack songs, including funk, with isolated bass audio stems and no symbolic MIDI; notes must be extracted from audio. CC BY-NC-SA 4.0.

## Books, Courses, and References Cited in `playbook.json`

- Allan Slutsky and Chuck Silverman, *The Funkmasters: The Great James Brown Rhythm Sections 1960-1973* (1997)
- Ed Friedland, *Slap Bass*
- Jon Liebman, *Funk Bass*
- Jaco Pastorius, *Modern Electric Bass*
- Mark Harrison, *The Pop Piano Book* (1995)
- Rickey Vincent, *Funk: The Music, the People, and the Rhythm of the One* (1996)
- Kip Lornell and Charles C. Stephenson Jr., *The Beat: Go-Go Music from Washington, D.C.* (2009)

## Uncertainties and Gaps

- **P-Funk, Minneapolis and go-go**: no dedicated bass method exists for these idioms in English. Each card carries an explicit no-dedicated note, and the fields that rest on it (skeleton, interplay) are marked `low`; sections stay `medium` where Vincent or Lornell supports the form.
- **Slap and thumb technique**: the IDMT single-note set documents plucking styles on isolated notes, not continuous slap grooves; no open dataset captures real slap bass lines with unquantised timing and real velocities outside the Lucerne excerpts.
- **MoisesDB** provides audio stems, not MIDI, so any timing or pitch measurement needs extraction and is not directly comparable to the hand-transcribed Lucerne lines.
- **The 70s-funk figures** follow the Funkmasters transcriptions in placement, not in exact notes; the cards describe the idiom, not a specific recorded line.
