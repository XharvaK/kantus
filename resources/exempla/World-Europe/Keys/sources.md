# World-Europe / Keys: Sources and Datasets

## Real-player datasets covering this folder

**None.** No dataset in `_datasets/datasets.jsonl` has `World-Europe/Keys` in its `covers` array. There is no open set of flamenco guitar comping, musette accordion, klezmer keyboard, fado guitar or tarantella organetto performances in the bank, and nothing with measured timing or velocity for these styles. Every keyboard figure in `figures.md` is an idiom written from the sources below, not a measurement.

Two datasets do cover other World-Europe instruments. Neither is a Round 1 folder, and neither was used for any card here:

- **Global Grooves Rhythm Dataset v1.0** (`https://zenodo.org/records/22058189`), Sebastian Trump, Soroush Shafiee, Alexander Lunt, Jens Petzold and Bastian Vobig, 2026. Covers `World-Europe/Percussion` (and other world percussion folders). Licence quoted from the dataset row: "Creative Commons Attribution 4.0 International". Notes were made by hand transcription from audio, selectively reduced to the Generic Percussion Mapping GPM-v1.1 at 96 PPQN; timing is quantised and velocities are not real.
- **GAPS (Guitar-Aligned Performance Scores)** (`https://zenodo.org/records/13962272`), Xavier Riley, Zixun Guo, Drew Edwards and Simon Dixon, 2024. Covers `World-Europe/Guitar`. Licence quoted from the dataset row: "Creative Commons Attribution Non Commercial Share Alike 4.0 International". Notes were made by audio-score aligned note-level MIDI transcription from real recorded classical guitar performances; timing is unquantised and velocities are not real. GAPS is classical guitar, not flamenco, so it does not support the flamenco cards even indirectly.

## Books and methods cited in `playbook.json`

- Gerhard Graf-Martinez, *Flamenco Guitar Method*, Vol. 1 (Schott, 2002) and Vol. 2 (Schott, 2003): compas, rasgueo, thumb, chord shapes. This is the one playing method in the folder that supports a card directly, which is why flamenco-buleria and flamenco-rumba carry `high` on skeleton and harmony.
- Claus Schreiner (ed.), *Flamenco: Gypsy Dance and Music from Andalusia* (Amadeus Press, 1990): band roles, forms, era.
- André Astier and Joss Baselli, *Méthode d'accordéon* (Henry Lemoine): left-hand bass and chord buttons, right-hand register, used for musette-waltz.
- Timothy Rice, James Porter and Chris Goertzen (eds.), *The Garland Encyclopedia of World Music, Vol. 8: Europe* (Routledge, 2000): musette, klezmer and tarantella context.
- Henry Sapoznik and Pete Sokolow, *The Compleat Klezmer* (Tara Publications, 1987): tune types, forms, chord symbols, repertoire.
- Seth Rogovoy, *Klezmer! Jewish Music from Old World to Our American Century* (Schirmer, 2000): ensemble roles and history.
- Paul Vernon, *A History of the Portuguese Fado* (Ashgate, 1998): fado forms, the guitarra portuguesa and viola roles, era.
- Ernesto de Martino, *The Land of Remorse: A Study of Southern Italian Tarantism* (Free Association Books, 2005, English translation): context for tarantella only.

## The four keyboard voices

The folder states a different instrument voice on each card, because "keys" in this genre is four different jobs:

- **flamenco-buleria and flamenco-rumba: nylon-string flamenco guitar.** Left hand is the thumb (bass on the compas accents), right hand is the rasgueo (three-note strums between the accents). The two forms differ in metre: bulerias is a 12-beat compas, rumba is a straight 4/4.
- **musette-waltz: French musette accordion.** Left hand is the bass and chord buttons (root on beat 1, chord on 2 and 3), right hand doubles the "pah-pah" in the musette register.
- **klezmer-freylekhs: the accompaniment around a clarinet.** Roots on 1 and 3, offbeat "tsum" triads in the clarinet's register, never the melody.
- **fado: sparse guitar-and-voice support.** One root and two quiet chords, leaving the voice and the guitarra portuguesa in front.
- **tarantella: organetto.** Root and fifth on the two dotted-quarter beats, chords on the last eighth of each group, where the tambourine accents.

## Uncertainties and gaps

- **No keyboard method or dataset for musette, klezmer, fado or tarantella.** The musette left hand is documented in a general accordion method, so `skeleton` is `medium` there. The klezmer, fado and tarantella keyboard parts are adaptations of the guitar, viola and organetto roles, so `skeleton` is `low` on those three cards and the harmony marks are `low` or `medium` according to how directly the source supports them.
- **Musette tuning.** The sour-sweet musette sound depends on the accordion's detuned reeds, which no notation can capture; a piano can copy the rhythm but not the timbre.
- **Fado and the guitarra portuguesa.** The guitarra's arpeggios and its paired courses are not reproduced here. The keys card covers the viola's chords and the bass, not the guitarra's ornament line.
- **No measured timing or velocity.** No open dataset in the bank records real comping timing or dynamics for these styles, so no microtiming or velocity curve is quoted.
