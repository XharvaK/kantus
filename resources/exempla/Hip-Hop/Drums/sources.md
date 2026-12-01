# Hip-Hop / Drums: Sources and Datasets

## Real-Player Datasets Covering Hip-Hop/Drums (from `_datasets/datasets.jsonl`)

1. **The Lucerne Groove Library (2026 Expansion)** (`https://osf.io/sfwcg/`): 444 eight-bar popular-music drum and bass excerpts, including hip-hop, transcribed from audio by hand with expert musicians measuring microtiming onsets manually and reconstructing MIDI/WAV/Reaper files; licence `not stated` on the OSF node.
2. **Lucerne Groove Research Library (Original 250 Drum Beats)** (`https://www.grooveresearch.ch/`): 250 eight-bar pop, rock, funk, soul, disco and hip-hop drum patterns transcribed from audio by hand with manual LARA spectrogram/oscillogram onset measurement at about 3 ms accuracy and 4-level dynamic classification. Licence quote: "The entire contents of this website are protected by copyright." Commercial use: no.
3. **Drum Groove Timing Corpora** (`https://osf.io/3sejt/`): compiled onset timing tables from The Loop Loft (real studio drum audio, automatic onset detection), the Lucerne library (human annotation), and the Groove MIDI Dataset (live electronic kit MIDI); licence quote: "CC-By Attribution 4.0 International".

All three cover the folder at the genre level. None labels its excerpts by hip-hop subgenre, so they support the shared hip-hop timing and dynamics, not the individual style names.

## Books, Courses, and References Cited in `playbook.json`

- Joseph G. Schloss, *Making Beats: The Art of Sample-Based Hip-Hop* (2004)
- Mark Katz, *Groove Music: The Art and Culture of the Hip-Hop DJ* (2012)
- Adam Krims, *Rap Music and the Poetics of Identity* (2000)
- Jeff Chang, *Can't Stop Won't Stop: A History of the Hip-Hop Generation* (2005)
- Ben Westhoff, *Original Gangstas* (2016)
- Rick Snoman, *Dance Music Manual* (4th ed., 2019)
- Amir Said, *The BeatTips Manual* (2008)
- Bobby Owsinski, *The Mixing Engineer's Handbook* (2017)
- Mike Senior, *Mixing Secrets for the Small Studio* (2018)

## Uncertainties and Gaps

- **No dedicated method for six styles:** G-funk, Southern bounce, drill, lo-fi, jazz-rap and phonk have no dedicated drum method or subgenre-labelled dataset in this bank. Their cards carry an explicit no-dedicated source, and every field that rests on it is marked `low`.
- **Trap has production manuals, not a drum method:** Snoman and Said document programming and arrangement, so trap stays at `medium`, never `high`.
- **Rolls on a 16th grid:** Triplet and 32nd hat rolls are written as 16th-note bursts in `figures.md`. The grid is 16th by design; the roll is a performance gesture, not a separate meter.
- **No measured 808 glide data:** The datasets contain acoustic drum performances. Sliding 808 pitch and portamento are production gestures and are not measured here.
- **Velocity:** The Lucerne library measures dynamics in four levels; no open hip-hop dataset gives per-hit acoustic velocity curves.
