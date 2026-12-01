# Hip-Hop / Bass: Sources and Datasets

## Real-Player Datasets Covering Hip-Hop/Bass (from `_datasets/datasets.jsonl`)

1. **The Lucerne Groove Library (2026 Expansion)** (`https://osf.io/sfwcg/`): 444 eight-bar popular-music drum and bass excerpts, including hip-hop bass lines, transcribed from audio by hand with expert musicians measuring microtiming onsets manually and reconstructing MIDI/WAV/Reaper files; licence `not stated` on the OSF node.

No other dataset in `_datasets/datasets.jsonl` names Hip-Hop/Bass in its `covers` array. The acoustic and electric bass datasets in the bank cover pop, rock, funk, blues and jazz, not hip-hop.

## Books, Courses, and References Cited in `playbook.json`

- Joseph G. Schloss, *Making Beats: The Art of Sample-Based Hip-Hop* (2004)
- Adam Krims, *Rap Music and the Poetics of Identity* (2000)
- Jeff Chang, *Can't Stop Won't Stop: A History of the Hip-Hop Generation* (2005)
- Rick Snoman, *Dance Music Manual* (4th ed., 2019)
- Amir Said, *The BeatTips Manual* (2008)
- Bobby Owsinski, *The Mixing Engineer's Handbook* (2017)
- Mike Senior, *Mixing Secrets for the Small Studio* (2018)

## Uncertainties and Gaps

- **Only one dataset:** The Lucerne 2026 expansion is the only measured hip-hop bass source here, and it does not label excerpts by subgenre or separate programmed 808s from sampled electric bass.
- **No dedicated method for six styles:** G-funk, Southern bounce, drill, lo-fi, jazz-rap and phonk carry an explicit no-dedicated source, and every field that rests on it is marked `low`.
- **Trap has production manuals, not a bass method:** Snoman and Said document 808 programming, so trap stays at `medium`, never `high`.
- **Glides are not measured:** Portamento depth and timing on G-funk, trap, drill and phonk 808s are production gestures; the figures write the slide targets only.
- **Sampled bass:** Boom-bap, lo-fi and jazz-rap often use a chopped sample rather than a played line, so the "performance" is sample selection and editing, which no dataset here measures.
