# Caribbean / Keys: Sources and Datasets

## Real-Player Datasets Covering Caribbean/Keys (from `_datasets/datasets.jsonl`)

**None.** No dataset in `_datasets/datasets.jsonl` has `Caribbean/Keys` in its `covers` array, and no dataset in the file contains isolated reggae organ, piano or skank performances at all. The only Caribbean rows are `Caribbean/Drums` (MDB Drums) and `Caribbean/Percussion` (Global Grooves Rhythm Dataset v1.0, round 2).

The brief's part 3 lists "reggae skank" as one of the wanted keyboard targets beyond pop piano. This folder is written without it: the skank figures come from the playing method below and from recordings, and no Caribbean keyboard timing or velocity is measured.

## Books, Courses, and References Cited in `playbook.json`

- Jimmy Peart, *How to Play Reggae Keyboard: A Complete Method for Mastering the Many Styles of Reggae Piano and Organ* (Hal Leonard, 1999, compiled by Ray Hitchins). The one dedicated playing method found for the skank and the bubble, and the reason ska, rocksteady and one drop carry `high` skeleton confidence, with rockers and steppers at `medium`.
- Lloyd Bradley, *Bass Culture: When Reggae Was King* (2000): how the Jamaican rhythm sections divided the bar between bass, skank and bubble.
- Steve Barrow and Peter Dalton, *The Rough Guide to Reggae* (3rd ed., 2004): style definitions, era and region.
- Michael E. Veal, *Dub: Soundscapes and Shattered Songs in Jamaican Reggae* (2007): dub as a mix practice, and the drop-outs the keys must leave room for.
- Norman C. Stolzoff, *Wake the Town and Tell the People: Dancehall Culture in Jamaica* (2000): the digital riddim and the role of the stab.
- Jocelyne Guilbault, *Zouk: World Music in the West Indies* (1993): the zouk synth layer and the ti-bwa grid.
- Heather Augustyn, *Ska: An Oral History* (2010): ska era and section practice.
- Donald R. Hill, *Calypso Calaloo: Early Carnival Music in Trinidad* (1993): calypso era and form.
- Peter Manuel with Michael Largey, *Caribbean Currents: Caribbean Music from Rumba to Reggae* (3rd ed., 2016): regional context.
- Mark Vail, *The Synthesizer* (2014): pad and stab sound design for the zouk card.
- Mick Berry and Jason Gianni, *The Drummer's Bible* (2nd ed., 2012): used only for the kick and skank lock.

## Uncertainties and Gaps

- **Dancehall, soca and calypso keys.** No dedicated keyboard method exists for these three. The cards carry a `No dedicated ... found` source and mark `skeleton` low; sections and harmony stay `medium` on the histories and on Peart's reggae material.
- **Dub arrangement.** The dub card marks `sections` low because its shape is a mixing decision, not a keyboard decision. Peart covers dub organ playing, which is why skeleton and harmony stay `medium`.
- **The register split.** LH MIDI 48-60 and RH 60-79 is a written convention for this bank, not a measured one. It places the skank above the bass and below the lead vocal, which is what the style asks for, but a real player's hands move more than the fixed split suggests.
- **Thirds.** The test charts move between major and minor chords inside one 8-bar phrase, so the fixed figures use R, 5, 8, 9, 6 and b7 and avoid thirds. A real keyboard player would voice the third where the chord is stable; the bank's chord-relative tokens cannot follow both qualities in a single repeated figure.
- **No velocity data.** The velocity digits are structural accents, not measurements. There is no Caribbean keyboard corpus in the bank to measure them against.
