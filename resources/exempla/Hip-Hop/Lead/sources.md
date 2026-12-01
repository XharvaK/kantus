# Hip-Hop / Lead: Sources and Datasets

## Real-player datasets covering this folder

No row in `_datasets/datasets.jsonl` names `Hip-Hop/Lead` in its `covers` field. The folder has no direct real-player dataset support.

Rows that cover lead lines in other genres were checked and excluded:

- **Weimar Jazz Database (WJazzD)** and **Charlie Parker Aligned Digital Omnibook** name `Jazz/Lead` and `Jazz/Horns`; their hand transcriptions of jazz solos do not include hip-hop lead lines.
- **Saraga (Indian Art Music Open Datasets)** names `South-Asian/Lead`.
- **MedleyDB 1.0 and 2.0** and **MoisesDB** contain lead and vocal stems, but their `covers` fields do not name `Hip-Hop/Lead`.

So no contour, bend or phrase in this folder is claimed as measured. The figures are structural.

## Books and production references the cards rely on

- Joseph G. Schloss, *Making Beats: The Art of Sample-Based Hip-Hop* (2004): sampled horn and vibes motifs, loop repetition and phrase placement around a vocal.
- Mark Katz, *Groove Music: The Art and Culture of the Hip-Hop DJ* (2012): the break and the DJ cut, used for the boom-bap bridge and solo notes.
- Rick Snoman, *Dance Music Manual*, 4th ed. (2019): monophonic lead synthesis, portamento, filter and delay, and how a lead is placed against a vocal.
- Mark Levine, *The Jazz Theory Book* (1995): minor pentatonic, dorian and natural-minor note choices and the ninth colour used in the harmony fields.
- Ben Westhoff, *Original Gangstas* (2016): the West Coast era and G-funk production context, used for `era_region` only.

## No-dedicated notes carried by the cards

Each card also carries its own style-specific note. These are the exact strings in `playbook.json`:

- *boom-bap* (No dedicated boom-bap lead method or dataset found; the motif is reconstructed from sample-based recordings and phrase practice): supports `skeleton` only, at low.
- *g-funk* (No dedicated G-funk lead method or dataset found; the portamento motif is reconstructed from West Coast recordings and synth practice): supports `skeleton` only, at low.
- *southern-bounce* (No dedicated Southern-bounce lead method or dataset found; the riff is reconstructed from New Orleans recordings and brass practice): supports `skeleton` only, at low.
- *trap* (No dedicated trap lead method or dataset found; the motif is reconstructed from Atlanta recordings and production practice): supports `skeleton` only, at low.
- *drill* (No dedicated drill lead method or dataset found; the cold cell is reconstructed from Chicago and UK recordings): supports `skeleton` only, at low.
- *lo-fi* (No dedicated lo-fi lead method or dataset found; the soft line is reconstructed from lo-fi recordings and sample-based production): supports `skeleton` only, at low.
- *jazz-rap* (No dedicated jazz-rap lead method or dataset found; the phrase is reconstructed from sampled jazz records and jazz phrase practice): supports `skeleton` only, at low.
- *phonk* (No dedicated phonk lead method or dataset found; the riff is reconstructed from Memphis recordings and modern phonk production): supports `skeleton` only, at low.

## What I am unsure about, per style

- **boom-bap:** The sampled vibes or horn motif is clear from records, but no dedicated lead method exists. `skeleton` is low; sections, harmony and interplay are medium.
- **g-funk:** Portamento and the whiny filter are described from recordings and synth practice; the exact glide shape is not measured. `skeleton` is low; sections, harmony and interplay are medium.
- **southern-bounce:** The brass or square riff is inferred from recordings. `skeleton`, `sections` and `interplay` are low.
- **trap:** The bell or pluck motif is a production choice, not a played lead tradition. `skeleton` is low; sections, harmony and interplay are medium.
- **drill:** The cold bell cell is inferred from recordings; `skeleton`, `sections` and `interplay` are low.
- **lo-fi:** The soft melodic fragment is a sample or a played approximation; `skeleton` and `sections` are low, harmony and interplay medium.
- **jazz-rap:** The phrase follows jazz practice and Levine's note choices, but the hip-hop placement is inferred. `skeleton` is low, the rest medium.
- **phonk:** The cowbell or vocal-chop riff is documented mainly by recordings and production practice; `skeleton`, `sections` and `harmony` are low, interplay medium.
- **Ornaments:** Bends, slides and portamento are described in the cards but cannot be encoded in the step tokens; the figures carry pitch and rhythm only.
- **Register:** Ranges are working ranges, not measured tessituras. A real lead may sit an octave higher or lower.
