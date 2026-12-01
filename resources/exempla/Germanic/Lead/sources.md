# Germanic / Lead: Sources and Datasets

## Real-player datasets covering this folder

No row in `_datasets/datasets.jsonl` names `Germanic/Lead` in its `covers` field, so this folder has no direct real-player dataset support. No lead line here is claimed as measured; the figures are structural only.

Two rows come closest, and both are listed with the method recorded in `datasets.jsonl`:

- **MedleyDB 1.0 and 2.0** (`https://medleydb.weebly.com/description.html`) contains melody stems and some horn and string lines, but its `covers` field names only `Pop/Drums`, `Pop/Bass`, `Pop/Keys`, `Rock/Drums`, `Rock/Bass`, `Jazz/Bass` and `Ballad-Songwriter/Keys`. Creation method recorded there: played live in professional studios, isolated multitrack WAV stems, no symbolic MIDI notes. Licence quoted in `datasets.jsonl`: "Each song in MedleyDB is available under a Creative Commons Attribution - NonCommercial - ShareAlike license, which allows the release of the audio and annotations for noncommercial purposes."
- **MoisesDB** (`https://github.com/moises-ai/moises-db`) has wind, string and vocal stem classes, but its `covers` field names only `Pop/Drums`, `Pop/Bass`, `Pop/Keys`, `Pop/Synth` and bass or drum folders elsewhere. Creation method recorded there: played live and studio-recorded real multitrack audio stems, no symbolic MIDI. Licence quoted in `datasets.jsonl`: "MoisesDB is distributed under the Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International License (CC BY-NC-SA 4.0)."

Neither row covers this folder. Saraga covers Indian art-music lead lines and the Charlie Parker Aligned Digital Omnibook covers jazz lead lines; neither is this repertoire.

## Books and teaching material the cards rely on

- Keith Stein, *The Art of Clarinet Playing* (1958): legato and staccato articulation, the short note that is cut rather than tapered, and the clarinet's working register.
- Ivan Galamian, *Principles of Violin Playing and Teaching* (1962): bowing for the violin option, the clipped beat 2 and the long beat 3.
- Philip Farkas, *The Art of Brass Playing* (1962): breath and marcato articulation for the trumpet option.
- Samuel Adler, *The Study of Orchestration*, 3rd ed. (2002): how a single melodic line is written against a dance band, and the playable registers.
- Don Michael Randel (ed.), *The Harvard Dictionary of Music*, 4th ed. (2003): the entries on the waltz, Landler, polka, Zwiefacher and march behind tempo, meter and era.
- Timothy Rice, James Porter and Chris Goertzen (eds.), *The Garland Encyclopedia of World Music, Volume 8: Europe* (2000): the Alpine and German dance-band context behind the section arc.
- Charles Keil and Angeliki V. Keil, *Polka Happiness* (1992): the polka melody's pickups and the band's call-and-response.
- Felix Hoerburger, *Die Zwiefachen: Gestaltung und Umgestaltung der Tanzmelodien im noerdlichen Altbayern* (1956): the 3/4+2/4 pair and its repeats.

## What I am unsure about, per style

- **waltz:** the clarinet-versus-violin choice is the band's, not the style's, and the ornament style is not codified anywhere. The skeleton is a reconstruction from recordings and the dance description; `skeleton` and `interplay` are low.
- **landler:** the two-bar phrase and the pickup are documented, but the exact shape of the pickup varies by region. The card states one common shape and marks it low.
- **polka:** the grace note and the turn are band conventions, not a written method; the clarinet and trumpet versions differ in articulation. `skeleton` is low.
- **zwiefacher:** the melodic marking of the switch is inferred from recordings; Hoerburger writes about the melodies but not about a lead player's phrasing. `skeleton` and `interplay` are low.
- **marsch:** fanfare rhythms vary by regiment and region. The card gives one common two-bar shape and keeps the claim low.
- **Key and register:** every block is written in G major so it matches the genre's test charts. A band would transpose for the clarinet or trumpet; the `degrees: key` tokens are unaffected by that transposition.
