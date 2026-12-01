# Soul-RnB / Horns: Sources and Datasets

## Real-Player Datasets Covering Soul-RnB/Horns (from `_datasets/datasets.jsonl`)

No row in `_datasets/datasets.jsonl` has `Soul-RnB/Horns` in its `covers` array. The Weimar Jazz Database and the Charlie Parker Aligned Digital Omnibook cover Jazz/Horns only. No soul or R&B horn dataset exists in the bank, so no dataset licence is quoted here.

## Books and References Cited in `playbook.json`

- Nelson George, *Where Did Our Love Go: The Rise and Fall of the Motown Sound* (1985)
- Rob Bowman, *Soulsville, U.S.A.: The Story of Stax Records* (1997)
- Peter Guralnick, *Sweet Soul Music* (1986)
- John A. Jackson, *A House on Fire: The Rise and Fall of Philadelphia Soul* (2004)
- Ted Pease and Ken Pullig, *Modern Jazz Voicings* (Berklee Press, 2001)
- Samuel Adler, *The Study of Orchestration* (3rd ed., 2002)
- Allan Slutsky, *Standing in the Shadows of Motown* (1989)
- Mark Levine, *The Jazz Piano Book* (1989)
- Mark Harrison, *The Pop Piano Book* (1995)
- Mark Vail, *The Synthesizer* (2014)
- Rick Snoman, *Dance Music Manual* (4th ed., 2019)
- Zoro, *The Commandments of R&B Drumming* (1998)
- Bobby Owsinski, *The Mixing Engineer's Handbook* (2017)
- Mike Senior, *Mixing Secrets for the Small Studio* (2018)

## Uncertainties and Gaps

- **No dedicated soul horn method**: there is no verified author-and-title method for Motown, Stax or Philly horn sections. The section writing rests on Pease and Pullig for voicings and on the history books for roles, so `skeleton`, `sections`, `harmony` and `interplay` are at most `medium`.
- **Low fields**:
  - soul-ballad and 90s-rnb: `interplay` is `low`; the sources describe the parts but not how the section shares space with the vocal in those styles.
  - neo-soul: `skeleton` is `low`; the late attack is drawn from records, not from a method.
  - contemporary-rnb: all four keys are `low`; no source documents a 2010s horn texture.
- **No dataset**: no open dataset measures soul horn playing. `figures.md` velocities are written, not measured.
- **Section size and mutes**: the number of players and the mute choices are inferred from the records; they are not stated in any of the cited books.
- **Voicing labels**: `[mono]`, `[shell]`, `[triad]` and `[cluster]` describe written note counts, not measured performance voicings.
