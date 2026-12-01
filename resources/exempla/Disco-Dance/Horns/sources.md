# Disco-Dance / Horns: Sources and Datasets

## Real-Player Datasets Covering Disco-Dance/Horns (from `_datasets/datasets.jsonl`)

No row in `_datasets/datasets.jsonl` has `Disco-Dance/Horns` in its `covers` array. The four rows that name this genre are drum and bass only: The Lucerne Groove Library (2026 Expansion), the Lucerne Groove Research Library (Original 250 Drum Beats), Drum Groove Timing Corpora and MDB Drums all name `Disco-Dance/Drums`, and the Lucerne Groove Library (2026 Expansion) also names `Disco-Dance/Bass`. None of them contains horn parts, so no dataset licence is quoted here and the velocity digits in `figures.md` are written attack weights, not measured dynamics.

## Books and References Cited in `playbook.json`

- Peter Shapiro, *Turn the Beat Around: The Secret History of Disco* (2005)
- Alice Echols, *Hot Stuff: Disco and the Remaking of American Culture* (2010)
- Simon Reynolds, *Energy Flash: A Journey Through Rave Music and Dance Culture* (1998)
- Simon Reynolds, *Rip It Up and Start Again: Postpunk 1978-1984* (2005)
- Simon Reynolds, *Retromania: Pop Culture's Addiction to Its Own Past* (2011)
- Samuel Adler, *The Study of Orchestration* (3rd ed., 2002)
- Mark Levine, *The Jazz Theory Book* (1995)
- Rick Snoman, *Dance Music Manual* (4th ed., 2019)
- Mark Vail, *The Synthesizer* (2014)
- John Seabrook, *The Song Machine: Inside the Hit Factory* (2015)
- Ben Cardew, *Daft Punk's Discovery: The Future Unfurled* (2021)

## Uncertainties and Gaps

- **No dedicated disco horn-section method**: the stab and answer style is heard on the records and described in the history books, but no method book teaches it. `skeleton` is `medium` for disco only and `low` for every other style.
- **No measured horn data**: the dataset rows are drums and bass, so the velocity digits are authored attack weights, not measured section dynamics.
- **Philadelphia**: the chorale writing is audible but not documented in a method; `skeleton` is `low`, while `sections`, `harmony` and `interplay` rest on the history books and the orchestration manual at `medium`.
- **Synth-brass styles**: for hi-NRG, Italo-disco and Eurodance the folder notates the written brass part even when it is played on a synth. The patch description rests on the production histories at `medium`; Italo `harmony` and `interplay` are `low` because no source documents the voicing practice.
- **French touch**: the horns are a filtered sample, and the exact source record is not identified; `harmony` and `interplay` are `low`.
