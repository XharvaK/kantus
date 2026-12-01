# Hip-Hop / Guitar: Sources and Datasets

## Real-player datasets covering this folder

No row in `_datasets/datasets.jsonl` names `Hip-Hop/Guitar` in its `covers` field. The folder has no direct real-player dataset support.

Rows that cover guitar in other genres were checked and excluded:

- **EGDB (Electric Guitar Database)** names `Rock/Guitar`, `Pop/Guitar` and `Metal/Guitar`; its played electric-guitar onsets do not include hip-hop material.
- **GuitarSet** names `Rock/Guitar`, `Ballad-Songwriter/Guitar`, `Brazilian/Guitar`, `Jazz/Guitar` and `Funk/Guitar`.
- **GAPS (Guitar-Aligned Performance Scores)** names `Ballad-Songwriter/Guitar` and `World-Europe/Guitar`.
- **MedleyDB 1.0 and 2.0** and **MoisesDB** contain guitar stems in some songs, but their `covers` fields do not name `Hip-Hop/Guitar`.

So no chop, scratch or riff in this folder is claimed as measured. The figures are structural.

## Books and production references the cards rely on

- Joseph G. Schloss, *Making Beats: The Art of Sample-Based Hip-Hop* (2004): sampled guitar chops, loop repetition and the practice of leaving the vocal room.
- Mark Katz, *Groove Music: The Art and Culture of the Hip-Hop DJ* (2012): the break and the DJ cut, used for the boom-bap interplay notes.
- Rick Snoman, *Dance Music Manual*, 4th ed. (2019): clean versus distorted tone, muting, dead notes and how a guitar layer is balanced in a programmed mix.
- Mark Levine, *The Jazz Theory Book* (1995): seventh and ninth voicings, shell voicings and the minor-pentatonic and dorian lines used in the harmony fields.
- Ben Westhoff, *Original Gangstas* (2016): the West Coast era and the G-funk production context. Used for `era_region` only, never for technique.

## No-dedicated notes carried by the cards

Each card also carries its own style-specific note. These are the exact strings in `playbook.json`:

- *boom-bap* (No dedicated boom-bap guitar method or dataset found; the chop practice is reconstructed from sample-based recordings and production practice): supports `skeleton` only, at low.
- *g-funk* (No dedicated G-funk guitar method or dataset found; the scratch pattern is reconstructed from West Coast recordings and funk guitar practice): supports `skeleton` only, at low.
- *southern-bounce* (No dedicated Southern-bounce guitar method or dataset found; the offbeat riff is reconstructed from New Orleans recordings and general guitar practice): supports `skeleton` only, at low.
- *trap* (No dedicated trap guitar method or dataset found; the dark loop is reconstructed from Atlanta recordings and hip-hop production practice): supports `skeleton` only, at low.
- *drill* (No dedicated drill guitar method or dataset found; the cold note is reconstructed from Chicago and UK recordings and hip-hop production practice): supports `skeleton` only, at low.
- *lo-fi* (No dedicated lo-fi guitar method or dataset found; the soft comp is reconstructed from lo-fi recordings and sample-based production practice): supports `skeleton` only, at low.
- *jazz-rap* (No dedicated jazz-rap guitar method or dataset found; the comp is reconstructed from sampled jazz records and general jazz guitar practice): supports `skeleton` only, at low.
- *phonk* (No dedicated phonk guitar method or dataset found; the stab pattern is reconstructed from Memphis recordings and modern phonk production): supports `skeleton` only, at low.

## What I am unsure about, per style

- **boom-bap:** The sampled-chop practice is clear from records and Schloss, but no guitar method codifies the chop rhythm. `skeleton` is low; sections, harmony and interplay are medium.
- **g-funk:** The single-note funk scratch is inferred from records and funk guitar practice. `skeleton` is low; sections, harmony and interplay are medium.
- **southern-bounce:** The offbeat chicken-pick is a plausible reconstruction, not a documented bounce guitar method. `skeleton`, `sections` and `interplay` are low.
- **trap, drill, lo-fi, phonk:** These parts are usually a sampled or programmed loop rather than a played guitar. `skeleton` is low on all four; section and interplay confidence varies as marked in the cards.
- **jazz-rap:** The comp follows jazz guitar practice and Levine's voicings, but the hip-hop placement is inferred. `skeleton` is low; sections, harmony and interplay are medium.
- **Voicings:** Chord stacks are written as chord-relative degrees for structure, not as fretboard shapes. A real player would choose a different string set and inversion.
- **Dynamics:** Velocity tokens are structural accents. No dataset measures how hard a hip-hop guitar chop is played.
