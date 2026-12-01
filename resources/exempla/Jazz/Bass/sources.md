# Jazz / Bass: Sources and Datasets

## Real-Player Datasets Covering Jazz/Bass (from `_datasets/datasets.jsonl`)

1. **FiloBass** (`https://zenodo.org/records/10069709`): 48 tracks, about 5 hours and over 50,000 note events, with hand-verified transcriptions of real jazz double bass performances aligned to the audio; MusicXML scores, aligned MIDI, beats, downbeats, chords and sections. CC BY 4.0.
2. **Steve Gilmore Aligned Basslines Dataset** (`https://huggingface.co/datasets/xavriley/SteveGilmoreAlignedBasslines`): 17 tracks transcribed from audio by hand and performance-aligned to real bass stems. MIT for the annotations and MIDI; the Aebersold audio remains third-party copyrighted.
3. **Ray Brown Aligned Basslines Dataset** (`https://huggingface.co/datasets/xavriley/RayBrownAlignedBasslines`): 9 tracks transcribed from audio by hand and aligned to real Oscar Peterson Trio recordings. MIT for the annotations and MIDI; the audio remains third-party copyrighted.
4. **The Lucerne Groove Library (2026 Expansion)** (`https://osf.io/sfwcg/`): 444 eight-bar excerpts pairing drum patterns with simultaneous bass lines, including jazz, transcribed from audio by hand with manual microtiming measurement. Licence `not stated` on the OSF node.
5. **IDMT-SMT-Bass-Single-Track Dataset** (`https://zenodo.org/records/7544099`): 17 electric bass lines played live across styles including jazz, with note, fretboard, plucking-style and expression annotations. CC BY-NC-ND 4.0.
6. **Jazz Trio Database (JTD)** (`https://github.com/HuwCheston/Jazz-Trio-Database`): 1,294 jazz piano trio recordings with 543,693 bass onsets detected by an algorithm after source separation, plus beats and downbeats. MIT for annotations and MIDI.
7. **Weimar Jazz Database (WJazzD)** (`https://jazzomat.hfm-weimar.de/download/download.html`): 456 hand-transcribed jazz solos with a partial extension giving beat-wise bass pitches for 426 tracks. ODbL 1.0.
8. **MedleyDB 1.0 and 2.0** (`https://medleydb.weebly.com/description.html`): real studio multitracks including jazz bass stems; no symbolic MIDI, so notes must be measured from the audio. CC BY-NC-SA 4.0.

## Books, Courses and Studies Cited in `playbook.json`

- Ed Friedland, *Building Walking Bass Lines* (1995)
- Rufus Reid, *The Evolving Bassist* (1974)
- Mark Levine, *The Jazz Theory Book* (1995)
- John Patitucci, *John Patitucci Electric Bass* (1996)
- Stanton Moore, *Groove Alchemy* (2010)
- Sammy Nestico, *The Complete Arranger* (1993)
- Michael Dregni, *Django: The Life and Music of a Gypsy Legend* (2004)

## Uncertainties and Gaps

- **No real velocities**: FiloBass, Steve Gilmore, Ray Brown, JTD and WJazzD are hand or algorithmically transcribed scores and onsets. Timing is unquantised, but velocity is not the player's own. The figures therefore describe note choice and placement, not dynamics curves.
- **Odd-meter fusion**: no dedicated 7/4 or 11/4 fusion bass method could be cited. Both cards are marked `low` and rest on the grouping map plus recordings.
- **Two-feel coverage**: the method books cover two-feel as a chapter, not as a dedicated study. `sections` for two-feel is `high` because the recorded datasets include it directly; the walking and two-feel cards share the same grammar.
- **New Orleans**: there is no open dataset that isolates a second-line bass line; the card is marked `medium` and leans on the recorded references.
