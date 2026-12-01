# Brazilian / Lead: Sources and Datasets

## Real-player datasets covering this folder

No row in `_datasets/datasets.jsonl` names `Brazilian/Lead` in its `covers` field, so this folder has no direct real-player dataset support. The nearest row is context only:

- **Charlie Parker Aligned Digital Omnibook** (`https://zenodo.org/records/14628467`): hand-aligned alto saxophone solos with pitch and onset annotations. Its `covers` field names only `Jazz/Horns` and `Jazz/Lead`, so it cannot support a Brazilian line even though it is the closest transcription study in the bank. Licence quoted in `datasets.jsonl`: "Creative Commons Attribution 4.0 International".

Every figure here is a structural idiom, not a transcription, and no velocity is claimed as measured.

## Books and teaching material the cards rely on

- Chris McGowan and Ricardo Pessanha, *The Brazilian Sound* (1998): the role of the lead in each style and the section convention. A cultural history, so `medium` at most.
- John P. Murphy, *Music in Brazil* (2006): the circle form behind the partido-alto soloist and the Northeast melody practice. `medium` at most.
- Ruy Castro, *Bossa Nova: The Story of the Brazilian Music That Seduced the World* (2000): the bossa phrase and its scale. `medium` only.
- Andrea Pejrolo and Richard DeRosa, *Acoustic and MIDI Orchestration for the Contemporary Composer* (2009): phrase shape, register and where a lead line leaves room for an arrangement. General orchestration, so `medium` and never `high`.
- Nelson Faria, *The Brazilian Guitar Book* (1995): the samba cell and its phrasing, used for the samba lead's rhythm.
- Mark Levine, *The Jazz Piano Book* (1989): the extended voicings the samba-funk lead answers.

## What I am unsure about, per style

- **bossa-nova:** the melodic language is well documented in the songbook but no method or dataset isolates a bossa lead line. `skeleton`, `sections` and `harmony` are `medium`; `interplay` is `low` because how a horn or flute sits against the voice is a per-recording judgement.
- **samba:** the short-call convention is audible everywhere and the rhythm is `medium`, but the balance with the response group is `low`.
- **batucada:** the lead does not exist as a melody; the apito cue is ensemble practice. Every field is `low`.
- **partido-alto:** the versejador's phrasing is oral practice with no method and no transcription study, so every field is `low`.
- **baiao:** the accordion turn is documented as practice and audible on every Gonzaga record, so `skeleton` and `harmony` are `medium`; the section arc and the interplay with the zabumba are `low`.
- **forro:** the run is inferred from recordings at speed, not from a method; `sections` and `interplay` are `low`.
- **mpb:** the melody is `medium` throughout, but nothing here measures how a real singer shapes a rubato line, so no field is `high`.
- **samba-funk:** the shared riff is audible on the 1970s records, but no method covers it, so `sections` and `interplay` are `low`.
- **All styles:** the register lines describe a working range for flute, sax, accordion or voice. No line in this folder is a transcription of a specific recording, and the degree numbers are relative to the key of the chart, not to a fixed instrument's fingering.
