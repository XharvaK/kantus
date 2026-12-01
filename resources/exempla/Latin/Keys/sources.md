# Latin / Keys: Sources and Datasets

## Real-Player Datasets Covering Latin/Keys (from `_datasets/datasets.jsonl`)

None. No dataset in `_datasets/datasets.jsonl` lists `Latin/Keys` in its `covers` array.

- **IEMP** (`https://osf.io/37fws/`) covers the Cuban son and salsa ensemble, but its annotations are instrument-separated onsets for percussion and bass, not piano comping.
- **Aria-MIDI**, **MAESTRO** and **POP909** are solo-piano sets and are not Latin ensemble montuno; MAESTRO and POP909 are skipped in this bank per brief, and Aria-MIDI is listed under `Pop/Keys`.
- **MoisesDB** and **MedleyDB** carry isolated piano and keys stems for some songs, but their genre lists do not name Latin and no montuno annotation exists.

## Books, Courses, and References Cited in `playbook.json`

- Rebecca Mauleon, *The Salsa Guidebook for Piano and Ensemble* (1993)
- Rebecca Mauleon, *101 Montunos* (1999)
- Mark Levine, *The Jazz Piano Book* (1989)
- Ed Uribe, *The Essence of Afro-Cuban Percussion and Drum Set* (1996)
- iASO Records, *Bachata Breakdown: Percussion* (2013)
- Tim Cant, *How to make reggaeton*, Native Instruments tutorial (2019)

## Uncertainties and Gaps

- **No open dataset of montuno comping.** Every montuno detail in this folder comes from Mauleon's two books and from the recordings, not from measured MIDI. The figures are structure only.
- **Cumbia, merengue, tango and latin-pop keys.** No dedicated keyboard method for these was found; those cards are marked low where the field depends on the no-dedicated note.
- **Reggaeton stab.** The four-position stab is a production convention; it is documented in tutorials but not in a playing method, so the skeleton is medium.
- **Bolero arpeggio.** The triplet arpeggio is well documented as a texture, but the exact voicing and the amount of rubato are choices; the card is medium on harmony and high only on the skeleton, which the recordings and Mauleon support directly.
- **Voicing labels.** A broken chord that plays one note at a time is labelled mono throughout (the bolero arpeggio), because that is what the lane plays.
