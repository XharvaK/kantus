# Caribbean / Synth: Sources and Datasets

## Real-Player Datasets Covering Caribbean/Synth (from `_datasets/datasets.jsonl`)

**None.** No dataset in `_datasets/datasets.jsonl` has `Caribbean/Synth` in its `covers` array. The file holds no isolated synth, melodica or organ performances for any Caribbean style.

The brief's part 3 lists synth sequences and arpeggios as a lower priority, and no open dataset of played Caribbean synth exists. Every synth figure here is written from the production histories, from the keyboard method and from the records cited, and none of it is measured.

## Books, Courses, and References Cited in `playbook.json`

- Jimmy Peart, *How to Play Reggae Keyboard* (Hal Leonard, 1999): the source for the keyboard layer the synth doubles or replaces (skank, bubble, melodica register).
- Michael E. Veal, *Dub: Soundscapes and Shattered Songs in Jamaican Reggae* (2007): dub as a mix practice, and the sub drone and melodica fragments in the cards.
- Mark Vail, *The Synthesizer* (2014): pad, brass and lead sound design, and the attack and release behaviour the figures assume.
- Lloyd Bradley, *Bass Culture: When Reggae Was King* (2000): how the Jamaican rhythm sections divided the bar.
- Steve Barrow and Peter Dalton, *The Rough Guide to Reggae* (3rd ed., 2004): style definitions, era and region.
- Norman C. Stolzoff, *Wake the Town and Tell the People: Dancehall Culture in Jamaica* (2000): the digital riddim and the lead hook.
- Jocelyne Guilbault, *Zouk: World Music in the West Indies* (1993): zouk as a studio-built, synth-led idiom.
- Heather Augustyn, *Ska: An Oral History* (2010): ska era and horn practice.
- Donald R. Hill, *Calypso Calaloo: Early Carnival Music in Trinidad* (1993): calypso era and lead practice.
- Peter Manuel with Michael Largey, *Caribbean Currents: Caribbean Music from Rumba to Reggae* (3rd ed., 2016): regional context.
- Mick Berry and Jason Gianni, *The Drummer's Bible* (2nd ed., 2012): used only for the kick and stab lock.

## Uncertainties and Gaps

- **No dedicated synth method.** Every card carries the same explicit `No dedicated Caribbean synthesizer method found` source, so `skeleton` and `sections` are `low` on all ten cards. `harmony` stays `medium` where Peart, Vail or Guilbault support the voicing and the role.
- **The synth is not a traditional Caribbean instrument.** In ska, rocksteady, soca and calypso the synth is a doubling or substitute voice for horns, strings or pan, and the cards say so rather than pretending it is an authentic lead. In one drop, dub and zouk the synth has a real role (melodica, sub, pad); in dancehall it is a digital lead.
- **No measured data.** The velocity digits are structural accents. Nothing in the bank measures Caribbean synth timing, velocity or patch behaviour.
- **Sound over playing.** Most of what makes a Caribbean synth part work is the patch and the mix (short brass, dry pluck, long sub, wet pad). The figures encode rhythm and register, and the `setup` field carries the sound; the split is deliberate because the bank does not measure timbre.
