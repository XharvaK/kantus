# Funk / Drums: Sources and Datasets

## Real-Player Datasets Covering Funk/Drums (from `_datasets/datasets.jsonl`)

1. **The Lucerne Groove Library (2026 Expansion)** (`https://osf.io/sfwcg/`): 444 eight-bar popular music drum and bass excerpts transcribed from audio by hand; expert musicians transcribed commercial recordings and measured microtiming onsets manually, then reconstructed MIDI, WAV and Reaper files. Licence `not stated` on the OSF node.
2. **Lucerne Groove Research Library (Original 250 Drum Beats)** (`https://www.grooveresearch.ch/`): 250 eight-bar drum patterns from 50 drummers, transcribed from audio by hand with manual LARA spectrogram and oscillogram onset measurement (about 3 ms accuracy) and four-level dynamic classification. Strictly non-commercial copyright terms.
3. **Drum Groove Timing Corpora** (`https://osf.io/3sejt/`): three compiled timing corpora, mixing human annotation (Lucerne), automatic onset detection on real studio drum audio (The Loop Loft) and live electronic-kit MIDI (Groove MIDI Dataset). CC BY 4.0.
4. **MDB Drums** (`https://github.com/CarlSouthall/MDBDrums`): 23 studio acoustic drum multitracks from MedleyDB, including funk, transcribed semi-automatically with manual verification of onsets and playing techniques. CC BY-NC-SA 4.0.
5. **STAR Drums** (`https://zenodo.org/records/15690078`): real recordings separated and transcribed by an algorithm into 18 drum classes, then resynthesized with virtual drums and estimated velocities. BSD 3-Clause for annotations and code; audio carries mixed Creative Commons licences.

*(Note: Groove MIDI Dataset and E-GMD also cover funk drums and are already in use in Kantus, so they are skipped in `_datasets/` per the brief.)*

## Books, Courses, and References Cited in `playbook.json`

- Allan Slutsky and Chuck Silverman, *The Funkmasters: The Great James Brown Rhythm Sections 1960-1973* (1997)
- Jim Payne, *Funk Drumming*
- Rick Latham, *Advanced Funk Studies* (1980)
- Tommy Igoe, *Groove Essentials 1.0* (2006)
- Mark Levine, *The Jazz Piano Book* (1989)
- Mark Vail, *The Synthesizer* (2014)
- Rickey Vincent, *Funk: The Music, the People, and the Rhythm of the One* (1996)
- Kip Lornell and Charles C. Stephenson Jr., *The Beat: Go-Go Music from Washington, D.C.* (2009)

## Uncertainties and Gaps

- **P-Funk, Minneapolis, go-go and boogie**: no dedicated drum method exists for these idioms in English. Each card carries an explicit no-dedicated note, and the fields that rest on it (skeleton, interplay) are marked `low`; sections stay `medium` where Vincent or Lornell supports the form.
- **Velocities**: the Lucerne, MDB and STAR datasets provide onset timing but not raw acoustic velocity curves; the velocity lanes in `figures.md` are written by hand for structure, not measured.
- **Go-go**: the style is documented mainly through recordings and the Lornell and Stephenson history; the triplet grid and the 6+6+6+6 grouping are a practical encoding of its swing, not a published transcription.
- **STAR Drums** is algorithmically transcribed and resynthesized, so its timing reflects the source audio but its drum identities and velocities are estimates.
