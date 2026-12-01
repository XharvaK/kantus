# Caribbean / Bass: Sources and Datasets

## Real-Player Datasets Covering Caribbean/Bass (from `_datasets/datasets.jsonl`)

**None.** No dataset in `_datasets/datasets.jsonl` has `Caribbean/Bass` in its `covers` array. The closest coverage is `Caribbean/Drums` (MDB Drums), which records the kit and the bass relationship but no isolated bass notes, and `Caribbean/Percussion` (Global Grooves Rhythm Dataset v1.0), which is round 2 and percussion only.

This is the same gap the bank records in `_gaps.md`: there is no open, played electric bass dataset outside jazz. Every bass figure here is written from method books and records, and the timing and velocity of real players are not measured from a Caribbean bass corpus.

## Books, Courses, and References Cited in `playbook.json`

- Ed Friedland, *Reggae Bass* (Hal Leonard, Bass Builders, 1998). The only dedicated playing method for Jamaican bass found: it covers early ska, rock steady, roots reggae, dub, modern ska and dance hall. It is the reason ska, rocksteady, one drop, dub and dancehall carry `high` skeleton confidence, and the reason rockers and steppers can rest at `medium` on its roots-reggae material.
- Lloyd Bradley, *Bass Culture: When Reggae Was King* (2000): the bass as the lead voice, and how the Jamaican rhythm sections divided the bar.
- Steve Barrow and Peter Dalton, *The Rough Guide to Reggae* (3rd ed., 2004): style definitions, era and region.
- Michael E. Veal, *Dub: Soundscapes and Shattered Songs in Jamaican Reggae* (2007): dub as a mix practice and what it asks of the bass.
- Norman C. Stolzoff, *Wake the Town and Tell the People: Dancehall Culture in Jamaica* (2000): the digital riddim and the role of the bass loop.
- Jocelyne Guilbault, *Zouk: World Music in the West Indies* (1993): the zouk bass as the lead voice.
- Heather Augustyn, *Ska: An Oral History* (2010): ska era and section practice.
- Donald R. Hill, *Calypso Calaloo: Early Carnival Music in Trinidad* (1993): calypso era and form.
- Peter Manuel with Michael Largey, *Caribbean Currents: Caribbean Music from Rumba to Reggae* (3rd ed., 2016): regional context.
- Mick Berry and Jason Gianni, *The Drummer's Bible* (2nd ed., 2012): used only for the kick and bass lock, which is a drum source, not a bass method.

## Uncertainties and Gaps

- **Soca, calypso and zouk bass.** No dedicated bass method exists for these three in the material found. The cards carry a `No dedicated ... found` source and mark `skeleton` low; sections and harmony stay `medium` on the histories and on Friedland's Caribbean-adjacent material.
- **Rockers and steppers.** Friedland's roots reggae chapter covers the one-drop and its denser variants but does not name rockers or steppers separately. Both cards are `medium` for skeleton.
- **No measured bass data.** Nothing in the bank measures Caribbean bass timing or velocity. The velocity digits are structural accents, not measurements, and the `register` line is a written range, not a measured one.
- **Third-free hooks.** The test charts move between major and minor chords within the same 8 bars, so the one-drop and ska hooks avoid thirds and use R, 5, 8, b7 and 6. A real player would add the third where the chord is stable; the bank's degree tokens are chord-relative, and a fixed figure cannot follow both qualities bar by bar.
