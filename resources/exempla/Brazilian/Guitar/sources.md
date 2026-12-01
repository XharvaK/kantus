# Brazilian / Guitar: Sources and Datasets

## Real-player datasets covering this folder

One row in `_datasets/datasets.jsonl` names `Brazilian/Guitar` in its `covers` field.

- **GuitarSet**, Xi, Bittner, Pauwels, Ye and Bello, 2019 (`https://zenodo.org/records/3371780`). 360 excerpts of about 30 seconds, roughly three hours, played by six guitarists in five styles (Rock, Singer-Songwriter, Bossa Nova, Jazz, Funk), on a hexaphonic acoustic guitar. How the notes were made: played live on the hexaphonic instrument with semi-automatic per-string pitch and onset annotation into JAMS and MIDI. Timing is left as played (unquantised); velocities are not real, because only pitch and onset are annotated. Licence, quoted from the row: "Creative Commons Attribution 4.0 International". Commercial use is allowed and derived statistics may be published. This dataset is the direct support for the `high` skeleton and harmony ratings on the bossa-nova card: it contains real bossa-nova comping, with chord and key annotations, played by six different guitarists.

No other row names this folder. EGDB is electric guitar only and its `covers` field names Pop, Rock and Metal, so it is not coverage here. MedleyDB and MoisesDB contain guitar stems in Brazilian-adjacent productions but their `covers` fields name other folders.

## Books and teaching material the cards rely on

- Nelson Faria, *The Brazilian Guitar Book* (1995): the samba, bossa nova, baião and choro chapters, the cavaquinho chair, and the damped cell strokes. This is the only dedicated Brazilian guitar method cited, and it is the source of the `high` skeleton rating on the samba card.
- Chris McGowan and Ricardo Pessanha, *The Brazilian Sound* (1998): history and section convention. A cultural history, so it supports nothing above `medium`.
- Ruy Castro, *Bossa Nova: The Story of the Brazilian Music That Seduced the World* (2000): the bossa section arc and the chamber scale of the guitar. `medium` only.
- John P. Murphy, *Music in Brazil* (2006): the Northeast chapters behind the baião and forró interplay notes, and the MPB section notes. `medium` only.
- Duduka Da Fonseca and Bob Weiner, *Brazilian Rhythms for Drumset* (1991): used only for how the guitar's cell sits against the bateria, never as a guitar method.

## What I am unsure about, per style

- **bossa-nova:** the batida rhythm, the voicing type and the register are backed by GuitarSet's bossa excerpts and by Faria, so `skeleton` and `harmony` are `high`. How loudly a real guitarist plays the thumb against the upper voices is not measured, so the dynamics text is structural, and `interplay` stays `medium`.
- **samba:** the cavaquinho cell is documented in Faria, which is why `skeleton` is `high`, but the card is written for a guitar taking the cavaquinho chair, not for the cavaquinho itself. The upper-register register line is a consequence of that substitution.
- **batucada:** the guitar is genuinely absent from the idiom. Every field is `low`, and the card describes a session convention (a muted chank) rather than a documented practice.
- **partido-alto:** the cell is well documented, but no dedicated method isolates the style's guitar section arc, so `sections` is `low`.
- **baiao:** Faria covers the baião chank, but no method covers the section arc for guitar specifically, so `sections` is `low`.
- **forro:** the five-stroke chank is inferred from forró trio recordings and from the baião chapter, not from a forró-specific method. `interplay` is `low` because the balance with the zabumba is a listening judgement.
- **mpb:** the harmony is `medium`, not `high`: the extended voicings are documented in general terms but no dataset or method isolates MPB guitar comping.
- **samba-funk:** the riff is `medium` from the records of the 1970s Rio scene; harmony and section arc are `low` because the guitar's role there is rhythmic and no method covers it.
- **All styles:** GuitarSet is played on an acoustic guitar, so the electric cards (batucada, samba-funk) get no direct dataset support.
