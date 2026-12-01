# Pop / Keys: Sources and Datasets

## Real-Player Datasets Covering Pop/Keys (from `_datasets/datasets.jsonl`)

1. **Aria-MIDI** (`https://github.com/loubbrad/aria-midi`): 1,186,253 automatically transcribed solo-piano MIDI files (~100,629 hours) across classical, pop, soundtrack, jazz, and folk (solo piano rather than band comping; timing unquantised, velocities estimated by Aria-AMT); CC-BY-NC-SA 4.0.
2. **MedleyDB 1.0 and 2.0** (`https://medleydb.weebly.com/description.html`): Real studio multitrack audio stems including pop piano and electric piano stems (no symbolic MIDI; audio stems only); CC BY-NC-SA 4.0.
3. **MoisesDB** (`https://github.com/moises-ai/moises-db`): 240 real studio multitrack songs across 12 genres including pop (isolated piano/keys audio stems, no symbolic MIDI); CC BY-NC-SA 4.0.

*(Note: MAESTRO and POP909 also cover piano and are already in use in Kantus, so they are skipped in `_datasets/` per brief.)*

## Books, Courses, and References Cited in `playbook.json`

- Mark Harrison, *The Pop Piano Book* (1995)
- Mark Levine, *The Jazz Piano Book* (1989)
- Rick Snoman, *Dance Music Manual* (4th ed., 2019)
- Mark Vail, *The Synthesizer* (2014)
- Mike Senior, *Mixing Secrets for the Small Studio* (2018)
- Bobby Owsinski, *The Mixing Engineer's Handbook* (2017)
- Andrea Pejrolo and Richard DeRosa, *Acoustic and MIDI Orchestration for the Contemporary Composer* (2017)

## Uncertainties and Gaps

- **No open real-player MIDI dataset for band keyboard comping**: Aria-MIDI covers solo piano performances, not band-context pop stabs, 80s DX7 comping, dance-pop club piano, or city-pop Rhodes voicings.
- **K-pop, J-pop, and City-pop**: English-language method books rarely codify modern K-pop, J-pop, or 1980s city-pop keyboard comping directly. Each card carries an explicit no-dedicated note, and every field that rests on it is marked `low`; harmony stays `high` where Harrison and Levine support the voicings directly.
