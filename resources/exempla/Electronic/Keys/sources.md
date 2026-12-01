# Electronic / Keys: Sources and Datasets

## Real-Player Datasets Covering Electronic/Keys (from `_datasets/datasets.jsonl`)

No dataset in `_datasets/datasets.jsonl` lists `Electronic/Keys` in its `covers` array. The keyboard datasets in the bank are jazz, funk, soul and pop oriented (Jazz Trio Database, PiJAMA, Weimar Jazz Database, CONLON for Funk/Soul/Pop keys, Aria-MIDI, MedleyDB), and none records house stabs, deep-house Rhodes comping, garage chords or ambient pads as played electronic keyboard parts. There is therefore no open, played electronic keys data with real timing and velocity behind this folder; every voicing and placement is a structural idiom.

## Books, Courses, and References Cited in `playbook.json`

- Mark J. Butler, *Unlocking the Groove: Rhythm, Meter, and Musical Design in Electronic Dance Music* (2006). Used for the offbeat stab and chord placements in house, techno and garage.
- Rick Snoman, *Dance Music Manual* (4th ed., 2019). Used for arrangement, filtering and sound design, not as a playing method.
- Mark Harrison, *The Pop Piano Book* (1995). Used for triad, 7th, 9th and inversion voicings and for left-hand root support.
- Dan Sicko, *Techno Rebels: The Renegades of Electronic Funk* (2nd ed., 2010). Used for techno and electro era and section context.
- Simon Reynolds, *Energy Flash: A Journey Through Rave Music and Dance Culture* (2nd ed., 2012). Used for era and scene context across house, jungle, garage and dubstep.
- Michael Veal, *Dub: Soundscapes and Shattered Songs in Jamaican Reggae* (2007). Used for the skank and dub chord behaviour in jungle, trip-hop and dubstep.
- David Toop, *Ocean of Sound* (1995) and Curtis Roads, *Microsound* (2001). Used for ambient and psychill section behaviour.
- Mark Vail, *The Synthesizer* (2014). Used for pad, Rhodes and synth-piano sound design.
- Mike Senior, *Mixing Secrets for the Small Studio* (2018). Used for chord balance and space only.

## Confidence Notes

- `high` on `skeleton` is used where Butler's rhythm analysis and Harrison's voicing method support the placement directly: classic-house, deep-house, tech-house, techno, minimal, acid, electro, trance.
- Snoman, Senior and Vail are production texts, so any field resting only on them is `medium` at most. Jungle, UK garage, dubstep, synthwave, breakbeat, trip-hop and downtempo are `medium` for that reason.
- IDM, psychill and ambient carry the explicit `No dedicated keyboard-comping method for this style found` source. `skeleton` and `interplay` rest on it and are `low`; `sections` stays `medium` because Toop or Roads supports the section behaviour.

## Uncertainties and Gaps

- **No played electronic keys data.** There is no open corpus of performed house stabs, Rhodes comping, garage chords or ambient pads with microtiming and velocity.
- **Voicing labels.** The lane labels (`mono`, `open5`, `triad`, `shell`, `cluster`) describe the number of notes in each attack, not chord quality. A three-note `cluster` in this folder is a three-note stack such as root, fifth and ninth, not a semitone cluster.
- **Left-hand register.** Electronic keyboard parts often leave the low register to the bass and sub. The written register stays inside the brief's 36..90 range and the left hand is kept above MIDI 40 where possible.
- **Ambient and psychill.** There is no comping idiom; the blocks show slow stacks held for half a bar, and both cards are marked low on `skeleton` and `interplay`.
