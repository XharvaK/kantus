# Caribbean / Guitar: Sources and Datasets

## Real-player datasets covering Caribbean/Guitar (from `_datasets/datasets.jsonl`)

**None.** No row in `_datasets/datasets.jsonl` has `Caribbean/Guitar` in its `covers` array. The guitar rows in the file are GuitarSet (Rock, Singer-Songwriter, Bossa Nova, Jazz, Funk), GAPS (classical guitar) and EGDB (Rock, Pop, Metal); none of them contains a Jamaican or Eastern Caribbean skank, soca comp or zouk push. MDB Drums and the Global Grooves Rhythm Dataset cover the drum and percussion folders only.

This folder is therefore written without any measured Caribbean guitar timing or velocity. The rhythm placements come from the histories and from the recordings named in the cards; the voicings and the register split are written conventions for this bank, not measurements.

## Books, methods and references cited in `playbook.json`

- Steve Barrow and Peter Dalton, *The Rough Guide to Reggae*, 3rd ed. (2004). Style boundaries, era and section practice; supports `sections` at medium.
- Lloyd Bradley, *Bass Culture: When Reggae Was King* (2000). How the guitar skank divides the bar with the bass and the organ; supports `interplay` at medium.
- Ed Friedland, *Reggae Bass* (1998). The bass lock that the skank answers; supports `interplay` at medium.
- Heather Augustyn, *Ska: An Oral History* (2010). Ska era and the role of the offbeat guitar; supports `sections` at medium on the ska card.
- Peter Manuel with Michael Largey, *Caribbean Currents*, 3rd ed. (2016). Soca, calypso and zouk context; supports `sections` and `interplay` at medium.
- Donald R. Hill, *Calypso Calaloo* (1993). Calypso era and the two-and-four comp; supports `sections` at medium.
- Jocelyne Guilbault, *Zouk: World Music in the West Indies* (1993). The ti-bwa and the studio arrangement; supports `sections` and `interplay` at medium.
- Norman C. Stolzoff, *Wake the Town and Tell the People* (2000). Dancehall riddim construction; supports `sections` at medium.
- Sonjah Stanley Niaah, *Dancehall: From Slave Ship to Ghetto* (2010). Dancehall performance context; supports `interplay` at medium.
- Michael E. Veal, *Dub: Soundscapes and Shattered Songs in Jamaican Reggae* (2007). Dub as a mix practice and the space the guitar must leave; supports `sections` and `interplay` at medium.
- No dedicated Caribbean guitar method was found for the skank, the soca comp or the zouk push. Every card carries that note against `harmony`, and the dancehall card also carries it against `skeleton`, which is why those fields are `low`.

## Uncertainties and gaps

- **Voicings.** The bank uses R+5+8 as the fixed shape and avoids thirds because the test charts move between major and minor chords. A real ska or rocksteady guitarist voices the third and often uses two- or three-note shapes on the top strings; the exact inversions here are a written convention.
- **Ska.** The card assumes upstrokes on every offbeat 8th and a muted release. Some first-wave players use down-up strokes and a slightly longer chord; the 2-tone revival is tighter and brighter. No method fixes the stroke direction.
- **Rocksteady.** The two-step hold on beats 2 and 4 is a transcription of the records, not a rule. Some players release after one step; others let the chord ring into the next beat.
- **One-drop.** The dead note on the 'and' of 2 is optional and varies by player. The card keeps the skank on 2 and 4 and leaves beat 1 alone, which is the part all the sources agree on.
- **Rockers and steppers.** The push on the 'and' of 3 (rockers) and the double layer of accents and chops (steppers) are inferred from the records and from the rhythm-section descriptions. They are not taught in a method.
- **Dub.** The chord length and the delay are mix decisions. The card writes one long chord and one answer; a real dub guitar part may be a single chord for eight bars.
- **Dancehall.** Guitar is often absent from a digital riddim; when it appears it doubles a synth stab. There is no dedicated dancehall guitar method, so `skeleton` and `harmony` are low.
- **Soca and calypso.** The soca comp doubles the synth brass on the offbeats, and the calypso comp sits on 2 and 4. Both are band conventions; the sources describe the role rather than a single canonical part.
- **Zouk.** The push on the 'a' of every beat is the guitar version of the ti-bwa, but the records also use straight 8th comps and clean funk patterns. The card chooses the push because it is the most characteristic.
- **No measured feel.** There is no Caribbean guitar corpus in the bank. The velocity digits are structural accents, not measurements.
