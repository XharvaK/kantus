# Soul-RnB / Keys: Sources and Datasets

## Real-Player Datasets Covering Soul-RnB/Keys (from `_datasets/datasets.jsonl`)

1. **CONLON (ASF-4 and HP-10)** (`https://paolo-f.github.io/CONLON/datasets.html`): 910 four-bar patterns for four instruments (ASF-4) and 983 four-bar patterns for ten instruments (HP-10), including Rhodes electric piano, Hammond organ and pads. **The notes were programmed in a DAW by two professional musicians, quantized at 1/32**, so the dataset carries structural voicings and roles, not live feel. Academic research only; no commercial use.

This is the only dataset in `_datasets` whose `covers` array names `Soul-RnB/Keys`. It is programmed, so it does not support timing or velocity claims, and it is not cited as a performance source in `playbook.json`.

## Books, Courses and References Cited in `playbook.json`

- Mark Harrison, *The Pop Piano Book* (1995)
- Mark Harrison, *Modern Pop Keyboard* (Hal Leonard, 2016)
- Mark Levine, *The Jazz Piano Book* (1989)
- Gospel Musicians, *Fundamentals of Neo-Soul* (instructional course, 2015)
- Zoro, *The Commandments of R&B Drumming: A Comprehensive Guide to Soul, Funk and Hip-Hop* (Alfred, 1998)
- Mark Vail, *The Synthesizer* (2014)
- Rick Snoman, *Dance Music Manual* (4th ed., 2019)
- Bobby Owsinski, *The Mixing Engineer's Handbook* (2017)
- Mike Senior, *Mixing Secrets for the Small Studio* (2018)

## Uncertainties and Gaps

- **No open, played soul/R&B keyboard dataset**: CONLON is programmed, and the Lucerne and MoisesDB covers do not name `Soul-RnB/Keys`. Rhodes comping, organ drawbars and clavinet articulation therefore rest on method books and recordings, not on measured data.
- **Motown and Stax keys**: no dedicated keyboard method was found for either era. Both cards say so explicitly and mark `sections` `low`; harmony stays `high` because Harrison and Levine support the voicings directly.
- **Contemporary R&B keys**: no dedicated method or dataset was found. The card marks `skeleton` and `sections` `low`.
- **Voicing labels**: the `[triad]`, `[cluster]`, `[shell]`, `[open5]` and `[unison+12]` labels describe written note counts in these figures, not measured performance voicings.
- **Rhodes timbre**: no dataset carries instrument timbre. The setup notes are production guidance, not measured sound.
