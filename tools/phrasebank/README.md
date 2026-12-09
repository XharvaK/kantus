# Phrase bank tools

Offline Python that turns human-played corpora into the phrase bank Kantus
reads. Nothing here touches the C++ tree, and no corpus file or bank output is
ever stored in this repository.

## What it produces

`C:/Users/Xharv/Documents/Kantus/Phrasebank/`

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
the id because the brief's `<source>_<stem>_b<bar>` collides when one file
feeds two roles (GuitarSet bossa comp takes are both guitar and thumb bass)
or two genres (a GigaMIDI file can carry two style labels).

Genres: `pop rock funk_soul jazz bossa`. Roles: `drums bass keys guitar`.
4/4 only.

## Environment

```powershell
py -3 -m venv C:\Users\Xharv\Documents\KantusCorpora\_venv_phrasebank
C:\Users\Xharv\Documents\KantusCorpora\_venv_phrasebank\Scripts\python.exe -m pip install mido
```

Everything is standard library apart from `mido` (MIDI parsing). JAMS is read
with `json` and MusicXML files are not needed.

## Rebuild from scratch

Run from the repository root, in this order. Every script is resumable: it
skips source files whose candidates already exist, and `fetch.py` skips
anything already downloaded or extracted. To rebuild from nothing, delete
`C:/Users/Xharv/Documents/Kantus/Phrasebank/{candidates,holdout,bank}` first.

```powershell
$py = "C:\Users\Xharv\Documents\KantusCorpora\_venv_phrasebank\Scripts\python.exe"

# 1. shared library tests (plain asserts; needs no mido)
py -3 tools\phrasebank\test_common.py

# 2. downloads (POP909, GuitarSet annotations, PiJAMA MIDI) and the
#    GigaMIDI selection + extraction into Datasets/GigaMIDI/selected
& $py tools\phrasebank\fetch.py

# 3. drums (GMD)
& $py tools\phrasebank\ingest_drums.py

# 4. guitar and bossa thumb bass (GuitarSet comp takes)
& $py tools\phrasebank\ingest_guitarset.py

# 5. bass (Lucerne, FiloBass, Gilmore, Brown, GigaMIDI bossa)
& $py tools\phrasebank\ingest_bass.py

# 6. keys (POP909, PiJAMA, GigaMIDI)
& $py tools\phrasebank\ingest_keys.py

# 7. curate (ranks energy/complexity, writes holdout/ and bank/, prints REPORT.md)
& $py tools\phrasebank\curate.py

# 8. validate the bank and the holdout (needs no mido)
py -3 tools\phrasebank\validate.py C:/Users/Xharv/Documents/Kantus/Phrasebank
```

The ingest and fetch steps need `mido`, so run them with the venv interpreter
shown above. `test_common.py` and `validate.py` import `common` without
touching MIDI, so the system `py -3` is enough for them.

`fetch.py --select` re-runs only the GigaMIDI metadata scan and extraction.

## Where the inputs live

| source | path |
|---|---|
| GMD | `C:/Users/Xharv/Documents/Kantus/Content/Groove/groove/` (`info.csv` for style, meter, bpm) |
| Lucerne | `C:/Users/Xharv/Documents/KantusCorpora/lucerne/` (`events.csv` grid + accent, `stimuli.csv` style + tempo) |
| FiloBass | `C:/Users/Xharv/Documents/KantusCorpora/filobass/x/FiloBass ISMIR Publication/midi_fully_aligned/` |
| Gilmore | `C:/Users/Xharv/Documents/Kantus/Datasets/SteveGilmoreAlignedBasslines/` |
| Brown | `C:/Users/Xharv/Documents/Kantus/Datasets/RayBrownAlignedBasslines/` |
| GigaMIDI | `C:/Users/Xharv/Documents/Kantus/Datasets/GigaMIDI/` (metadata CSV + `Final_GigaMIDI_V2.0_Final.zip`) |
| POP909 | downloaded to `C:/Users/Xharv/Documents/Kantus/Datasets/POP909-Dataset/` |
| GuitarSet | downloaded to `C:/Users/Xharv/Documents/Kantus/Datasets/GuitarSet/` (annotations only) |
| PiJAMA | downloaded to `C:/Users/Xharv/Documents/Kantus/Datasets/PiJAMA/` (MIDI only) |

## Decisions that were forced by the data

- **GigaMIDI archive shape.** `Final_GigaMIDI_V2.0_Final.zip` wraps three split
  zips; the training split wraps one zip per instrument category. `fetch.py`
  copies each level to a temporary file, pulls the selected members by name,
  and deletes it. The selection is cached in `Datasets/GigaMIDI/selection.json`
  with the metadata scan counters.
- **GigaMIDI "expressive".** The `loopability (expressive)` column is non-empty
  only for tracks at NOMML level 12 (the paper's expressive class). The
  metadata CSV has no time-signature column, so the meter is read from each
  extracted MIDI and non-4/4 files are skipped.
- **Lucerne grid.** Its MIDI is aligned to audio, so ticks are seconds, not
  beats. The corpus' `events.csv` `position` column is the musical grid and its
  `accent` column the per-note accent; `stimuli.csv` supplies the tempo. Bass
  velocities come from the MIDI notes matched on their time in seconds.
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
- **Caps on phrase volume.** PiJAMA is 5,554 full-length performances and
  POP909 songs run several minutes, so cutting every 4-bar window would write
  gigabytes of candidates for cells that keep 32 phrases. The caps:
  - PiJAMA: at most 300 files, chosen deterministically by sorting the file
    names (relative to the PiJAMA folder) on their sha1 hex digest and taking
    the first 300; at most 20 phrases per file, spread evenly through the
    performance.
  - POP909: every song, at most 12 phrases per song, spread evenly.
  - GigaMIDI keys: at most 300 files per genre (the metadata selection cap).
  - Drums, guitar and bass keep every window; their files are short.
