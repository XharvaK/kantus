# Pop / Percussion: Sources and Datasets

## Real-player datasets covering this folder

No row in `_datasets/datasets.jsonl` names `Pop/Percussion` in its `covers` field, so this folder has no direct real-player dataset support. The nearest rows are noted below and were used only as context, never as evidence of timing or velocity:

- **MedleyDB 1.0 and 2.0** (`https://medleydb.weebly.com/description.html`): real studio multitracks with isolated percussion, tambourine and shaker stems in pop songs. Its `covers` field names only `Pop/Drums`, `Pop/Bass`, `Pop/Keys`, `Rock/Drums`, `Rock/Bass`, `Jazz/Bass` and `Ballad-Songwriter/Keys`, so it does not cover this folder. Method: played live in professional studios, unmixed stems only, no symbolic MIDI. Licence quoted in `datasets.jsonl`: "Each song in MedleyDB is available under a Creative Commons Attribution - NonCommercial - ShareAlike license, which allows the release of the audio and annotations for noncommercial purposes."
- **MoisesDB** (`https://github.com/moises-ai/moises-db`): 240 studio multitracks, 47 artists, 12 genres, with a percussion stem class. `covers` names only `Pop/Drums`, `Pop/Bass`, `Pop/Keys`, `Pop/Synth` and bass or drum folders in other genres, so it does not cover this folder either. Method: played live and studio-recorded, no symbolic MIDI, no velocity data. Licence quoted in `datasets.jsonl`: "MoisesDB is distributed under the Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International License (CC BY-NC-SA 4.0)."

Because no dataset covers the folder, no percussion figure here is claimed as measured; all lane velocities are structural.

## Books and teaching material the cards rely on

- Rick Snoman, *Dance Music Manual*, 4th ed. (2019): pop and dance percussion layering, section-by-section density, and why the shaker and tambourine sit at fixed levels.
- Mike Senior, *Mixing Secrets for the Small Studio* (2018): dry versus reverberant tambourine, shaker placement, and how a small percussion layer is balanced against a vocal.
- Bobby Owsinski, *The Mixing Engineer's Handbook* (2017): level relationships between claps, tambourine and a gated snare.
- Mark Vail, *The Synthesizer* (2014): drum-machine and sampled percussion practice behind the synth-pop and 80s-pop layers.
- Mark Butler, *Unlocking the Groove* (2006): metric function and offbeat placement in dance music.
- Tommy Igoe, *Groove Essentials* (2005): backbeat placement and 16th-note subdivision used as a cross-check for the shaker and clap lanes (drumset method, applied at medium confidence only).
- Andrea Pejrolo and Richard DeRosa, *Acoustic and MIDI Orchestration for the Contemporary Composer* (2017): how a small percussion layer is voiced under a lead vocal.
- John Seabrook, *The Song Machine* (2015): K-pop and modern pop arrangement practice, backing the section and interplay notes only.

## What I am unsure about, per style

- **modern-pop, 80s-pop, dance-pop, synth-pop, indie-pop, acoustic-pop:** the stroke vocabulary and layer ordering are well documented, but nothing measures how loud a real tambourine sits against a real snare. Dynamics are idiomatic, not measured.
- **power-ballad:** percussion is often a production choice rather than a session-player part; the conga-as-low-pulse role is a reasonable reconstruction, not a documented practice. Interplay is marked low for that reason.
- **synth-pop:** most of this percussion is programmed or sampled, so a "player" description is an abstraction. Interplay is marked low.
- **k-pop, j-pop, city-pop:** no English-language percussion method covers these styles. Section behaviour is inferred from the genre pages and from arranging practice, so `sections` and `interplay` are marked low in all three cards.
- **All styles:** the exact number of players is never fixed. A single percussionist can cover tambourine, shaker and claps with overdubs, which is why no hand/foot limit is applied to these lanes.
