# Blues / Keys: Sources and Datasets

## Real-Player Datasets Covering Blues/Keys (from `_datasets/datasets.jsonl`)

No dataset in `_datasets/datasets.jsonl` currently covers `Blues/Keys`. The keyboard corpora that were collected (Jazz Trio Database, PiJAMA, Weimar Jazz Database, ATEPP, ASAP, Aria-MIDI, CONLON) list Jazz, Ballad-Songwriter, Cinematic, Pop, Funk, Soul-RnB or Electronic in their `covers` arrays, but none lists Blues. Nothing in this folder is measured from a blues keyboard dataset.

## Methods, Books and Studies Cited in `playbook.json`

- Mark Harrison, *Blues Piano* (Hal Leonard Keyboard Style Series, 2003). Dedicated blues piano method: scales and chords, left-hand patterns, walking bass, endings and turnarounds, right-hand techniques, comping and soloing. Supports the skeleton and harmony on the piano-led cards, and the section approach where the arrangement is piano-based.
- Tim Richards, *Improvising Blues Piano* (Schott, 1997). Boogie, gospel, jump-jive, Chicago and Kansas City styles, left-hand patterns, voicings and riffs. Supports the skeleton, harmony and variation on the piano-led cards.
- Robert Palmer, *Deep Blues* (1981), and Mike Rowe, *Chicago Blues: The City and the Music* (1975). History and band context for the Chicago and Texas cards.
- Ed Roscetti, *Blues Drumming* (2001). Cited on the slow-blues card for the 12/8 relationship between the comp and the kit.
- Ed Friedland, *Blues Bass* (Hal Leonard, 2005). Cited on the jump-blues card for the boogie line the piano left hand doubles.
- Rob Bowman, *Soulsville, U.S.A.: The Story of Stax Records* (1997), and Peter Guralnick, *Sweet Soul Music* (1986). Arrangement context for the soul-blues card.

## No-Dedicated Source Entries

Two cards carry a source entry that begins `No dedicated ... found`; the fields it supports are marked `low` on those cards, as the brief requires:

- `No dedicated blues-rock keyboard method found; the organ and piano roles rest on the recordings cited and on general blues piano methods` (Keys/blues-rock, supports `sections`, `interplay`).
- `No dedicated soul-blues keyboard method found; the organ and piano roles rest on the Stax and Chicago recordings cited` (Keys/soul-blues, supports `sections`, `interplay`).


## Uncertainties and Gaps

- **No blues keyboard dataset.** The figures are structural. The two piano methods are the strongest support in this genre folder, but neither measures timing or velocity.
- **Blues-rock keyboard.** No dedicated blues-rock keyboard or organ method was found. The card marks `skeleton` and `harmony` medium and `sections` and `interplay` low, resting on the recordings and on general blues piano methods.
- **Soul-blues keyboard.** No dedicated soul-blues keyboard method was found. The card marks `sections` and `interplay` low and keeps `skeleton` and `harmony` medium.
- **Texas piano.** The piano is optional in Texas shuffles and often absent from the small groups. The figure is a boogie option, not a claim that every Texas recording has a piano.
- **Organ versus piano.** The bank has one Keys player. The cards name both instruments, and the figures are written to work on either; organ sustain is described in the setup field, not encoded in the lanes.
