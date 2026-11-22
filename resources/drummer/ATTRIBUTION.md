# Attribution: Groove MIDI Dataset

`groove_library.bin` is derived from the Groove MIDI Dataset, published by Google Magenta.

- Authors: Jon Gillick, Adam Roberts, Jesse Engel, Douglas Eck, David Bamman (Google Magenta, 2019)
- Dataset page: https://magenta.tensorflow.org/datasets/groove
- License: Creative Commons Attribution 4.0 International (CC BY 4.0), http://creativecommons.org/licenses/by/4.0/

The original MIDI files are not shipped. The library keeps only the derived phrase and fill data that the Drummer uses to replay and recombine real drummers' phrases: quantised positions are replaced by the played ticks, and velocities, hat openness and piece identities are kept as recorded.

## What was extracted

- Source: 1,150 rows of `info.csv` (503 beat files, 647 fill files). The 12 files that are not in 4-4 are skipped, so 1,138 files are read.
- Beat files: 491 performances and 4,844 two-bar phrases (at most 16 phrases per performance). 45 performances have no phrase that qualifies.
- Fill files: 647 fills, each the bar before a landing bar plus the landing hits.
- Events: 201,869 events on 14 pieces mapped from Roland TD-11 note numbers. No note in the used files is outside that mapping.
- Descriptors per phrase and fill (density, syncopation, velocity, ghost count, hat velocity spread, flags), and a swing flag per performance.

## How to regenerate

From the repository root:

```
node scripts/extract-groove-library.mjs
```

The script takes an optional corpus folder and output file. It defaults to `%USERPROFILE%\Documents\Kantus\Content\Groove\groove` and `resources/drummer/groove_library.bin`. The output is deterministic: the same corpus gives a byte identical file.
