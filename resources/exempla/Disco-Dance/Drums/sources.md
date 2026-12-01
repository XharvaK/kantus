# Disco-Dance / Drums: Sources and Datasets

## Real-Player Datasets Covering Disco-Dance/Drums (from `_datasets/datasets.jsonl`)

1. **The Lucerne Groove Library (2026 Expansion)** (`https://osf.io/sfwcg/`): 444 eight-bar drum and bass excerpts from popular music, including disco, transcribed from audio by hand by expert musicians with manual microtiming onset measurement and then reconstructed as MIDI, WAV and Reaper files; licence `not stated` on OSF.
2. **Lucerne Groove Research Library (Original 250 Drum Beats)** (`https://www.grooveresearch.ch/`): 250 eight-bar pop, rock, funk, soul and disco drum patterns from 50 drummers, transcribed from audio by hand with manual LARA spectrogram and oscillogram onset measurement; copyright terms permit study, teaching and research only and forbid commercial use.
3. **Drum Groove Timing Corpora** (`https://osf.io/3sejt/`): onset timing tables compiled from The Loop Loft studio drum audio with automatic onset detection, the Lucerne library with human annotation, and Groove MIDI Dataset with live electronic kit MIDI; CC-By Attribution 4.0 International.
4. **MDB Drums** (`https://github.com/CarlSouthall/MDBDrums`): 23 studio acoustic drum multitracks from MedleyDB, including disco, with semi-automatic transcription and manual verification of onsets and playing techniques; CC BY-NC-SA 4.0.

*(Note: Groove MIDI Dataset and E-GMD are already in use in Kantus, so they are skipped in `_datasets/` per brief.)*

## Books, Courses, and References Cited in `playbook.json`

- Peter Shapiro, *Turn the Beat Around: The Secret History of Disco* (2005)
- Alice Echols, *Hot Stuff: Disco and the Remaking of American Culture* (2010)
- Tim Lawrence, *Love Saves the Day* (2003)
- Rick Snoman, *Dance Music Manual* (4th ed., 2019)
- Mark Butler, *Unlocking the Groove: Rhythm, Meter, and Musical Design in Electronic Dance Music* (2006)
- Mark Vail, *The Synthesizer* (2014)
- Simon Reynolds, *Energy Flash* (1998)
- Simon Reynolds, *Rip It Up and Start Again* (2005)
- John Seabrook, *The Song Machine* (2015)
- Bill Brewster and Frank Broughton, *Last Night a DJ Saved My Life* (1999)
- Ben Cardew, *Daft Punk's Discovery: The Future Unfurled* (2021)
- Olivier Senn, Lorenz Kilchenmann, Toni Bechtold and Florian Hoesl, "Groove in drum patterns as a function of both rhythmic properties and listeners' attitudes", PLOS ONE (2018)

## Uncertainties and Gaps

- **No dedicated drum method for hi-nrg, Italo-disco, Eurodance, nu-disco or French touch.** These cards carry an explicit no-dedicated note and mark the fields that rest on it `low`. Sections stay `medium` where dance-production manuals and genre histories support the arrangement.
- **Philadelphian disco feel.** The Lucerne library transcribes disco patterns but does not label a Philadelphia subset, so the Philly ghost-note and hat-wash detail is supported by the recordings and by Shapiro and Echols, not by a measured corpus. The variation and phrase-end fields are `low`.
- **Velocities.** All four datasets provide onset timing without raw acoustic velocity curves, so the velocity numbers in the figures are structural accents, not measured dynamics.
