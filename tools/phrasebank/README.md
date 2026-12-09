# Phrase bank tools

Offline Python that turns human-played corpora into the phrase bank Kantus
reads. Nothing here touches the C++ tree, and no corpus file or bank output is
ever stored in this repository.

## Paths

Every tool reads its roots from `paths.py`:

| variable | default | holds |
|---|---|---|
| `KANTUS_DATASETS` | `~/Documents/Kantus/Datasets` | GigaMIDI, GuitarSet, POP909, ... |
| `KANTUS_CORPORA` | `~/Documents/KantusCorpora` | Lucerne, FiloBass |
| `KANTUS_PHRASEBANK_ROOT` | `~/Documents/Kantus/Phrasebank` | candidates, holdout, bank |
| `KANTUS_GROOVE` | `~/Documents/Kantus/Content/Groove/groove` | GMD |

## What it produces

`$KANTUS_PHRASEBANK_ROOT/` (default `~/Documents/Kantus/Phrasebank/`)

- `candidates/<source>/<genre>_<role>.jsonl` — every phrase cut from a source
  file, one JSON object per line, holdout phrases included (`"holdout": true`).
  Energy and complexity are still raw here.
- `holdout/<source>/<genre>_<role>.jsonl` — the phrases that the sha1 rule
  sends to the holdout, written by `curate.py` with percentile ranks; they
  never enter the bank.
- `bank/<genre>_<role>.json` — the curated bank, up to 32 grooves (plus up to
  8 fills for drums) per file, ordered by energy then id.
- `bank/index.json` — version, build date and per file counts.
- `bank/REPORT.md` — the ingest and coverage report.

Ids are `<source>_<genre>_<role>_<file stem>_b<bar>`. Genre and role are in
the id because one source file can feed two roles (GuitarSet bossa comp takes
are both guitar and thumb bass) or two genres (a GigaMIDI file can carry two
style labels).

Genres: `pop rock funk_soul jazz bossa`. Roles: `drums bass keys guitar`.
4/4 only.

## Environment

```powershell
py -3 -m venv $HOME\Documents\KantusCorpora\_venv_phrasebank
$HOME\Documents\KantusCorpora\_venv_phrasebank\Scripts\python.exe -m pip install mido
```

Everything is standard library apart from `mido` (MIDI parsing). JAMS is read
with `json` and MusicXML files are not needed.

## Rebuild from scratch

Run from the repository root, in this order. Every script is resumable: it
skips source files whose candidates already exist, and `fetch.py` skips
anything already downloaded or extracted. To rebuild from nothing, delete
`$KANTUS_PHRASEBANK_ROOT/{candidates,holdout,bank}` first.

```powershell
$root = Join-Path $HOME "Documents\Kantus\Phrasebank"
$py = Join-Path $HOME "Documents\KantusCorpora\_venv_phrasebank\Scripts\python.exe"

# 1. shared library tests (plain asserts; needs no mido)
py -3 tools\phrasebank\test_common.py

# 2. downloads (POP909, GuitarSet annotations) and the GigaMIDI selection +
#    extraction into $KANTUS_DATASETS/GigaMIDI/selected
& $py tools\phrasebank\fetch.py

# 3. drums (GMD)
& $py tools\phrasebank\ingest_drums.py

# 4. guitar and bossa thumb bass (GuitarSet comp takes)
& $py tools\phrasebank\ingest_guitarset.py

# 5. bass (Lucerne, FiloBass on the score grid, GigaMIDI bossa)
& $py tools\phrasebank\ingest_bass.py

# 6. keys (POP909, GigaMIDI)
& $py tools\phrasebank\ingest_keys.py

# 7. curate (filters, ranks energy/complexity, writes holdout/ and bank/,
#    prints REPORT.md)
& $py tools\phrasebank\curate.py

# 8. validate the bank and the holdout (needs no mido)
py -3 tools\phrasebank\validate.py $root
```

The ingest and fetch steps need `mido`, so run them with the venv interpreter
shown above. `test_common.py` and `validate.py` import `common` without
touching MIDI, so the system `py -3` is enough for them.

`fetch.py --select` re-runs only the GigaMIDI metadata scan and extraction.

## Where the inputs live

Paths are relative to the roots in `paths.py`.

