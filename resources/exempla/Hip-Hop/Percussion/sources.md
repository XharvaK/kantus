# Hip-Hop / Percussion: Sources and Datasets

## Real-player datasets covering this folder

No row in `_datasets/datasets.jsonl` names `Hip-Hop/Percussion` in its `covers` field. The folder has no direct real-player dataset support.

Rows that cover adjacent material and were checked and excluded:

- **The Lucerne Groove Library (2026 Expansion)** names `Hip-Hop/Drums` and `Hip-Hop/Bass`; **Lucerne Groove Research Library (Original 250 Drum Beats)** and **Drum Groove Timing Corpora** name `Hip-Hop/Drums` only. Their hand or semi-automatic transcriptions of drum-kit and bass performances are used in the Round 1 Drums and Bass folders, not here.
- **Global Grooves Rhythm Dataset v1.0** names percussion folders for Balkan, MENA, African, Brazilian, Latin, Caribbean, World-Europe and South-Asian styles, not Hip-Hop.
- **Brazilian Rhythmic Instruments Dataset (BRID)**, **Uruguayan Candombe Drumming Dataset** and **IEMP Data Collection** name Latin, Brazilian or African percussion folders only.

So no stroke pattern in this folder is claimed as measured. The figures are structural placements.

## Books and production references the cards rely on

- Joseph G. Schloss, *Making Beats: The Art of Sample-Based Hip-Hop* (2004): sample-based workflow, chopping, loops and how a break becomes a beat. Used for section behaviour and interplay at medium.
- Mark Katz, *Groove Music: The Art and Culture of the Hip-Hop DJ* (2012): the DJ break, scratching and the role of the record in a live set. Used for interplay only.
- Rick Snoman, *Dance Music Manual*, 4th ed. (2019): drum programming, velocity layers, filtering and how a percussion layer is balanced against a vocal.
- Mike Senior, *Mixing Secrets for the Small Studio* (2018): the lo-fi card's filter and tape-texture notes, and how a soft percussion layer is kept under a sample loop.

## No-dedicated notes carried by the cards

Each card also carries its own style-specific note. These are the exact strings in `playbook.json`:

- *boom-bap* (No dedicated boom-bap percussion method or dataset found; the stroke pattern is reconstructed from sampled breaks and production practice): supports `skeleton` only, at low.
- *g-funk* (No dedicated g-funk percussion method or dataset found; the bed is reconstructed from West Coast recordings and general percussion practice): supports `skeleton` only, at low.
- *southern-bounce* (No dedicated Southern-bounce percussion method or dataset found; the bell cell is reconstructed from New Orleans recordings and general percussion practice): supports `skeleton` only, at low.
- *trap* (No dedicated trap percussion method or dataset found; the sparse bed is reconstructed from Atlanta recordings and production practice): supports `skeleton` only, at low.
- *drill* (No dedicated drill percussion method or dataset found; the gapped bed is reconstructed from Chicago and UK recordings): supports `skeleton` only, at low.
- *lo-fi* (No dedicated lo-fi percussion method or dataset found; the soft bed is reconstructed from lo-fi recordings and sample-based practice): supports `skeleton` only, at low.
- *jazz-rap* (No dedicated jazz-rap percussion method or dataset found; the light bed is reconstructed from sampled jazz breaks and percussion practice): supports `skeleton` only, at low.
- *phonk* (No dedicated phonk percussion method or dataset found; the cowbell practice is reconstructed from Memphis recordings and modern phonk production): supports `skeleton` only, at low.

## What I am unsure about, per style

- **boom-bap:** The 16th-triplet grid and the accent pattern are idiomatic, but there is no dedicated study of tambourine or shaker placement in sample-based hip-hop. `skeleton` is low on every card; the section and interplay notes are medium because they follow Schloss and Katz.
- **g-funk:** The lazy cabasa and cowbell bed is inferred from recordings, not from a method. `skeleton` is low.
- **southern-bounce:** The bounce bell cell is well known in New Orleans practice, but no dedicated percussion method or dataset exists. `skeleton`, `sections` and `interplay` are all low.
- **trap:** The felt half-time backbeat on beat 3 is clear from recordings, but the percussion layer is usually programmed and no measured dataset exists. `skeleton` is low, section and interplay notes medium.
- **drill:** The gaps are the style, but there is no dedicated drill percussion source. `skeleton`, `sections` and `interplay` are low.
- **lo-fi:** The soft, filtered bed is production practice rather than instrumental technique. `skeleton` and `sections` are low; `interplay` is medium from Senior and Schloss.
- **jazz-rap:** The light conga and shaker bed follows sampled jazz breaks, not a hip-hop percussion method. `skeleton` is low, sections and interplay medium.
- **phonk:** The cowbell riff is documented mainly by recordings and production practice. `skeleton`, `sections` and `interplay` are low.
- **Velocities:** Every velocity character in `figures.md` is a structural accent level, not a measured dynamic. No open hip-hop percussion dataset provides per-stroke velocity.
