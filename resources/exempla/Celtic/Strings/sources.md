# Celtic / Strings: Sources and Datasets

## Real-Player Datasets Covering This Folder

**None.** No row in `_datasets/datasets.jsonl` has `Celtic/Strings` in its `covers` array, and no row names Celtic. The bowed-string and choir corpora in the bank do not cover this folder:

- **Saraga** covers South-Asian strings, not Celtic.
- **Dagstuhl ChoirSet** and **Choral Singing Dataset** cover voices, not strings.
- **GAPS** covers classical and fingerstyle guitar for Ballad-Songwriter and World-Europe, not Celtic strings.
- **MedleyDB** and **MoisesDB** contain real audio with string or fiddle-like sources in some songs, but their `covers` arrays do not name Celtic/Strings. They are adjacent audio, not coverage.

Because no dataset covers the folder, every bow length and velocity digit is structural. The figures describe where a section would bow, not how a measured section played.

## Books, Methods and Studies the Cards Rely On

- Matt Cranitch, *The Irish Fiddle Book*, Ossian Publications, 1988. A dedicated Irish fiddle method: bowing, cuts, rolls and phrase shaping. It supports `skeleton`, `variation` and `phrase_ends` at medium confidence, because it teaches a solo fiddle, not a section.
- Samuel Adler, *The Study of Orchestration*, 3rd ed., 2002. Section size, seating, bowing and register for a small string group. It is a general orchestration text, so it supports `harmony` and `register` at medium confidence, never high for the Celtic idiom.
- Fintan Vallely (ed.), *The Companion to Irish Traditional Music*, Cork University Press, 1999. The session, the dance forms and the accompaniment roles. Supports `sections` and `era_region` at medium confidence.
- Alastair J. Hardie, *The Caledonian Companion*, 1992, and J. Murray Neil, *The Scots Fiddle*, 1999. The strathspey snap, the march and the Scottish dance setting. They support the strathspey card's `skeleton` and `sections` at medium confidence.
- No dedicated Celtic string-section method was found. The section is an arranging role, not a traditional session role, so every card marks `interplay` low and its no-dedicated note lists only that field.

## What I Am Unsure About, Per Style

- **reel:** a string section is not part of a bare session. The two-bow pad is an arrangement choice; the card describes how a section can support a reel without taking the melody.
- **jig:** the two-pulse bow is clear, but the exact voicing and the amount of ring depend on the arrangement. `harmony` is medium, not high.
- **slip-jig:** the long bow over two pulses is idiomatic for a section, but no source measures how a section phrases a 9/8. The card is an arranging inference.
- **slide:** short bows on each beat are a practical solution at speed. A section may instead play a single drone per bar; both are used.
- **hornpipe:** the long-short bow is written on the triplet grid. A section may play it more evenly than a solo fiddler; the card follows the solo fiddle convention.
- **polka:** the two-beat bow and the silent third 8th are structural. The amount of bow noise and the cello's role vary widely.
- **strathspey:** the snap is supported by Hardie and Neil for the fiddle, not by a section method. The section's `skeleton` is medium.
- **march:** the broad bow and lighter second beat are drawn from the tune literature. No dedicated march string-section method was verified.
- **All styles:** the section size is a suggestion (two or three violins, viola and cello). A real arrangement may use only two fiddles and a cello, or a full chamber section; the register and bow lengths are the parts that carry over.
- **Interplay:** every card is `low` because no source documents how a Celtic string section trades with a bodhran or guitar. The figures are original arrangement examples.
