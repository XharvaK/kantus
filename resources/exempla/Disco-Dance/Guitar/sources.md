# Disco-Dance / Guitar: Sources and Datasets

## Real-Player Datasets Covering Disco-Dance/Guitar (from `_datasets/datasets.jsonl`)

No row in `_datasets/datasets.jsonl` has `Disco-Dance/Guitar` in its `covers` array. The four rows that name this genre are drum and bass only: The Lucerne Groove Library (2026 Expansion), the Lucerne Groove Research Library (Original 250 Drum Beats), Drum Groove Timing Corpora and MDB Drums all name `Disco-Dance/Drums`, and the Lucerne Groove Library (2026 Expansion) also names `Disco-Dance/Bass`. None of them contains guitar, so no dataset licence is quoted here and the velocity digits in `figures.md` are written attack weights, not measured dynamics.

## Books and References Cited in `playbook.json`

- Nile Rodgers, *Le Freak: An Upside Down Story of Family, Disco, and Destiny* (2011)
- Peter Shapiro, *Turn the Beat Around: The Secret History of Disco* (2005)
- Alice Echols, *Hot Stuff: Disco and the Remaking of American Culture* (2010)
- Simon Reynolds, *Energy Flash: A Journey Through Rave Music and Dance Culture* (1998)
- Simon Reynolds, *Rip It Up and Start Again: Postpunk 1978-1984* (2005)
- Simon Reynolds, *Retromania: Pop Culture's Addiction to Its Own Past* (2011)
- Mark Levine, *The Jazz Theory Book* (1995)
- Rick Snoman, *Dance Music Manual* (4th ed., 2019)
- Mark Vail, *The Synthesizer* (2014)
- John Seabrook, *The Song Machine: Inside the Hit Factory* (2015)
- Ben Cardew, *Daft Punk's Discovery: The Future Unfurled* (2021)

## Uncertainties and Gaps

- **No dedicated disco rhythm-guitar method**: the chank is a playing technique that is demonstrated on records and described in Nile Rodgers's memoir, not in a method book. `skeleton` is `medium` for disco only, and `low` for every other style.
- **No measured guitar data**: the dataset rows are drums and bass, so the velocity digits are authored attack weights, not measured.
- **Philadelphia**: the broken-chord part is audible on the records but no source describes it in detail; `skeleton` is `low`, while `sections` and `interplay` rest on the history books at `medium`.
- **Italo-disco and French touch**: the guitar is often a synth double or a sample, and no source documents the exact doubling or filter settings; `harmony` and `interplay` are `low` for both.
- **Eurodance**: the offbeat stabs are clear on the records but no method documents them, so `harmony` is `low` while `interplay` is `medium` because the lock with the piano and bass pump is audible and consistent.
