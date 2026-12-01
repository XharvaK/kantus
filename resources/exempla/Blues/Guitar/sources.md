# Blues / Guitar: Sources and Datasets

## Real-Player Datasets Covering Blues/Guitar (from `_datasets/datasets.jsonl`)

No row in `_datasets/datasets.jsonl` has `Blues/Guitar` in its `covers` array. The guitar corpora in the bank (GuitarSet, GAPS, EGDB) list Funk, Rock, Metal, Pop, Jazz or Country, but none lists Blues. The only Blues row is IDMT-SMT-Bass-Single-Track Dataset, and it covers `Blues/Bass` only. No dataset licence is quoted in this folder because no dataset covers it.

## Methods and Books Cited in `playbook.json`

- John Ganapes, *Blues You Can Use* (Hal Leonard). A dedicated blues guitar method: shuffle and slow-blues comping, chord shells, turnarounds and single-string phrasing. Supports skeleton, variation, harmony and dynamics on all six cards.
- Robert Palmer, *Deep Blues* (1981). History and band context for the Chicago, Texas and blues-rock cards.
- Mike Rowe, *Chicago Blues: The City and the Music* (1975). Chicago club and recording context for the chicago-shuffle card.
- Ed Friedland, *Blues Bass* (Hal Leonard, 2005). Used on the Texas and jump cards for how the guitar comp leaves the walking bass audible.
- Mark Harrison, *Blues Piano* (Hal Leonard, 2003). Used on the jump card for the boogie line the guitar doubles.
- Ed Roscetti, *Blues Drumming* (Musicians Institute Press, 2001). Used on the slow-blues and blues-rock cards for where the guitar attack sits against the kit.
- Rob Bowman, *Soulsville, U.S.A.: The Story of Stax Records* (1997), and Peter Guralnick, *Sweet Soul Music* (1986). Arrangement context for the soul-blues card.

## No-Dedicated Source Entry

One card carries a source entry that begins `No dedicated ... found`:

- `No dedicated soul-blues guitar method found; the comping role rests on the Stax and Chicago recordings cited` (Guitar/soul-blues, supports `interplay`, which is `low` on that card).

## Uncertainties and Gaps

- **No blues guitar dataset.** Nothing in the folder is measured from real playing; the velocity lanes are written, not observed. Timing feel must come from the recordings named on the cards.
- **Chicago comping.** The two-stab shell is the common small-group role, but many Chicago records use the guitar as a lead or slide voice instead. The card describes the rhythm-chair role, not the whole tradition.
- **Texas comping.** The piano is optional and the guitar often carries the arrangement; the card assumes a band with a walking bass and a separate lead voice.
- **Slow blues.** The amount of silence varies a great deal between players; the figure is a sparse comp, not a fixed pattern.
- **Jump blues.** Guitar comping is secondary to the piano boogie and the horn riffs on many records; the card is a rhythm-chair sketch.
- **Blues-rock.** No single comping practice exists across British and American records; the power-chord riff is the common core, not a rule.
- **Soul-blues.** The guitar is often absent or buried under the horns. The card keeps it to two stabs, and the interplay field is marked `low`.
- **Voicing labels.** `[shell]` means two or three written notes and `[open5]` means exactly root and fifth; the labels describe note counts, not measured fingerings.
