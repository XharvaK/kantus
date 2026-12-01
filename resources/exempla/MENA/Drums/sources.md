# MENA / Drums: Sources and Datasets

## Real-Player Datasets Covering MENA/Drums (from `_datasets/datasets.jsonl`)

**None.** No dataset in `_datasets/datasets.jsonl` has `MENA/Drums` in its `covers` array, so no played kit timing or velocity exists for this folder. The two datasets with any MENA coverage are round 2 percussion only and cannot support a drum kit card:

1. **Global Grooves Rhythm Dataset v1.0** (`https://zenodo.org/records/22058189`): 35 percussion patterns transcribed from audio by hand into a selective symbolic reduction, including a Maqsum pattern; licence quoted from the dataset row: "Creative Commons Attribution 4.0 International". It covers `MENA/Percussion`, not `MENA/Drums`.
2. **IEMP Data Collection (Cuban Son & Salsa, Malian Jembe, Tunisian Stambeli)** (`https://osf.io/37fws/`): live studio and field takes with event onsets extracted from audio and assigned to metrical positions by specialist curators; licence quoted from the dataset row: "Creative Commons Attribution-NonCommercial-NoDerivatives 4.0 International Public License". It covers `MENA/Percussion`, not `MENA/Drums`.

Neither dataset contains a drum kit, a kit performance, or a kit transcription. All kit figures in this folder are structure only.

## Books, Courses, and References Cited in `playbook.json`

- Johnny Farraj, MaqamWorld, iqa' pages (2001-2018), `https://www.maqamworld.com/en/iqaa.php`
- Johnny Farraj and Sami Abu Shumays, *Inside Arabic Music* (Oxford University Press, 2019)
- Scott L. Marcus, *Music in Egypt: Experiencing Music, Expressing Culture* (Oxford University Press, 2007)
- Habib Hassan Touma, *The Music of the Arabs*, trans. Laurie Schwartz (Amadeus Press, 1996)
- Ali Jihad Racy, *Making Music in the Arab World: The Culture and Artistry of Tarab* (Cambridge University Press, 2003)
- Mary Ellen Donald, *Doumbec Delight* (1976), *Arabic Tambourine* (1985), and *Middle Eastern Rhythms for Intermediate/Advanced* (booklet and CD)
- Hossam Ramzy, *Rhythms of the Nile: Introduction to Egyptian Dance Rhythms* (ARC Music, 1998; reissued 2016)
- Simon Broughton, Mark Ellingham and Jon Lusk (eds.), *The Rough Guide to World Music: Africa and the Middle East* (Rough Guides, 2006)
- Marc Schade-Poulsen, *Men and Popular Music in Algeria: The Social Significance of Rai* (University of Texas Press, 1999)
- Suhaila Salimpour, *Rhythms* (suhaila.com/rhythms, 2024)

## Uncertainties and Gaps

- **No played MENA kit data at all.** Every figure in this folder is structure only. Timing, stroke weight and the exact placement of the dum against the riq must come from recordings, not from these blocks.
- **The kit transfer is ours.** The darbuka, riq and frame-drum strokes are documented, but a drum kit is not a traditional MENA instrument. The kick-as-dum and snare-as-tek mapping is an arrangement decision, not a tradition.
- **Maqsum, baladi, saidi, malfuf, ayoub and masmoudi reach `high` on skeleton** because MaqamWorld, Mary Ellen Donald and Hossam Ramzy document the stroke cycles directly. The sections and interplay stay `medium` because those sources describe the ensemble and the roles, not a kit part.
- **Chaabi, rai and dabke are `low` on skeleton and interplay.** No dedicated kit transcription or method exists for them, and the card says so.
- **Khaleeji is `medium` on skeleton.** Gulf music is often taught as a 2/4 dum-dum-tek; this bank follows the brief's 6/8 frame, so the 6/8 placement is an adaptation of the 2/4 teaching. The card says this.
- **Masmoudi saghir is the 4/4 form.** It is baladi plus one tek; masmoudi kebir is the separate 8-beat cycle. The card states which form it uses and must not be read as a fast pop groove.
- **The 6/8 cards** use a 12-step 16th grid with a 6+6 grouping. Traditional 6/8 is often felt in two dotted-quarter beats; the figures describe the grouping, not a triplet shuffle.
