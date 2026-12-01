# Cinematic / Bass: Sources and Datasets

## Real-Player Datasets Covering Cinematic/Bass (from `_datasets/datasets.jsonl`)

**None.** No row in `_datasets/datasets.jsonl` lists `Cinematic/Bass` in its `covers` array.

The bass rows in the file are all jazz or song-based: FiloBass, the Steve Gilmore Aligned Basslines Dataset and the Ray Brown Aligned Basslines Dataset are walking jazz bass aligned to scores; IDMT-SMT-Bass-Single-Track and IDMT-SMT-Bass are isolated pop/rock/funk bass recordings used for note detection; Lucerne Groove Library (2026 Expansion) and MoisesDB contain pop and rock bass stems. None of them is a film-scoring session and none carries a Cinematic style label. The classical piano datasets (ATEPP, ASAP, Aria-MIDI) cover Cinematic/Keys only and contain no bass part.

There is therefore no measured evidence in this bank for Cinematic bass timing or velocity. Every card carries a `No dedicated ... found` entry, and the fields that rest on it are marked `low`.

## Books, Courses and References Cited in `playbook.json`

- Fred Karlin and Rayburn Wright, *On the Track: A Guide to Contemporary Film Scoring* (2nd ed., 2004)
- Ed Friedland, *Hal Leonard Bass Method Complete Edition* (1998)
- Samuel Adler, *The Study of Orchestration* (4th ed., 2016)
- Nikolai Rimsky-Korsakov, *Principles of Orchestration* (1922)
- Mark Harrison, *The Pop Piano Book* (1998)
- Andrea Pejrolo and Richard DeRosa, *Acoustic and MIDI Orchestration for the Contemporary Composer* (2nd ed., 2017)
- Michel Chion, *Audio-Vision: Sound on Screen* (1994)
- Brian Eno, liner notes to *Ambient 1: Music for Airports* (1978)
- David Toop, *Ocean of Sound* (1995)
- Kathryn Kalinak, *Film Music: A Very Short Introduction* (2010)

## How These Sources Are Used

- Karlin and Wright supply the cue structure: where a bass holds, where it moves, and where it clears for a hit. They support `sections` and `phrase_ends`.
- Friedland supports `harmony` (root, fifth, octave, chromatic approach) and `register`. It is a general bass method, not a film-scoring one, so `harmony` stays at `medium`.
- Adler and Rimsky-Korsakov support the orchestral voices: low strings in octaves for epic-ostinato, the pizzicato waltz frame for fantasy-orchestral, and the weight of the low end at a peak.
- Harrison supports the piano left-hand role on emotional-piano.
- Chion, Eno and Toop support the suspense and ambient cards at `medium`; they write about texture and listening, not about bass playing.

## Uncertainties and Gaps

- **No playing evidence for Cinematic bass.** The `skeleton` fields are idiom reconstructions, not measurements. On the trailer-hybrid, suspense-pulse and ambient-score cards the skeleton is `low`.
- **The voice changes inside the folder.** Some cards describe a sub synth, some low strings, some a piano left hand. The lane is always `bass`, but a player switching instruments should follow the `setup` field of each card.
- **Trailer low end is a production decision.** Whether the sub is a sine synth, a low string section or both is chosen in the mix; the figure describes the note placement, not the sound design.
- **No measured orchestra.** No figure claims to come from a real orchestral session.
