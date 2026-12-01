# Country / Drums: Sources and Datasets

## Real-Player Datasets Covering Country/Drums (from `_datasets/datasets.jsonl`)

1. **MDB Drums** (`https://github.com/CarlSouthall/MDBDrums`): 23 studio acoustic drum tracks, about 21 minutes and 7,994 onsets, drawn from the MedleyDB Music Delta sessions and including country. Notes were made by semi-automatic transcription with manual verification of real studio drum multitracks, keeping unquantised timing; annotations give 6 drum classes, 21 playing-technique subclasses (flam, drag, roll, rimshot) and onsets. Velocities are not supplied. Licence quote: "The audio and annotation files are published under a Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International License." Commercial use: no.

*(Note: MedleyDB and MoisesDB both record Country sessions, but their `covers` arrays name other folders rather than `Country/Drums`, so they are not listed as covering this folder. MDB Drums is the annotated subset of MedleyDB used here.)*

## Books, Courses, and References Cited in `playbook.json`

- Kennan Wylie with Gregg Bissonette, *Hal Leonard Drumset Method, Book 2* (2017), Lesson 17, "Country Drumming"
- Tim Carman, *The Shuffle Book, Volume 1* (Hudson Music, 2025), which covers country shuffle variations including the Ray Price beat
- Brandon Toews, *The Drummer's Toolbox: The Ultimate Guide to Learning 101 Drumming Styles* (Drumeo, 2019), country chapter
- Christian Dorn, "PAS Playlist: Train Beat", Percussive Arts Society (2023), `https://pas.org/pas-blog/pas-playlist-train-beat`

## Uncertainties and Gaps

- **Bluegrass**: no dedicated bluegrass drum-kit method exists, because the idiom has no drummer. The card describes the hired-kit fallback and is marked `low` on skeleton and interplay.
- **Americana and folk-rock**: no dedicated drum method for either style was found in English. Both cards rest on general country practice plus listening, and are marked `low` on skeleton and interplay.
- **Western swing**: no dedicated drum method covers the swing ride in a country context; the card is marked `medium` throughout and leans on the shuffle book and jazz-adjacent practice.
- **Velocities**: MDB Drums provides onsets and technique labels but not real acoustic velocity curves, so dynamics in these figures are structural, not measured.
