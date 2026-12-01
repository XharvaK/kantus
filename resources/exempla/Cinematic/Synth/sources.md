# Cinematic / Synth: Sources and Datasets

## Real-Player Datasets Covering Cinematic/Synth (from `_datasets/datasets.jsonl`)

**None.** No row in `_datasets/datasets.jsonl` lists `Cinematic/Synth` in its `covers` array.

The synth-adjacent rows are not a match. CONLON (ASF-4 and HP-10) covers Pop/Synth and Electronic/Synth, and its own row marks the material as composed and programmed in a DAW and quantised to 1/32 at 120 BPM, so it is not played performance data. MoisesDB and MedleyDB contain isolated synth audio stems in pop and rock mixes but no symbolic parts and no Cinematic style label. The classical piano datasets (ATEPP, ASAP, Aria-MIDI) cover Cinematic/Keys only and contain no synth.

There is therefore no measured evidence in this bank for Cinematic synth timing or velocity. Every card carries a `No dedicated ... found` entry, and the fields that rest on it are marked `low`.

## Books, Courses and References Cited in `playbook.json`

- Mark Vail, *The Synthesizer: A Comprehensive Guide to Understanding, Programming, Playing, and Recording the Ultimate Electronic Music Instrument* (2014)
- Andrea Pejrolo and Richard DeRosa, *Acoustic and MIDI Orchestration for the Contemporary Composer* (2nd ed., 2017)
- Samuel Adler, *The Study of Orchestration* (4th ed., 2016)
- Bobby Owsinski, *The Mixing Engineer's Handbook* (4th ed., 2017)
- Michel Chion, *Audio-Vision: Sound on Screen* (1994)
- Brian Eno, liner notes to *Ambient 1: Music for Airports* (1978)
- David Toop, *Ocean of Sound* (1995)
- Kathryn Kalinak, *Film Music: A Very Short Introduction* (2010)

## How These Sources Are Used

- Vail supports the sound design and the pad, gate and arpeggio behaviour: `setup`, `harmony`, and the dynamic description of the pads. It is a synth practice book, so `skeleton` is `medium` where the figure is a pad or arpeggio and `low` where the figure is a scoring idiom (braam, gated fifth, ambient pad).
- Pejrolo and DeRosa support `sections` and `interplay`: where a layer enters, what it doubles, and where it must clear.
- Adler supports the bell arpeggio and its register on fantasy-orchestral.
- Chion, Eno and Toop support the suspense and ambient cards at `medium`.
- Kalinak supports the western drone's period context.

## Uncertainties and Gaps

- **No played synth data at all.** Unlike the piano, there is no dataset in the bank of human-played synth parts in any genre, let alone film cues. Everything here is a reconstruction from practice and programming knowledge, and the `skeleton` fields that rest on the no-dedicated note are `low`.
- **Synth patches are not instruments.** The same written part changes character with the patch, the filter and the envelope. The cards describe note placement and the intended sound; they cannot describe the sound itself.
- **Trailer-hybrid is production practice, not a school.** The braam cluster is a sound-design convention; no book in this list documents it as a playing method.
- **Ambient and suspense are aesthetic, not notational.** The books cited write about listening and texture, so `harmony` is `low` on those two cards even though the figures are simple.
- **No card claims a real orchestra or a measured session.** The figures are structural only.
