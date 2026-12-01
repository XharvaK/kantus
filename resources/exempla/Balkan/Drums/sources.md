# Balkan / Drums: Sources and Datasets

## Real-player datasets covering Balkan/Drums (from `_datasets/datasets.jsonl`)

Only one dataset lists `Balkan/Drums` in its `covers` array.

1. **Global Grooves Rhythm Dataset v1.0** (`https://zenodo.org/records/22058189`), Sebastian Trump, Soroush Shafiee, Alexander Lunt, Jens Petzold and Bastian Vobig (Nuremberg University of Music), 2026. Paper: Lunt and Trump, "Pattern Atlas: Exploring Personal Rhythm Spaces in Ableton Live with a Transformer-Based Variational Autoencoder", AIMC 2026 (forthcoming).
   - **How the notes were made:** "transcribed from audio by hand (selective symbolic reduction to GPM-v1.1 at 96 PPQN; skip GG027 Turkish file per Kantus rule)".
   - **Size and content:** 35 manually transcribed MIDI percussion patterns representing 33 traditions, including Balkan 5/8 and 7/8. The mapping is the Generic Percussion Mapping (GPM-v1.1), not a drum kit, and the set does not cover all twelve Balkan styles.
   - **Timing and velocity:** timing is quantised (`timing_unquantised: false`) and velocities are not real (`velocities_real: false`). The dataset supports accent structure, never feel.
   - **Licence, quoted verbatim from `_datasets/datasets.jsonl`:** "Creative Commons Attribution 4.0 International". The licence is stated at the same Zenodo record. Commercial use: yes. Derived statistics publishable: yes.
   - **Format and size:** ZIP containing SMF format 0 MIDI files and the GPM-v1.1 PDF, 22.1 kB.
   - **What it supports here:** the 5/8 and 7/8 patterns support the accent maps of paidushko and ruchenitsa in the playbook and figures. The other meters rest on the studies below.

## Books, studies and methods cited in `playbook.json`

- Timothy Rice, *May It Fill Your Soul: Experiencing Bulgarian Music* (University of Chicago Press, 1994). Bulgarian dance meters, wedding-band practice, tapan and the 2+2+3+2+2 and 2+2+3 families; supports skeleton, variation and phrase ends.
- Donna A. Buchanan, *Performing Democracy: Bulgarian Music and Musicians in Transition* (University of Chicago Press, 2006). Professional Bulgarian folk and wedding ensembles, their instrumentation and section practice; supports sections and interplay.
- Carol Silverman, *Romani Routes: Cultural Politics of Balkan Music in Diaspora* (Oxford University Press, 2012). Cocek rhythmic patterns (Figure 2.1), Roma brass and wedding bands; supports the cocek and Serbian brass cards.
- Daniel Goldberg, "What's the Meter of Elenino Horo? Rhythm and Timing in Drumming for a Bulgarian Folk Dance", *Analytical Approaches to World Music* 7(2) (2019). A transcription and timing study of drumming for elenino horo; supports the elenino skeleton, dynamics and repetition.
- Borislav Petrov, "Bulgarian Rhythms: Past, Present and Future", *Dutch Journal of Music Theory* 17(3) (2012). The asymmetric meter chart used to cross-check the 5/8, 7/8, 9/8 and 11/8 groupings; supports meters and dynamics.
- Béla Bartók, *Rumanian Folk Music* (Martinus Nijhoff, 1967). Romanian dance tunes, hora and sirba rhythms; supports the Romanian cards at the tune level, not at the drum-pattern level.
- National Inventory of Intangible Cultural Heritage of Greece, "Kalamatianos Dance" (2025). States the 7/8 as 3+2+2 and the dance's step pattern; supports the kalamatianos meter and skeleton.
- No dedicated tapan-to-drum-kit method found; the kit mapping in this folder is the bank's own adaptation of tapan dum and tek strokes. It supports the lesnoto skeleton and interplay, the romanian-hora interplay, the sirba interplay, and the kalamatianos sections and interplay, all marked low.

## Uncertainties and gaps

- **The kit mapping is ours.** No open method transcribes tapan playing to a drum kit. The kick and low tom stand for the dum, the snare for the tek, and the hats for the light eighth-note strokes. The source studies document the meters and the ensemble role, not this voicing.
- **The dataset is small and generic.** It holds 35 patterns for 33 traditions, so at most one or two Balkan patterns. It cannot support style-by-style drum figures. Its timing is quantised and its velocities are not real.
- **Coverage is uneven.** Bulgarian styles have Rice, Buchanan, Petrov and, for elenino, Goldberg. Cocek and Serbian brass have Silverman. Romanian styles have Bartók at the tune level. Macedonian lesnoto and Greek kalamatianos have no dedicated percussion method in this bank, and the cards say so.
- **No recorded feel.** Every figure here is structural. Timing and velocity for the player must come from the recordings listed in the cards, not from these blocks.

## Link note

The dataset official page and licence page are the same Zenodo record (`https://zenodo.org/records/22058189`). The licence quote is copied verbatim from `_datasets/datasets.jsonl`, not rewritten.
