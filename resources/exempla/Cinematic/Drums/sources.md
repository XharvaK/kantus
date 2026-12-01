# Cinematic / Drums: Sources and Datasets

## Real-Player Datasets Covering Cinematic/Drums (from `_datasets/datasets.jsonl`)

**None.** No row in `_datasets/datasets.jsonl` lists `Cinematic/Drums` in its `covers` array. The drum corpora in the file (Lucerne Groove Library, Drum Groove Timing Corpora, MDB Drums, IDMT-SMT-Drums, ADTOF, STAR Drums, MedleyDB, MoisesDB) cover pop, rock, funk, soul, disco, hip-hop, metal, jazz, Latin, Caribbean and country folders. None of them contains film-scoring sessions, trailer percussion or orchestral colour played on a kit, and none is labelled with a Cinematic style.

There is therefore no measured evidence in this bank for Cinematic drum timing, velocity or fill placement. Every card says so in a `No dedicated ... found` source entry, and the fields that rest on that entry are marked `low`.

*(Groove MIDI Dataset and E-GMD are in use in Kantus and are excluded from `_datasets/` per the brief, so they are not used here either.)*

## Books, Courses and References Cited in `playbook.json`

- Fred Karlin and Rayburn Wright, *On the Track: A Guide to Contemporary Film Scoring* (2nd ed., 2004)
- Richard Davis, *Complete Guide to Film Scoring* (2nd ed., 2010)
- Andrea Pejrolo and Richard DeRosa, *Acoustic and MIDI Orchestration for the Contemporary Composer* (2nd ed., 2017)
- Samuel Adler, *The Study of Orchestration* (4th ed., 2016)
- Ertugrul Sevsay, *The Cambridge Guide to Orchestration* (2013)
- Bobby Owsinski, *The Mixing Engineer's Handbook* (4th ed., 2017)
- Mike Senior, *Mixing Secrets for the Small Studio* (2nd ed., 2018)
- Michel Chion, *Audio-Vision: Sound on Screen* (1994)
- Brian Eno, liner notes to *Ambient 1: Music for Airports* (1978)
- David Toop, *Ocean of Sound* (1995)
- Kathryn Kalinak, *Film Music: A Very Short Introduction* (2010)
- Mervyn Cooke, *A History of Film Music* (2008)

## How These Sources Are Used

- The film-scoring books (Karlin and Wright, Davis) supply cue structure, section function and the relationship between hit points and accents. They support `sections`, `phrase_ends` and parts of `skeleton`, but they describe the score, not how a session drummer plays a kit.
- The orchestration books (Adler, Sevsay) support the waltz frame, low-drum weight and the accent patterns of orchestral percussion at `medium`.
- The mixing books (Owsinski, Senior) support `setup` and the dynamic description only. They say nothing about how the part is played, so no `skeleton`, `sections` or `interplay` field rests on them alone.
- Chion, Eno and Toop support the ambient and suspense texture at `medium`; they are writing about sound and listening, not about drum technique.
- Kalinak and Cooke support the western lope and its period scoring context at `medium`.

## Uncertainties and Gaps

- **No playing evidence at all for Cinematic drums.** Unlike the Pop folder, there is no dataset in the bank from which to measure where a real player places a fill or how hard a trailer percussion hit is struck. `skeleton` is `low` on the trailer-hybrid, emotional-piano and ambient-score cards, and `interplay` is `low` on every card.
- **Trailer-hybrid is a production idiom, not a school.** There is no recognised method book for trailer percussion. The figure is a reconstruction from scoring practice and from listening; it should be treated as a scaffold, not a transcription.
- **Half-time readings.** Trailer cues are often notated at double the felt tempo. The cards give a tempo range but the felt pulse may be half of the written value.
- **Hybrid setup varies by studio.** The kit listed is one common configuration. Whether the low drums are real taiko, sampled taiko or a synth sub is a production choice, not a playing rule.
- **No card claims a measured orchestra.** The figures are structural only.
