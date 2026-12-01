# Blues / Bass: Sources and Datasets

## Real-Player Datasets Covering Blues/Bass (from `_datasets/datasets.jsonl`)

1. **IDMT-SMT-Bass-Single-Track Dataset** (`https://zenodo.org/records/7544099`): 17 electric bass lines across multiple music styles with aligned note onset and offset, pitch, string and fret, 5 plucking styles, 6 expression styles and pattern boundaries. The notes were **played live on an electric bass guitar**, with manual annotations. Timing is left as played (not quantised); velocities are not real (audio and symbolic annotations, no MIDI velocity curves). Licence quoted from the dataset entry: `Creative Commons Attribution Non Commercial No Derivatives 4.0 International`. Non-commercial use; derived statistics may be published for non-commercial research; modified files may not be redistributed. 20.5 MB, WAV, MIDI, MusicXML, Guitar Pro and annotation files. The dataset maps to `Blues/Bass` but is a cross-style set of 17 lines rather than a blues-specific corpus, so it supports articulation, dynamics and repetition, not the style skeletons.

No other dataset in `_datasets/datasets.jsonl` covers `Blues/Bass`.

## Methods, Books and Studies Cited in `playbook.json`

- Ed Friedland, *Blues Bass: A Guide to the Essential Styles and Techniques* (Hal Leonard, 2005). Dedicated blues bass method: shuffle rhythm, slow blues, turnarounds, stops and kicks, endings, and arrangements that include Louis Jordan, T-Bone Walker, B.B. King, Albert King, Stevie Ray Vaughan and Muddy Waters. Supports the skeleton, sections, harmony and interplay on the Chicago, Texas, slow, jump and blues-rock cards; the soul-blues card keeps them at medium or low because the style-specific horn arrangement is not covered.
- Ed Friedland, *Building Walking Bass Lines* (Hal Leonard, 1995). Walking construction, chord tones on strong beats and chromatic approaches; supports the Texas, jump and blues-rock walks.
- Mike Rowe, *Chicago Blues: The City and the Music* (1975), and Robert Palmer, *Deep Blues* (1981). History and band context for the Chicago and Texas cards.
- Ed Roscetti, *Blues Drumming* (2001). Cited on the slow-blues card for the drum and bass relationship in 12/8.
- Mark Harrison, *Blues Piano* (2003). Cited on the jump-blues card for the boogie left hand the bass doubles.
- Rob Bowman, *Soulsville, U.S.A.: The Story of Stax Records* (1997), and Peter Guralnick, *Sweet Soul Music* (1986). Arrangement context for the soul-blues card.

## No-Dedicated Source Entry

The soul-blues card carries a source entry that begins `No dedicated ... found`; the fields it supports are marked `low` on that card, as the brief requires:

- `No dedicated soul-blues bass method found; arrangement details rest on the Stax and Chicago soul-blues recordings cited` (Bass/soul-blues, supports `sections`, `interplay`).


## Uncertainties and Gaps

- **No played blues bass MIDI corpus with real velocities.** IDMT is the only dataset that maps to this folder; it is audio plus manual annotations, not a MIDI performance with velocity. All feel decisions are structural.
- **Soul-blues bass.** No dedicated soul-blues bass method was found. The card marks `sections` and `interplay` low and keeps `skeleton` and `harmony` at medium, resting on Friedland's blues and R&B-adjacent arrangements.
- **Texas walking versus jump walking.** Both use quarter-note walks, but at different tempos and with different note choices. The figures keep Texas on chord tones with a sixth, and jump on the boogie eighths that the piano plays.
- **Register.** The written register line is the usual range of the figures, not a measured range from the dataset.
