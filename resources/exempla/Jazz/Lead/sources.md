# Jazz / Lead: Sources and Datasets

## Real-Player Datasets Covering Jazz/Lead (from `_datasets/datasets.jsonl`)

Two rows list `Jazz/Lead` in `covers`:

1. **Weimar Jazz Database (WJazzD)** (`https://jazzomat.hfm-weimar.de/download/download.html`). 456 monophonic jazz solo transcriptions, about 13.5 hours, for saxophone, trumpet, trombone, clarinet, guitar and vibraphone, transcribed from audio by hand with pitches, onsets, offsets, chords, beats and phrases. Licence quoted in the bank: "The Weimar Jazz Database is released under the Open Data Commons Open DataBase License (ODbL)." This is the main support for the skeleton, harmony and variation fields, and it is why the swing, bebop, hard-bop, gypsy-jazz and big-band skeletons reach `high`.
2. **Charlie Parker Aligned Digital Omnibook** (`https://zenodo.org/records/14628467`). 50 alto saxophone recordings with hand-aligned MIDI, MusicXML, downbeats and separated saxophone stems. Licence quoted in the bank: "Creative Commons Attribution 4.0 International". It supports the bebop harmony and the chromatic-approach variation directly.

Neither dataset records a lead line in a section context: WJazzD transcribes solos, not section leads, so the big-band lead card's register and cut-off behaviour come from the arranging method and the recordings. No dataset covers New Orleans parade lead or the odd-meter fusion lead.

## Method Books and Studies the Playbook Relies On

- Mark Levine, *The Jazz Theory Book* (1995). Guide tones, chord-scale choices, enclosures and chromatic approaches. Supports harmony and sections at `medium`.
- Jamey Aebersold, *How to Play Jazz and Improvise*. Phrase construction, rests and the use of guide tones. Supports the skeleton and sections of the two-feel and second-line cards at `medium`.
- John Riley, *The Art of Bop Drumming* (1994). Where the drummer's comp accents fall, which the lead answers. Used for the sections and interplay wording of the swing, hard-bop and big-band cards.
- Sammy Nestico, *The Complete Arranger*. The lead trumpet's register and role inside a section. Used for the big-band card only.
- Michael Dregni, *Django: The Life and Music of a Gypsy Legend* (2004). The manouche line and its ornaments; a history book, so at most `medium`, and the gypsy-jazz card's sections and interplay stay at `medium`.

## What Is Uncertain

- **Single-line corpora are strong, but section leads are not covered.** WJazzD gives measured solo phrasing and pitch choice; it says nothing about how a big-band lead shapes a written section figure, so that card's sections and interplay are `medium`.
- **Ornaments are described, not measured.** Slides, bends and vibrato are performance details that the transcriptions capture as pitch curves at best; the figures therefore encode the notes and the rests only, and the ornaments live in the prose.
- **New Orleans lead.** No dataset or dedicated method covers parade lead; the card borrows the blues vocabulary and the call-and-response shape and stays at `medium`.
- **Odd-meter fusion.** No dedicated 7/4 or 11/4 lead method exists, so the sections and interplay of those two cards are `low`, and the no-dedicated note in each card says so.
- **Velocities.** WJazzD and the Omnibook are hand transcriptions with loudness estimates, not the players' own velocities; the 1-9 accents are idiomatic conventions.
- **Gypsy-jazz lead.** The Django transcriptions in WJazzD are single-line choruses, not the violin's ornament vocabulary, so the vibrato and slide descriptions come from the recordings and Dregni only.
