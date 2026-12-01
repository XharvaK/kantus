# ProgRock / Guitar: Sources and Datasets

## Real-Player Datasets Covering ProgRock/Guitar (from `_datasets/datasets.jsonl`)

No dataset in `_datasets/datasets.jsonl` lists `ProgRock/Guitar` in its `covers` array. The only ProgRock row is ADTOF, and it covers `ProgRock/Drums` only. GuitarSet, EGDB and GAPS are real played guitar corpora, but their `covers` name Rock, Pop, Metal, Ballad-Songwriter, Brazilian, Jazz, Funk and World-Europe, not ProgRock, and none of them records odd-meter progressive-rock comping. MedleyDB and MoisesDB are real band multitracks, but they do not list ProgRock and carry no symbolic guitar notes.

This is a real gap for the folder: there is no open, played dataset of progressive-rock rhythm guitar with note-level timing and velocity. The figures here are structural only; feel has to come from the recordings listed in the cards.

## Method Books and References Cited in `playbook.json`

- Mick Goodrick, *The Advancing Guitarist* (Hal Leonard, 1987): chord voicings, inversions, comping and fretboard organisation. Supports the triad and open-fifth skeletons and the harmony notes.
- William Leavitt, *A Modern Method for Guitar, Vol. 1* (Berklee Press, 1966): position work, pick control and register. Supports variation and the stated working range.
- Steve Vai, *Vaideology* (Hal Leonard, 2019): chord construction and modal theory for guitarists. Supports the harmony notes in the math-rock card.
- Edward Macan, *Rocking the Classics* (Oxford University Press, 1997): history of English progressive rock. Used only at medium for sections and interplay.

## Genre Context Cited in `genre.md`

- Paul Hegarty and Martin Halliwell, *Beyond and Before: Progressive Rock since the 1960s* (2011)

## Uncertainties and Gaps

- **No dedicated progressive-rock guitar method found.** The five odd-meter cards rest on Goodrick's voicing material, Leavitt's position work and Macan's history. Their `skeleton` and `sections` are `medium`; `harmony` is `high` only because Goodrick supports the voicing construction directly.
- **No dedicated math-rock guitar method found.** The math-rock card marks `skeleton`, `sections` and `interplay` as `low`; only `harmony` is `medium`, from general guitar theory.
- No dataset measures odd-meter guitar timing or velocity. The `~` durations in `figures.md` show structure, not a performed feel.

Per style:

- **prog-5-4:** the three-stab cell comes from the 3+2 description in `genre.md`; no measured guitar performance confirms the exact step placement inside the 3-group.
- **prog-7-8:** the two-sixteenth clipping and the long-group chuck are idiomatic choices, not measured durations.
- **prog-7-4:** the wide triad register is an arranging choice drawn from Goodrick; no progressive-rock transcription confirms it.
- **prog-9-8:** the fingerpicked R-5 and R-8 pattern is extrapolated from the meter; no open 9/8 guitar transcription was used.
- **prog-11-8:** the three-sixteenth long-group hold and the clipped last pair are structural choices, not measured statistics.
- **math-rock-mixed:** no dedicated method exists, so `skeleton`, `sections` and `interplay` stay `low`.
