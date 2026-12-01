# Cinematic / Keys: Sources and Datasets

## Real-Player Datasets Covering Cinematic/Keys (from `_datasets/datasets.jsonl`)

Three rows list `Cinematic/Keys` in their `covers` array. All three are solo piano, and none is a film-scoring session.

1. **ATEPP (Automatically Transcribed Expressive Piano Performance)** (`https://zenodo.org/records/6927429`): 11,674 performances (about 1,000 hours, 49 pianists, 25 classical composers), transcribed by an algorithm from real classical piano audio recordings; timing left unquantised, velocities not real. Licence quoted from the row: "Creative Commons Attribution 4.0 International".
2. **ASAP (Aligned Scores and Performances)** (`https://github.com/fosfrancesco/asap-dataset`): 1,067 MIDI performances (about 92 hours) aligned to 222 to 236 Western classical scores; played live on a MIDI instrument (Disklavier), timing unquantised, velocities real. Licence quoted from the row: "The dataset is made available under a Creative Commons Attribution Non-Commercial Share-Alike 4.0 (CC BY-NC-SA 4.0) license."
3. **Aria-MIDI** (`https://github.com/loubbrad/aria-midi`): 1,186,253 MIDI files (about 100,629 hours) of solo piano across genres; transcribed by an algorithm from real solo-piano audio recordings, timing unquantised, velocities not real. Licence quoted from the row: "Aria-MIDI is distributed with the CC-BY-NC-SA 4.0 license."

**The limitation, stated plainly.** ATEPP, ASAP and Aria-MIDI are classical and expressive solo-piano performance datasets. They contain no film cues, no cinematic style labels, no pads, no harp and no orchestral reductions, and they cannot show how a scoring pianist voices a trailer hit or a waltz accompaniment. They are cited only for `register` and for the general dynamic behaviour of the piano. No card claims that they support a Cinematic figure.

## Books, Courses and References Cited in `playbook.json`

- Fred Karlin and Rayburn Wright, *On the Track: A Guide to Contemporary Film Scoring* (2nd ed., 2004)
- Samuel Adler, *The Study of Orchestration* (4th ed., 2016)
- Nikolai Rimsky-Korsakov, *Principles of Orchestration* (1922)
- Andrea Pejrolo and Richard DeRosa, *Acoustic and MIDI Orchestration for the Contemporary Composer* (2nd ed., 2017)
- Mark Harrison, *The Pop Piano Book* (1998)
- Bobby Owsinski, *The Mixing Engineer's Handbook* (4th ed., 2017)
- Michel Chion, *Audio-Vision: Sound on Screen* (1994)
- Brian Eno, liner notes to *Ambient 1: Music for Airports* (1978)
- David Toop, *Ocean of Sound* (1995)
- Kathryn Kalinak, *Film Music: A Very Short Introduction* (2010)

## How These Sources Are Used

- Harrison supports the piano cards at `high` where the field is a playing method: the broken-chord ballad figure (emotional-piano) and its voicings.
- Karlin and Wright, Adler, Rimsky-Korsakov and Pejrolo and DeRosa support the arrangement side: the hit-driven trailer texture, the ostinato reduction, the waltz frame and the action stab map. Those fields are `medium` because a scoring text describes the score, not a keyboard player's touch.
- Owsinski supports `setup` and the dynamic description of the trailer keys.
- Eno, Toop and Chion support the ambient and suspense cards at `medium`.
- Kalinak supports the western card's period context.

## Uncertainties and Gaps

- **The datasets are classical.** ATEPP, ASAP and Aria-MIDI cannot be used as evidence for a Cinematic figure. Every Keys card that cites them says so in the source entry, and they are attached to `register` and `dynamics` only.
- **No pads or harp in any dataset.** The ambient-score and fantasy-orchestral cards describe pad and harp behaviour that no row in `_datasets` measures; those fields are `low` or `medium`, never `high`.
- **Trailer keys are a mockup practice.** The cluster hits on the trailer-hybrid card are reconstructed from scoring practice; there is no measured trailer session in the bank.
- **Voicing notation.** `[mono]` is used for every arpeggiated lane (one note at a time), even where the harmony implies a chord. `[cluster]` is reserved for stacks of three to six notes.
- **No card claims a real orchestra.** The figures are structural only.
