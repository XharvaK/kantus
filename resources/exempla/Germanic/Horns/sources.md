# Germanic / Horns: Sources and Datasets

## Real-player datasets covering this folder

No row in `_datasets/datasets.jsonl` names `Germanic/Horns` in its `covers` field, so this folder has no direct real-player dataset support. No horn figure here is claimed as measured; the figures are structural only.

Two rows come closest, and both are listed with the method recorded in `datasets.jsonl`:

- **MedleyDB 1.0 and 2.0** (`https://medleydb.weebly.com/description.html`) contains horn and string stems in some multitrack songs, but its `covers` field names only `Pop/Drums`, `Pop/Bass`, `Pop/Keys`, `Rock/Drums`, `Rock/Bass`, `Jazz/Bass` and `Ballad-Songwriter/Keys`. Creation method recorded there: played live in professional studios, isolated multitrack WAV stems, no symbolic MIDI notes. Licence quoted in `datasets.jsonl`: "Each song in MedleyDB is available under a Creative Commons Attribution - NonCommercial - ShareAlike license, which allows the release of the audio and annotations for noncommercial purposes."
- **MoisesDB** (`https://github.com/moises-ai/moises-db`) has a wind/brass stem class, but its `covers` field names only `Pop/Drums`, `Pop/Bass`, `Pop/Keys`, `Pop/Synth` and bass or drum folders elsewhere. Creation method recorded there: played live and studio-recorded real multitrack audio stems, no symbolic MIDI. Licence quoted in `datasets.jsonl`: "MoisesDB is distributed under the Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International License (CC BY-NC-SA 4.0)."

Neither row covers this folder. A search of the 34 rows found no Germanic brass-band recordings, and no dataset with note-level horn parts in this repertoire.

## Books and teaching material the cards rely on

- Philip Farkas, *The Art of Brass Playing* (1962): breath, attack and release behind the pad and stab descriptions, and the written register.
- Samuel Adler, *The Study of Orchestration*, 3rd ed. (2002): section sizes, spacing and doubling for a three-part brass group.
- Don Michael Randel (ed.), *The Harvard Dictionary of Music*, 4th ed. (2003): the entries on the waltz, Landler, polka, Zwiefacher and march behind tempo, meter and era.
- Timothy Rice, James Porter and Chris Goertzen (eds.), *The Garland Encyclopedia of World Music, Volume 8: Europe* (2000): the Alpine and German dance-band context behind the section arc.
- Charles Keil and Angeliki V. Keil, *Polka Happiness* (1992): the polka band's division of labour and the brass answers on beat 2.
- Felix Hoerburger, *Die Zwiefachen: Gestaltung und Umgestaltung der Tanzmelodien im noerdlichen Altbayern* (1956): the 3/4+2/4 pair and its repeats.

## What I am unsure about, per style

- **waltz:** there is no dedicated Germanic waltz brass method. The pad rhythm is inferred from the band description and from the Strauss scoring; the section size and the decision to leave beats 2 and 3 to the accordion are a reconstruction, so `skeleton` and `interplay` are low.
- **landler:** the clipped beat 2 and the two-bar answer are documented in the dance descriptions, but the brass voicing and the tongue stop are inferred. `skeleton` and `interplay` are low.
- **polka:** Keil describes the American polka band rather than the Bavarian brass section. The offbeat placement is plausible and marked medium at best; the exact cut-off length is not documented.
- **zwiefacher:** Hoerburger documents the dance melodies and the pair, not the brass parts. The decision to keep the section off both downbeats is a reconstruction, and `skeleton` and `interplay` are low.
- **marsch:** no dedicated German march brass method was found. The block-chord reading follows general brass-band practice; the rudimental detail belongs to the snare, not to this folder.
- **Section size:** a village band may have two tenor horns and a trombone, a larger one may add trumpet and flugelhorn. The setups give a plausible size; they are not a rule.
