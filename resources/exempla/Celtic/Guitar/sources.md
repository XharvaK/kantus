# Celtic / Guitar: Sources and Datasets

## Real-Player Datasets Covering This Folder

**None.** No row in `_datasets/datasets.jsonl` has `Celtic/Guitar` in its `covers` array, and no row names Celtic at all. The guitar corpora in the bank are from other traditions:

- **GuitarSet** covers Rock, Ballad-Songwriter, Brazilian, Jazz and Funk guitar, not Celtic.
- **GAPS (Guitar-Aligned Performance Scores)** covers Ballad-Songwriter and World-Europe guitar, not Celtic.
- **EGDB (Electric Guitar Database)** covers Rock, Pop and Metal guitar, not Celtic.
- **MedleyDB** and **MoisesDB** contain real audio stems with guitar, but their `covers` arrays do not name Celtic/Guitar. They are adjacent audio, not coverage.

Because no dataset covers the folder, no figure here is claimed as measured. The digits are structural accents and chord placements; timing and velocity feel must come from the recordings listed in the cards.

## Books and Teaching Material the Cards Rely On

- Sarah McQuaid, *The Irish DADGAD Guitar Book*, Ossian Publications, 1995. A dedicated method for Irish DADGAD tuning: chord shapes, scales, drones and backing traditional tunes. Supports `skeleton`, `harmony`, `variation` and `setup` at high confidence for reel, jig, slip-jig, slide, hornpipe and polka.
- Fintan Vallely (ed.), *The Companion to Irish Traditional Music*, Cork University Press, 1999. The session, the accompaniment role and the dance forms. Supports `sections`, `interplay` and `era_region` at medium confidence.
- Alastair J. Hardie, *The Caledonian Companion*, 1992, and J. Murray Neil, *The Scots Fiddle*, 1999. The strathspey snap and the Scottish dance setting. They support `sections` and `harmony` at medium confidence, not guitar technique.
- No dedicated strathspey rhythm-guitar method was found. The strathspey card's `skeleton` and `interplay` are `low`, and its no-dedicated note lists only those fields.
- The march card stays at medium for `skeleton` because McQuaid's method covers the DADGAD grip but not a march-specific accompaniment chapter.

## What I Am Unsure About, Per Style

- **reel:** the offbeat placement and the dead-string mute are common, but the exact amount of ring is a player choice. The card describes a dry session sound; a player in a large hall may let the chords ring longer.
- **jig:** the dum-cha-cha shape is clear, but whether the third 8th of each pulse is chorded or left empty varies. The figure chords it; some players leave it to the fiddle.
- **slip-jig:** the long holds are idiomatic, but the third-pulse voicing is an arrangement choice. `harmony` is high for the chord vocabulary, not for one fixed shape.
- **slide:** at 128 to 148 BPM the guitar often simplifies to one chord per beat. The card's two-stroke beat is one common solution, not the only one.
- **hornpipe:** the long-short pair is a bowing and picking feel; the card writes it on the triplet grid. A player may swing it slightly wider than 2:1.
- **polka:** the offbeat chord is short and the third 8th is silent. How much the second beat pushes is a feel the digits only approximate.
- **strathspey:** no dedicated strathspey guitar method was verified. The snap is adapted from Hardie and Neil; the DADGAD grip is from McQuaid. `skeleton` and `interplay` are `low`.
- **march:** the broad grip and lighter second beat are drawn from the tune literature and McQuaid's general method. No march-specific guitar chapter was verified, so `skeleton` is medium.
- **All styles:** DADGAD is not the only tuning used. The figures are chord-relative, so a standard-tuning player can play the same shapes in the same register; the open-string drones are the DADGAD part.
- **Bouzouki:** the bouzouki is at least as common as the guitar in Irish bands. This folder is Guitar; where a band uses bouzouki, the same offbeat role applies but the octave and string pairs differ.
