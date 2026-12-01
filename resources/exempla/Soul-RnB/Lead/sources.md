# Soul-RnB / Lead: Sources and Datasets

## Real-Player Datasets Covering Soul-RnB/Lead (from `_datasets/datasets.jsonl`)

No row in `_datasets/datasets.jsonl` has `Soul-RnB/Lead` in its `covers` array. The Weimar Jazz Database and the Charlie Parker Aligned Digital Omnibook cover Jazz/Lead only. No soul or R&B lead dataset exists in the bank, so no dataset licence is quoted here.

## Books and References Cited in `playbook.json`

- Mark Levine, *The Jazz Theory Book* (1995)
- Mark Levine, *The Jazz Piano Book* (1989)
- Nelson George, *Where Did Our Love Go: The Rise and Fall of the Motown Sound* (1985)
- Rob Bowman, *Soulsville, U.S.A.: The Story of Stax Records* (1997)
- Peter Guralnick, *Sweet Soul Music* (1986)
- John A. Jackson, *A House on Fire: The Rise and Fall of Philadelphia Soul* (2004)
- Samuel Adler, *The Study of Orchestration* (3rd ed., 2002)
- Allan Slutsky, *Standing in the Shadows of Motown* (1989)
- Mark Harrison, *The Pop Piano Book* (1995)
- Mark Vail, *The Synthesizer* (2014)
- Rick Snoman, *Dance Music Manual* (4th ed., 2019)
- Zoro, *The Commandments of R&B Drumming* (1998)
- Bobby Owsinski, *The Mixing Engineer's Handbook* (2017)
- Mike Senior, *Mixing Secrets for the Small Studio* (2018)

## Uncertainties and Gaps

- **No dedicated soul lead method**: there is no verified author-and-title method for soul lead phrasing. Levine supports the scales and phrasing, and the history books support the roles, so `skeleton`, `sections`, `harmony` and `interplay` are at most `medium`.
- **Instrument identity**: the Lead folder is written for one line, not a specific instrument. Each card's `setup` names the sax, synth or voice-like sound the figure suits; the figures themselves are instrument-agnostic.
- **Low fields**:
  - soul-ballad and 90s-rnb: `interplay` is `low`; the sources describe the line but not how it shares the space with the vocal.
  - neo-soul: `skeleton` is `low`; the late phrasing is drawn from records.
  - contemporary-rnb: `skeleton`, `sections` and `interplay` are `low`; `harmony` is `medium` because Levine supports the scale choice.
- **No dataset**: no open dataset measures soul lead playing. `figures.md` velocities are written, not measured.
- **Degrees**: the Lead blocks write degrees relative to the key (B flat), not the chord. The `degrees: key` header says so, and the cards describe the chord tones in words.
