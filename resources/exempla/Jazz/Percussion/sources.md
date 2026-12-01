# Jazz / Percussion: Sources and Datasets

## Real-Player Datasets Covering Jazz/Percussion (from `_datasets/datasets.jsonl`)

**None.** No row in `datasets.jsonl` lists `Jazz/Percussion` in its `covers` field. The jazz datasets in the bank measure the bass, the piano and the drum kit, not a hand-percussion chair:

- FiloBass, the Steve Gilmore and Ray Brown aligned bassline sets, and the Jazz Trio Database all cover `Jazz/Bass`; the Jazz Trio Database also covers `Jazz/Keys` and `Jazz/Drums` with onset-level annotations.
- PiJAMA and Aria-MIDI cover `Jazz/Keys` only.
- The Weimar Jazz Database covers `Jazz/Horns`, `Jazz/Lead`, `Jazz/Guitar`, `Jazz/Bass`, `Jazz/Drums` and `Jazz/Keys`.
- The Lucerne Groove Library and the Lucerne Groove Research Library cover `Jazz/Drums` (kit patterns and microtiming), not small percussion.
- GuitarSet covers `Jazz/Guitar` and MedleyDB covers `Jazz/Bass`.

The consequence is stated in the cards: every Jazz/Percussion card is at most `medium`, and the gypsy-jazz card is `low` on every field. No measured stroke timing, stroke velocity or instrument-choice distribution from real percussion players exists in this bank, so the shaker, cabasa and conga placements are derived from the recordings listed in each card and from the method books below.

## Method Books and Studies the Playbook Relies On

- John Riley, *The Art of Bop Drumming* (1994). Ride pattern, comping placement and section dynamics. Used for the sections and interplay fields of the swing, bebop, two-feel, ballad, waltz, hard-bop, modal, straight-eighth, second-line, big-band and fusion cards. It is a drumset method, so it supports the percussion chair only at `medium`.
- Stanton Moore, *Groove Alchemy* (2010). Groove construction, second-line and funk percussion roles. Used for the skeleton field of the same cards, at `medium`.
- Rick Latham, *Advanced Funk Studies* (1980). Odd-meter funk grooves and 16th-note hand patterns. Used for the skeleton of the 7/4 and 11/4 fusion cards, at `medium`.
- Mark Levine, *The Jazz Piano Book* (1989). Comping placement that the congas answer; used indirectly for the interplay wording of the swing, bebop and modal cards. It does not support any field at `high` for this folder.

No dedicated jazz small-percussion method exists that this bank could verify, and no jazz percussion dataset was found with an official page. The gypsy-jazz chair has no dedicated source at all: the idiom has no percussion, and the card says so and marks every field `low`.

## What Is Uncertain

- **Swing and bebop percussion are optional in the idiom.** Many classic small groups have no percussion chair at all; the swing and bebop cards describe a guest chair that doubles the ride's swung eighth. The exact stroke density a real player would choose is not measured anywhere in this bank.
- **Conga tunings and stroke names.** Open, slap and muted are used in the figures, but no jazz-specific stroke taxonomy was found. The Latin percussion literature describes them for son and rumba; applying those names to a jazz chair is an analogy, which is why the confidence stays at `medium`.
- **Gypsy jazz.** There is no percussion in the idiom. The card is a guest-chair description and every field is `low`.
- **Odd-meter fusion.** The 7/4 and 11/4 cards mark the group boundary from the meter map and the bass riff; no percussion method covers those meters, so sections and interplay are `low`.
- **No real velocities.** Every figure is structure only. No dataset in the bank measures hand-percussion stroke velocity, so the 1-9 accents are idiomatic conventions, not measurements.
