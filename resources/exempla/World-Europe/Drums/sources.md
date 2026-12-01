# World-Europe / Drums: Sources and Datasets

## Real-player datasets covering this folder

**None.** No dataset in `_datasets/datasets.jsonl` has `World-Europe/Drums` in its `covers` array, and the bank has no World-Europe drum recordings, no flamenco, musette, klezmer, fado or tarantella drum transcriptions, and no measured timing or velocity for any of these styles. Every drum figure in `figures.md` is therefore an idiom written from the sources below, not a measurement.

Two datasets do cover other World-Europe instruments. Neither is a Round 1 folder, and neither was used for any card here:

- **Global Grooves Rhythm Dataset v1.0** (`https://zenodo.org/records/22058189`), Sebastian Trump, Soroush Shafiee, Alexander Lunt, Jens Petzold and Bastian Vobig, 2026. Covers `World-Europe/Percussion` (and other world percussion folders). Licence quoted from the dataset row: "Creative Commons Attribution 4.0 International". Notes were made by hand transcription from audio, selectively reduced to the Generic Percussion Mapping GPM-v1.1 at 96 PPQN; timing is quantised and velocities are not real.
- **GAPS (Guitar-Aligned Performance Scores)** (`https://zenodo.org/records/13962272`), Xavier Riley, Zixun Guo, Drew Edwards and Simon Dixon, 2024. Covers `World-Europe/Guitar`. Licence quoted from the dataset row: "Creative Commons Attribution Non Commercial Share Alike 4.0 International". Notes were made by audio-score aligned note-level MIDI transcription from real recorded classical guitar performances; timing is unquantised and velocities are not real.

## Books and methods cited in `playbook.json`

- Gerhard Graf-Martinez, *Flamenco Guitar Method*, Vol. 1 (Schott, 2002) and Vol. 2 (Schott, 2003): compas, palmas, rasgueo, rumba.
- Claus Schreiner (ed.), *Flamenco: Gypsy Dance and Music from Andalusia* (Amadeus Press, 1990): band roles, forms, era.
- André Astier and Joss Baselli, *Méthode d'accordéon* (Henry Lemoine): accordion left-hand bass and chord buttons, used for the musette card.
- Timothy Rice, James Porter and Chris Goertzen (eds.), *The Garland Encyclopedia of World Music, Vol. 8: Europe* (Routledge, 2000): musette, klezmer and tarantella context.
- Henry Sapoznik and Pete Sokolow, *The Compleat Klezmer* (Tara Publications, 1987): tune types, forms, repertoire.
- Seth Rogovoy, *Klezmer! Jewish Music from Old World to Our American Century* (Schirmer, 2000): ensemble roles and history.
- Paul Vernon, *A History of the Portuguese Fado* (Ashgate, 1998): fado forms, roles, era.
- Ernesto de Martino, *The Land of Remorse: A Study of Southern Italian Tarantism* (Free Association Books, 2005, English translation): context for tarantella only.

## Uncertainties and gaps

- **No drum-kit method exists for any of these six styles.** Flamenco uses palmas and cajon, musette and fado use little or no kit, klezmer uses a march two-feel, and tarantella is led by the tambourine. The kit parts here are adaptations, which is why `skeleton` is `low` on musette-waltz, klezmer-freylekhs, fado and tarantella. On the two flamenco cards the compas itself is documented by Graf-Martinez, so `skeleton` is `medium` rather than `low`, but the orchestration onto kick, side-stick and hats is still an adaptation.
- **No measured timing or velocity.** The dataset gap means no swing ratio, microtiming or dynamic curve can be quoted for these styles; the cards describe accents in words only.
- **Klezmer notation.** The sources notate the freylekhs in 2/4. The bank writes it in 4/4 as the brief requires, so one written bar equals two 2/4 bars. This is a notation choice, not a different rhythm.
- **Bulerias starting point.** The compas is a cycle. The bank writes it from count 12 (step 1 = count 12), which puts the five accents on steps 1, 4, 7, 9 and 11. A chart that starts on count 1 would place the same accents on steps 12, 3, 6, 8 and 10. Both are the same compas; the mapping is stated in `genre.md` and in every flamenco-buleria card.
