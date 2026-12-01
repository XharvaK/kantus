# Disco-Dance / Percussion: Sources and Datasets

## Real-Player Datasets Covering Disco-Dance/Percussion (from `_datasets/datasets.jsonl`)

No row in `_datasets/datasets.jsonl` has `Disco-Dance/Percussion` in its `covers` array. The four rows that name this genre are drum and bass only: The Lucerne Groove Library (2026 Expansion), the Lucerne Groove Research Library (Original 250 Drum Beats), Drum Groove Timing Corpora and MDB Drums all name `Disco-Dance/Drums`, and the Lucerne Groove Library (2026 Expansion) also names `Disco-Dance/Bass`. None of them records tambourine, shaker, cabasa, cowbell or conga strokes, so no dataset licence is quoted here and the velocity digits in `figures.md` are written stroke weights, not measured dynamics.

## Books and References Cited in `playbook.json`

- Peter Shapiro, *Turn the Beat Around: The Secret History of Disco* (2005)
- Alice Echols, *Hot Stuff: Disco and the Remaking of American Culture* (2010)
- Simon Reynolds, *Energy Flash: A Journey Through Rave Music and Dance Culture* (1998)
- Simon Reynolds, *Rip It Up and Start Again: Postpunk 1978-1984* (2005)
- Simon Reynolds, *Retromania: Pop Culture's Addiction to Its Own Past* (2011)
- Mark Butler, *Unlocking the Groove: Rhythm, Meter, and Musical Design in Electronic Dance Music* (2006)
- Rick Snoman, *Dance Music Manual* (4th ed., 2019)
- Mark Vail, *The Synthesizer* (2014)
- John Seabrook, *The Song Machine: Inside the Hit Factory* (2015)
- Ben Cardew, *Daft Punk's Discovery: The Future Unfurled* (2021)
- Bill Brewster and Frank Broughton, *Last Night a DJ Saved My Life: The History of the Disc Jockey* (1999)

## Uncertainties and Gaps

- **No dedicated disco percussion method**: no book in this list teaches tambourine, conga, cowbell or shaker placement for disco. The stroke patterns are read from the records and from the role the history books describe, so `skeleton` is `medium` only for disco and `low` for every later style, and `interplay` is `low` for italo-disco, eurodance and french-touch.
- **No measured stroke data**: the dataset rows cover drum kits, not hand percussion. Ghost and accent digits are authored weights.
- **Philadelphia and nu-disco**: the wash and the played ghost strokes are audible on the records but no method documents them, so `skeleton` is `low` and the rest of the card rests on the history books at `medium`.
- **Italo-disco, Eurodance and French touch**: the percussion is often a sample or a machine layer, and no source describes how it was played. `skeleton` and `interplay` are `low`, and `sections` is `medium` from the production histories.
- **Instruments**: only tambourine, shaker, cabasa, cowbell, conga open and conga slap are notated, because those are the instruments these arrangements call for. Handclaps are described in the cards for disco and hi-NRG but are not given a lane.
