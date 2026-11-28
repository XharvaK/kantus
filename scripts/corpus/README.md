# Player corpus bands

`build-player-bands.mjs` reads human MIDI corpora and writes `resources/players/bands.json`:
percentile bands (p10 to p90, sample count, source) per style family and metric. The metric
definitions are the shared contract in `W1_METRIC_DEFINITIONS.md` (session players).

## Sources and licences

| Dataset | Used for | Licence | Files used |
|---|---|---|---|
| Groove MIDI Dataset v1.0.0, MIDI only (Magenta) | drums: beat takes | CC BY 4.0 | 470 |
| E-GMD v1.0.0, MIDI only (Magenta) | drums: no new takes (see below) | CC BY 4.0 | 0 |
| MAESTRO v3.0.0, MIDI (Magenta) | piano keys: voice leading, pedal | CC BY-NC-SA 4.0 | 1276 |
| POP909 (Music X Lab), MIDI with beat and chord annotations | pop piano keys, timing | MIT | 880 |

MAESTRO is non-commercial and share-alike. `bands.json` holds only derived statistics
(percentiles and counts), never MIDI or note data. Keep it that way if the file is reused.

Fallback bands (`"source": "fallback"`) come from spec 38 sections 10.1 and 10.2 for
bass, metal, folk and electronic families. They are not measured here.

## Raw data (never committed)

Keep the corpora outside the repository. `.gitignore` ignores `corpus-raw/` as well, in case
a copy is placed inside the tree.

```
mkdir -p /home/claude/corpus/raw && cd /home/claude/corpus/raw
unzip gmd-midionly.zip -d gmd-midionly
unzip egmd-midi.zip -d egmd-midi
unzip maestro-midi.zip -d maestro-midi
cp -r /home/claude/corpus/pop909/POP909 POP909      # POP909 git clone, folder POP909/
```

The script finds each dataset by its metadata file (`info.csv`, `e-gmd-v1.0.0.csv`,
`maestro-v3.0.0.csv`) and the `POP909` folder, so the layout inside the folder does not matter.

## Run

From the repository root (Node 22, no npm dependencies, about 5 seconds):

```
node scripts/corpus/build-player-bands.mjs --raw /home/claude/corpus/raw --out resources/players/bands.json
```

The output is deterministic: sorted keys, 4 decimals, no timestamps. Running twice gives
identical bytes.

## Choices that matter

- **E-GMD dedupe.** Every E-GMD beat take is a kit re-render of a GMD performance with the same
  id. Ticks, pitches and velocities match the GMD file exactly. Ids already in GMD are skipped,
  so E-GMD adds no samples.
- **Drum windows** are 2 bars (contract sample unit). Only `beat` takes are used; `fill` takes are
  skipped. Pitch 22 and 26 count as hats (GMD hat aliases; the contract table does not list them).
- **Swing windows** use positions in [0.40, 0.71] of the beat (swingRatio8) or of the eighth
  (swingRatio16), as revised in the contract. The old [0.33, 0.80] read straight sixteenths as 0.625.
  Positions are measured against the local beat: each beat's reference is the median start of
  hats and ride within 0.15 beats of it (the grid point when there are none). Eighths work the
  same way with a 0.5-beat grid.
- **Fill bars** (no spans in corpus): the last 2 beats hold 2 or more toms, or 4 or more snares
  at v >= 50 AND at least twice as many such snares as the first 2 beats of the bar.
- **Informative bands** (`"informative": true`) are reported, never gated: `keys-pop`
  microtimingSdMs (POP909 MIDI is quantised), `keys-pop` and `keys-piano` pedalLiftClarity
  (POP909 and MAESTRO), `keys-pop` chordToneShare (chord tones come from the same annotation).
- **Pedal gates.** Where pedalLiftClarity has only informative corpus bands, the spec gate
  (p15 0.90, p85 1.0, `source: fallback`, shares clamped to 1.0) is the `pedalLiftClarity` band.
  The informative corpus band is kept under `pedalLiftClarity.corpus`, because one family and
  metric can hold only one band.
- **MAESTRO** has no bar or beat grid. Windows are 16 quarter-note beats of performance time
  (4/4 assumed). Chord changes come from chord groups: a change is a group whose pitch-class set
  differs from the previous group by 2 or more pitch classes (symmetric difference). MAESTRO timing
  is not measured.
- **POP909**: windows follow the annotated downbeats (3/4 and 4/4 only; other meters are skipped).
  Chord changes and chord tones come from `chord_midi.txt`. Only the PIANO track is used. The
  `versions/` alternates are ignored.
- **Keys families** are `keys-pop` (POP909) and `keys-piano` (MAESTRO). Bass families are
  `bass-*`, so the same family name never carries two sources.
- **Fallback percentiles.** p15 and p85 are the published range ends. The other percentiles are
  linear between them (not published). Fallback bands have `n: 0`.
- **styleFamilies** is nested by role (`drummer`, `bass`, `keys`) because `gospel` and `afrobeat`
  are both drummer and bass style ids.
- Bands with fewer than 10 samples are left out.

## Observations (data as measured, not adjusted)

- Funk and rock have almost the same snare ghost-to-accent gap in GMD (per-note means about 85
  and 84; window p50 82.1 and 82.4). Funk differs in ghost density (p50 6 vs 1), not in the gap.
- Jazz microtimingSdMs is wide: p15 5.1, p50 10.6, p85 20.1 ms per 2-bar window. The spec's
  4 to 10 ms is narrower than the measured spread.
- GMD jazz swing: the pooled, note-weighted mean of in-window positions is 0.56 (0.57 without
  pedal hat 44), but the band is the median of per-window means (2 bars, at least 8 notes):
  mean of window means 0.52, median 0.50. The band follows the per-window contract. The
  `jazz` family also includes the GMD `neworleans` takes (jazz-only median 0.501, with them 0.498).
- MAESTRO pedalLiftClarity p50 is 0.2 at the 40 ms tolerance, well below the spec's 90% target.
  The gate stays at the spec value; the corpus number is informative.
