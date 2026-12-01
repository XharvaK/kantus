# Brazilian / Voices: Sources and Datasets

## Real-player datasets covering this folder

No row in `_datasets/datasets.jsonl` names `Brazilian/Voices` in its `covers` field, so this folder has no direct real-player dataset support. The nearest rows are context only:

- **Dagstuhl ChoirSet (DCS)** (`https://www.audiolabs-erlangen.de/resources/MIR/2020-DagstuhlChoirSet`): a real SATB choir recorded with individual voice microphones and score annotations. Its `covers` field names only `Cinematic/Voices` and `Ballad-Songwriter/Voices`. Licence quoted in `datasets.jsonl`: "The data provided on this website is licensed under a Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International License."
- **Choral Singing Dataset (CSD)** (`https://zenodo.org/records/2649950`): a real SATB quartet in a classical programme, again covered for Cinematic and Ballad-Songwriter only. Licence quoted in `datasets.jsonl`: "Creative Commons Attribution Non Commercial 4.0 International".

Neither is coverage here, and neither is Brazilian. Every velocity in this folder is structural, not measured.

## Books and teaching material the cards rely on

- Chris McGowan and Ricardo Pessanha, *The Brazilian Sound* (1998): the role of the response group in samba, the refrain group in the Northeast styles, and the arrangement scale of MPB. A cultural history, so `medium` at most.
- John P. Murphy, *Music in Brazil* (2006): the circle form and the call-and-response convention behind the partido-alto and samba cards. `medium` at most.
- Ruy Castro, *Bossa Nova: The Story of the Brazilian Music That Seduced the World* (2000): the bossa vocal group and the chamber scale of the backing. `medium` only.
- Alma Guillermoprieto, *Samba* (1990): the bateria's shout and the parada.
- Andrea Pejrolo and Richard DeRosa, *Acoustic and MIDI Orchestration for the Contemporary Composer* (2009): close versus wide voicing for a small group, and where to leave a hole for the lead. General orchestration, so `medium` for harmony and never `high`.

## What I am unsure about, per style

- **bossa-nova:** the closed-mouth stack is audible on many recordings but no method or dataset measures it, so all four fields are `medium` and the vowel shapes are a listening judgement.
- **samba:** the response group is well documented historically, but how many voices and how they are balanced is a per-recording choice. All four fields are `medium`.
- **batucada:** the voices are shouts, not a choir, and no source isolates them. Every field is `low`.
- **partido-alto:** the circle's response is documented as practice, so `skeleton` and `interplay` are `medium`; the section arc and the harmony are `low` because there is no method for a horn-style arrangement of the response.
- **baiao:** the parallel-third refrain is inferred from recordings, not from a method, so `sections` and `interplay` are `low`.
- **forro:** the close answer group is a session convention; `sections` and `interplay` are `low`.
- **mpb:** the choir pad is an arranging choice, documented in general orchestration rather than in an MPB method, so all four fields are `medium`.
- **samba-funk:** the clipped four-part stabs are audible on the 1970s Rio records, but no method covers them, so `sections` and `interplay` are `low`.
- **All styles:** the number of singers is never fixed. The same part works with three voices or thirty, and the voicing notes say which voice takes the top.
