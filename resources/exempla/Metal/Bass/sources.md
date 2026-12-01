# Metal / Bass: Sources and Datasets

## Real-Player Datasets Covering Metal/Bass (from `_datasets/datasets.jsonl`)

1. **The Lucerne Groove Library (2026 Expansion)** (`https://osf.io/sfwcg/`): 444 eight-bar Western popular music drum and bass excerpts, including metal, hand-transcribed from audio with simultaneous bass lines and manual onset timing, delivered as MIDI/WAV/Reaper projects; Toni Bechtold et al., *Behavior Research Methods*, 2026; licence `not stated` on the OSF node.
2. **MoisesDB** (`https://github.com/moises-ai/moises-db`): 240 studio multitrack songs by 47 artists across 12 genres including metal, with isolated bass stems; Igor Pereira et al., ISMIR 2023; the notes are not symbolic, so pitch and onset must be extracted from audio; CC BY-NC-SA 4.0.

Neither dataset ships metal bass MIDI with real velocities. The Lucerne library gives written bass lines and timing; MoisesDB gives audio to measure. Feel still has to come from the recordings named in the cards.

## No-Dedicated Notes Cited in `playbook.json`

- doom-metal: no dedicated doom-metal bass method found; the sustained root-fifth approach is drawn from recordings and genre histories.
- sludge: no dedicated sludge bass method or dataset found; the distorted chug approach is documented in recordings and interviews.
- black-metal: no dedicated black-metal bass method found beyond general extreme-metal tremolo technique; the thin mix comes from recordings.
- power-metal: no dedicated power-metal bass method or dataset found; the gallop is covered by general metal bass methods.
- metalcore: no dedicated metalcore bass method or dataset found; the drop-tuned chug approach is documented in recordings.
- djent: no dedicated djent bass method or dataset found; the grouping practice is documented in interviews and recordings.
- nu-metal: no dedicated nu-metal bass method or dataset found; the drop-tuned syncopation is documented in recordings.
- prog-metal-7-8, prog-metal-11-8, prog-metal-13-8: no dedicated prog-metal bass method for those meters found; the groupings are drawn from the brief and from recordings.

## Books, Courses and References Cited in `playbook.json`

- Alex Webster, *Extreme Metal Bass: Essential Techniques, Concepts, and Applications for Metal Bassists* (2011)
- Robert Walser, *Running with the Devil: Power, Gender, and Madness in Heavy Metal Music* (1993)
- Troy Stetina, *Speed Mechanics for Lead Guitar* (1991), used for right-hand precision and palm-mute control transferred to bass
- Ian Christe, *Sound of the Beast: The Complete Headbanging History of Heavy Metal* (2003)
- Jeff Wagner, *Mean Deviation: Four Decades of Progressive Heavy Metal* (2010)
- Mike Senior, *Mixing Secrets for the Small Studio* (2018)

## Uncertainties and Gaps

- **No dedicated bass method or dataset for sludge, djent or nu-metal.** Those cards carry an explicit `No dedicated ... found` source and mark the fields that rest on it `low`.
- **Odd-meter metal.** Webster's book covers extreme-metal technique but not 7/8, 11/8 or 13/8 specifically. The prog-metal bass figures follow the brief's groupings and are marked `medium` for skeleton and `low` for sections.
- **Tuning.** Drop tunings are described as typical, not measured. The written register stays inside MIDI 28..55 so the figures can be transposed to any tuning.
- **Velocities.** Lucerne provides dynamics classes, not raw velocities; MoisesDB provides audio only. No metal bass velocity curve is claimed here.
