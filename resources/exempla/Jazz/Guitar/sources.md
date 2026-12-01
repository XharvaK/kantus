# Jazz / Guitar: Sources and Datasets

## Real-Player Datasets Covering Jazz/Guitar (from `_datasets/datasets.jsonl`)

Two rows list `Jazz/Guitar` in `covers`:

1. **GuitarSet** (`https://zenodo.org/records/3371780`). 360 excerpts of about 30 seconds, roughly 3 hours, by six guitarists in five styles including jazz and funk. Notes were made by playing live on a hexaphonic acoustic guitar with semi-automatic per-string pitch and onset annotation into JAMS and MIDI, so the timing is unquantised and the per-string pitches are real; velocities are estimated, not the player's own. Licence quoted in the bank: "Creative Commons Attribution 4.0 International". This is the support for the comping skeleton and the register of the four-to-the-bar, two-feel and straight-eighth cards.
2. **Weimar Jazz Database (WJazzD)** (`https://jazzomat.hfm-weimar.de/download/download.html`). 456 monophonic jazz solo transcriptions, about 13.5 hours, transcribed from audio by hand with chords, beats and sections; the guitar entries are single-line solos, not comping. Licence quoted in the bank: "The Weimar Jazz Database is released under the Open Data Commons Open DataBase License (ODbL)." It supports the variation and register fields of the bebop, modal and gypsy-jazz cards; it does not measure chord voicings.

No row measures jazz rhythm-guitar comping as a chord corpus. The shells, la pompe chops and four-to-the-bar velocities therefore come from the recordings in each card and from the method books below, which is why every card stays at `medium` for sections and interplay and only the 4/4 comping skeletons reach `high`.

## Method Books and Studies the Playbook Relies On

- Ralph Denyer, *The Guitar Handbook* (1982). Guitar setup, right-hand damping and chord construction. Used for the setup and dynamics fields of every card, at `medium` at most.
- Mark Levine, *The Jazz Theory Book* (1995). Shell voicings, rootless voicings, altered dominants and modal quartal harmony. Used for the harmony and sections fields, at `medium` for sections and as a support for the harmony field.
- Sammy Nestico, *The Complete Arranger*. Section writing and the guitar's role inside a big band. Used for the big-band card only.
- Rick Latham, *Advanced Funk Studies* (1980). Sixteenth-note funk gating and odd-meter grooves. Used for the fusion skeletons, at `medium`.
- Michael Dregni, *Django: The Life and Music of a Gypsy Legend* (2004). The manouche rhythm tradition and la pompe. A history book, so at most `medium`; the gypsy-jazz card is medium on every field.

## What Is Uncertain

- **La pompe is not transcribed anywhere in the bank.** WJazzD's Django entries are lead lines. The pompe rhythm and the 2 and 4 accent come from the recordings and Dregni's description, so the gypsy-jazz card has no `high` field.
- **Chord voicings are not measured.** GuitarSet annotates per-string pitches, so its jazz excerpts show which notes were played, but the bank does not run a voicing census over them. The shells in the figures are the standard Freddie Green and rootless shapes, not a measured distribution.
- **Second-line guitar.** No dataset or dedicated method covers New Orleans rhythm guitar; the card borrows the offbeat chop from the blues and funk literature and stays at `medium`.
- **Odd-meter fusion.** No dedicated 7/4 or 11/4 guitar method exists, so the sections and interplay of those two cards are `low`, and the no-dedicated note in each card says so.
- **Velocities.** Every dataset here estimates velocity rather than recording the player's own; the 1-9 accents in the figures are idiomatic conventions, not measurements.
- **Ballad and waltz.** GuitarSet is 4/4 material, so the 3/4 waltz skeleton is supported only by the method books and the recordings, at `medium`.
