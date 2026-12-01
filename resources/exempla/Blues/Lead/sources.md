# Blues / Lead: Sources and Datasets

## Real-Player Datasets Covering Blues/Lead (from `_datasets/datasets.jsonl`)

No row in `_datasets/datasets.jsonl` has `Blues/Lead` in its `covers` array. The jazz solo corpora (Weimar Jazz Database, Charlie Parker Aligned Digital Omnibook) cover jazz lead folders; no dataset lists blues lead playing. The only Blues row is IDMT-SMT-Bass-Single-Track Dataset, and it covers `Blues/Bass`. No dataset licence is quoted here because no dataset covers this folder.

## Methods and Books Cited in `playbook.json`

- John Ganapes, *Blues You Can Use* (Hal Leonard). A dedicated blues guitar method covering phrasing, bends, the blues scale and call-and-response. Supports skeleton, variation and harmony on every card.
- Mark Levine, *The Jazz Theory Book* (Sher Music, 1995). Chord-scale relationships and the blues scale as a harmonic source; supports `harmony`.
- Jerry Coker, *Improvising Jazz* (Prentice-Hall, 1964). Phrase construction, rests and the shape of a solo; supports `skeleton`, `phrase_ends` and `dynamics`.
- Larry Teal, *The Art of Saxophone Playing* (Summy-Birchard, 1963). Tonguing, breath and attack for the jump card, where the lead is a saxophone.
- Robert Palmer, *Deep Blues* (1981). Chicago and Texas lead roles and the call-and-response practice.
- Mark Harrison, *Blues Piano* (Hal Leonard, 2003). Used on the jump card for how the lead trades with the boogie piano.
- Rob Bowman, *Soulsville, U.S.A.: The Story of Stax Records* (1997), and Peter Guralnick, *Sweet Soul Music* (1986). The vocal-like lead role on the soul-blues card.

## No-Dedicated Source Entry

One card carries a source entry that begins `No dedicated ... found`:

- `No dedicated soul-blues lead method found; the phrasing rests on the Stax and Chicago recordings cited` (Lead/soul-blues, supports `interplay`, which is `low` on that card).

## Uncertainties and Gaps

- **No blues lead dataset.** Nothing in the folder is measured from real playing. The velocity lanes are written, and the bends, slides and vibrato described in the cards are not encoded in the figures.
- **Instrument.** The Lead player is written as a single line and works for guitar, harmonica or saxophone. The cards name the instrument that carries each style, but any of the three can play the line.
- **Pitch choices in the 8-bar charts.** The charts are all dominant harmony. The figures avoid the flat third over those chords and use the second, fourth, fifth, sixth, flat seventh and ninth instead; this is a written harmonic decision, not a transcription.
- **Chicago and Texas lead.** The line between a lead voice and a comping guitar is fluid; these cards describe the answering role, not the whole tradition.
- **Slow blues.** The amount of silence and the width of the vibrato vary widely between players.
- **Jump blues.** The saxophone is the usual lead but guitar and piano trade the riff; the card describes the shared phrase shape.
- **Blues-rock.** The fast pentatonic language is not documented by one method; the card is a common core.
- **Soul-blues.** No dedicated method was found and the lead often doubles the vocal; `interplay` is `low`.
- **Sourcing level.** No field is `high`: there is no dedicated blues lead method that covers these six styles and no dataset, so every field rests on general methods plus the recordings and is at most `medium`.
