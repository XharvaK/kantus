# Disco-Dance / Strings: Sources and Datasets

## Real-Player Datasets Covering Disco-Dance/Strings (from `_datasets/datasets.jsonl`)

No row in `_datasets/datasets.jsonl` has `Disco-Dance/Strings` in its `covers` array. The four rows that name this genre are drum and bass only: The Lucerne Groove Library (2026 Expansion), the Lucerne Groove Research Library (Original 250 Drum Beats), Drum Groove Timing Corpora and MDB Drums all name `Disco-Dance/Drums`, and the Lucerne Groove Library (2026 Expansion) also names `Disco-Dance/Bass`. None of them contains string parts, so no dataset licence is quoted here and the velocity digits in `figures.md` are written bowing weights, not measured dynamics.

## Books and References Cited in `playbook.json`

- Peter Shapiro, *Turn the Beat Around: The Secret History of Disco* (2005)
- Alice Echols, *Hot Stuff: Disco and the Remaking of American Culture* (2010)
- Simon Reynolds, *Energy Flash: A Journey Through Rave Music and Dance Culture* (1998)
- Simon Reynolds, *Rip It Up and Start Again: Postpunk 1978-1984* (2005)
- Simon Reynolds, *Retromania: Pop Culture's Addiction to Its Own Past* (2011)
- Samuel Adler, *The Study of Orchestration* (3rd ed., 2002)
- Rick Snoman, *Dance Music Manual* (4th ed., 2019)
- Mark Vail, *The Synthesizer* (2014)
- John Seabrook, *The Song Machine: Inside the Hit Factory* (2015)
- Ben Cardew, *Daft Punk's Discovery: The Future Unfurled* (2021)

## Uncertainties and Gaps

- **No dedicated disco string-section method**: the phrasing and the section size are audible on the records and described in the history books, but no method teaches the disco string style. `skeleton` is `medium` for disco and Philadelphia only and `low` for the machine and sample styles.
- **No measured string data**: the dataset rows are drums and bass, so the velocity digits are authored bowing weights, not measured.
- **String-machine styles**: for hi-NRG, Italo-disco and Eurodance the pad is a machine part, and the patch and envelope descriptions rest on the production histories and the synth guide at `medium`; Italo `harmony` and `interplay` are `low` because no source documents the voicing practice.
- **French touch**: the strings are a filtered sample whose source record is not identified, so `harmony` and `interplay` are `low`.
- **Registers**: the written registers are inside the usual orchestral range from the orchestration manual, not measured from the records.
