# Caribbean / Voices: Sources and Datasets

## Real-player datasets covering Caribbean/Voices (from `_datasets/datasets.jsonl`)

**None.** No row in `_datasets/datasets.jsonl` has `Caribbean/Voices` in its `covers` array. The choir rows in the file are the Dagstuhl ChoirSet and the Choral Singing Dataset, both Western SATB repertoire, and Saraga covers Indian art-music voices; none of them contains Jamaican, Trinidadian or French Antillean backing vocals. There is no Caribbean vocal corpus in the bank with measured entry points, vowel lengths or intonation.

The folder is therefore written without measured vocal timing or velocity. The syllable shapes, section sizes and entry points come from the histories and from the recordings named in the cards; they are not measurements.

## Books, methods and references cited in `playbook.json`

- Steve Barrow and Peter Dalton, *The Rough Guide to Reggae*, 3rd ed. (2004). Style boundaries and the role of the backing group; supports `sections` at medium.
- Lloyd Bradley, *Bass Culture: When Reggae Was King* (2000). How the vocal sits against the rhythm section; supports `interplay` at medium.
- Heather Augustyn, *Ska: An Oral History* (2010). Ska era and the short group answer; supports `sections` at medium on the ska card.
- Peter Manuel with Michael Largey, *Caribbean Currents*, 3rd ed. (2016). Soca, calypso and zouk context; supports `sections` and `interplay` at medium.
- Donald R. Hill, *Calypso Calaloo* (1993). Calypso era and the call-and-response tag; supports `sections` at medium.
- Jocelyne Guilbault, *Zouk: World Music in the West Indies* (1993). The chorused group and the studio arrangement; supports `sections` and `interplay` at medium.
- Norman C. Stolzoff, *Wake the Town and Tell the People* (2000). Dancehall riddim construction and the deejay tag; supports `sections` at medium.
- Sonjah Stanley Niaah, *Dancehall: From Slave Ship to Ghetto* (2010). Dancehall performance context; supports `interplay` at medium.
- Michael E. Veal, *Dub: Soundscapes and Shattered Songs in Jamaican Reggae* (2007). Dub as a mix practice and the vocal fragment; supports `sections` at medium.
- Ed Friedland, *Reggae Bass* (1998). The bass lock that the group answers; supports `interplay` at medium on steppers.
- No dedicated Caribbean backing-vocal method was found for the syllable shapes, section size or entry points. Every card carries that note against `harmony`, and the dancehall card also carries it against `skeleton`, which is why those fields are `low`.

## Uncertainties and gaps

- **Syllables and language.** The cards name vowel shapes ('oh', 'ooh', 'ah', 'eh') rather than words. Jamaican Patois, Trinidadian English and French Antillean Creole have their own vowel colours and consonant drops; the bank cannot represent them, and the cards do not try.
- **Section size.** Ska and rocksteady groups range from a single tenor to a five-part choir; the cards choose three parts for ska and three for rocksteady. Soca and zouk often use four or more.
- **Voicings.** The bank uses R+5+8, R+5+8+9 and a single note, and avoids thirds because the test charts move between major and minor chords. Real arrangers voice the third and use close or spread harmony; the exact voicings here are a written convention.
- **Ska.** The short 'hey' answer is a common shape, not a rule. First-wave ska often uses a single shouting group, and the 2-tone revival uses a brighter, more staccato sound.
- **Rocksteady.** The long 'ooh' pad is a transcription of the records, not a rule; some groups sing words, and some records have no backing group at all.
- **One-drop and dub.** The group is an arrangement decision; the dub mix may remove it entirely or turn it into a delay tail. The cards write one fragment and say so.
- **Rockers and steppers.** The four-part cluster and the offbeat stabs are inferred from the records; no method states them. Steppers can be played with a single voice instead of a group.
- **Dancehall.** The shout is usually a deejay tag or a sampled group, not a sung harmony. There is no dedicated dancehall vocal method, so `skeleton` and `harmony` are low.
- **Soca and calypso.** The call-and-response chorus and the 'day-o' tag are band conventions. Trinidadian groups vary the vowel and the answer by band and by year.
- **Zouk.** The chorused four-part pad is a studio construction; a live group may sing straighter harmony. The card chooses the pad because it is the most characteristic.
- **No measured feel.** There is no Caribbean vocal corpus in the bank. The velocity digits are structural accents, not measurements.
