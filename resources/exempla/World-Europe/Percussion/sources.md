# World-Europe / Percussion: Sources and Datasets

## Real-player datasets covering this folder

One row in `_datasets/datasets.jsonl` names `World-Europe/Percussion` in its `covers` field.

- **Global Grooves Rhythm Dataset v1.0** (`https://zenodo.org/records/22058189`), Sebastian Trump, Soroush Shafiee, Alexander Lunt, Jens Petzold and Bastian Vobig (Nuremberg University of Music), 2026. Thirty-five manually transcribed MIDI percussion patterns representing 33 traditions, including one flamenco pattern. Notes were made by hand transcription from audio, selectively reduced to the Generic Percussion Mapping GPM-v1.1 at 96 PPQN. Timing is quantised and velocities are not real, so the dataset confirms that a flamenco 12-count exists and what its stroke placement looks like in a reduced mapping; it is not evidence for timing or velocity. Licence, quoted verbatim from the dataset row: "Creative Commons Attribution 4.0 International".
- No row covers the other five styles. There is no musette, klezmer, fado or tarantella percussion data in the bank, and no second flamenco transcription.

Because only one flamenco pattern is available, the percussive detail in this folder is idiomatic description drawn from the methods below, not measurement. Every figure is structure only.

## Books, methods and teaching material the cards rely on

- Gerhard Graf-Martinez, *Flamenco Guitar Method*, Vol. 1 (Schott, 2002) and Vol. 2 (Schott, 2003): the twelve-count compas, the five accents, palmas and the cajon's place under the guitar. Used for the two flamenco cards.
- Claus Schreiner (ed.), *Flamenco: Gypsy Dance and Music from Andalusia* (Amadeus Press, 1990): band roles, the letra and estribillo arc, and the cante's relationship to the compas.
- Andre Astier and Joss Baselli, *Methode d'accordeon* (Henry Lemoine): the accordion's left-hand bass button and chord buttons, which is what any musette percussion part would double.
- Timothy Rice, James Porter and Chris Goertzen (eds.), *The Garland Encyclopedia of World Music, Vol. 8: Europe* (Routledge, 2000): musette, klezmer and southern Italian dance context, and the tambourine's role in the tarantella.
- Henry Sapoznik and Pete Sokolow, *The Compleat Klezmer* (Tara Publications, 1987): tune types, the A/B strain form, the two-feel.
- Seth Rogovoy, *Klezmer! Jewish Music from Old World to Our American Century* (Schirmer, 2000): ensemble roles and the dance repertoire.
- Paul Vernon, *A History of the Portuguese Fado* (Ashgate, 1998): the trio, the strophic form, and the absence of a drum kit in classic fado.
- Ernesto de Martino, *The Land of Remorse: A Study of Southern Italian Tarantism* (Free Association Books, 2005, English translation): the dance context of the tarantella; it says nothing about tambourine technique.

## What I am unsure about, per style

- **flamenco-buleria:** the twelve-count and its five accents are documented; the split of those accents between palmas and cajon is an orchestration choice, so `skeleton` and `interplay` are `medium`, not `high`. The one Global Grooves flamenco pattern is quantised, so it cannot settle stroke timing.
- **flamenco-rumba:** the groove is documented as a 4/4 rumba, but no method describes the palmas and cajon roles together; `interplay` is `low` and drawn from the recordings.
- **musette-waltz:** there is no musette percussion tradition to document. The tambourine and clap here double the accordion's chord buttons and are an arrangement choice, so all three confidence keys are `low`.
- **klezmer-freylekhs:** the forms and the two-feel are documented, but the frame-drum part is extrapolated from march sources; `skeleton` and `interplay` are `low`, while `sections` rests on the strain form in Sapoznik and Sokolow.
- **fado:** classic fado has no percussion, so every field here describes an optional added layer. All three keys are `low`, and the fake signs say plainly that a backbeat or a crash has no place in the style.
- **tarantella:** the tambourine's role as the spine of the dance is well documented, but no method gives stroke-by-stroke technique for the tamburello in this repertoire; `skeleton` is `medium` from the Garland survey and the reference recordings, not `high`.
- **All styles:** no dataset measures hand percussion in any of these traditions except the single flamenco pattern, so no timing, velocity curve or microtiming claim is made anywhere in this folder.
