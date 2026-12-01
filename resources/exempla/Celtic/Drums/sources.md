# Celtic / Drums: Sources and Datasets

## Real-Player Datasets Covering Celtic/Drums (from `_datasets/datasets.jsonl`)

**None.** No dataset in `_datasets/datasets.jsonl` covers Celtic at all. The file has 34 rows, and none has a `covers` entry for Celtic/Drums, Celtic/Bass or Celtic/Keys. There is no Celtic drum, bodhran or dance-tune dataset in the bank to measure.

That means the figures in `figures.md` are structure only: the digits describe the intended accents (dum, tek, ghost), not measured timing or velocity. Feel has to come from the recordings listed in the cards, not from this folder.

## Books, Methods and Studies Cited in `playbook.json`

- Steafan Hannigan, *The Bodhran Book*, Ossian Publications, 1991. The main playing method for the bodhran: strokes, the dum and tek vocabulary, and dance-tune accompaniment. Supports skeleton, dynamics and variation for reel, jig, slip-jig, slide, hornpipe, polka and march.
- Fintan Vallely (ed.), *The Companion to Irish Traditional Music*, Cork University Press, 1999. Reference entries on the session, accompaniment, the bodhran and the dance forms. Supports sections, interplay and era_region.
- Breandan Breathnach, *Folk Music and Dances of Ireland*, Mercier Press, 1971. The dance forms, phrase lengths and the tune-part structure. Supports phrase_ends and sections.
- Matt Cranitch, *The Irish Fiddle Book*, Ossian Publications, 1988. The melody-side ornaments (cuts, rolls, the phrase-end breath) that the drummer has to leave room for. Supports variation and phrase_ends for reel, slide and hornpipe.
- Tomas O Canainn, *Traditional Music in Ireland*, Routledge and Kegan Paul, 1978. Traditional style, variation and the player's treatment of a repeat. Supports variation and repetition.
- J. Murray Neil, *The Scots Fiddle*, 1999. Scottish tune forms and the strathspey repertoire. Supports sections and phrase_ends for strathspey.
- Alastair J. Hardie, *The Caledonian Companion*, 1992. Scottish dance music, strathspeys and the dance-band setting. Supports variation and dynamics for strathspey.
- No dedicated strathspey bodhran method found; the pattern is adapted from the Scottish dance-band snare and kit practice described by Neil and Hardie. Supports skeleton for strathspey, which is why that field is `low`.

## Uncertainties and Gaps

- **No dataset.** There is no measured Celtic performance data in `_datasets`, so no digit in these figures is a transcription. The dum and tek labels are a teaching abstraction; players differ in which 16th gets the ghost.
- **Slip-jig and slide.** No dedicated slip-jig or slide bodhran study was verified. Both use the general stroke vocabulary from Hannigan; their skeletons are marked `medium`.
- **Strathspey.** It is Scottish, outside Hannigan's Irish scope, and no Scottish bodhran method was verified. Its skeleton is `low` and depends on the no-dedicated note above.
- **Regional variation.** Sliabh Luachra slides and polkas, Donegal reels and Clare jigs do not phrase identically. The cards describe the common session practice, not one county's style.
- **Accents only.** The velocity digits are structural accents, not measured dynamics; the tempo ranges are session ranges, not metronome markings.
