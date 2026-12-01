# ProgRock / Lead: Sources and Datasets

## Real-Player Datasets Covering ProgRock/Lead (from `_datasets/datasets.jsonl`)

No dataset in `_datasets/datasets.jsonl` lists `ProgRock/Lead` in its `covers` array. The only ProgRock row is ADTOF, and it covers `ProgRock/Drums` only. The jazz solo corpora (WJazzD, Charlie Parker Omnibook) and the guitar corpora (GuitarSet, EGDB, GAPS) are real played material, but none of them lists ProgRock and none transcribes odd-meter progressive-rock lead guitar.

This is a real gap for the folder: there is no open, played dataset of progressive-rock lead guitar with note-level timing, bends or vibrato. The figures here are structural only; feel has to come from the recordings listed in the cards.

## Method Books and References Cited in `playbook.json`

- Guthrie Govan, *Creative Guitar 1: Cutting-Edge Techniques* (Sanctuary Publishing, 2002): legato, bending, vibrato, phrasing and target-note playing. Supports the lead skeletons, variation and dynamics.
- Troy Stetina, *Speed Mechanics for Lead Guitar* (Hal Leonard, 1990): picking, articulation and controlled speed. Supports the clipped and accented phrasing.
- Steve Vai, *Vaideology* (Hal Leonard, 2019): scales, modes and chord construction for guitarists. Supports the harmony notes.
- Edward Macan, *Rocking the Classics* (Oxford University Press, 1997): history of English progressive rock. Used only at medium for sections and interplay.

## Genre Context Cited in `genre.md`

- Paul Hegarty and Martin Halliwell, *Beyond and Before: Progressive Rock since the 1960s* (2011)

## Uncertainties and Gaps

- **No dedicated progressive-rock lead guitar method found.** The five odd-meter cards rest on Govan's and Stetina's technique material plus Macan's history. `skeleton` is `high` because the phrasing method supports it directly; `sections`, `harmony` and `interplay` stay `medium`.
- **No dedicated math-rock lead method or transcription found.** The math-rock card marks `skeleton`, `sections` and `interplay` as `low`; only `harmony` is `medium`, from general guitar theory.
- No dataset measures bend depth, vibrato rate or odd-meter lead timing. The `~` durations in `figures.md` show structure, not a performed feel.

Per style:

- **prog-5-4:** bend depth and the slow vibrato on the held notes are described, not measured.
- **prog-7-8:** the bend into the long group and the cut on the last eighth are inferred from the 2+2+3 shape.
- **prog-7-4:** the half-note breathing and the 3-group turn are inferred; no 7/4 lead transcription was used.
- **prog-9-8:** the grace-note slides are a stylistic inference, not a measured ornament.
- **prog-11-8:** the clipped five-cell phrasing is inferred from the meter; no 11/8 lead transcription was used.
- **math-rock-mixed:** no dedicated method exists, so `skeleton`, `sections` and `interplay` stay `low`.
