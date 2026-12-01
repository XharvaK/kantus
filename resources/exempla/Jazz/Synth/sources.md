# Jazz / Synth: Sources and Datasets

## Real-Player Datasets Covering Jazz/Synth (from `_datasets/datasets.jsonl`)

None. No dataset in `_datasets/datasets.jsonl` lists `Jazz/Synth` in its `covers` array, and no open jazz dataset isolates a synth performance. The nearest measured material is acoustic piano and organ:

- **Jazz Trio Database** (`https://github.com/HuwCheston/Jazz-Trio-Database`): piano trio recordings, piano MIDI transcribed by algorithm; useful only as a model for the comping the synth doubles. MIT for annotations and MIDI.
- **Weimar Jazz Database** (`https://jazzomat.hfm-weimar.de/download/download.html`): hand-transcribed jazz solos including piano; useful for phrasing, not for synth sound or technique. ODbL 1.0.
- **PiJAMA** (`https://zenodo.org/records/8354955`): 2,777 solo jazz piano performances transcribed by algorithm; a model for sustained voicings, not for synth. CC BY-NC 4.0.

## Books, Courses and Studies Cited in `playbook.json`

- Mark Levine, *The Jazz Piano Book* (1989), for the harmony the synth doubles
- Mark Vail, *The Synthesizer* (2014), for sound design and patch choice
- Sammy Nestico, *The Complete Arranger* (1993), for big-band doubling
- Stanton Moore, *Groove Alchemy* (2010), for the second-line feel
- Michael Dregni, *Django: The Life and Music of a Gypsy Legend* (2004), for gypsy jazz

## Uncertainties and Gaps

- **No dedicated jazz-synth method and no dataset**: every card carries a "No dedicated ... found" source for the synth-specific fields, so `skeleton`, `sections` and `interplay` are `low` throughout this folder. Harmony is `medium` where Levine supports the notes, and sound is `medium` from Vail.
- **Synth roles are extrapolated**: in acoustic swing, bebop, two-feel, ballad, waltz, hard-bop, New Orleans, gypsy and big-band contexts the synth is a doubling or pad voice, not a native instrument. The cards say so explicitly rather than inventing a tradition.
- **Fusion lead**: the analog lead tradition is documented by recordings, not by a method book that could be cited, so even the fusion cards keep `skeleton` at `low`.
- **No open Rhodes or synth performance MIDI for jazz**: velocity and articulation for these patches cannot be measured from the current bank.
