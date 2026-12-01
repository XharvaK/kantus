# Brazilian / Horns: Sources and Datasets

## Real-player datasets covering this folder

No row in `_datasets/datasets.jsonl` names `Brazilian/Horns` in its `covers` field, so this folder has no direct real-player dataset support. The nearest rows are context only, never evidence:

- **MedleyDB 1.0 and 2.0** has isolated horn stems in pop and rock productions, but its `covers` field names only Pop and Rock folders. Method: played live in professional studios, unmixed stems, no symbolic MIDI. Licence quoted in `datasets.jsonl`: "Each song in MedleyDB is available under a Creative Commons Attribution - NonCommercial - ShareAlike license, which allows the release of the audio and annotations for noncommercial purposes."
- **MoisesDB** has a wind stem class, but its `covers` field names bass, drum, keys and synth folders in other genres. Licence quoted in `datasets.jsonl`: "MoisesDB is distributed under the Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International License (CC BY-NC-SA 4.0)."
- **CONLON** includes brass-synth and lead, but its `covers` field names Funk, Soul-RnB, Pop and Electronic folders.

Because no dataset covers the folder, no figure here is claimed as measured; every velocity is structural.

## Books and teaching material the cards rely on

- Andrea Pejrolo and Richard DeRosa, *Acoustic and MIDI Orchestration for the Contemporary Composer* (2009): section sizes, voicing from the third up, mute choice and the difference between a pad and a stab. This is a general orchestration text, not a Brazilian one, so it supports `skeleton` and `harmony` at `medium` and never `high`.
- Chris McGowan and Ricardo Pessanha, *The Brazilian Sound* (1998): where a section sits in a samba or an MPB arrangement. A cultural history, so `medium` at most.
- John P. Murphy, *Music in Brazil* (2006): the Northeast chapters behind the baião and forró balance with the trio. `medium` at most.
- Ed Uribe, *The Essence of Brazilian Percussion and Drum Set* (1993): used only for what the horns must stay out of, especially the zabumba's ta and the batucada's call.
- Alma Guillermoprieto, *Samba* (1990): the batucada parada and the role of the shout.
- Duduka Da Fonseca and Bob Weiner, *Brazilian Rhythms for Drumset* (1991): how a section's stab sits against the samba groove.

## What I am unsure about, per style

- **bossa-nova:** there is no dedicated bossa horn method, and many bossa recordings use flute or no horns at all. The guide-tone pad is an arranging reconstruction, so `sections` and `interplay` are `low`.
- **samba:** the section's clipped offbeat stabs are well documented in arranging practice and audible on many records, so all four fields are `medium`. No measurement of section balance exists, so nothing is `high`.
- **batucada:** the horn is absent from the idiom. Every field is `low`, and the card describes a session convention (one unison shout on the parada).
- **partido-alto:** no dedicated method covers a horn answer in the circle, so `skeleton`, `sections` and `interplay` are `low`; only the two-horn harmony is `medium` from general section writing.
- **baiao:** the stabs and the balance with the trio are inferred from recordings and from general orchestration, not from a baião horn method, so `sections` and `interplay` are `low`.
- **forro:** forró pé-de-serra has no horn section. The single sax doubling the accordion is a session convention, and every field is `low`.
- **mpb:** the pad is an arranging choice, documented in general orchestration rather than in an MPB-specific method, so all four fields are `medium`.
- **samba-funk:** the section's shared accent map with the guitar riff is audible on the 1970s Rio records, but no method or dataset covers it, so everything stays at `medium`.
- **All styles:** the number of players is a convention, not a rule. The same card works with two horns or five, and the voicing notes say which voice takes the top.
