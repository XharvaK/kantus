# Celtic / Bass: Sources and Datasets

## Real-Player Datasets Covering Celtic/Bass (from `_datasets/datasets.jsonl`)

**None.** No dataset in `_datasets/datasets.jsonl` covers Celtic at all. The file has 34 rows, and none has a `covers` entry for Celtic/Drums, Celtic/Bass or Celtic/Keys. There is no Celtic bass dataset, played or programmed, in the bank.

That means the figures in `figures.md` are structure only: the tokens describe roots, fifths, octaves, dead notes and approaches, not measured timing or velocity. Feel has to come from the recordings listed in the cards, not from this folder.

## Books, Methods and Studies Cited in `playbook.json`

- Fintan Vallely (ed.), *The Companion to Irish Traditional Music*, Cork University Press, 1999. Reference entries on the session, accompaniment, the bouzouki, piano and bass roles. Supports sections, interplay and era_region.
- Breandan Breathnach, *Folk Music and Dances of Ireland*, Mercier Press, 1971. The dance forms, phrase lengths and modal tune plans. Supports harmony and phrase_ends.
- Tomas O Canainn, *Traditional Music in Ireland*, Routledge and Kegan Paul, 1978. Traditional style, variation and the repeat. Supports variation and dynamics.
- J. Murray Neil, *The Scots Fiddle*, 1999. Scottish tune forms and the strathspey repertoire. Supports sections and phrase_ends for strathspey.
- Alastair J. Hardie, *The Caledonian Companion*, 1992. Scottish dance music and the strathspey setting. Supports harmony and variation for strathspey.
- No dedicated Celtic session-bass method or real-player dataset found; the line is reconstructed from the accompaniment practice described in Vallely and Breathnach. Supports skeleton, which is why every bass skeleton is `low`.
- For strathspey, no dedicated Celtic or Scottish session-bass method or real-player dataset found; the line is reconstructed from Vallely, Breathnach and Neil.

## Uncertainties and Gaps

- **No dataset.** There is no measured Celtic bass data in `_datasets`, so no note length, velocity or timing here is a transcription.
- **No dedicated bass method.** The bass is a 20th-century addition to the session band, and the sources describe the accompaniment role rather than a bass method. Every skeleton is `low`; sections and harmony are `medium` because the dance forms and modal plans are documented.
- **The bass may be absent.** Many traditional session bands use no bass at all, or use the bouzouki's low string instead. The cards describe the common modern accompaniment, not a mandatory part.
- **Chord plans vary.** The I, IV, V, bVII frame is common in D, G and A tunes, but players substitute freely, and a Dorian tune changes the colour of the IV chord. The cards give the common frame, not a rule.
- **Strathspey.** The Scottish snap is described from the tune collections, not from a bass method; its skeleton is `low`.
- **Register.** MIDI 28..52 is a practical double-bass and electric-bass range for these parts, not a measured one.
