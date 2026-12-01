# World-Europe / Bass: Sources and Datasets

## Real-player datasets covering this folder

**None.** No dataset in `_datasets/datasets.jsonl` has `World-Europe/Bass` in its `covers` array. There is no open set of flamenco, musette, klezmer, fado or tarantella bass performances in the bank, and nothing with measured note timing or velocity for these styles. Every bass line in `figures.md` is an idiom written from the sources below, not a measurement.

Two datasets do cover other World-Europe instruments. Neither is a Round 1 folder, and neither was used for any card here:

- **Global Grooves Rhythm Dataset v1.0** (`https://zenodo.org/records/22058189`), Sebastian Trump, Soroush Shafiee, Alexander Lunt, Jens Petzold and Bastian Vobig, 2026. Covers `World-Europe/Percussion` (and other world percussion folders). Licence quoted from the dataset row: "Creative Commons Attribution 4.0 International". Notes were made by hand transcription from audio, selectively reduced to the Generic Percussion Mapping GPM-v1.1 at 96 PPQN; timing is quantised and velocities are not real.
- **GAPS (Guitar-Aligned Performance Scores)** (`https://zenodo.org/records/13962272`), Xavier Riley, Zixun Guo, Drew Edwards and Simon Dixon, 2024. Covers `World-Europe/Guitar`. Licence quoted from the dataset row: "Creative Commons Attribution Non Commercial Share Alike 4.0 International". Notes were made by audio-score aligned note-level MIDI transcription from real recorded classical guitar performances; timing is unquantised and velocities are not real.

## Books and methods cited in `playbook.json`

- Gerhard Graf-Martinez, *Flamenco Guitar Method*, Vol. 1 (Schott, 2002) and Vol. 2 (Schott, 2003): the thumb line that the bass doubles in bulerias and rumba.
- Claus Schreiner (ed.), *Flamenco: Gypsy Dance and Music from Andalusia* (Amadeus Press, 1990): band roles, forms, era.
- André Astier and Joss Baselli, *Méthode d'accordéon* (Henry Lemoine): the accordion's left-hand bass buttons, used for the musette card.
- Timothy Rice, James Porter and Chris Goertzen (eds.), *The Garland Encyclopedia of World Music, Vol. 8: Europe* (Routledge, 2000): musette, klezmer and tarantella context.
- Henry Sapoznik and Pete Sokolow, *The Compleat Klezmer* (Tara Publications, 1987): tune types, forms, the two-feel.
- Seth Rogovoy, *Klezmer! Jewish Music from Old World to Our American Century* (Schirmer, 2000): ensemble roles and history.
- Paul Vernon, *A History of the Portuguese Fado* (Ashgate, 1998): fado forms, the double bass role, era.
- Ernesto de Martino, *The Land of Remorse: A Study of Southern Italian Tarantism* (Free Association Books, 2005, English translation): context for tarantella only.

## Uncertainties and gaps

- **No bass method or dataset exists for any of these six styles.** The bass in flamenco doubles the guitar's thumb; in musette it doubles the accordion's bass buttons; in klezmer it is the tuba or double bass of the kapelye; in fado it is a double bass holding roots; in tarantella it is often absent. Those roles are described in the sources, but the written lines are adaptations, so `skeleton` is `low` on musette-waltz, klezmer-freylekhs, fado and tarantella. On the two flamenco cards the thumb line is documented by Graf-Martinez, so `skeleton` is `medium`.
- **No measured timing or velocity.** No open dataset in the bank records real bass timing or dynamics for these styles, so no microtiming or velocity figures are quoted.
- **Register.** All lines are written inside MIDI 28 to 48 because that is where a bass guitar doubles a flamenco thumb or an accordion bass button without crossing the voice. Double bass parts in fado and klezmer may sit an octave lower than the written register suggests.
- **Bulerias starting point.** The bass follows the same 12-beat cycle as the drums and keys: step 1 is count 12, and the accents fall on steps 1, 4, 7, 9 and 11. The mapping is explained in `genre.md` and in the card skeleton.
