# Hip-Hop / Voices: Sources and Datasets

## Real-player datasets covering this folder

No row in `_datasets/datasets.jsonl` names `Hip-Hop/Voices` in its `covers` field. The folder has no direct real-player dataset support.

Rows that cover voices in other genres were checked and excluded:

- **Dagstuhl ChoirSet (DCS)** and **Choral Singing Dataset (CSD)** name `Cinematic/Voices` and `Ballad-Songwriter/Voices`; they are choral recordings, not hip-hop backing vocals.
- **Saraga (Indian Art Music Open Datasets)** names `South-Asian/Voices`.
- **MedleyDB 1.0 and 2.0** and **MoisesDB** contain vocal stems, but their `covers` fields do not name `Hip-Hop/Voices`.

So no entry, cut-off, stack or breath in this folder is claimed as measured. The figures are structural.

## Books and production references the cards rely on

- Joseph G. Schloss, *Making Beats: The Art of Sample-Based Hip-Hop* (2004): sampled vocal chops and how a hook is built from a record.
- Mark Katz, *Groove Music: The Art and Culture of the Hip-Hop DJ* (2012): the DJ and MC exchange, used for the answer placement in the boom-bap and jazz-rap cards.
- Adam Krims, *Rap Music and the Poetics of Identity* (2000): verse and hook function, flow and the space a lead rapper needs. Used for section behaviour only.
- Rick Snoman, *Dance Music Manual*, 4th ed. (2019): vocal tuning, doubling, ad-lib placement and how a backing stack is balanced under a lead.
- Mark Levine, *The Jazz Theory Book* (1995): the seventh, ninth and sixth stacks used in the G-funk, lo-fi and jazz-rap harmony fields.

## No-dedicated notes carried by the cards

Each card also carries its own style-specific note. These are the exact strings in `playbook.json`:

- *boom-bap* (No dedicated boom-bap vocal method or dataset found; the answer is reconstructed from sample-based recordings and vocal-chop practice): supports `skeleton` only, at low.
- *g-funk* (No dedicated G-funk vocal method or dataset found; the 'ooh' stack is reconstructed from West Coast recordings and vocal-arranging practice): supports `skeleton` only, at low.
- *southern-bounce* (No dedicated Southern-bounce vocal method or dataset found; the chant is reconstructed from New Orleans recordings and call-and-response practice): supports `skeleton` only, at low.
- *trap* (No dedicated trap vocal method or dataset found; the ad-lib practice is reconstructed from Atlanta recordings and vocal production practice): supports `skeleton` only, at low.
- *drill* (No dedicated drill vocal method or dataset found; the spoken answer is reconstructed from Chicago and UK recordings): supports `skeleton` only, at low.
- *lo-fi* (No dedicated lo-fi vocal method or dataset found; the soft pad is reconstructed from lo-fi recordings and sample-based production practice): supports `skeleton` only, at low.
- *jazz-rap* (No dedicated jazz-rap vocal method or dataset found; the comp is reconstructed from sampled jazz records and jazz vocal practice): supports `skeleton` only, at low.
- *phonk* (No dedicated phonk vocal method or dataset found; the chop is reconstructed from Memphis recordings and modern phonk production): supports `skeleton` only, at low.

## What I am unsure about, per style

- **boom-bap:** The sampled or unison answer is idiomatic, but no dedicated study of hip-hop backing-vocal placement exists. `skeleton` is low; sections, harmony and interplay are medium.
- **g-funk:** The smooth 'ooh' stack is inferred from records, not from a vocal method. `skeleton` is low; sections, harmony and interplay are medium.
- **southern-bounce:** The shouted chant is a live practice with no dedicated method or dataset. `skeleton`, `sections` and `interplay` are low.
- **trap:** Ad-lib placement and octave doubling are production practice; `skeleton` is low, sections, harmony and interplay medium.
- **drill:** The dry spoken answer is inferred from recordings. `skeleton`, `sections` and `interplay` are low.
- **lo-fi:** The soft 'ooh' texture is a sample-layer practice, not a vocal method. `skeleton` and `sections` are low; harmony and interplay medium.
- **jazz-rap:** The jazz vocal comp follows Levine's voicings and sampled-group practice; the hip-hop placement is inferred. `skeleton` is low, the rest medium.
- **phonk:** The chopped, pitched vocal is a production technique. `skeleton`, `sections`, `harmony` and `interplay` are low.
- **Breath and cut-off:** The figures show entry and release steps, not real breath timing. No dataset measures breath in hip-hop backing vocals.
