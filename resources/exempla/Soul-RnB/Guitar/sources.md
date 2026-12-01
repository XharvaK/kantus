# Soul-RnB / Guitar: Sources and Datasets

## Real-Player Datasets Covering Soul-RnB/Guitar (from `_datasets/datasets.jsonl`)

No row in `_datasets/datasets.jsonl` has `Soul-RnB/Guitar` in its `covers` array. GuitarSet names Rock, Ballad-Songwriter, Brazilian, Jazz and Funk; GAPS names Ballad-Songwriter and World-Europe; EGDB names Rock, Pop and Metal; the Weimar Jazz Database names Jazz. None of them covers soul or R&B guitar, so no dataset licence is quoted here.

## Books and References Cited in `playbook.json`

- Allan Slutsky, *Standing in the Shadows of Motown* (1989)
- Nelson George, *Where Did Our Love Go: The Rise and Fall of the Motown Sound* (1985)
- Rob Bowman, *Soulsville, U.S.A.: The Story of Stax Records* (1997)
- Peter Guralnick, *Sweet Soul Music* (1986)
- John A. Jackson, *A House on Fire: The Rise and Fall of Philadelphia Soul* (2004)
- Ted Greene, *Chord Chemistry* (1971)
- Mark Levine, *The Jazz Piano Book* (1989)
- Mark Harrison, *The Pop Piano Book* (1995)
- Mark Vail, *The Synthesizer* (2014)
- Zoro, *The Commandments of R&B Drumming* (1998)
- Rick Snoman, *Dance Music Manual* (4th ed., 2019)
- Bobby Owsinski, *The Mixing Engineer's Handbook* (2017)
- Mike Senior, *Mixing Secrets for the Small Studio* (2018)

## Uncertainties and Gaps

- **No dedicated soul/R&B guitar method**: there is no author-and-title method for Motown, Stax or Philly comping that I could verify. `skeleton` is `medium` because the history books and the records document the part; it is not `high`.
- **Low fields**:
  - soul-ballad, new-jack-swing and 90s-rnb: `interplay` is `low`, because no source describes how the guitar shares the arrangement with the vocal in those styles.
  - neo-soul: `skeleton` is `low`; the late comping is drawn from records with no method to support the rhythmic claim.
  - contemporary-rnb: all four keys are `low`; no method book or dataset documents the 2010s guitar texture.
- **No dataset**: no open dataset measures soul guitar comping. The `figures.md` velocities are written, not measured.
- **Voicing labels**: `[mono]`, `[shell]`, `[triad]` and `[cluster]` describe the written note count in these figures, not a measured performance voicing.
- **NJS and 90s**: the guitar is often a synth or a sampled stab in these eras. The cards describe the written guitar part; the synth substitution is noted in `setup`.
