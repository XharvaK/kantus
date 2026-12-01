# Exempla

Reference library of how professional session musicians play across 26 genres and 227 styles, built for Kantus Komites (formerly Session Players; library formerly SessionBank).

- **Date:** 2026-11-30 (Round 1 complete: 94 of 94; Round 2 in progress: 103 of 112)
- **Built by:** Gemini 4 Neon (scaffold, datasets, Pop, Round 1 audit and cleanup) and DeepSeek V4.1 Flash (post-Pop Round 1 genres)
- **Spec:** `_brief.md` (exact copy of `DATABANK_PROMPT.md`)
- **Progress tracker:** `index.json`
- **Dataset catalog:** `_datasets/datasets.md` and `_datasets/datasets.jsonl` (34 verified entries, including 2 programmed/synthetic warnings)
- **Bass hunt:** `_datasets/bass/` (36 verified sources, coverage and permission routes)
- **Gaps and uncertainties:** `_gaps.md`

## How to Read Exempla

- `_datasets/` catalogs open real-player datasets verified against their official pages, with word-for-word licence quotes, creation methods, and flags for whether timing is unquantised and velocities are real. Feel (microtiming and velocity curves) for Kantus comes only from real recordings, never from the example figures here. `_datasets/bass/` is a deeper bass-only hunt with coverage and permission routes.
- Each `<Genre>/genre.md` describes the genre as a band: tempo/meter/feel, interplay, section arcs, starts and ends, band-level fake signs, reference recordings, sources, confidence, and two original 8-bar test charts (verse and chorus).
- Each `<Genre>/<Instrument>/` folder contains:
  - `playbook.json`: one structured card per style in order, with Kantus `app_id` where matched (`null` otherwise).
  - `figures.md`: structure-only idiomatic figures in strict `pattern` block format (`grooveA`, `grooveB`, `fill1Bar` for Drums/Percussion; `verseCell1`, `verseCell2`, `turnaround` for pitched instruments; plus `verse8` and `chorus8` over the genre test charts for the first style and every style with a Kantus `app_id`).
  - `sources.md`: covering datasets from `_datasets/datasets.jsonl`, books/courses cited in `playbook.json`, and folder-level uncertainties.

## Current Counts (Round 2 in progress)

- **Genres scaffolded:** 26 (227 styles)
- **Total Genre/Instrument folders:** 206 (94 Round 1; 112 Round 2)
- **Completed folders:** 197 / 206 (all 94 Round 1; 103 of 112 Round 2)
- **Completed cards:** 1,749
- **Completed pattern blocks:** 5,743 (Round 1: 2,786. Round 2: 2,957; Pop 192, Rock 128, ProgRock 40, Metal 114, Funk 115, Soul-RnB 156, Gospel 100, Blues 60, Jazz 176, Latin 210, Brazilian 130, Caribbean 160, African 145, Country 128, Hip-Hop 104, Electronic 177, Disco-Dance 138, Ballad-Songwriter 80, Balkan 190, Celtic 104, Nordic 51, Germanic 51, World-Europe 80, MENA 128)
- **Datasets cataloged:** 34 (32 real-player / research corpora + 2 explicitly warned programmed/synthetic corpora)
- **Bass sources cataloged:** 36 in `_datasets/bass/bass_sources.jsonl`

## Bass Hunt

- **Best note-plus-feel sources:** Lucerne Groove Library (no stated corpus licence), FiloBass (non-commercial), IDMT-SMT-Bass-Single-Track (CC BY-NC-ND), Weimar Jazz Database (ODbL), Jazz Trio Database bass onsets (MIT), GigaMIDI (CC BY-NC, partial and scraped).
- **Real timing and dynamics, audio only:** MUSDB18 and MUSDB18-HQ, MedleyDB 1.0 and 2.0, MoisesDB, the Cambridge-MT libraries, Wikiloops.
- **Genres with nothing:** Balkan, Celtic, Nordic, Germanic, MENA, South-Asian.
- **Genres with no note-data source:** Ballad-Songwriter, Cinematic.
- **Permission:** none needed. Kantus is Doc's own DAW and is never shipped or given to anyone, so a licence never rules a source out (rule of 2026-11-30). The licence columns stay as a record only. `_datasets/bass/permissions.md` is kept as a record.

