# Gospel / Synth: Sources and Datasets

## Real-Player Datasets Covering Gospel/Synth (from `_datasets/datasets.jsonl`)

None. No dataset listed in `_datasets/datasets.jsonl` has `Gospel/Synth` in its `covers` array. The synth datasets in the bank are CONLON (Pop/Synth and Electronic/Synth, programmed in a DAW and quantised) and MoisesDB (Pop/Synth audio stems). None of them contains a gospel pad, gospel string layer or shout brass played by a gospel musician.

This is a real gap, not an omission. Every figure in this folder is a structural idiom drawn from arrangement and synthesis references, not a measured performance, and no card claims dataset support.

## Books, Courses, and References Cited in `playbook.json`

- Mark Vail, *The Synthesizer: A Comprehensive Guide to Understanding, Programming, Playing, and Recording the Ultimate Electronic Music Instrument* (2014). Pad programming, attack and release, filtering and layering; supports the setup and dynamics fields.
- Andrea Pejrolo and Richard DeRosa, *Acoustic and MIDI Orchestration for the Contemporary Composer* (2017). How a sustained layer sits under a vocal and a rhythm section, register placement and doubling; supports the skeleton, section and register fields.
- Bobby Owsinski, *The Mixing Engineer's Handbook* (2017). Level and space for a pad in a dense mix; supports the setup field only.
- Mark Harrison, *Gospel Keyboard Styles* (2002). The harmony the pad doubles: 9ths, 13ths, dominant clusters and the 7-3-6-2-5-1 motion.

## Uncertainties and Gaps

- **No open dataset**: no gospel synth performance with real timing, velocity and expression exists in the bank.
- **No dedicated method**: the synth is a doubling instrument in gospel, not a lead voice, and no gospel synth method exists. The doubling role and the voicing choices are drawn from recordings and from the orchestration references, so every card marks `harmony` low.
- **Quartet**: the pad is optional and absent on most quartet recordings; the card marks `skeleton` low.
- **Sound design**: filter, attack, release and stereo width belong to the instrument model. The cards describe them only where they change how the part is played.
