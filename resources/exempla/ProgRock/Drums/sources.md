# ProgRock / Drums: Sources and Datasets

## Real-Player Datasets Covering ProgRock/Drums (from `_datasets/datasets.jsonl`)

1. **ADTOF** (`https://github.com/MZehren/ADTOF`): 359 hours of real-world music annotated for 5 drum classes (available on request via Zenodo DOI 10.5281/zenodo.10084510). The notes were made by hand: crowdsourced rhythm-game drum charts aligned to real recordings, then automatically cleansed. Timing is left unquantised; velocities are not real. The creators are Mickael Zehren, Marco Alunno and Paolo Bientinesi (ISMIR 2021). Licence quote: "The content of this repository is licensed under a Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International License." Commercial use: no. Derived statistics publishable: yes for non-commercial research.

No other dataset in `_datasets/datasets.jsonl` lists `ProgRock/Drums` in its `covers` array. The Lucerne Groove Library, the Lucerne Groove Research Library, Drum Groove Timing Corpora, MDB Drums, IDMT-SMT-Drums and STAR Drums cover rock, pop, metal, funk and jazz drums but not the ProgRock folder. MedleyDB and MoisesDB are real multitrack audio but do not list ProgRock either.

## Books, Courses, and References Cited in `playbook.json`

- Dave Lewitt, *The Odd Time Drumming Book* (Hudson Music), grooves and etudes in 5/4, 7/4, 5/8, 7/8, 9/8, 11/8 and 13/8, with transcriptions of odd-meter recordings.
- Gavin Harrison, *Rhythmic Designs* (Hudson Music, 2010), 204 pages of note-for-note progressive drum transcriptions with commentary.
- Mike Portnoy, *Progressive Drum Concepts* (Hal Leonard, 2003), DVD and booklet covering odd time signatures, grooves and phrasing.
- Bill Bruford, *When in Doubt, Roll!* (1988; Foruli Classics reprint 2012), 18 notated Bruford recordings with commentary.
- Gary Chaffee, *Rhythm and Meter Patterns* (1994), odd rhythms, mixed meters and metric modulation.
- Stef Broks, *Polymath Drumbook*, polyrhythm method for prog rock, djent and math rock.
- Edward Macan, *Rocking the Classics* (1997), genre history used for the section shapes.

## Genre Context Cited in `genre.md`

- Paul Hegarty and Martin Halliwell, *Beyond and Before: Progressive Rock since the 1960s* (2011)

## Uncertainties and Gaps

- ADTOF labels only five drum classes (kick, snare, toms, hi-hat, cymbals), has no meter or grouping annotation, and does not provide velocities. It can confirm that a hit pattern exists in real prog recordings, not that a particular 2+2+3 grouping is being played.
- No open dataset measures odd-meter prog drumming with both onset timing and velocity. Feel and velocity in the figures come from the method books and from listening, not from a measured prog corpus.
- Math rock has no dedicated open drum dataset. The math-rock card rests on Chaffee, Broks and recorded practice, and its section shape is marked medium.