## Status by Genre (Round 1)

| # | Genre | Styles | Round 1 Instruments | Status |
|---|---|---|---|---|
| 1 | `Pop` | 10 | Drums (done), Bass (done), Keys (done), Synth (done) | Round 1 complete (40 cards, 140 blocks) |
| 2 | `Rock` | 10 | Drums (done), Bass (done), Keys (done) | Round 1 complete (30 cards, 104 blocks) |
| 3 | `ProgRock` | 6 | Drums (done), Bass (done), Keys (done), Synth (done) | Round 1 complete (24 cards, 80 blocks; math-rock uses a 30-step 4/4+7/8 cycle) |
| 4 | `Metal` | 12 | Drums (done), Bass (done), Keys (done), Synth (done) | Round 1 complete (48 cards, 152 blocks) |
| 5 | `Funk` | 7 | Drums (done), Bass (done), Keys (done), Synth (done) | Round 1 complete (28 cards, 94 blocks) |
| 6 | `Soul-RnB` | 8 | Drums (done), Bass (done), Keys (done), Synth (done) | Round 1 complete (32 cards, 116 blocks) |
| 7 | `Gospel` | 6 | Drums (done), Bass (done), Keys (done), Synth (done) | Round 1 complete (24 cards, 84 blocks) |
| 8 | `Blues` | 6 | Drums (done), Bass (done), Keys (done) | Round 1 complete (18 cards, 66 blocks) |
| 9 | `Jazz` | 14 | Drums (done), Bass (done), Keys (done), Synth (done) | Round 1 complete (56 cards, 178 blocks) |
| 10 | `Latin` | 11 | Drums (done), Bass (done), Keys (done), Synth (done) | Round 1 complete (44 cards, 140 blocks) |
| 11 | `Brazilian` | 8 | Drums (done), Bass (done), Keys (done) | Round 1 complete (24 cards, 80 blocks) |
| 12 | `Caribbean` | 10 | Drums (done), Bass (done), Keys (done), Synth (done) | Round 1 complete (40 cards, 136 blocks) |
| 13 | `African` | 9 | Drums (done), Bass (done), Keys (done), Synth (done) | Round 1 complete (36 cards, 116 blocks) |
| 14 | `Country` | 10 | Drums (done), Bass (done), Keys (done) | Round 1 complete (30 cards, 98 blocks) |
| 15 | `Hip-Hop` | 8 | Drums (done), Bass (done), Keys (done), Synth (done) | Round 1 complete (32 cards, 112 blocks) |
| 16 | `Electronic` | 19 | Drums (done), Bass (done), Keys (done), Synth (done) | Round 1 complete (76 cards, 268 blocks) |
| 17 | `Disco-Dance` | 7 | Drums (done), Bass (done), Keys (done), Synth (done) | Round 1 complete (28 cards, 92 blocks) |
| 18 | `Ballad-Songwriter` | 6 | Drums (done), Bass (done), Keys (done) | Round 1 complete (18 cards, 64 blocks) |
| 19 | `Balkan` | 12 | Drums (done), Bass (done), Keys (done) | Round 1 complete (36 cards, 114 blocks) |
| 20 | `Celtic` | 8 | Drums (done), Bass (done), Keys (done) | Round 1 complete (24 cards, 78 blocks) |
| 21 | `Nordic` | 5 | Drums (done), Bass (done), Keys (done) | Round 1 complete (15 cards, 51 blocks) |
| 22 | `Germanic` | 5 | Drums (done), Bass (done), Keys (done) | Round 1 complete (15 cards, 51 blocks) |
| 23 | `World-Europe` | 6 | Drums (done), Bass (done), Keys (done) | Round 1 complete (18 cards, 60 blocks) |
| 24 | `MENA` | 10 | Drums (done), Bass (done), Keys (done), Synth (done) | Round 1 complete (40 cards, 128 blocks) |
| 25 | `South-Asian` | 6 | Drums (done), Bass (done), Keys (done), Synth (done) | Round 1 complete (24 cards, 80 blocks) |
| 26 | `Cinematic` | 8 | Drums (done), Bass (done), Keys (done), Synth (done) | Round 1 complete (32 cards, 104 blocks) |

