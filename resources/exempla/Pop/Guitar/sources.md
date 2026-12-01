# Pop / Guitar: Sources and Datasets

## Real-player datasets covering this folder

- **EGDB (Electric Guitar Database)** (`https://ss12f32v.github.io/Guitar-Transcription/`): 240 performed electric-guitar tablatures (about 118 minutes per amp tone), covering Pop, Rock and Metal, so its `covers` field names `Pop/Guitar`. How the notes were made: played live on a hexaphonic electric guitar to a click, with per-string onset detection checked by hand on all 240 recordings. Timing is left as played (unquantised); velocities are not real (only onsets and pitches are annotated). Licence: not stated on the official page, so commercial use is unknown. This dataset supports the rhythm and register claims in the electric-guitar cards; it does not measure dynamics.

No other row's `covers` field names `Pop/Guitar`. MedleyDB 1.0 and MoisesDB both contain guitar stems in pop songs, but their `covers` fields name only drums, bass, keys and synth folders, so they are noted here as adjacent audio, not as coverage.

## Books and teaching material the cards rely on

- Ralph Denyer, *The Guitar Handbook* (1982): instrument setup, voicing and chord-shape practice across the electric and acoustic cards.
- Mike Senior, *Mixing Secrets for the Small Studio* (2018): dry versus reverberant guitar in a pop mix, and how a rhythm guitar is balanced against a vocal.
- Rick Snoman, *Dance Music Manual*, 4th ed. (2019): the muted 16th-note scratch and its place against a four-on-the-floor kick.
- Mark Vail, *The Synthesizer* (2014): how a clean guitar sits against sequenced parts in synth-pop.
- Bobby Owsinski, *The Mixing Engineer's Handbook* (2017): double-tracking and delay practice behind the 80s-pop and power-ballad cards.

## What I am unsure about, per style

- **modern-pop, 80s-pop, dance-pop, indie-pop, k-pop, j-pop, city-pop:** the rhythm and register of these parts are supported by EGDB's played electric-guitar data, but nothing here measures how loud each chord or scratch sits. Dynamics are idiomatic, not measured. EGDB also contains no acoustic guitar, so the acoustic-pop card is marked medium.
- **synth-pop and power-ballad:** the parts are drawn from recorded practice and theory rather than a dataset, so their skeletons are marked medium.
- **k-pop, j-pop, city-pop:** no dedicated English-language guitar method covers these idioms. Section behaviour and interplay are inferred from the genre descriptions and from arranging practice, and both fields are marked low.
- **Chorus8 lift:** the modern-pop chorus is about 4.4 times the verse in total velocity. That is a structural figure for the guitar part only (sparse stabs against continuous 8th strums), not a mix level.
