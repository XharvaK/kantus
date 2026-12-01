# Ballad-Songwriter / Bass: Sources and Datasets

## Real-Player Datasets Covering Ballad-Songwriter/Bass

None. No row in `_datasets/datasets.jsonl` lists `Ballad-Songwriter/Bass` in its `covers` array. The bass rows in the bank (FiloBass, Steve Gilmore Aligned Basslines, Ray Brown Aligned Basslines, IDMT-SMT-Bass single-track and single-note sets) are labelled Jazz or are instrument-only sets with no genre assignment; none of them covers the sustained ballad-songwriter line. The `Ballad-Songwriter` rows are assigned to Keys, Guitar and Voices.

## Books, Courses and References Cited in `playbook.json`

- Ed Friedland, *Hal Leonard Bass Method* (1997)
- Ed Friedland, *Building Walking Bass Lines* (1995)
- Andrea Pejrolo and Richard DeRosa, *Acoustic and MIDI Orchestration for the Contemporary Composer* (2017)

## Uncertainties and Gaps

- **No played ballad bass dataset.** The style is defined by long sustains and stepwise approaches, and no open dataset carries that repertoire with note-level ground truth, so every card carries a `No dedicated ... found` entry supporting `variation` and `repetition`, and both fields are marked `low`.
- **Method books support the mechanics, not the genre.** The Hal Leonard method documents note values and root movement, which is why `skeleton` is `high` in the 4/4 styles; `Building Walking Bass Lines` documents chord-tone placement and approach notes, which supports `harmony` directly. Neither book is about ballad-songwriter repertoire, so `skeleton` drops to `medium` in the 6/8 and 3/4 styles.
- **Interplay is inferred.** The claim that the root lands with the kick and the step answers the piano is drawn from the reference recordings and orchestration practice, so `sections` and `interplay` are `medium`.
- **Tempo ranges** are typical ranges from the reference recordings, not measurements.
- **Chamber-pop** has no dedicated bass source; `interplay` and `variation` are `low`.