| source | path |
|---|---|
| GMD | `$KANTUS_GROOVE/` (`info.csv` for style, meter, bpm) |
| Lucerne | `$KANTUS_CORPORA/lucerne/` (`events.csv` grid + accent, `stimuli.csv` style + tempo) |
| FiloBass | `$KANTUS_CORPORA/filobass/x/FiloBass ISMIR Publication/` (`midi_from_score/` grid, `midi_fully_aligned/` played timing) |
| GigaMIDI | `$KANTUS_DATASETS/GigaMIDI/` (metadata CSV + `Final_GigaMIDI_V2.0_Final.zip`) |
| POP909 | downloaded to `$KANTUS_DATASETS/POP909-Dataset/` |
| GuitarSet | downloaded to `$KANTUS_DATASETS/GuitarSet/` (annotations only) |

## Sources not used

- **Gilmore**, **Brown**: audio-aligned bass MIDI at a nominal tempo. Their
  ticks are played seconds, not beats, so onset phases spread evenly over the
  beat and no honest grid can be recovered. The ingest code stays (run it with
  `ingest_bass.py --source gilmore|brown`), but neither source feeds the bank.
- **PiJAMA**: transcribed solo piano with no beat grid either - the MIDI follows
  the performance, not a score. The ingest code stays
  (`ingest_keys.py --source pijama`), but it does not feed the bank.

## Decisions that were forced by the data

- **GigaMIDI archive shape.** `Final_GigaMIDI_V2.0_Final.zip` wraps three split
  zips; the training split wraps one zip per instrument category. `fetch.py`
  copies each level to a temporary file, pulls the selected members by name,
  and deletes it. The selection is cached in `$KANTUS_DATASETS/GigaMIDI/selection.json`
  with the metadata scan counters.
- **GigaMIDI "expressive".** The `loopability (expressive)` column is non-empty
  only for tracks at NOMML level 12 (the paper's expressive class). The
  metadata CSV has no time-signature column, so the meter is read from each
  extracted MIDI and non-4/4 files are skipped.
- **GigaMIDI keys.** A keys part is selected by program only (pianos 0-7,
  organs 16-23); there is no fallback track. Jazz joins rock, funk/soul and
  bossa under the same expressive filter and 300-file cap.
- **Lucerne grid.** Its MIDI is aligned to audio, so ticks are seconds, not
  beats. The corpus' `events.csv` `position` column is the musical grid and its
  `accent` column the per-note accent; `stimuli.csv` supplies the tempo. Bass
  velocities come from the MIDI notes matched on their time in seconds.
- **FiloBass grid.** `midi_fully_aligned` holds the played seconds at a nominal
  120 bpm, so its ticks are not beats. `midi_from_score` holds the same notes,
  in the same order, on the score's grid. `ingest_bass.py` pairs the two by
  note index and fits a tempo locally through the on-beat notes; each note's
  beat is its score beat plus its residual against that fit.
- **GuitarSet grid.** The JAMS beat annotation is the grid, per the brief. The
  six `note_midi` annotations are in string order 0..5, which supplies `string`
  and `fret`; JAMS has no velocity, so notes carry 90.
- **POP909.** The `PIANO` track is the keys part; `chord_midi.txt` supplies the
  chord labels. The file is quantized to the midpoint between sixteenths, so
  its offsets are a constant ~1/24 beat rather than zero.
- **Hands.** Only an explicit left/right track name counts as a hand split;
  otherwise each note is LH when it is below both the phrase median pitch and
  C4.
- **Percentile ranks.** Energy and complexity are ranked per genre and role
  over candidates and holdout together, so the ranking runs in `curate.py`,
  after every source has been ingested.
- **Per-file filters.** Before ranking, `curate.py` judges each (candidate file,
  source file) pair over all its phrases and drops the whole pair when the
  data is not what the role claims: a near-uniform onset-phase histogram
  (`grid`), a chordal/dense/high part for bass (`not_bass`), or a dense part
  outside the piano register for keys (`not_keys`).
- **Thin cells.** When a genre/role cell has fewer than 4 source files after
  the filters, none of its phrases goes to the holdout and the per-file cap
  rises to `ceil(32 / files)`, so 32 grooves can still be picked.
- **Caps on phrase volume.** POP909 songs run several minutes, so cutting
  every 4-bar window would write gigabytes of candidates for cells that keep
  32 phrases. The caps: POP909 keeps every song at up to 12 phrases per song,
  spread evenly; GigaMIDI keeps at most 300 files per genre and role (the
  metadata selection cap). Drums, guitar and bass keep every window; their
  files are short.
