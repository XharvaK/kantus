# Caribbean / Horns: Sources and Datasets

## Real-player datasets covering Caribbean/Horns (from `_datasets/datasets.jsonl`)

**None.** No row in `_datasets/datasets.jsonl` has `Caribbean/Horns` in its `covers` array, and no row contains isolated trumpet, saxophone or trombone performances from Jamaican or Eastern Caribbean music. The horn rows in the file are the Weimar Jazz Database and the Charlie Parker Aligned Digital Omnibook, both jazz, and neither covers this folder.

The folder is therefore written without measured Caribbean horn timing, breath or velocity. The section sizes, phrase lengths and register splits come from the histories and from the recordings named in the cards; they are not measurements.

## Books, methods and references cited in `playbook.json`

- Steve Barrow and Peter Dalton, *The Rough Guide to Reggae*, 3rd ed. (2004). Style boundaries and the role of the horn section; supports `sections` at medium.
- Lloyd Bradley, *Bass Culture: When Reggae Was King* (2000). How the horn answer fits the rhythm-section division; supports `interplay` at medium.
- Heather Augustyn, *Ska: An Oral History* (2010). Ska era and the two-bar horn answer; supports `sections` at medium on the ska card.
- Peter Manuel with Michael Largey, *Caribbean Currents*, 3rd ed. (2016). Soca, calypso and zouk context; supports `sections` and `interplay` at medium.
- Donald R. Hill, *Calypso Calaloo* (1993). Calypso era and the written tag; supports `sections` at medium.
- Jocelyne Guilbault, *Zouk: World Music in the West Indies* (1993). The synth-brass layer and the ti-bwa; supports `sections` and `interplay` at medium.
- Norman C. Stolzoff, *Wake the Town and Tell the People* (2000). Dancehall riddim construction and the sampled stab; supports `sections` at medium.
- Sonjah Stanley Niaah, *Dancehall: From Slave Ship to Ghetto* (2010). Dancehall performance context; supports `interplay` at medium.
- Michael E. Veal, *Dub: Soundscapes and Shattered Songs in Jamaican Reggae* (2007). Dub as a mix practice and the horn fragment; supports `sections` at medium.
- Mick Berry and Jason Gianni, *The Drummer's Bible*, 2nd ed. (2012), Caribbean chapter. Used only for the soca tempo and section shape, not for horn writing.
- No dedicated Caribbean horn-section method was found for the two-, three- or four-part voicings, the mute choices or the breath patterns. Every card carries that note against `harmony`, and the dancehall card also carries it against `skeleton`, which is why those fields are `low`.

## Uncertainties and gaps

- **Section size.** Ska and rocksteady sections range from two to five players; the cards choose three for ska and two or three for rocksteady. A real band may use a single tenor, or a full five-part section with two trumpets.
- **Voicings.** The bank uses R+5+8, R+5 and R+5+8+9 and avoids thirds because the test charts move between major and minor chords. Real horn arrangers voice the third and use close or drop-2 spreads; the exact voicings here are a written convention.
- **Ska.** The two-bar answer is a common shape, not a rule. First-wave ska horn lines are often through-composed riffs, and the 2-tone revival uses shorter, punchier stabs.
- **Rocksteady.** The section is often only a tenor and a trombone, and the answers are softer and more melodic than the card's two-step holds.
- **One-drop and dub.** The horn part is an arrangement decision; some records have no horns at all, and the dub mix may remove them entirely. The cards write one fragment and say so.
- **Rockers and steppers.** The offbeat stabs are inferred from the records; no method states them. Steppers can be played with synth brass instead of a live section.
- **Dancehall.** The stab is usually a synth or a sample, not a live section. There is no dedicated dancehall horn method, so `skeleton` and `harmony` are low.
- **Soca and calypso.** The soca cluster and the calypso tag are band conventions. Trinidadian sections vary the voicing and the rhythm by band and by year.
- **Zouk.** The synth-brass push is a studio construction; a live section may play straight 8th stabs instead. The card chooses the push because it is the most characteristic.
- **No measured feel.** There is no Caribbean horn corpus in the bank. The velocity digits are structural accents, not measurements.
