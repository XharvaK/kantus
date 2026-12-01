# Jazz / Drums: Sources and Datasets

## Real-Player Datasets Covering Jazz/Drums (from `_datasets/datasets.jsonl`)

1. **The Lucerne Groove Library (2026 Expansion)** (`https://osf.io/sfwcg/`): 444 eight-bar excerpts pairing drum patterns and bass lines, including jazz; transcribed from audio by hand with manual microtiming measurement into MIDI, WAV and Reaper files. Licence `not stated` on the OSF node.
2. **Lucerne Groove Research Library (Original 250 Drum Beats)** (`https://www.grooveresearch.ch/`): 250 eight-bar drum patterns from 50 drummers, including jazz, transcribed from audio by hand with manual LARA onset measurement and four dynamic levels. The website terms are non-commercial, research and teaching only.
3. **MDB Drums** (`https://github.com/CarlSouthall/MDBDrums`): studio acoustic drum multitracks from MedleyDB, jazz included, with semi-automatic onset and technique-class annotation verified by hand. CC BY-NC-SA 4.0.
4. **Jazz Trio Database (JTD)** (`https://github.com/HuwCheston/Jazz-Trio-Database`): 1,294 jazz piano trio recordings, 44.5 hours, with 796,604 drum onsets detected by an algorithm after source separation, plus beats and downbeats. MIT for the annotations and MIDI; linked YouTube audio is not covered.
5. **Weimar Jazz Database (WJazzD)** (`https://jazzomat.hfm-weimar.de/download/download.html`): 456 hand-transcribed jazz solos, about 13.5 hours, with a partial extension giving ride-cymbal onsets for 67 tracks. ODbL 1.0.

## Books, Courses and Studies Cited in `playbook.json`

- John Riley, *The Art of Bop Drumming* (1994)
- John Riley, *Beyond Bop Drumming* (1997)
- Ed Thigpen, *The Sound of Brushes* (1999)
- Stanton Moore, *Groove Alchemy* (2010)
- Charley Wilcoxon, *The All-American Drummer* (1915)
- Sammy Nestico, *The Complete Arranger* (1993)
- Michael Dregni, *Django: The Life and Music of a Gypsy Legend* (2004)

## Uncertainties and Gaps

- **No drum kit in gypsy jazz**: the idiom is guitar, bass and violin. The gypsy-jazz card is an explicit adaptation for productions that add drums, and every field rests on a "No dedicated gypsy-jazz drum method found" source, so all four confidence fields are `low`.
- **Odd-meter fusion**: there is no dedicated method for 7/4 or 11/4 fusion drumming that can be cited here. The grouping maps are the support, and the 7/4 and 11/4 cards are marked `low`.
- **Velocities**: all five datasets provide onsets and timing, not acoustic velocity curves. The figures give structure only; velocity and human timing must come from the measured audio, not from this folder.
- **Lucerne licence**: the 2026 OSF node states no licence, so the bank treats it as unknown for commercial use.
