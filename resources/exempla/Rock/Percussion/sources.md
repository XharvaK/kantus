# Rock / Percussion: Sources and Datasets

## Real-Player Datasets Covering Rock/Percussion

None. No row in `_datasets/datasets.jsonl` has `Rock/Percussion` in its `covers` array. The percussion rows in the bank cover other folders: the Global Grooves Rhythm Dataset covers Balkan, MENA, African, Brazilian, Latin, Caribbean, World-Europe and South-Asian Percussion; BRID covers Brazilian Percussion; the Uruguayan Candombe dataset covers Latin Percussion; IEMP covers Latin, African, MENA and South-Asian Percussion. None of them records a rock session percussionist playing tambourine, cowbell or conga against a rock kit.

This is a real gap. Every figure in this folder is a structural idiom drawn from instrument methods and recordings, not from a measured rock-percussion performance, and no card claims dataset support.

## Method Books and References Cited in `playbook.json`

- Garwood Whaley and Neil Grover, *The Art of Tambourine and Triangle Playing* (Meredith Music, 2000): tambourine grip, shake and accent technique. Supports `setup`, `skeleton` and `dynamics` where the tambourine carries the groove.
- Alan Dworsky and Betsy Sansby, *Conga Drumming: A Beginner's Guide to Playing with Time* (Dancing Hands Music, 1994): open tone, slap and mute technique on one conga. Supports `skeleton` where a conga is in the line-up.
- Bobby Owsinski and Paul Ill, *The Studio Musician's Handbook* (Hal Leonard, 2009): the session-percussion player's role, overdub etiquette and how a percussion part is fitted to a track. Supports `interplay` only, at medium.
- Andrea Pejrolo and Richard DeRosa, *Acoustic and MIDI Orchestration for the Contemporary Composer* (2017): density, register and section contrast. Supports `sections` at medium.

## Confidence

No card in this folder reaches `high`. There is no dedicated rock session-percussion method and no rock-percussion dataset, so the strongest support for a played stroke is an instrument method that covers the instrument but not the rock idiom. Classical and Latin percussion methods support the technique of a stroke, not the choice of stroke in a rock arrangement; that distinction is why `skeleton` is at most `medium` and why the styles with no dedicated source are `low`.

## Uncertainties by Style

- **Classic-rock**: tambourine, cowbell and conga are all documented in 1970s rock recordings, but no method describes the exact three-instrument split. The conga line is the least certain element.
- **Hard-rock**: the cowbell-accent role is drawn from recordings; no hard-rock percussion method exists. `sections` is `low`.
- **Garage-rock**: the tambourine-led role follows the genre description and 1960s singles. The shaker layer is an interpretation, not a documented garage-rock practice.
- **Punk and pop-punk**: tambourine and gang claps are audible on records, but there is no method and no dataset. The clap is a live/studio overdub whose exact placement varies by record.
- **Grunge**: the loose, room-based tambourine is drawn from recordings; the shaker layer is an interpretation. `skeleton`, `sections` and `interplay` are `low`.
- **Alt-indie-rock**: the dry tambourine and shaker layer is well attested, but the exact split between the two is not documented; only the tambourine technique is supported by a method.
- **Halftime-rock**: the spaced tambourine is drawn from recordings; there is no dedicated source, so `skeleton`, `sections` and `interplay` are `low`.
- **Southern-rock**: conga and cowbell are audible in the idiom, but no method covers the southern-rock percussion role; the conga part is the least certain.
- **Post-rock**: the layered shaker build is drawn from recordings; no method or dataset covers it, so the card is `low` on all three confidence keys.

## Notation Notes

- The `fill1Bar` landing sits on the lowest drum in the line-up where one exists (the conga in classic-rock and southern-rock). In line-ups without a drum, the landing sits on the tambourine or shaker that carries the groove, and the caption says so.
- All patterns are structural. Timing, velocity curves and the amount of behind-the-beat pull must come from recordings.