## Status by Genre (Round 2)

| # | Genre | Round 2 Instruments | Status |
|---|---|---|---|
| 1 | `Pop` | Percussion, Guitar, Horns, Strings, Voices, Lead (done) | Round 2 complete (60 cards, 192 blocks) |
| 2 | `Rock` | Percussion, Guitar, Voices, Lead (done) | Round 2 complete (40 cards, 128 blocks) |
| 3 | `ProgRock` | Guitar, Lead (done) | Round 2 complete (12 cards, 40 blocks) |
| 4 | `Metal` | Guitar, Voices, Lead (done) | Round 2 complete (36 cards, 114 blocks) |
| 5 | `Funk` | Percussion, Guitar, Horns, Voices, Lead (done) | Round 2 complete (35 cards, 115 blocks) |
| 6 | `Soul-RnB` | Percussion, Guitar, Horns, Strings, Voices, Lead (done) | Round 2 complete (48 cards, 156 blocks) |
| 7 | `Gospel` | Percussion, Guitar, Horns, Voices, Lead (done) | Round 2 complete (30 cards, 100 blocks) |
| 8 | `Blues` | Guitar, Horns, Lead (done) | Round 2 complete (18 cards, 60 blocks) |
| 9 | `Jazz` | Percussion, Guitar, Horns, Lead (done) | Round 2 complete (56 cards, 176 blocks) |
| 10 | `Latin` | Percussion, Guitar, Horns, Strings, Voices, Lead (done) | Round 2 complete (66 cards, 210 blocks) |
| 11 | `Brazilian` | Percussion, Guitar, Horns, Voices, Lead (done) | Round 2 complete (40 cards, 130 blocks) |
| 12 | `Caribbean` | Percussion, Guitar, Horns, Voices, Lead (done) | Round 2 complete (50 cards, 160 blocks) |
| 13 | `African` | Percussion, Guitar, Horns, Voices, Lead (done) | Round 2 complete (45 cards, 145 blocks) |
| 14 | `Country` | Guitar, Strings, Voices, Lead (done) | Round 2 complete (40 cards, 128 blocks) |
| 15 | `Hip-Hop` | Percussion, Guitar, Voices, Lead (done) | Round 2 complete (32 cards, 104 blocks) |
| 16 | `Electronic` | Percussion, Voices, Lead (done) | Round 2 complete (57 cards, 177 blocks) |
| 17 | `Disco-Dance` | Percussion, Guitar, Horns, Strings, Voices, Lead (done) | Round 2 complete (42 cards, 138 blocks) |
| 18 | `Ballad-Songwriter` | Guitar, Strings, Voices, Lead (done) | Round 2 complete (24 cards, 80 blocks) |
| 19 | `Balkan` | Percussion, Guitar, Horns, Strings, Lead (done) | Round 2 complete (60 cards, 190 blocks) |
| 20 | `Celtic` | Percussion, Guitar, Strings, Lead (done) | Round 2 complete (32 cards, 104 blocks) |
| 21 | `Nordic` | Guitar, Strings, Lead (done) | Round 2 complete (15 cards, 51 blocks) |
| 22 | `Germanic` | Horns, Strings, Lead (done) | Round 2 complete (15 cards, 51 blocks) |
| 23 | `World-Europe` | Percussion, Guitar, Strings, Lead (done) | Round 2 complete (24 cards, 80 blocks) |
| 24 | `MENA` | Percussion, Strings, Voices, Lead (done) | Round 2 complete (40 cards, 128 blocks) |
| 25 | `South-Asian` | Percussion, Strings, Voices, Lead | todo |
| 26 | `Cinematic` | Percussion, Horns, Strings, Voices, Lead | todo |
