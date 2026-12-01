# Latin / Drums: Sources and Datasets

## Real-Player Datasets Covering Latin/Drums (from `_datasets/datasets.jsonl`)

1. **MDB Drums** (`https://github.com/CarlSouthall/MDBDrums`): 23 studio acoustic drum multitracks from MedleyDB (the Music Delta sessions), including Latin tracks among rock, country, disco, Caribbean, jazz, funk and pop. The notes were made by semi-automatic transcription with manual verification: onsets and six drum classes, plus 21 playing-technique subclasses, annotated from real recorded multitracks. Timing is left as played and there are no velocities. Licence: Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International License. The Latin subset is small (a few tracks), so it supports timing and density observations for the folder, not a style-by-style skeleton.

## Datasets That Cover the Genre but Not This Folder

- **IEMP Data Collection (Cuban Son and Salsa)** (`https://osf.io/37fws/`) and **Global Grooves Rhythm Dataset v1.0** (`https://zenodo.org/records/22058189`) cover Latin percussion, not the drum kit; they are listed in `Latin/Percussion` when that folder is built.

## Books, Courses, and References Cited in `playbook.json`

- Frank Malabe and Bob Weiner, *Afro-Cuban Rhythms for Drumset* (1990)
- Ed Uribe, *The Essence of Afro-Cuban Percussion and Drum Set* (1996)
- Tito Puente and Jim Payne, *Drumming with the Mambo King* (2000)
- Lincoln Goines and Robby Ameen, *Funkifying the Clave: Afro-Cuban Grooves for Bass and Drums* (1996)
- Rebecca Mauleon, *The Salsa Guidebook for Piano and Ensemble* (1993)
- iASO Records, *Bachata Breakdown: Percussion* (2013)
- Tim Cant, *How to make reggaeton*, Native Instruments tutorial (2019)

## Uncertainties and Gaps

- **The cascara is written in 2-3.** The two-bar version used in the figures follows the common timbale lesson version: the two-side bar has four strokes (the "and" of 1, beat 2, beat 3, beat 4) and the three-side bar has five (1, 2, the "and" of 2, the "and" of 3, the "and" of 4). Players vary it by region and tempo, and the 3-2 version is the same cycle started a bar later. The cards mark it high because the pattern is documented, but the exact variant is a choice, not the only answer.
- **Kit translation for merengue and cumbia.** Mapping the tambora's two hands and the guacharaca onto kick, snare and hat is a practical convention, not a tradition; no dedicated method for either on a drum kit was found, so those skeletons are marked low.
- **Bolero and tango on a kit.** Neither has a dedicated kit method in the sources found. The bolero triplet pulse and the tango marcato are documented in orchestration practice, so the cards are medium at best, and the interactions are marked low.
- **No real velocity data for Latin kit playing.** MDB Drums provides onsets without velocities, and the IEMP corpus is percussion rather than kit, so velocity shapes in the figures are idiomatic estimates, not measurements.
- **MDB Drums Latin subset size.** The dataset covers Latin but with a handful of tracks; it cannot support per-style statistics.
