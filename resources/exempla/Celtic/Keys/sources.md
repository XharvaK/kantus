# Celtic / Keys: Sources and Datasets

## Real-Player Datasets Covering Celtic/Keys (from `_datasets/datasets.jsonl`)

**None.** No dataset in `_datasets/datasets.jsonl` covers Celtic at all. The file has 34 rows, and none has a `covers` entry for Celtic/Drums, Celtic/Bass or Celtic/Keys. There is no Celtic piano or accordion dataset in the bank.

That means the figures in `figures.md` are structure only: the tokens describe voicings, roots, fifths, octaves and inversions, not measured timing or velocity. Feel has to come from the recordings and courses listed here and in the cards, not from this folder.

## Books, Courses and Studies Cited in `playbook.json`

- Geraldine Cotter, *Seinn an Piano*. A traditional Irish piano tutor covering solo and accompaniment playing, chords in several keys, and the dance rhythms (jigs, reels, hornpipes, set dances and polkas). Supports skeleton, harmony and dynamics for reel, jig, hornpipe, polka and slide. The publication year was not verified on the publisher or retailer pages consulted, so it is cited without a year.
- Peter Romero, *Irish Traditional Piano Accompaniment* (Blayne Chastain course, https://blaynechastain.com/courses/trad-piano). A 26-lesson course on accompanying Irish tunes: tune-type recognition, chord relationships, rhythmic backing for reels and jigs, voice leading and session practice. Supports sections and interplay for reel, jig, hornpipe and polka. Only the public course outline was consulted.
- Marie McTeague, *Piano Accompaniment Basics* (Online Academy of Irish Music, oaim.ie). A 13-lesson course on vamping, left-hand runs, block chords and accompaniment for jigs, reels, hornpipes, polkas and a slide. Supports sections, dynamics and variation for slip-jig, slide and march. Only the public course outline was consulted.
- Mirella Murray, *Irish Piano Accordion Technique* (Online Academy of Irish Music, oaim.ie). A 13-lesson accordion course covering cuts, triplets, double stops and left-hand chord technique for jigs, reels, hornpipes, marches and slip jigs. Supports the accordion left-hand skeleton and variation. Only the public course outline was consulted.
- Fintan Vallely (ed.), *The Companion to Irish Traditional Music*, Cork University Press, 1999. Reference entries on the session, accompaniment, the piano and the dance forms. Supports sections, interplay and era_region.
- J. Murray Neil, *The Scots Fiddle*, 1999. Scottish tune forms and the strathspey repertoire. Supports sections and phrase_ends for strathspey.
- Alastair J. Hardie, *The Caledonian Companion*, 1992. Scottish dance music and the strathspey setting. Supports harmony and variation for strathspey.
- No dedicated strathspey keyboard-accompaniment method verified; the vamp is adapted from the Scottish dance-band piano practice and the Irish piano tutors listed. Supports skeleton for strathspey, which is why that field is `low`.

## Uncertainties and Gaps

- **No dataset.** There is no measured Celtic keyboard data in `_datasets`, so no voicing, velocity or timing here is a transcription.
- **Piano and accordion are different roles.** In a session the accordion is often the melody, while the piano accompanies. The folder covers both, but the figures are accompaniment figures; the accordion left hand is represented by the root-fifth bass and chord buttons.
- **Course evidence is outline-level.** The two Online Academy of Irish Music courses and the Blayne Chastain course were read from their public outlines, not watched lesson by lesson. That is why the styles they cover are `medium` on skeleton rather than `high`, except where Cotter's tutor supports the field directly.
- **Slide, slip-jig and march.** The courses list these tune types, but a style-specific comping method was not verified; their skeletons are `medium`.
- **Strathspey.** No dedicated keyboard method was verified, and the style is Scottish rather than Irish; its skeleton is `low`.
- **Chord plans vary.** The I, IV, V, bVII frame is common in D, G and A tunes, but players substitute freely and a Dorian tune changes the IV colour. The cards give the common frame, not a rule.
- **Register.** MIDI 36..84 is a practical piano and accordion range for these parts, not a measured one.
