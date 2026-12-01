# Celtic / Percussion: Sources and Datasets

## Real-Player Datasets Covering This Folder

**None.** `_datasets/datasets.jsonl` has 34 rows, and no row's `covers` array names `Celtic/Percussion` or any other Celtic folder. There is no bodhran, shaker or tambourine dataset in the bank to measure.

The nearest rows are percussion or acoustic-guitar corpora from other traditions, and none is used here as evidence of Celtic timing or velocity:

- **Global Grooves Rhythm Dataset v1.0** covers Balkan, MENA, African, Brazilian, Latin, Caribbean, World-Europe and South-Asian percussion, not Celtic.
- **Brazilian Rhythmic Instruments Dataset (BRID)**, **Uruguayan Candombe Drumming Dataset** and **IEMP Data Collection** cover Brazilian, Uruguayan, Cuban, Malian and Tunisian material, not Celtic.
- **GuitarSet**, **GAPS** and **EGDB** cover guitar, not percussion.
- **Dagstuhl ChoirSet** and **Choral Singing Dataset** cover voices, not percussion.

Because no dataset covers the folder, every digit in `figures.md` is a structural accent, not a measured performance. The dum, te and tek labels are a teaching abstraction; players differ in which 16th gets the ghost.

## Books and Methods the Cards Rely On

- Steafan Hannigan, *The Bodhran Book*, Ossian Publications, 1991. The main playing method for the bodhran: the dum, te and tek strokes, the roll, and dance-tune accompaniment. Supports `skeleton`, `dynamics` and `variation` at high confidence for reel, jig, slip-jig, slide, hornpipe, polka and march.
- Fintan Vallely (ed.), *The Companion to Irish Traditional Music*, Cork University Press, 1999. Reference entries on the session, accompaniment, the bodhran and the dance forms. Supports `sections`, `interplay` and `era_region` at medium confidence.
- Breandan Breathnach, *Folk Music and Dances of Ireland*, Mercier Press, 1971. The dance forms, phrase lengths and tune-part structure. Supports `phrase_ends` and `repetition` at medium confidence.
- Matt Cranitch, *The Irish Fiddle Book*, Ossian Publications, 1988. The melody-side ornaments (cuts, rolls and the phrase-end breath) that the bodhran and shaker must leave room for. Supports `variation` and `phrase_ends` for the hornpipe at medium confidence.
- Alastair J. Hardie, *The Caledonian Companion*, 1992, and J. Murray Neil, *The Scots Fiddle*, 1999. Scottish dance music, the strathspey snap and the march repertoire. They support `sections` at medium confidence; they are fiddle books, not bodhran methods.
- No dedicated strathspey bodhran method was found. The strathspey card's `skeleton` and `interplay` are `low`, and the no-dedicated note in that card lists only those two fields, as the citation rule requires.

## What I Am Unsure About, Per Style

- **reel:** the dum and tek placement is well documented, but the amount of shaker on a session reel is a band choice, not a rule. The bodhran core is high; the shaker lane is structural.
- **jig:** the 3+3 grouping and the dum-te-tek cell are clear. The tambourine's exact accent on the second pulse varies by player, so `sections` and `interplay` stay medium.
- **slip-jig:** Hannigan's method covers the 9/8, but no dedicated slip-jig study measures how much the third pulse is lifted. The card keeps the third dum strongest; `sections` stays medium.
- **slide:** the four-beat dum-te-te pattern is a session convention. Regional Sliabh Luachra players differ in how much they ghost the third 8th, so the figure is one common shape, not the only one.
- **hornpipe:** the long-short swing is written on the 16th-triplet grid. The exact ratio (2:1 or a little wider) is a player choice; the card gives the common 2:1.
- **polka:** the two-beat cell is clear, but the second-beat push is a feel that the digits can only approximate. `dynamics` describes the shape, not a measured curve.
- **strathspey:** no dedicated bodhran method or transcription was verified. The snap pattern is adapted from Scottish dance-band snare and kit practice described by Hardie and Neil. `skeleton` and `interplay` are `low`.
- **march:** the strong first beat and lighter second are documented in the tune literature, but a bodhran march is usually a pipe-band or ceili-band adaptation. `sections` stays medium.
- **All styles:** the shaker and tambourine lanes are second-layer session choices. No Celtic-specific method measures them, so they are written as structural support for the bodhran, not as a transcription.
