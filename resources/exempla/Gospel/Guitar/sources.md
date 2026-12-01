# Gospel / Guitar: Sources and Datasets

## Real-player datasets covering this folder

No row in `_datasets/datasets.jsonl` names `Gospel/Guitar` in its `covers` field, so this folder has no direct real-player dataset support. The guitar rows cover other folders:

- **GuitarSet** covers Rock, Ballad-Songwriter, Brazilian, Jazz and Funk guitar only.
- **GAPS (Guitar-Aligned Performance Scores)** covers Ballad-Songwriter and World-Europe guitar only.
- **EGDB (Electric Guitar Database)** covers Rock, Pop and Metal guitar only.
- **MedleyDB** and **MoisesDB** include guitar in their mixes but name only drums, bass, keys and synth folders in `covers`.

No gospel guitar performance with real timing and velocity exists in the bank. Every figure here is a structural idiom, not a measured performance.

## Books and teaching material the cards rely on

- Robert L. Stone, *Sacred Steel: Inside an African American Steel Guitar Tradition* (2010): the documented gospel lap-steel tradition behind the traditional-gospel card. It is a history and ethnography, so it supports `setup`, `skeleton` and `era_region` at medium confidence only.
- Ted Greene, *Chord Chemistry* (1971): voicing construction, add9 and 6/9 shapes, and register placement. Supports `harmony` and `register`.
- Anthony Heilbut, *The Gospel Sound: Good News and Bad Times* (1971): section behaviour and the role of the guitar in church and quartet settings; history, so at most medium.
- Horace Clarence Boyer, *How Sweet the Sound: The Golden Age of Gospel* (1995): quartet practice behind the quartet card; history, at most medium.
- No dedicated gospel guitar comping method was found. The placement of chops and answers is drawn from the Sacred Steel study, arranging practice and the recordings listed in the cards. The field that rests on this gap, `interplay`, is marked `low` in every card.

## What I am unsure about, per style

- **traditional-gospel:** the Sacred Steel tradition is documented, but the clean electric comp described here is a second, church-band practice that is not covered by one method. The two are related, not identical, so `interplay` is low.
- **quartet:** many quartet recordings have no guitar at all, and the ones that do vary between a single-note fill player and a chop player. The two-chop reading is a common modern reconstruction; `interplay` is low.
- **contemporary-gospel:** the ambient delay part is a production choice and is often doubled or replaced by a synth. `interplay` is low.
- **praise-break:** the muted 16th scratch is well attested in live recordings, but the exact accent map varies by player and by tempo. `interplay` is low.
- **gospel-shuffle:** the triplet chop is clearly audible on many 12/8 sides, but whether the chord holds through the third triplet or is cut after the second varies. The figures use the hold; `interplay` is low.
- **worship:** many worship bands use two or three guitarists and the part is a pad, not a riff. The card describes the smallest useful version; `interplay` is low.
- **All styles:** the figures write chord-relative degrees, so the third changes with the chord quality. A player reading the card must map 3 and b3 to the actual chord, never keep one shape through a minor bar.
