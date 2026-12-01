# Jazz / Horns: Sources and Datasets

## Real-Player Datasets Covering Jazz/Horns (from `_datasets/datasets.jsonl`)

Two rows list `Jazz/Horns` in `covers`:

1. **Weimar Jazz Database (WJazzD)** (`https://jazzomat.hfm-weimar.de/download/download.html`). 456 monophonic jazz solo transcriptions, about 13.5 hours, for saxophone, trumpet, trombone and clarinet, transcribed from audio by hand with chords, beats and sections. Licence quoted in the bank: "The Weimar Jazz Database is released under the Open Data Commons Open DataBase License (ODbL)." It supports the skeleton and harmony of the cards where the horn carries a line; it does not measure section voicings or cut-offs.
2. **Charlie Parker Aligned Digital Omnibook** (`https://zenodo.org/records/14628467`). 50 alto saxophone recordings with hand-aligned MIDI, MusicXML, downbeats and separated saxophone stems. Licence quoted in the bank: "Creative Commons Attribution 4.0 International". It supports the bebop harmony and variation fields at `high`, because the front-line punches in that idiom follow the same melodic grammar as the transcribed line.

Neither dataset records a horn section as a section: there is no multi-track corpus of trumpet, tenor and trombone playing written figures in the bank. The section sizes, mute choices and cut-offs therefore come from the arranging method below and from the recordings in each card.

## Method Books and Studies the Playbook Relies On

- Sammy Nestico, *The Complete Arranger*. Section writing, voicing, dynamics, mute choice and the rhythm-section relationship. The one dedicated arranging method this folder relies on; it supports the skeleton and sections of the big-band card at `high` and of the other section cards at `medium` or `high` as marked.
- Mark Levine, *The Jazz Theory Book* (1995). Voicing, altered dominants and the harmonic grammar of the section figures. Supports harmony and sections at `medium`.
- John Riley, *The Art of Bop Drumming* (1994). The drummer's set-ups that the written figures land against; used for the interplay wording of the swing, bebop and big-band cards only.
- Mark Levine, *The Jazz Piano Book* (1989). Comping placement that the section answers. Used for interplay.
- Michael Dregni, *Django: The Life and Music of a Gypsy Legend* (2004). The manouche line-up, which has no horn section; a history book, so at most `medium`, and in this folder the gypsy-jazz card is `low` on every field.

## What Is Uncertain

- **Section size and balance are not measured.** No dataset in the bank records a real horn section, so the four- and five-part voicings, the mute choices and the exact cut-off lengths are written from Nestico and the recordings, not from a measured corpus.
- **Gypsy jazz.** The idiom has no horn section; the card describes a guest horn and marks every field `low`, with a no-dedicated note.
- **Odd-meter fusion.** No dedicated 7/4 or 11/4 horn method exists, so the sections and interplay of those two cards are `low`, and the no-dedicated note in each card says so.
- **Velocities.** WJazzD and the Omnibook are hand or algorithmically transcribed and carry dynamics estimates, not the players' own velocities; the 1-9 accents are idiomatic conventions.
- **Ballad and waltz.** No dataset covers slow section pads or 3/4 section writing, so those skeletons stay at `medium` even though the voicing grammar is well documented.
