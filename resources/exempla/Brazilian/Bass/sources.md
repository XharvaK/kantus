# Brazilian / Bass: Sources and Datasets

## Real-Player Datasets Covering Brazilian/Bass (from `_datasets/datasets.jsonl`)

1. **Ray Brown Aligned Basslines Dataset** (`https://huggingface.co/datasets/xavriley/RayBrownAlignedBasslines`): 9 tracks of Ray Brown's double bass with the Oscar Peterson Trio, transcribed from audio by hand and performance-aligned to the recordings, with aligned MIDI, scores and audio (427 MB); licence quote: `mit` (the annotations and MIDI are MIT, the underlying audio remains third-party copyrighted). The playing is by a person and the timing is unquantised, but the dataset has no velocities and its Brazilian material is a jazz reading of Brazilian tunes rather than Brazilian session bass.

No other dataset in `_datasets/datasets.jsonl` lists `Brazilian/Bass`.

## Books and Methods Cited in `Playbook.json`

- Oscar Stagnaro, *The Latin Bass Book* (2001): bossa nova, samba and partido-alto bass lines, chord tones and approaches.
- Chris McGowan and Ricardo Pessanha, *The Brazilian Sound: Samba, Bossa Nova, and the Popular Music of Brazil* (1998): style roles and arrangement practice.
- Duduka Da Fonseca and Bob Weiner, *Brazilian Rhythms for Drumset* (1991): the surdo, caixa and tamborim layers the bass locks to.
- Ed Uribe, *The Essence of Brazilian Percussion and Drum Set* (1993): the batucada ensemble and its optional low end.

## Uncertainties and Gaps

- **No Brazilian electric bass dataset**: the only Brazilian-covered bass data is a jazz double-bass transcription set. There is no open, played electric bass corpus for bossa, samba, partido-alto, baião, forró, MPB or samba-funk, so timing and velocity are not measured.
- **Batucada**: the style is unaccompanied percussion. The card describes the optional surdo doubling that appears on recordings with a bass, and every field that rests on that inference is marked `low`.
- **Partido-alto, baião, forró, MPB and samba-funk**: no dedicated bass method isolates these styles. General Latin bass technique and the genre literature carry the skeleton and harmony; sections and phrase ends are `low`, and interplay is `low` for partido-alto and forró because the sources do not describe the lock directly.
- **Ray Brown dataset**: useful for note choice, articulation and approach-note timing in a Brazilian jazz context, but not for the feel of a Brazilian rhythm section. It supports phrase ends and repetition at the level of melodic logic, not groove.
