# Jazz / Keys: Sources and Datasets

## Real-Player Datasets Covering Jazz/Keys (from `_datasets/datasets.jsonl`)

1. **Jazz Trio Database (JTD)** (`https://github.com/HuwCheston/Jazz-Trio-Database`): 1,294 jazz piano trio recordings, 44.5 hours, with 2,174,833 piano MIDI notes produced by source separation and automated transcription, plus bass and drum onsets, beats and downbeats. MIT for annotations and MIDI; linked YouTube audio is not covered.
2. **PiJAMA (Piano Jazz with Automatic MIDI Annotations)** (`https://zenodo.org/records/8354955`): 2,777 unique solo jazz piano performances by 120 pianists, over 200 hours and about 7.1 million MIDI notes, transcribed by an algorithm from real recordings. CC BY-NC 4.0.
3. **Weimar Jazz Database (WJazzD)** (`https://jazzomat.hfm-weimar.de/download/download.html`): 456 hand-transcribed jazz solos, including 6 piano solos, with chords, sections and style labels. ODbL 1.0.
4. **Aria-MIDI** (`https://github.com/loubbrad/aria-midi`): 1,186,253 piano MIDI files across genres including jazz, transcribed by the Aria-AMT model from real solo-piano audio. CC BY-NC-SA 4.0.

## Books, Courses and Studies Cited in `playbook.json`

- Mark Levine, *The Jazz Piano Book* (1989)
- Dan Haerle, *Jazz Piano Voicing Skills* (Jamey Aebersold Jazz, 1994)
- Sammy Nestico, *The Complete Arranger* (1993)
- George Russell, *The Lydian Chromatic Concept of Tonal Organization* (1953)
- Mark Vail, *The Synthesizer* (2014), for the electric-piano and synth sound only
- Michael Dregni, *Django: The Life and Music of a Gypsy Legend* (2004)
- Stanton Moore, *Groove Alchemy* (2010)

## Uncertainties and Gaps

- **Comping is not annotated**: JTD, PiJAMA and Aria-MIDI transcribe what was played, note by note, but none labels which notes were comping and which were solo. The comping grammar in the figures comes from Levine, Aebersold and the recorded references, not from a measured comping corpus.
- **No real velocities**: all four datasets are algorithmic or hand transcriptions; timing is unquantised but velocity is estimated, not the player's own.
- **Gypsy jazz**: the idiom is guitar-led and has no dedicated keyboard method that could be cited. The keyboard card is an adaptation of la pompe and every field is marked `low`.
- **Odd-meter fusion**: no dedicated 7/4 or 11/4 keyboard method could be cited; both cards are marked `low`.
- **Aria-MIDI licence**: CC BY-NC-SA 4.0, so it is usable for non-commercial analysis only.
