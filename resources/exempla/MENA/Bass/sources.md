# MENA / Bass: Sources and Datasets

## Real-Player Datasets Covering MENA/Bass (from `_datasets/datasets.jsonl`)

**None.** No dataset in `_datasets/datasets.jsonl` has `MENA/Bass` in its `covers` array, so no played MENA bass timing, note length or velocity exists for this folder. The two datasets with any MENA coverage are percussion only:

1. **Global Grooves Rhythm Dataset v1.0** (`https://zenodo.org/records/22058189`): 35 percussion patterns transcribed from audio by hand; licence quoted from the dataset row: "Creative Commons Attribution 4.0 International". It covers `MENA/Percussion`, not `MENA/Bass`.
2. **IEMP Data Collection (Cuban Son & Salsa, Malian Jembe, Tunisian Stambeli)** (`https://osf.io/37fws/`): live studio and field takes with curator-assigned onsets; licence quoted from the dataset row: "Creative Commons Attribution-NonCommercial-NoDerivatives 4.0 International Public License". It covers `MENA/Percussion`, not `MENA/Bass`.

The IEMP collection does include bass for its Latin sub-corpus, but its `covers` array names `Latin/Bass`, not `MENA/Bass`, and it has no MENA bass recordings. No other dataset covers MENA bass.

## Books, Courses, and References Cited in `playbook.json`

- Johnny Farraj, MaqamWorld, iqa' pages (2001-2018), `https://www.maqamworld.com/en/iqaa.php`
- Johnny Farraj and Sami Abu Shumays, *Inside Arabic Music* (Oxford University Press, 2019)
- Habib Hassan Touma, *The Music of the Arabs*, trans. Laurie Schwartz (Amadeus Press, 1996)
- Scott L. Marcus, *Music in Egypt: Experiencing Music, Expressing Culture* (Oxford University Press, 2007)
- Ali Jihad Racy, *Making Music in the Arab World: The Culture and Artistry of Tarab* (Cambridge University Press, 2003)
- Simon Broughton, Mark Ellingham and Jon Lusk (eds.), *The Rough Guide to World Music: Africa and the Middle East* (Rough Guides, 2006)
- Marc Schade-Poulsen, *Men and Popular Music in Algeria: The Social Significance of Rai* (University of Texas Press, 1999)
- Suhaila Salimpour, *Rhythms* (suhaila.com/rhythms, 2024)

## Uncertainties and Gaps

- **No dedicated MENA bass method or transcription found.** Every card marks `skeleton` and `interplay` `low`; the line is inferred from the iqa', the maqam and the recordings above.
- **No played MENA bass data.** Every line is structure only. Note length, slides, finger noise and the exact lock with the dum must come from recordings.
- **Microtones are approximated.** The cards use 12-tone tokens. The maqam's lowered 3rd and 7th are written `b3` and `b7`; no card claims exact microtonal intonation.
- **The 8-bar chord charts are Western reductions.** Maqam music is modal, not chord-based. The test charts in `genre.md` give the bank a common progression, and each card treats the symbols as tonal centers.
- **Rai and chaabi harmony stay `medium`, not high.** The maqam literature supports the tonal material, but the genre's mix of major and minor color varies by song and by region.
- **Dabke keeps `b2` out of the bass.** The Hijaz color is left to the melody; the bass stays on root, fifth, fourth and b7.
