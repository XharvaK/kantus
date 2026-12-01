# Balkan / Bass: Sources and Datasets

## Real-player datasets covering Balkan/Bass (from `_datasets/datasets.jsonl`)

**No dataset in `_datasets/datasets.jsonl` covers Balkan/Bass.** The only Balkan entry in the datasets list is the Global Grooves Rhythm Dataset v1.0, whose `covers` array names `Balkan/Drums` and `Balkan/Percussion` only. It is a percussion transcription with no bass parts. There is therefore no played Balkan bass data in this bank, and every bass figure here is a structural reading of the dance accent maps, not a measured performance.

## Books, studies and methods cited in `playbook.json`

- Donna A. Buchanan, *Performing Democracy: Bulgarian Music and Musicians in Transition* (University of Chicago Press, 2006). Documents the professional Bulgarian wedding and folk ensembles, including electric bass, accordion and tapan roles; supports skeleton, sections and interplay for the Bulgarian styles.
- Timothy Rice, *May It Fill Your Soul: Experiencing Bulgarian Music* (University of Chicago Press, 1994). Bulgarian dance meters and ensemble practice; supports variation and phrase ends.
- Borislav Petrov, "Bulgarian Rhythms: Past, Present and Future", *Dutch Journal of Music Theory* 17(3) (2012). The asymmetric meter chart used to cross-check the 5/8, 7/8, 9/8 and 11/8 groupings.
- Carol Silverman, *Romani Routes: Cultural Politics of Balkan Music in Diaspora* (Oxford University Press, 2012). Cocek, brass-band and Macedonian Roma ensemble practice; supports the cocek, Serbian brass and lesnoto cards at the ensemble level.
- Béla Bartók, *Rumanian Folk Music* (Martinus Nijhoff, 1967). Romanian dance tunes and their rhythms; supports the Romanian cards at the tune level, not at the bass-line level.
- Daniel Goldberg, "What's the Meter of Elenino Horo? Rhythm and Timing in Drumming for a Bulgarian Folk Dance", *Analytical Approaches to World Music* 7(2) (2019). The elenino meter and timing; supports the elenino skeleton.
- National Inventory of Intangible Cultural Heritage of Greece, "Kalamatianos Dance" (2025). The 7/8 as 3+2+2 and the dance's step pattern; supports the kalamatianos meter and skeleton.
- Global Grooves Rhythm Dataset v1.0 (`https://zenodo.org/records/22058189`), licence "Creative Commons Attribution 4.0 International", quoted verbatim from `_datasets/datasets.jsonl`. It covers Balkan/Drums, not Balkan/Bass; it is listed here only because the ruchenitsa and paidushko cards cite its 7/8 and 5/8 patterns for repetition, and it does not support any bass-specific field.
- No dedicated Balkan electric bass method found; the bass figures in this folder are the bank's own reading of the dance accent maps. It supports the lesnoto, romanian-hora and sirba skeletons and interplays, and the kalamatianos skeleton, sections and interplay, all marked low.

## Uncertainties and gaps

- **No played bass data.** The bank has no open dataset of Balkan electric bass or tuba performance, and no method book that notates Balkan bass lines. The figures are written from the dance accent maps and from the ensemble descriptions in the sources, not from measured bass playing.
- **No published bass transcriptions.** Buchanan and Silverman describe the ensembles and their roles, but they do not print a corpus of bass parts. The cards mark skeleton as medium where those descriptions carry it, and low where they do not.
- **Romanian, Greek and Macedonian lines are the weakest.** Bartók documents the tunes, not the accompaniment. The Greek and Macedonian cards have no dedicated bass source and are marked low throughout.
- **Tuba and electric bass differ.** In brass-band settings the tuba line is the model; the electric bass doubles it an octave up. The figures are written in the electric bass register (MIDI 33..50) and do not attempt tuba-specific articulation.
- **No feel data.** Every figure is structural. Timing and velocity for the player must come from the recordings listed in the cards.
