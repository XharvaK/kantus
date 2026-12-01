# Brazilian / Drums: Sources and Datasets

## Real-Player Datasets Covering Brazilian/Drums (from `_datasets/datasets.jsonl`)

1. **Brazilian Rhythmic Instruments Dataset (BRID)** (`https://zenodo.org/records/14051323`): 367 tracks (274 solo, 93 multi-instrument) of surdo, caixa, tamborim, pandeiro, repique, agogô, cuíca, reco-reco, shaker and tanta, played live in a professional studio, with manual beat and style annotations and ~2 h 57 min of audio; licence: Creative Commons Attribution 4.0 International. The notes were played by people, so the set is useful for the surdo, caixa and tamborim layers that the kit imitates, but it is percussion rather than drumset.

No other dataset in `_datasets/datasets.jsonl` lists `Brazilian/Drums`. The Global Grooves Rhythm Dataset v1.0 includes a Samba pattern, but its `covers` array lists `Brazilian/Percussion`, not `Brazilian/Drums`, so it is not counted here.

## Books and Methods Cited in `Playbook.json`

- Duduka Da Fonseca and Bob Weiner, *Brazilian Rhythms for Drumset* (1991): samba, bossa nova, baião, partido-alto and their kit adaptations.
- Ed Uribe, *The Essence of Brazilian Percussion and Drum Set* (1993): the bateria instruments and their transfer to the kit.
- Chris McGowan and Ricardo Pessanha, *The Brazilian Sound: Samba, Bossa Nova, and the Popular Music of Brazil* (1998): style history and section roles.
- Alma Guillermoprieto, *Samba* (1990): the Rio samba school, its bateria and its rehearsal practice.
- John P. Murphy, *Music in Brazil* (2006): baião, forró and MPB context.

## Uncertainties and Gaps

- **No drumset MIDI or audio dataset for Brazilian styles**: BRID records hand percussion, not a kit, and there is no open, played drumset corpus for samba, bossa, baião, forró, MPB or samba-funk. Timing and velocity for the kit therefore come from the methods and from listening, not from measurement.
- **Partido-alto, forró, MPB and samba-funk**: no dedicated method or dataset isolates these styles. Partido-alto, MPB and samba-funk are covered inside general samba or Brazilian rhythm methods; forró is covered through baião. The cards mark the fields that rest on that inference `low`.
- **Bossa nova kit**: the bossa pattern is usually taught as a jazz-kit adaptation of the guitar batida, and the method books differ on whether the cross-stick falls on 2 and 4, on the "and" of 2, or on a 3+3+2 cell. The card follows the cross-stick on 2 and 4, with the pickup as a variation.
