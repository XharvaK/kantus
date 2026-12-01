# Soul-RnB / Voices: Sources and Datasets

## Real-Player Datasets Covering Soul-RnB/Voices (from `_datasets/datasets.jsonl`)

No row in `_datasets/datasets.jsonl` has `Soul-RnB/Voices` in its `covers` array. The Dagstuhl ChoirSet and the Choral Singing Dataset cover Cinematic and Ballad-Songwriter voices only. MoisesDB lists vocals among its stem types for Soul-RnB songs, but its `covers` array names only `Soul-RnB/Bass` and it holds audio, not part-writing data. No dataset licence is quoted here.

## Books and References Cited in `playbook.json`

- Samuel Adler, *The Study of Orchestration* (3rd ed., 2002)
- Nelson George, *Where Did Our Love Go: The Rise and Fall of the Motown Sound* (1985)
- Rob Bowman, *Soulsville, U.S.A.: The Story of Stax Records* (1997)
- Peter Guralnick, *Sweet Soul Music* (1986)
- John A. Jackson, *A House on Fire: The Rise and Fall of Philadelphia Soul* (2004)
- Ted Pease and Ken Pullig, *Modern Jazz Voicings* (Berklee Press, 2001)
- Allan Slutsky, *Standing in the Shadows of Motown* (1989)
- Mark Levine, *The Jazz Piano Book* (1989)
- Mark Harrison, *The Pop Piano Book* (1995)
- Mark Vail, *The Synthesizer* (2014)
- Rick Snoman, *Dance Music Manual* (4th ed., 2019)
- Zoro, *The Commandments of R&B Drumming* (1998)
- Bobby Owsinski, *The Mixing Engineer's Handbook* (2017)
- Mike Senior, *Mixing Secrets for the Small Studio* (2018)

## Uncertainties and Gaps

- **No dedicated soul backing-vocal method**: there is no verified author-and-title method for Motown, Stax or Philly vocal arranging. Adler supports choral voicing and register; the history books support the roles. `skeleton`, `sections`, `harmony` and `interplay` are therefore at most `medium`.
- **Low fields**:
  - soul-ballad and 90s-rnb: `interplay` is `low`; the sources describe the group but not how it shares the space with the lead.
  - neo-soul: `skeleton` is `low`; the late entry and syllable placement are drawn from records.
  - contemporary-rnb: all four keys are `low`.
- **No dataset**: no open dataset measures soul backing vocals. `figures.md` velocities are written, not measured.
- **Syllables and vowels**: the "ooh", "ah" and "oh" shapes are described from the records. No cited book documents which syllable each era used, so these claims stay inside the `medium` ceiling.
- **Part counts**: three-part and four-part labels are written note counts, not measured ensemble sizes.
