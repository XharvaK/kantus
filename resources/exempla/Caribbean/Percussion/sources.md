# Caribbean / Percussion: Sources and Datasets

## Real-player datasets covering Caribbean/Percussion (from `_datasets/datasets.jsonl`)

**Global Grooves Rhythm Dataset v1.0** (Sebastian Trump, Soroush Shafiee, Alexander Lunt, Jens Petzold, Bastian Vobig; Zenodo record 22058189; 2026). This is the only row in the file whose `covers` array names `Caribbean/Percussion`. It holds 35 hand-transcribed MIDI percussion patterns representing 33 traditions, including one reggae pattern, reduced selectively to the Generic Percussion Mapping GPM-v1.1 at 96 PPQ. The notes were made by hand transcription from audio, not by a drummer playing to a click, so the file carries structure and instrument assignment but no usable unquantised timing or velocity. It supports the reggae-family `skeleton` at medium; it is one pattern per tradition, not a measured corpus. Licence, quoted verbatim from the record page: "Creative Commons Attribution 4.0 International". The official page and the licence page are the same record.

No other dataset in the file covers this folder. MDB Drums names `Caribbean/Drums` only and does not isolate congas, cowbell, shaker, tambourine or clave. There is no Caribbean percussion performance corpus with per-stroke timing in the bank, so every velocity digit in `figures.md` is a written accent, not a measurement.

## Books, methods and references cited in `playbook.json`

- Mick Berry and Jason Gianni, *The Drummer's Bible*, 2nd ed. (2012), Caribbean chapter. The drum-set patterns behind the ska, rocksteady, one-drop, rockers, steppers, soca and calypso skeletons, translated to the percussion layer. It is a drum method, not a dedicated percussion method, so it supports `skeleton` and `sections` at medium.
- Global Grooves Rhythm Dataset v1.0 (2026), the reggae pattern only. Supports `skeleton` at medium for reggae-one-drop, rockers, steppers and dub.
- Lloyd Bradley, *Bass Culture: When Reggae Was King* (2000). How the Jamaican rhythm section divides the bar; supports `interplay` at medium.
- Steve Barrow and Peter Dalton, *The Rough Guide to Reggae*, 3rd ed. (2004). Style boundaries and section practice; supports `sections` at medium.
- Heather Augustyn, *Ska: An Oral History* (2010). Ska era and the role of the tambourine and cowbell; supports `sections` at medium.
- Peter Manuel with Michael Largey, *Caribbean Currents*, 3rd ed. (2016). Regional context and the Trinidadian percussion layer; supports `sections` and `interplay` at medium.
- Donald R. Hill, *Calypso Calaloo* (1993). Calypso era and the iron-and-shaker timeline; supports `sections` at medium.
- Jocelyne Guilbault, *Zouk: World Music in the West Indies* (1993). The ti-bwa and the studio construction of zouk; supports `sections` and `interplay` at medium.
- Norman C. Stolzoff, *Wake the Town and Tell the People* (2000). Dancehall riddim construction; supports `sections` at medium.
- Sonjah Stanley Niaah, *Dancehall: From Slave Ship to Ghetto* (2010). Dancehall performance context; supports `interplay` at medium.
- Michael E. Veal, *Dub: Soundscapes and Shattered Songs in Jamaican Reggae* (2007). Dub as a mix practice; supports `sections` and `interplay` at medium.
- Ed Friedland, *Reggae Bass* (1998). The bass lock that the congas answer; supports `interplay` at medium on steppers and soca.

## Uncertainties and gaps

- **Ska.** The balance between tambourine, shaker and cowbell differs by band and by decade; the card uses the 1960s Jamaican layering and the 2-tone tambourine habit. No method documents the exact conga answers, which are written here as offbeat replies to the bass walk.
- **Rocksteady.** The percussion is often only tambourine and shaker on the records; the conga part is a live-band addition. The card is deliberately sparser than the ska card but still assumes a conga player.
- **Reggae one-drop.** The traditional nyabinghi layer uses three drums (bass, funde, repeater) with names and strokes that do not map to `congaOpen` and `congaMute`. The card uses congas as the nearest bank instruments and keeps the beat-3 drop; it is not a nyabinghi transcription.
- **Rockers and steppers.** The 16th shaker and the cowbell pushes are inferred from the records and from the drum method; no percussion method states them. Steppers in particular can be played with no percussion at all when the kit and synth carry the pulse.
- **Dub.** The percussion is an arrangement decision, not a fixed pattern. The card is a set of events that leaves room for the desk, and the `sections` confidence stays medium because the mix decides the form.
- **Dancehall.** A digital riddim usually has no live percussion; the shaker, cowbell and conga layer is a stage-band addition. There is no dedicated dancehall percussion method, so `skeleton` is low.
- **Soca and calypso.** The iron patterns here are simplified timelines. Trinidadian iron players vary the pattern by phrase and by band, and the sources describe the role rather than a single canonical rhythm.
- **Zouk.** The ti-bwa is documented as a woodblock and synth pattern, and the kit imitates it; the conga layer is not taught in a method. `skeleton` is low, while `sections` and `interplay` rest on Guilbault.
- **No measured feel.** There is no Caribbean percussion dataset with unquantised strokes or real velocities in the bank. The accents in the figures are structural, and the cards say so.
