# Soul-RnB / Percussion: Sources and Datasets

## Real-Player Datasets Covering Soul-RnB/Percussion (from `_datasets/datasets.jsonl`)

No row in `_datasets/datasets.jsonl` has `Soul-RnB/Percussion` in its `covers` array. The soul/R&B rows are drum and bass only: The Lucerne Groove Library (2026 Expansion), the Lucerne Groove Research Library, and Drum Groove Timing Corpora all name `Soul-RnB/Drums`, and MoisesDB names `Soul-RnB/Bass`. MoisesDB lists percussion among its stem types for Soul-RnB songs, but its `covers` array does not name this folder and it contains audio, not stroke data, so it is not counted as coverage and no dataset licence is quoted here.

## Books and References Cited in `playbook.json`

- Zoro, *The Commandments of R&B Drumming: A Comprehensive Guide to Soul, Funk and Hip-Hop* (Alfred, 1998)
- Nelson George, *Where Did Our Love Go: The Rise and Fall of the Motown Sound* (1985)
- Allan Slutsky, *Standing in the Shadows of Motown* (1989)
- Rob Bowman, *Soulsville, U.S.A.: The Story of Stax Records* (1997)
- Peter Guralnick, *Sweet Soul Music* (1986)
- John A. Jackson, *A House on Fire: The Rise and Fall of Philadelphia Soul* (2004)
- Mark Harrison, *The Pop Piano Book* (1995)
- Mark Levine, *The Jazz Piano Book* (1989)
- Mark Vail, *The Synthesizer* (2014)
- Rick Snoman, *Dance Music Manual* (4th ed., 2019)
- Bobby Owsinski, *The Mixing Engineer's Handbook* (2017)
- Mike Senior, *Mixing Secrets for the Small Studio* (2018)

## Uncertainties and Gaps

- **No dedicated soul/R&B tambourine or conga method**: the stroke patterns rest on the era's records and Zoro's R&B chapters, not on a percussion method. `sections` is `low` on motown, stax-southern-soul, philly-soul, soul-ballad and neo-soul for that reason; `skeleton` stays `medium` because the tambourine and conga roles are audible and consistently described in the history books.
- **No dataset**: no open dataset measures soul tambourine, shaker or conga strokes. The velocity digits in `figures.md` are written stroke weights, not measured dynamics.
- **New jack swing and 90s R&B**: Zoro covers the swung R&B pocket and Snoman covers the programmed production context, so `sections` is `medium`, but no dataset isolates either percussion style.
- **Neo-soul**: the interlocking conga pattern is drawn from records; no method book documents it, so `sections` is `low`.
- **Contemporary R&B**: no method book or dataset documents the sparse atmospheric percussion of the 2010s. All three confidence keys are `low`, and the card says so.
- **Instruments**: only tambourine, shaker, conga open, conga slap and cowbell are used, because those are the instruments these arrangements actually call for. No clap lane is written; handclaps are described in the cards but not notated.
