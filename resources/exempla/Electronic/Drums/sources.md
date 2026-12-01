# Electronic / Drums: Sources and Datasets

## Real-Player Datasets Covering Electronic/Drums (from `_datasets/datasets.jsonl`)

1. **IDMT-SMT-Drums Dataset** (`https://zenodo.org/records/7544164`, Fraunhofer IDMT, 2023): 608 WAV files, about 2 hours 10 minutes. Three subsets: RealDrum (played live on acoustic kits, manually annotated), WaveDrum (sample-library loops, manually annotated) and TechnoDrum (drum-synth loops, manually annotated). The TechnoDrum and WaveDrum loops are the only open, annotated electronic drum material in the bank; annotations are kick, snare and hi-hat onsets in XML and SVL, with no velocities. Licence quoted from the record: "Creative Commons Attribution Non Commercial No Derivatives 4.0 International". Commercial use: no. Derived statistics: yes for non-commercial research. This folder cites it only for the four-on-the-floor family (house, techno, minimal, acid), where the loop onsets directly show kick, snare and hat placement; it does not support breakbeat, garage, dubstep or ambient figures.

No other dataset in `_datasets/datasets.jsonl` lists `Electronic/Drums` in its `covers` array. In particular there is no open dataset of played or programmed house, techno, garage, jungle or dubstep drum MIDI with velocities, so feel (timing and velocity) is not measured from real players for this folder.

## Books, Courses, and References Cited in `playbook.json`

- Mark J. Butler, *Unlocking the Groove: Rhythm, Meter, and Musical Design in Electronic Dance Music* (2006). Used as a transcription study of four-on-the-floor, breakbeat and two-step rhythm design.
- Rick Snoman, *Dance Music Manual* (4th ed., 2019). Used for arrangement, drops, breakdowns and sound design, not as a playing method.
- Dan Sicko, *Techno Rebels: The Renegades of Electronic Funk* (2nd ed., 2010). Used for era and section context in Detroit and Berlin techno.
- Simon Reynolds, *Energy Flash: A Journey Through Rave Music and Dance Culture* (2nd ed., 2012). Used for era and scene context across house, jungle, garage and dubstep.
- Michael Veal, *Dub: Soundscapes and Shattered Songs in Jamaican Reggae* (2007). Used for the dub space and sub-bass behaviour in jungle, trip-hop and dubstep.
- David Toop, *Ocean of Sound* (1995). Used for ambient and psychill section behaviour.
- Curtis Roads, *Microsound* (2001). Used for IDM and ambient texture and dynamics.
- Mark Vail, *The Synthesizer* (2014). Used for machine setup and synthwave timbre.
- Bobby Owsinski, *The Mixing Engineer's Handbook* (2017) and Mike Senior, *Mixing Secrets for the Small Studio* (2018). Used for kit balance and room sound only.

## Confidence Notes

- `high` on `skeleton` is used only where Butler's rhythm analysis or the IDMT techno loops support the kick, snare and hat placement directly: classic-house, techno, minimal, acid, electro, breakbeat, drum-and-bass, trance.
- Snoman is a production manual, so any field resting only on it is `medium` at most. Jungle, UK garage, dubstep, synthwave, trip-hop and downtempo are `medium` for that reason.
- IDM, psychill and ambient carry the explicit `No dedicated drum-programming method for this style found` source. `skeleton` and `interplay` rest on it and are marked `low`; `sections` stays `medium` because Toop or Roads supports the section behaviour.

## Uncertainties and Gaps

- **No played electronic drum MIDI with velocities.** Every electronic style here is either programmed or sampled, and no open corpus of human-performed house, techno, garage or jungle drum MIDI with microtiming and velocity exists in the bank.
- **UK garage grid.** The figures use the brief's 24-step `16th-triplet` grid, grouping `6+6+6+6`. Real 2-step records vary the shuffle amount bar to bar and often sit between the triplet and straight grid; the figures show placement only.
- **Dubstep half-time.** The figures keep a 4/4 bar with the backbeat on step 9, which is a structural representation of a feel usually described as 140 BPM felt at 70. Real tracks vary the kick placement around that spine.
- **Ambient.** There is no drum idiom; the three blocks show a possible soft pulse rather than a groove, and the card is marked low accordingly.
- **IDMT licence scope.** The dataset is non-commercial and no-derivatives; it is used here only to confirm onset placement, not to derive audio.
