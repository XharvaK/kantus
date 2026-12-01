# Disco-Dance / Voices: Sources and Datasets

## Real-Player Datasets Covering Disco-Dance/Voices (from `_datasets/datasets.jsonl`)

No row in `_datasets/datasets.jsonl` has `Disco-Dance/Voices` in its `covers` array. The four rows that name this genre are drum and bass only: The Lucerne Groove Library (2026 Expansion), the Lucerne Groove Research Library (Original 250 Drum Beats), Drum Groove Timing Corpora and MDB Drums all name `Disco-Dance/Drums`, and the Lucerne Groove Library (2026 Expansion) also names `Disco-Dance/Bass`. None of them contains vocal parts, so no dataset licence is quoted here and the velocity digits in `figures.md` are written attack weights, not measured dynamics.

## Books and References Cited in `playbook.json`

- Peter Shapiro, *Turn the Beat Around: The Secret History of Disco* (2005)
- Alice Echols, *Hot Stuff: Disco and the Remaking of American Culture* (2010)
- Simon Reynolds, *Energy Flash: A Journey Through Rave Music and Dance Culture* (1998)
- Simon Reynolds, *Rip It Up and Start Again: Postpunk 1978-1984* (2005)
- Simon Reynolds, *Retromania: Pop Culture's Addiction to Its Own Past* (2011)
- Anne Peckham, *The Contemporary Singer: Elements of Vocal Technique* (Berklee Press, 2000)
- Mark Levine, *The Jazz Theory Book* (1995)
- Rick Snoman, *Dance Music Manual* (4th ed., 2019)
- Mark Vail, *The Synthesizer* (2014)
- John Seabrook, *The Song Machine: Inside the Hit Factory* (2015)
- Ben Cardew, *Daft Punk's Discovery: The Future Unfurled* (2021)

## Uncertainties and Gaps

- **No dedicated disco backing-vocal method**: the trio writing and the answer placement are audible on the records and described in the history books, but no method teaches the style. `skeleton` is `medium` for disco and Philadelphia only and `low` for the machine and sample styles.
- **No measured vocal data**: the dataset rows are drums and bass, so the velocity digits are authored attack weights, not measured.
- **Vowel and breath**: the vowel shapes and cut-offs rest on the general vocal technique method at `medium`; no source documents the exact vowels on these records.
- **Synth and sample styles**: for hi-NRG, Italo-disco and Eurodance the vocal is treated as a hook layer, and for French touch as a filtered sample. Italo and French touch `harmony` and `interplay` are `low` because no source documents the voicing or the treatment.
- **Lyrics**: no lyrics are reproduced or transcribed; the syllables are described only as vowels and entries.
