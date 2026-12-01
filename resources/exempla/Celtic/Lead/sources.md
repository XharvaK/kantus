# Celtic / Lead: Sources and Datasets

## Real-Player Datasets Covering This Folder

**None.** No row in `_datasets/datasets.jsonl` has `Celtic/Lead` in its `covers` array, and no row names Celtic. The melodic corpora in the bank are from other traditions:

- **Weimar Jazz Database**, **Charlie Parker Aligned Digital Omnibook** and **PiJAMA** cover jazz melody and improvisation, not Celtic dance tunes.
- **Saraga** covers South-Asian melody, not Celtic.
- **Dagstuhl ChoirSet** and **Choral Singing Dataset** cover voices, not fiddle, flute or whistle.
- **MedleyDB** and **MoisesDB** contain real audio with fiddle-like sources in some songs, but their `covers` arrays do not name Celtic/Lead. They are adjacent audio, not coverage.

Because no dataset covers the folder, no ornament or timing here is measured. The figures are original melodic cells in the idiom; the recordings in the cards are the listening reference for feel.

## Books and Teaching Material the Cards Rely On

- Matt Cranitch, *The Irish Fiddle Book*, Ossian Publications, 1988. A dedicated Irish fiddle method: bowing, cuts, rolls, turns and the shape of a dance-tune phrase. Supports `skeleton`, `harmony`, `variation` and `phrase_ends` at high confidence.
- Geraldine Cotter, *Traditional Irish Tin Whistle Tutor*, Ossian Publications, 1983. A dedicated whistle method with chapters on the reel, hornpipe, jig, slip jig, polka and march, plus the cut, the casadh and the roll. Supports `skeleton`, `harmony` and `variation` at high confidence.
- J. Murray Neil, *The Scots Fiddle*, 1999. Scottish fiddle repertoire, the strathspey snap and the dance setting. Supports the strathspey card's `skeleton`, `harmony` and `variation` at high confidence.
- Alastair J. Hardie, *The Caledonian Companion*, 1992. Scottish dance music and the strathspey setting. Supports `sections` and `phrase_ends` at medium confidence.
- Fintan Vallely (ed.), *The Companion to Irish Traditional Music*, Cork University Press, 1999. The session, regional styles and the accompaniment roles. Supports `sections`, `interplay` and `era_region` at medium confidence.

## What I Am Unsure About, Per Style

- **reel:** the 8th-note surface and the cadence turn are supported, but the exact roll placement differs by region and player. The card gives one common shape; `sections` is medium.
- **jig:** the 3+3 grouping and the roll on the pulse are documented. The amount of 16th ornament inside the pulse varies; the figure keeps it light.
- **slip-jig:** the long three-pulse line is clear, but no method measures how a player shapes the third pulse. The card's peak and cadence are one idiomatic reading.
- **slide:** the fast 8th run is supported by the Sliabh Luachra repertoire, but the amount of ornament at 128 to 148 BPM is a player choice. The figure is deliberately plain.
- **hornpipe:** the long-short pair is written on the triplet grid. The exact swing ratio is a feel; the card uses the common 2:1.
- **polka:** the two-beat line is simple and well documented, but the phrase-end breath varies. `interplay` is medium.
- **strathspey:** the snap is supported by Neil and Hardie. The card is Scottish, not Irish; the ornaments follow the Scottish fiddle tradition, not Cranitch's Irish one.
- **march:** a march is often led by pipes, and pipe ornament (crans) is not covered by the fiddle or whistle methods. The card's line is written for fiddle, flute or accordion; a piper would add crans.
- **All styles:** the figures are original cells, not transcriptions of any named tune. High confidence is for the method-backed scale, phrasing and ornament vocabulary, not for measured timing.
- **Region:** Donegal, Sligo, Clare and Sliabh Luachra players phrase differently. The cards describe common session practice, not one county's style.
