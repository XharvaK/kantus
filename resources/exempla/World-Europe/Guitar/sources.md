# World-Europe / Guitar: Sources and Datasets

## Real-player datasets covering this folder

One row in `_datasets/datasets.jsonl` names `World-Europe/Guitar` in its `covers` field.

- **GAPS (Guitar-Aligned Performance Scores)** (`https://zenodo.org/records/13962272`), Xavier Riley, Zixun Guo, Drew Edwards and Simon Dixon (Queen Mary University of London), 2024. Fourteen hours of real solo classical guitar performances by over 200 performers, with audio-score aligned note-level MIDI transcription, unquantised timing and non-real velocities. Licence, quoted verbatim from the dataset row: "Creative Commons Attribution Non Commercial Share Alike 4.0 International". The repertoire is classical guitar, not flamenco, musette, klezmer, fado or tarantella. It is therefore evidence for how a nylon-string guitar is played and voiced in general, never for any idiom in this folder, and no card cites it as style evidence.
- No other row covers the folder. There is no flamenco guitar dataset, no musette accompaniment data, no klezmer or fado guitar data and no tarantella data in the bank, so no timing or velocity claim in this folder is measured.

## Books, methods and teaching material the cards rely on

- Gerhard Graf-Martinez, *Flamenco Guitar Method*, Vol. 1 (Schott, 2002) and Vol. 2 (Schott, 2003): the twelve-count compas, rasgueo, alzapua, the rumba strum. The two flamenco cards rest on this method and are the only cards in the folder with a `high` skeleton.
- Claus Schreiner (ed.), *Flamenco: Gypsy Dance and Music from Andalusia* (Amadeus Press, 1990): the cante's relation to the compas, the letra and estribillo arc.
- Andre Astier and Joss Baselli, *Methode d'accordeon* (Henry Lemoine): the accordion's left-hand buttons, which the musette pompe follows.
- Timothy Rice, James Porter and Chris Goertzen (eds.), *The Garland Encyclopedia of World Music, Vol. 8: Europe* (Routledge, 2000): musette, klezmer and southern Italian context.
- Henry Sapoznik and Pete Sokolow, *The Compleat Klezmer* (Tara Publications, 1987): the freylekhs strains and the two-feel.
- Seth Rogovoy, *Klezmer! Jewish Music from Old World to Our American Century* (Schirmer, 2000): ensemble roles.
- Paul Vernon, *A History of the Portuguese Fado* (Ashgate, 1998): the trio and the viola's place in it.
- Ernesto de Martino, *The Land of Remorse: A Study of Southern Italian Tarantism* (Free Association Books, 2005, English translation): context for the tarantella dance, nothing about guitar technique.

## What I am unsure about, per style

- **flamenco-buleria:** the compas and the rasgueo are documented by a dedicated method, so `skeleton` and `harmony` are `high`. The orchestration against palmas, cajon and cante is described in the sources but not measured, so `interplay` is `medium`.
- **flamenco-rumba:** the strum is documented in Vol. 2 and is `high`; the voicings in a pop-flamenco arrangement are not, so `harmony` is `medium`.
- **musette-waltz:** no method describes the guitar or banjo pompe; it is inferred from the accordion's chord buttons and from the recordings, so `harmony` and `interplay` are `low` and `skeleton` is only `medium`.
- **klezmer-freylekhs:** the strains and the two-feel are documented, but the tsum voicing is not; `harmony` and `interplay` are `low`.
- **fado:** the viola's role is described in the history, not in a method; the batida here is drawn from the recordings and from classical guitar practice. `harmony` and `interplay` are `low`, and the guitarra portuguesa is deliberately not imitated.
- **tarantella:** the 6/8 dance and the tambourine's role are documented; the guitar strum is not, so `harmony` is `low` and `skeleton` is `medium`.
- **All styles:** the figures are structure only. GAPS is the only dataset that touches the folder and its repertoire is classical, so nobody should read its presence as evidence for any of these idioms.
