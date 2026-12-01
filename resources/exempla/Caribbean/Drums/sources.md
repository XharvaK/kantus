# Caribbean / Drums: Sources and Datasets

## Real-Player Datasets Covering Caribbean/Drums (from `_datasets/datasets.jsonl`)

1. **MDB Drums** (`https://github.com/CarlSouthall/MDBDrums`): 23 studio acoustic drum multitracks from MedleyDB (Music Delta), with semi-automatic transcription with manual verification from real studio acoustic drum multitracks. 6 drum classes, 21 playing technique subclasses and onsets; 23 tracks, about 21 minutes, 7,994 onsets. Timing is left as played; velocities are not provided. Licence, quoted word for word from the project page: "The audio and annotation files are published under a Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International License." Commercial use: no. Derived statistics publishable: yes for non-commercial research.

This is the only dataset in `_datasets/datasets.jsonl` whose `covers` array names `Caribbean/Drums`. The Global Grooves Rhythm Dataset v1.0 covers `Caribbean/Percussion` only, so it is not used here.

## Books, Courses, and References Cited in `playbook.json`

- Mick Berry and Jason Gianni, *The Drummer's Bible: How to Play Every Drum Style from Afro-Cuban to Zydeco* (2nd ed., 2012), Caribbean chapter: calypso, soca, ska, reggae (one drop), rockers, steppers. This is the playing method behind the drum skeletons, and it is the reason ska, rocksteady, one drop, rockers, steppers, soca and calypso carry `high` skeleton confidence.
- Ed Friedland, *Reggae Bass* (Hal Leonard, Bass Builders, 1998): used for the bass and drum relationship, not for the drum patterns.
- Heather Augustyn, *Ska: An Oral History* (2010): era, scene and section practice for ska.
- Steve Barrow and Peter Dalton, *The Rough Guide to Reggae* (3rd ed., 2004): style definitions, era and region.
- Lloyd Bradley, *Bass Culture: When Reggae Was King* (2000): arrangement and interplay between the Jamaican rhythm sections.
- Michael E. Veal, *Dub: Soundscapes and Shattered Songs in Jamaican Reggae* (2007): dub as a mix practice and what it asks of the players.
- Norman C. Stolzoff, *Wake the Town and Tell the People: Dancehall Culture in Jamaica* (2000): dancehall riddim construction and the digital turn.
- Sonjah Stanley Niaah, *Dancehall: From Slave Ship to Ghetto* (2010): dancehall section and performance context.
- Jocelyne Guilbault, *Zouk: World Music in the West Indies* (1993): zouk rhythm section, ti-bwa and the studio-built arrangement.
- Donald R. Hill, *Calypso Calaloo: Early Carnival Music in Trinidad* (1993): calypso era and form.
- Peter Manuel with Michael Largey, *Caribbean Currents: Caribbean Music from Rumba to Reggae* (3rd ed., 2016): regional context across the ten styles.

## Uncertainties and Gaps

- **Dub, dancehall and zouk drums.** The Drummer's Bible has chapters for calypso, soca, ska, reggae one drop, rockers and steppers, but not for dub, dancehall or zouk. Those three cards carry an explicit `No dedicated ... found` source; the fields it supports are `low`. Dub's skeleton stays `medium` because its kit is the one-drop with a mix aesthetic, which the reggae chapter does cover; dancehall and zouk skeletons are `low`.
- **Velocities.** MDB Drums provides onsets and technique labels but no real velocity curves. The velocity digits in these figures are structural accents, not measured dynamics.
- **Rocksteady as a separate chapter.** The Drummer's Bible treats the slow rocksteady pulse inside its reggae material rather than as a separate chapter. The card marks skeleton `high` on that coverage and sections `medium`.
- **Calypso and soca kit vs percussion.** The iron, shaker and cowbell that carry the timeline in both styles belong to the Percussion folder (round 2). The drum cards here deliberately stay off those patterns, and say so.
