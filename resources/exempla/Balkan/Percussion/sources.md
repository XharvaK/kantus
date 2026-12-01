# Balkan / Percussion: Sources and Datasets

## Real-player datasets covering Balkan/Percussion (from `_datasets/datasets.jsonl`)

One dataset lists `Balkan/Percussion` in its `covers` array.

1. **Global Grooves Rhythm Dataset v1.0** (`https://zenodo.org/records/22058189`), Sebastian Trump, Soroush Shafiee, Alexander Lunt, Jens Petzold and Bastian Vobig (Nuremberg University of Music), 2026. Paper: Lunt and Trump, "Pattern Atlas: Exploring Personal Rhythm Spaces in Ableton Live with a Transformer-Based Variational Autoencoder", AIMC 2026 (forthcoming).
   - **How the notes were made:** "transcribed from audio by hand (selective symbolic reduction to GPM-v1.1 at 96 PPQN; skip GG027 Turkish file per Kantus rule)".
   - **Size and content:** 35 manually transcribed MIDI percussion patterns representing 33 traditions, including Balkan 5/8 and 7/8. The mapping is the Generic Percussion Mapping (GPM-v1.1), not a tapan or darbuka map, and the set does not cover all twelve styles.
   - **Timing and velocity:** timing is quantised (`timing_unquantised: false`) and velocities are not real (`velocities_real: false`). The dataset supports stroke placement and accent structure, never feel.
   - **Licence, quoted verbatim from `_datasets/datasets.jsonl`:** "Creative Commons Attribution 4.0 International". The licence is stated at the same Zenodo record. Commercial use: yes. Derived statistics publishable: yes.
   - **Format and size:** ZIP containing SMF format 0 MIDI files and the GPM-v1.1 PDF, 22.1 kB.
   - **What it supports here:** the 5/8 and 7/8 patterns support the paidushko and ruchenitsa skeletons directly, which is why those two cards carry `high` on `skeleton`. The other meters rest on the studies below.

## Books, studies and methods cited in `playbook.json`

- Timothy Rice, *May It Fill Your Soul: Experiencing Bulgarian Music* (University of Chicago Press, 1994). Bulgarian dance meters, wedding-band practice, tapan and the 2+2+3+2+2 and 2+2+3 families; supports skeleton, variation and phrase ends.
- Donna A. Buchanan, *Performing Democracy: Bulgarian Music and Musicians in Transition* (University of Chicago Press, 2006). Professional Bulgarian folk and wedding ensembles, their instrumentation and section practice; supports sections and interplay.
- Carol Silverman, *Romani Routes: Cultural Politics of Balkan Music in Diaspora* (Oxford University Press, 2012). Cocek rhythmic patterns (Figure 2.1), Roma brass and wedding bands; supports the cocek and Serbian brass cards. An ethnography, so it supports those fields at `medium` at most.
- Daniel Goldberg, "What's the Meter of Elenino Horo? Rhythm and Timing in Drumming for a Bulgarian Folk Dance", *Analytical Approaches to World Music* 7(2) (2019). A transcription and timing study of drumming for elenino horo; supports the elenino skeleton and dynamics, and is the reason that skeleton is `high`.
- Borislav Petrov, "Bulgarian Rhythms: Past, Present and Future", *Dutch Journal of Music Theory* 17(3) (2012). The asymmetric meter chart used to cross-check the 5/8, 7/8, 9/8, 11/8 and 13/8 groupings; supports meters and dynamics.
- Bela Bartok, *Rumanian Folk Music* (Martinus Nijhoff, 1967). Romanian dance tunes, hora and sirba rhythms; supports the Romanian cards at the tune level, not at the percussion-pattern level.
- National Inventory of Intangible Cultural Heritage of Greece, "Kalamatianos Dance" (2025). States the 7/8 as 3+2+2 and the dance's step pattern; supports the kalamatianos meter and skeleton.
- No dedicated tapan percussion method found. The stroke mapping in this folder is the bank's own adaptation of dum and tek, so the fields that rest on it are marked `low`: lesnoto skeleton, sections and interplay; romanian-hora, sirba and kalamatianos sections and interplay.

## Uncertainties and gaps

- **The tapan mapping is ours.** No open method transcribes tapan or daouli playing to a fixed lane set. The low head stands for the dum, the high head for the tek, and the tambourine or def for the pulse. The studies document the meters and the ensemble role, not this voicing.
- **The dataset is small.** It holds 35 patterns for 33 traditions, so at most one or two Balkan patterns. Its timing is quantised and its velocities are not real.
- **Cocek is an ensemble, not one drum.** Silverman describes the rhythm, but the split between tapan, darbuka, cowbell and tambourine in this folder is the bank's arrangement for a section, not a transcription of one Roma band.
- **Serbian brass uses a snare, not a tapan.** The dobos and bass drum lanes are named for what the band actually carries; a kit player reads the snare lane as the kit snare.
- **Greek kalamatianos is voiced on a tapan pair.** The daouli is a different drum; the lane names stay inside the Balkan tapan set so Kantus can play the folder with one percussion map.
- **Coverage is uneven.** Bulgarian styles have Rice, Buchanan, Petrov and, for elenino, Goldberg. Cocek and Serbian brass have Silverman. Romanian styles have Bartok at the tune level. Macedonian lesnoto, Romanian hora and sirba, and Greek kalamatianos have no dedicated percussion method in this bank, and the cards say so.
- **No recorded feel.** Every figure here is structural. Timing and velocity for the player must come from the recordings listed in the cards, not from these blocks.

## Per style

- **kopanitsa:** no dedicated tapan method; the ghost tek at 13 and the lane split are the bank's reading of the 3-group.
- **ruchenitsa:** the Global Grooves 7/8 pattern supports the skeleton; the mapping to tapan low and high is ours.
- **lesnoto:** no Macedonian tapan method in the bank; skeleton, sections and interplay are low.
- **daichovo:** Rice and Petrov support the meter; the long-group answer at 17 is our choice.
- **elenino-horo:** Goldberg's transcription supports the skeleton; the lane split is ours.
- **paidushko:** the Global Grooves 5/8 pattern supports the skeleton; the lane split is ours.
- **pravo-horo:** no dedicated 2/4 tapan method; the lift on beat 2 is our reading.
- **cocek:** Silverman describes the pattern; the split between tapan, darbuka, cowbell and tambourine is our arrangement.
- **serbian-brass:** Silverman supports the march; the dobos and bass drum split is our reading.
- **romanian-hora:** Bartok supports the tune level only; sections and interplay are low.
- **sirba:** Bartok supports the tune level only; sections and interplay are low.
- **kalamatianos:** the Greek inventory supports the dance; the daouli-to-tapan mapping is ours and sections and interplay are low.

## Link note

The dataset official page and licence page are the same Zenodo record (`https://zenodo.org/records/22058189`). The licence quote is copied verbatim from `_datasets/datasets.jsonl`, not rewritten.
