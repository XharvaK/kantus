# Ballad-Songwriter / Drums: Sources and Datasets

## Real-Player Datasets Covering Ballad-Songwriter/Drums

None. No row in `_datasets/datasets.jsonl` lists `Ballad-Songwriter/Drums` in its `covers` array, so this folder rests on method books and the recordings cited in `playbook.json`, not on a measured dataset. The `Ballad-Songwriter` rows in `_datasets` are assigned to Keys (ATEPP, ASAP, Aria-MIDI, MedleyDB) and to Guitar and Voices for Round 2; the drum rows in the bank (Lucerne Groove Library, Drum Groove Timing Corpora, MDB Drums, IDMT-SMT-Drums, ADTOF, STAR Drums, MedleyDB, MoisesDB) are labelled Pop, Rock, Jazz or generic popular music, never Ballad-Songwriter.

## Books, Courses and References Cited in `playbook.json`

- Ed Thigpen, *The Sound of Brushes* (1999)
- Tommy Igoe, *Groove Essentials 1.0* (2006)
- Andrea Pejrolo and Richard DeRosa, *Acoustic and MIDI Orchestration for the Contemporary Composer* (2017)

## Uncertainties and Gaps

- **No played ballad drum dataset.** Brush ballads, shaker ballads, 6/8 ballads and waltz ballads are all in the quiet end of the dynamic range, and no open annotated set of them exists in `_datasets`. Every card therefore carries a `No dedicated ... found` entry supporting `variation` and `repetition`, and both fields are marked `low`.
- **Brush technique is documented, ballad repertoire is not.** `The Sound of Brushes` supports the stroke vocabulary and the soft dynamic range directly, which is why `skeleton` is `high` for the two brush styles and `medium` elsewhere. It does not document how a ballad drummer varies a part across a verse, so that stays low.
- **Arrangement evidence is second hand.** `sections` and `interplay` rest on orchestration practice and on listening to the reference recordings, not on measured playing data, so they are `medium`.
- **Tempo ranges** are typical ranges from the reference recordings, not measurements.
- **Chamber-pop** has no drum method at all; `interplay` and `variation` are `low` and the card says so.
