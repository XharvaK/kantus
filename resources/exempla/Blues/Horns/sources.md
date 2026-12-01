# Blues / Horns: Sources and Datasets

## Real-Player Datasets Covering Blues/Horns (from `_datasets/datasets.jsonl`)

No row in `_datasets/datasets.jsonl` has `Blues/Horns` in its `covers` array. The jazz horn corpora (Weimar Jazz Database, Charlie Parker Aligned Digital Omnibook) and the choral datasets cover other folders; none lists Blues. The only Blues row is IDMT-SMT-Bass-Single-Track Dataset, and it covers `Blues/Bass`. No dataset licence is quoted here because no dataset covers this folder.

## Methods and Books Cited in `playbook.json`

- Ted Pease and Ken Pullig, *Modern Jazz Voicings* (Berklee Press, 2001). Close-position voicings, unisons, thirds and sixths, and section balance. Supports `harmony` and `skeleton` on all six cards.
- Robert Palmer, *Deep Blues* (1981), and Mike Rowe, *Chicago Blues: The City and the Music* (1975). Chicago and Texas section roles, call-and-response and the small-group line-up.
- Ed Friedland, *Blues Bass* (Hal Leonard, 2005). Used on the Texas and jump cards for how the horn stabs sit against the walking bass.
- Mark Harrison, *Blues Piano* (Hal Leonard, 2003). Used on the jump card for the boogie line the horns answer.
- Ed Roscetti, *Blues Drumming* (Musicians Institute Press, 2001). Used on the slow-blues and blues-rock cards for phrasing against the kit.
- Rob Bowman, *Soulsville, U.S.A.: The Story of Stax Records* (1997), and Peter Guralnick, *Sweet Soul Music* (1986). The written-chart practice behind the soul-blues card.

## No-Dedicated Source Entry

One card carries a source entry that begins `No dedicated ... found`:

- `No dedicated blues-rock horn method found; the section role rests on the recordings cited and on general jazz voicing practice` (Horns/blues-rock, supports `skeleton`, `sections` and `interplay`, all `low` on that card).

No dedicated blues horn method exists in the bank: there is no verified author-and-title method for Chicago, Texas or jump horn sections. Section writing therefore rests on Pease and Pullig for voicings and on history books for roles, which keeps every field at `medium` at best.

## Uncertainties and Gaps

- **No blues horn dataset and no dedicated method.** Nothing here is measured from real playing; velocity lanes are written, not observed.
- **Section size.** Chicago and Texas groups range from one sax to a four-horn section. The cards describe the common two- or three-horn lineup, not every record.
- **Chicago horns.** Many classic Chicago small groups had no horns at all. The card describes the riff-section role used when a section was present, and the `sections` field is marked `medium`.
- **Texas horns.** On many Texas records the guitar and piano carry the arrangement and horns appear only on the chorus.
- **Slow blues.** The pad is a written arrangement choice; some records use organ instead of horns.
- **Jump blues.** The baritone and the shout-chorus harmonisation are inferred from the records and from standard section practice, not from a dedicated method.
- **Blues-rock.** Horns are a guest colour on most records and absent on many. `skeleton`, `sections` and `interplay` are `low`.
- **Soul-blues.** The chart is the arrangement, but no dedicated soul horn method is in the bank; the field stays `medium` on the strength of the Stax and Memphis histories.
- **Voicing labels.** `[mono]`, `[triad]` and `[cluster]` describe written note counts, not measured performance voicings.
