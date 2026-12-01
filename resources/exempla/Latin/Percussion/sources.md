# Latin / Percussion: Sources and Datasets

## Real-player datasets that cover this folder

Three rows in `_datasets/datasets.jsonl` name `Latin/Percussion` in their `covers` field.

- **Global Grooves Rhythm Dataset v1.0** (`https://zenodo.org/records/22058189`): 35 manually transcribed MIDI percussion patterns representing 33 traditions. Creation method, quoted from the row: "transcribed from audio by hand (selective symbolic reduction to GPM-v1.1 at 96 PPQN; skip GG027 Turkish file per Kantus rule)". Timing is quantised and velocities are not real, so it was used for stroke ordering and instrument assignment only. Licence quoted from the row: "Creative Commons Attribution 4.0 International".
- **Uruguayan Candombe Drumming Dataset** (`https://zenodo.org/records/6533068`): 35 ensemble performances by 26 players, over two hours. Creation method: "played live in studio (audio) with expert manual beat and downbeat annotations". It is Candombe, not Cuban or Dominican, so it was used only as a check on how a live hand-drum ensemble places beats against annotated downbeats. Licence quoted from the row: "Creative Commons Attribution 4.0 International".
- **IEMP Data Collection (Cuban Son & Salsa, Malian Jembe, Tunisian Stambeli)** (`https://osf.io/37fws/`): five Cuban son and salsa songs, 75 multitrack WAVs, with instrument-separated onsets, clave and section annotations. Creation method: "played live in studio/field with close microphones; event onsets extracted from audio and assigned to metrical positions by specialist curators". It covers salsa and son directly, which is why those two styles carry the strongest dataset support. Licence quoted from the row: "Creative Commons Attribution-NonCommercial-NoDerivatives 4.0 International Public License".

## Books and teaching material the cards rely on

- Rebecca Mauleon, *The Salsa Guidebook for Piano and Ensemble* (1993): clave direction, cascara versus mambo bell, conga tumbao and the section arc.
- Frank Malabe and Bob Weiner, *Afro-Cuban Rhythms for Drumset* (1990): the conga, bongo and bell patterns that the percussion lanes are built from.
- Ed Uribe, *The Essence of Afro-Cuban Percussion and Drum Set* (1996): instrument-by-instrument stroke vocabulary and how the parts interlock.
- Tito Puente and Jim Payne, *Drumming with the Mambo King* (2000): the mambo bell, timbale fills and big-band placement.
- iASO Records, *Bachata Breakdown* (`https://www.iasorecords.com/release/bachata-breakdown-en-vivo`): the derecho, majao and mambo percussion patterns.

## What I am unsure about, per style

- **cumbia, merengue, reggaeton, tango, latin-pop:** no dedicated percussion method was found. The stroke patterns are drawn from the recordings and from general practice, so all confidence keys are low and the cards say so.
- **bolero:** the bongo and maraca parts are documented in the recordings and in Mauleon's ballad chapter, but no method measures their level against a voice, so interplay is low.
- **salsa and son:** the clave, cascara, martillo and tumbao are well documented, but the exact number of players and the doubling between bongos and bells is an arrangement choice, not a fixed rule.
- **bachata:** the derecho and majao patterns are covered by the iASO breakdown, but the tambora's entry point differs between regional styles, so sections are medium.
- **All styles:** the figures are structure only. None of them claims measured timing or velocity from a real player; the datasets above either quantise timing or do not cover the style.
