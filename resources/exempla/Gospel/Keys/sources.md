# Gospel / Keys: Sources and Datasets

## Real-Player Datasets Covering Gospel/Keys (from `_datasets/datasets.jsonl`)

None. No dataset listed in `_datasets/datasets.jsonl` has `Gospel/Keys` in its `covers` array. The keyboard datasets in the bank cover other folders: Aria-MIDI and MedleyDB cover Pop/Keys, and MoisesDB adds audio stems; the Jazz Trio Database, PiJAMA, the Weimar Jazz Database and Aria-MIDI cover Jazz/Keys; ATEPP, ASAP, Aria-MIDI and MedleyDB cover Ballad-Songwriter/Keys, and ATEPP, ASAP and Aria-MIDI cover Cinematic/Keys; CONLON is programmed in a DAW and covers Funk/Keys and Soul-RnB/Keys. None of them contains gospel organ, gospel piano comping or shout licks played by a gospel player.

This is a real gap, not an omission. Every figure in this folder is a structural idiom drawn from a gospel keyboard method and from recordings, not a measured performance, and no card claims dataset support.

## Books, Courses, and References Cited in `playbook.json`

- Mark Harrison, *Gospel Keyboard Styles: A Complete Guide to Harmony, Rhythm and Melody in Authentic Gospel Style* (Hal Leonard, 2002, 120 pp). The dedicated method: slow triplet-feel gospel (the 3/4 and 12/8 world), fast syncopated gospel, walk-ups, backcycling, unison and octave runs, approach chords and comping. It supports the skeleton, harmony and section behaviour of the traditional, quartet, contemporary, praise-break and shuffle cards.
- Mark Harrison, *The Pop Piano Book* (Hal Leonard, 1995). Voicing and register reference; gospel chapters are the origin of the Gospel Keyboard Styles book.
- Mark Vail, *The Hammond Organ: Beauty in the B* (1997). Drawbars, percussion, Leslie behaviour and registration; supports the sound and dynamics fields, not the played figures.
- Mark Levine, *The Jazz Piano Book* (Sher Music, 1989). The extension vocabulary (9, 11, 13, altered dominants) that gospel shares with jazz.
- Anthony Heilbut, *The Gospel Sound: Good News and Bad Times* (1971). Performance context for the traditional and quartet eras.
- Bob Kauflin, *Worship Matters* (Crossway, 2008). The role of the band in a congregational service; supports the worship section arc, not keyboard technique.

## Uncertainties and Gaps

- **No open dataset**: no gospel keyboard audio or MIDI with real timing and velocity exists in the bank. The figures are structure only.
- **Worship**: no dedicated modern worship keyboard method was found. The pad and whole-note approach is drawn from congregational recordings and from Kauflin, so the skeleton is marked `low`.
- **Praise break**: the shout is covered by the fast-gospel chapters of Harrison, but the length of a praise break and the number of key lifts vary by church.
- **Registration**: drawbar numbers and Leslie speed are sound decisions. The cards describe them because they shape the performance, but the figures are written for the played part only.
- **Voicing labels**: every right-hand stack in `figures.md` is exactly three or four notes and every left-hand open fifth is exactly two (R+5), so the labels remain valid for Kantus's player.
