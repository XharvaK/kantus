# Gospel / Voices: Sources and Datasets

## Real-player datasets covering this folder

No row in `_datasets/datasets.jsonl` names `Gospel/Voices` in its `covers` field, so this folder has no direct real-player dataset support. The vocal rows cover other folders:

- **Dagstuhl ChoirSet (DCS)** covers Cinematic and Ballad-Songwriter voices only.
- **Choral Singing Dataset (CSD)** covers Cinematic and Ballad-Songwriter voices only.
- **Saraga** covers South-Asian voices only.
- **MedleyDB** and **MoisesDB** contain vocal stems, but their `covers` fields name drums, bass, keys and synth folders, not gospel voices.

No gospel choir performance with real timing and velocity exists in the bank. Every figure is a structural idiom, not a measured performance.

## Books and teaching material the cards rely on

- Horace Clarence Boyer, *How Sweet the Sound: The Golden Age of Gospel* (1995): quartet and choir practice, voice roles and section behaviour. A history, so it supports `sections`, `harmony` and `era_region` at medium confidence only.
- Anthony Heilbut, *The Gospel Sound: Good News and Bad Times* (1971): performance context for the traditional, quartet and shuffle cards; history, at most medium.
- Ysaye M. Barnwell, *Singing in the African American Tradition* (Musical Source): ensemble entry, breath, call and response and the sound of a group, not a solo voice. Supports `skeleton` and `dynamics`.
- Russell Robinson and Jay Althouse, *The Complete Choral Warm-Up Book* (1995): blend, vowel shape and cut-off. Supports `setup` and `dynamics`.
- No dedicated gospel choir method was found. The exact entry and cut-off points are drawn from ensemble practice and the recordings listed in the cards. The field that rests on this gap, `interplay`, is marked `low` in every card.

## What I am unsure about, per style

- **traditional-gospel:** the choir size and the split between choir and congregation vary by church. The four-part reading is the common written arrangement, not a rule; `interplay` is low.
- **quartet:** the number of backing voices varies from three to four and the microphone practice is not documented in one method. The close-harmony answers are a reconstruction from recordings; `interplay` is low.
- **contemporary-gospel:** the praise-team stack is often doubled or replaced by a synth pad in the mix. The card describes the sung part; `interplay` is low.
- **praise-break:** the shout is partly a live arrangement and the choir's cut points follow the band's stops, which vary by service. `interplay` is low.
- **gospel-shuffle:** the "float across the bar line" is audible on many sides but is not written in one method. The figures hold the second triad through the bar; `interplay` is low.
- **worship:** the team is optional and the congregation is the real choir. The two-part reading is the smallest useful version; `interplay` is low.
- **All styles:** the figures use chord-relative degrees. A choir director must map 3 and b3 to the chord quality; a major third over a minor chord is the most common written error in gospel charts.
