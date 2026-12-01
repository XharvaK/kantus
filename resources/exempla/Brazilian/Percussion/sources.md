# Brazilian / Percussion: Sources and Datasets

## Real-player datasets covering this folder

Two rows in `_datasets/datasets.jsonl` name `Brazilian/Percussion` in their `covers` field.

- **Brazilian Rhythmic Instruments Dataset (BRID)**, Maia et al., 2018 (`https://zenodo.org/records/14051323`). 367 tracks (274 solo, 93 multi-instrument), about 2 hours 57 minutes, recorded on surdo, caixa, tamborim, pandeiro, repique, agogo, cuica, reco-reco, shaker and tanta. How the notes were made: played live in a professional studio, with manual beat and rhythm-style annotations. Timing is left as played (unquantised); the annotation is audio plus beat positions, so velocities are not real. Licence, quoted from the row: "Creative Commons Attribution 4.0 International". Commercial use is allowed and derived statistics may be published. This dataset supports the stroke vocabulary and the instrument roles of the samba, batucada and bossa-nova cards; it does not measure how hard a stroke is played, so the dynamics text in every card is idiomatic, not measured.
- **Global Grooves Rhythm Dataset v1.0**, Trump, Shafiee, Lunt, Petzold and Vobig, 2026 (`https://zenodo.org/records/22058189`). 35 manually transcribed MIDI percussion patterns for 33 traditions, including a samba pattern. How the notes were made: transcribed from audio by hand into a selective symbolic reduction on the Generic Percussion Mapping, at 96 PPQN. Timing is quantised and velocities are not real. Licence, quoted from the row: "Creative Commons Attribution 4.0 International". It supports the skeleton of the samba card only; it is a pattern atlas, not a performance recording.

No other row names this folder. MedleyDB and MoisesDB contain percussion stems in Brazilian-adjacent pop productions, but their `covers` fields name only Pop and Rock folders, so they are not coverage here.

## Books and teaching material the cards rely on

- Ed Uribe, *The Essence of Brazilian Percussion and Drum Set* (1993): the stroke vocabulary of surdo, tamborim, agogo, cuica and repinique, and the samba, batucada and baião ensemble chapters. This is the only dedicated Brazilian percussion method cited, and it is the source of the `high` skeleton ratings for samba, batucada and baião.
- Duduka Da Fonseca and Bob Weiner, *Brazilian Rhythms for Drumset* (1991): the bossa, samba and partido-alto chapters, used here for how the percussion layer sits against a kit.
- Chris McGowan and Ricardo Pessanha, *The Brazilian Sound* (1998): history and section convention. A cultural history, so it never supports a field above `medium`.
- John P. Murphy, *Music in Brazil* (2006): the Northeast chapters behind the baião and forró interplay notes; also a cultural study, so `medium` at most.
- Alma Guillermoprieto, *Samba* (1990): the batucada section arc and the role of the parada; used at `medium` only.
- Ruy Castro, *Bossa Nova: The Story of the Brazilian Music That Seduced the World* (2000): the bossa section arc and the chamber scale of the percussion layer; `medium` only.
- David P. Appleby, *The Music of Brazil* (1983): the Northeast style background for baião; `medium` only.

## What I am unsure about, per style

- **bossa-nova:** the shaker is well documented, but the pandeiro and agogo in this card are a reconstruction of a small band layer rather than a fixed practice. Many bossa recordings use no percussion at all. `skeleton`, `sections` and `interplay` are all `medium` for that reason.
- **samba:** the stroke vocabulary is `high`, but nothing here measures how loud a real tamborim sits against a real surdo, so the dynamic numbers are structural. Whether the cuica belongs in a small-group samba or only in a bateria is a per-recording choice.
- **batucada:** the call-and-response block and the parada are `high`; the exact number of surdos and which one answers on beat 1 varies by escola and is not fixed here.
- **partido-alto:** no dedicated method or dataset isolates the style, so the section arc is `low`. The card describes circle practice, not a scored arrangement.
- **baiao:** the zabumba bom-ta is `high` from Uribe's baião chapter, but the mapping of bom to a surdo sample and ta to a repinique sample is the bank's own, because there is no zabumba lane.
- **forro:** no dedicated forró percussion method was found, so the section arc and the interplay are `low`. The bom-ta push is inferred from baião practice at a faster tempo and from recordings, and the late second ta is described from listening, not from a measured score.
- **mpb:** every field is `low`. MPB percussion is an arranging decision, and there is no method, dataset or fixed practice to cite.
- **samba-funk:** the ghosting and the loop are `medium` from records of the 1970s Rio scene; the section arc is `low` because no method covers it.
- **All styles:** the number of players is never fixed. One percussionist can cover several lanes with overdubs, which is why no hand limit is applied to these lanes.
