# Disco-Dance / Lead: Sources and Datasets

## Real-Player Datasets Covering Disco-Dance/Lead (from `_datasets/datasets.jsonl`)

No row in `_datasets/datasets.jsonl` has `Disco-Dance/Lead` in its `covers` array. The four rows that name this genre are drum and bass only: The Lucerne Groove Library (2026 Expansion), the Lucerne Groove Research Library (Original 250 Drum Beats), Drum Groove Timing Corpora and MDB Drums all name `Disco-Dance/Drums`, and the Lucerne Groove Library (2026 Expansion) also names `Disco-Dance/Bass`. None of them contains a lead line, so no dataset licence is quoted here and the velocity digits in `figures.md` are written accent weights, not measured dynamics.

## Books and References Cited in `playbook.json`

- Peter Shapiro, *Turn the Beat Around: The Secret History of Disco* (2005)
- Alice Echols, *Hot Stuff: Disco and the Remaking of American Culture* (2010)
- Simon Reynolds, *Energy Flash: A Journey Through Rave Music and Dance Culture* (1998)
- Simon Reynolds, *Rip It Up and Start Again: Postpunk 1978-1984* (2005)
- Simon Reynolds, *Retromania: Pop Culture's Addiction to Its Own Past* (2011)
- Larry Teal, *The Art of Saxophone Playing* (1963)
- Mark Levine, *The Jazz Theory Book* (1995)
- Rick Snoman, *Dance Music Manual* (4th ed., 2019)
- Mark Vail, *The Synthesizer* (2014)
- John Seabrook, *The Song Machine: Inside the Hit Factory* (2015)
- Ben Cardew, *Daft Punk's Discovery: The Future Unfurled* (2021)

## Uncertainties and Gaps

- **No dedicated disco lead-line method**: the answer-and-fall phrasing and the hook placement are heard on the records and described in the history books, but no method teaches them. `skeleton` is `low` for every style.
- **No measured lead data**: the dataset rows are drums and bass, so the velocity digits are authored accent weights, not measured.
- **Saxophone and flute**: the tone and range descriptions rest on Larry Teal's saxophone method; no disco-specific sax or flute method was found.
- **Synth leads**: for hi-NRG, Italo and Eurodance the patch descriptions rest on the production histories and the synth guide at `medium`; Italo `harmony` and `interplay` are `low` because no source documents the melodic practice.
- **French touch**: the lead is a filtered sample whose source record is not identified, so `harmony` and `interplay` are `low`.
