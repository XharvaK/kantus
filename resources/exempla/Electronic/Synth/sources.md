# Electronic / Synth: Sources and Datasets

## Real-Player Datasets Covering Electronic/Synth (from `_datasets/datasets.jsonl`)

1. **CONLON (ASF-4 and HP-10)** (`https://paolo-f.github.io/CONLON/datasets.html`, University of Florence, 2020): HP-10 has 983 four-bar, ten-instrument MIDI patterns including pad, brass-synth, dark-pad and lead tracks; ASF-4 has 910 four-bar, four-instrument patterns. **CAUTION:** the patterns were programmed in a DAW by two professional musicians and quantized at 1/32 resolution at 120 BPM. They are structural voicings only, not played feel, and the folder therefore uses them only as a check on pattern placement, never for timing or velocity. Licence quoted from the page: "Datasets are made available here exclusively for academic research purposes and cannot be used in any commercial project." Commercial use: no. Derived statistics: academic research only.

No other dataset in `_datasets/datasets.jsonl` lists `Electronic/Synth` in its `covers` array. There is no open dataset of played or unquantized analog synth arpeggios, pads or leads with real microtiming and velocity.

## Books, Courses, and References Cited in `playbook.json`

- Mark J. Butler, *Unlocking the Groove: Rhythm, Meter, and Musical Design in Electronic Dance Music* (2006). Used for the offbeat, arpeggio and two-step placements in house, techno, trance and drum-and-bass.
- Rick Snoman, *Dance Music Manual* (4th ed., 2019). Used for arrangement, filtering, drops and sound design, not as a playing method.
- Mark Vail, *The Synthesizer* (2014). Used for oscillator, filter and envelope descriptions and for the classic analog and digital instruments named in the setups.
- Dan Sicko, *Techno Rebels: The Renegades of Electronic Funk* (2nd ed., 2010). Used for techno and electro era and section context.
- Simon Reynolds, *Energy Flash: A Journey Through Rave Music and Dance Culture* (2nd ed., 2012). Used for era and scene context across house, jungle, garage and dubstep.
- Michael Veal, *Dub: Soundscapes and Shattered Songs in Jamaican Reggae* (2007). Used for the siren and dub chord behaviour in jungle, trip-hop and dubstep.
- David Toop, *Ocean of Sound* (1995) and Curtis Roads, *Microsound* (2001). Used for ambient and psychill section behaviour.
- Mike Senior, *Mixing Secrets for the Small Studio* (2018). Used for pad and arp balance only.

## Confidence Notes

- `high` on `skeleton` is used where Butler's rhythm analysis supports the placement directly: classic-house, deep-house, tech-house, techno, minimal, acid, electro, trance, drum-and-bass.
- Snoman, Vail and Senior are production texts and CONLON is programmed, so any field resting only on them is `medium` at most. Jungle, UK garage, dubstep, breakbeat, synthwave, trip-hop and downtempo are `medium` for that reason.
- IDM, psychill and ambient carry the explicit `No dedicated synth-programming method for this style found` source. `skeleton` and `interplay` rest on it and are `low`; `sections` stays `medium` because Toop or Roads supports the section behaviour.

## Uncertainties and Gaps

- **No played synth data.** There is no open corpus of performed analog arpeggios, pads or leads with microtiming and velocity. CONLON is quantized and programmed, and it is used only for placement.
- **Arpeggiator rate and gate.** The arp figures write 16th notes as tokens. They do not encode gate length, swing, or the up/down/random mode of a hardware arpeggiator beyond the note order.
- **Filter movement.** Most of the character of these parts is in the filter, resonance and LFO, which the token lane cannot show. The cards describe the movement in words.
- **Ambient, psychill and IDM.** There is no fixed idiom for these folders; the blocks show one plausible placement and the cards are marked low on `skeleton` and `interplay`.
