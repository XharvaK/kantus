# Funk / Guitar: Sources and Datasets

## Real-Player Datasets Covering Funk/Guitar (from `_datasets/datasets.jsonl`)

1. **GuitarSet** (`https://zenodo.org/records/3371780`, Xi, Bittner, Pauwels, Ye and Bello, 2019): 360 excerpts of about 30 seconds by 6 guitarists in 5 styles, Funk among them. The notes were made by playing live on a hexaphonic acoustic guitar with semi-automatic per-string pitch and onset annotation into JAMS and MIDI; timing is left as played, velocities are not real. It covers acoustic comping and chord shapes, not amplified funk rhythm guitar, so the playbook uses it only for harmony and register, never for feel.
   - Licence, quoted word for word from the `datasets.jsonl` row: "Creative Commons Attribution 4.0 International". Commercial use: yes. Derived statistics publishable: yes.

*(No other dataset in `_datasets/datasets.jsonl` lists `Funk/Guitar` in its `covers` array. There is no open dataset of played electric funk rhythm guitar with unquantised timing.)*

## Books, Courses, and References Cited in `playbook.json`

- Ross Bolton, *Funk Guitar: The Essential Guide* (Musicians Institute Press, 2001): 16th-note scratching, single-note skank, movable chord shapes and the muted-hand technique behind the skeleton and dynamics of the 70s-funk, P-Funk, Minneapolis, funk-rock and go-go cards.
- Allan Slutsky and Chuck Silverman, *The Funkmasters: The Great James Brown Rhythm Sections 1960-1973* (1997): the guitar parts in the James Brown transcriptions, used for phrase ends, interplay and the placement of stabs against the vocal.
- Rickey Vincent, *Funk: The Music, the People, and the Rhythm of the One* (1996): the history and section roles for the P-Funk, Minneapolis, funk-rock and boogie cards.
- Mark Vail, *The Synthesizer* (2014): only the drum-machine and production context for the Minneapolis and boogie setups.
- Jody Fisher, *Beginning Jazz Guitar* (Alfred): seventh-chord shapes and jazz comping for the jazz-funk card.
- Mark Levine, *The Jazz Theory Book* (1995): the ninth, eleventh and thirteenth harmony used in the jazz-funk card.

## Uncertainties and Gaps

- **No P-Funk, Minneapolis or boogie guitar method.** The cards for those styles carry explicit no-dedicated notes and mark the fields that rest on them `low`. The held-chord P-Funk comp, the clipped Minneapolis scratch and the boogie offbeat scrub are idiomatic reconstructions from the recordings, not transcriptions.
- **GuitarSet is acoustic.** It confirms chord shapes, string sets and register, not the amplified tone, muting or wah used here. It cannot support any field at `high`.
- **High confidence:** only the 70s-funk skeleton (Ross Bolton's dedicated method) and the jazz-funk skeleton and harmony (Jody Fisher's dedicated method plus Levine) are marked `high`. Everything else that rests on history or a general method is `medium` or lower.
- **Tone:** amplifier, pedal and pickup choices vary widely by record. The setups describe the common working sound, not one player's rig.
- **Velocities:** all velocity lanes are structural. GuitarSet does not provide real velocities, and no played funk guitar dataset with dynamics was found.
