# Metal / Keys: Sources and Datasets

## Real-Player Datasets Covering Metal/Keys (from `_datasets/datasets.jsonl`)

**None.** No dataset in `_datasets/datasets.jsonl` lists `Metal/Keys` in its `covers` array, so this folder has no real-player keyboard data to measure. MoisesDB contains piano and keys stems among its full-band multitracks, but its `covers` list does not name Metal/Keys, so it is not counted as coverage here. Every keyboard figure in `figures.md` is therefore structure from playing practice and recordings, not measured from a metal keyboard corpus.

## No-Dedicated Notes Cited in `playbook.json`

- doom-metal: no dedicated doom-metal keyboard method found; the sustained organ doubling is documented in recordings.
- sludge: no dedicated sludge keyboard method found; the distorted doubling is documented in recordings.
- thrash: no dedicated thrash keyboard method found; the doubling role is drawn from recordings and arrangement practice.
- death-metal: no dedicated death-metal keyboard method found; the layer is documented in recordings, not in a method.
- black-metal: no dedicated black-metal keyboard method found; the cold pad role is documented in recordings.
- power-metal: no dedicated power-metal keyboard method found; the doubling and counter-melody practice is documented in recordings.
- metalcore: no dedicated metalcore keyboard method found; the clean-versus-heavy role is documented in recordings.
- djent: no dedicated djent keyboard method found; the ambient doubling is documented in recordings.
- nu-metal: no dedicated nu-metal keyboard method found; the small-layer role is documented in recordings.

## Books, Courses and References Cited in `playbook.json`

- Mark Harrison, *The Pop Piano Book* (1995), for voicing, open fifths, block chords and register
- Jordan Rudess, *Total Keyboard Wizardry* (2003), for progressive-rock and metal keyboard technique
- Robert Walser, *Running with the Devil: Power, Gender, and Madness in Heavy Metal Music* (1993), for power-chord construction
- Jeff Wagner, *Mean Deviation: Four Decades of Progressive Heavy Metal* (2010)
- Ian Christe, *Sound of the Beast: The Complete Headbanging History of Heavy Metal* (2003)
- Bobby Owsinski, *The Mixing Engineer's Handbook* (2017)
- Mike Senior, *Mixing Secrets for the Small Studio* (2018)

## Uncertainties and Gaps

- **No dedicated metal keyboard method or dataset.** Every card except the three prog-metal ones carries an explicit `No dedicated ... found` source, and the fields resting on it are marked `low`. The prog-metal cards use Rudess for skeleton and harmony, which is a playing method, but still no metal keyboard dataset.
- **Harmony.** `harmony` is `medium` where Harrison and Walser support the power-chord and octave voicings directly, and `low` for death-metal, where the layer is a texture rather than a documented keyboard practice.
- **The role question.** Metal keys are usually organ, Mellotron, piano, Rhodes or synth brass doubling a guitar riff that the keyboard cannot reproduce in distortion. The figures describe that doubling; they are not transcriptions of any keyboard part.
- **Register.** Written register stays inside MIDI 36..90. The actual octave used depends on the arrangement; the cards state a working range per style.
