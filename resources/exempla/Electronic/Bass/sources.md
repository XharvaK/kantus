# Electronic / Bass: Sources and Datasets

## Real-Player Datasets Covering Electronic/Bass (from `_datasets/datasets.jsonl`)

No dataset in `_datasets/datasets.jsonl` lists `Electronic/Bass` in its `covers` array. The bass datasets in the bank are acoustic or jazz oriented (FiloBass, Steve Gilmore, Ray Brown, IDMT-SMT-Bass), and the electronic multi-instrument set (CONLON) lists `Electronic/Synth` only, not `Electronic/Bass`. There is therefore no open, played electronic bass data with real timing and velocity behind this folder; every line is a structural idiom.

## Books, Courses, and References Cited in `playbook.json`

- Mark J. Butler, *Unlocking the Groove: Rhythm, Meter, and Musical Design in Electronic Dance Music* (2006). Used for the offbeat, rolling and two-step bass placements that define house, techno, electro and drum-and-bass.
- Rick Snoman, *Dance Music Manual* (4th ed., 2019). Used for arrangement, drops, sidechain behaviour and sound design, not as a playing method.
- Dan Sicko, *Techno Rebels: The Renegades of Electronic Funk* (2nd ed., 2010). Used for techno and electro era and section context.
- Simon Reynolds, *Energy Flash: A Journey Through Rave Music and Dance Culture* (2nd ed., 2012). Used for era and scene context across house, jungle, garage and dubstep.
- Michael Veal, *Dub: Soundscapes and Shattered Songs in Jamaican Reggae* (2007). Used for the dub sub and delay behaviour in jungle, trip-hop, dubstep and psychill.
- David Toop, *Ocean of Sound* (1995) and Curtis Roads, *Microsound* (2001). Used for ambient and psychill section behaviour.
- Mark Vail, *The Synthesizer* (2014). Used for synthwave and electro sound design.
- Mike Senior, *Mixing Secrets for the Small Studio* (2018). Used for sub balance and sidechain behaviour only.

## Confidence Notes

- `high` on `skeleton` is used where Butler's rhythm analysis supports the placement directly: classic-house, deep-house, tech-house, techno, acid, electro, breakbeat, trance, drum-and-bass.
- Snoman and Senior are production texts, so any field resting only on them is `medium` at most. Jungle, UK garage, dubstep, synthwave, trip-hop and downtempo are `medium` for that reason.
- IDM, psychill and ambient carry the explicit `No dedicated bass method for this style found` source. `skeleton` and `interplay` rest on it and are `low`; `sections` stays `medium` because Toop or Roads supports the section behaviour.

## Uncertainties and Gaps

- **No played electronic bass data.** There is no open corpus of performed house, techno, garage or jungle bass with microtiming and velocity. All figures are structure; feel must come from the records named in the cards.
- **Tuning and octave.** Electronic sub lines often sit below MIDI 28 in the mix (sub octave). The figures keep the written register inside the brief's 28..55 range and leave the sub octave to the player.
- **Slides.** Acid, UK garage and psychill rely on portamento between notes. The tokens show pitch and placement, not glide time or depth.
- **Dubstep.** The card and figures describe a 140 BPM bar felt at half speed. The wobble is a filter movement; the token lane cannot show LFO rate or shape.
- **Ambient.** There is no bass idiom; the blocks show a drone option, and the card is marked low accordingly.
