# Gospel / Lead: Sources and Datasets

## Real-player datasets covering this folder

No row in `_datasets/datasets.jsonl` names `Gospel/Lead` in its `covers` field, so this folder has no direct real-player dataset support. The melodic rows cover other folders:

- **Weimar Jazz Database** covers Jazz/Lead and Jazz/Horns only.
- **Charlie Parker Aligned Digital Omnibook** covers Jazz/Lead and Jazz/Horns only.
- **Saraga** covers South-Asian lead only.
- **MedleyDB** and **MoisesDB** contain vocal and lead stems, but their `covers` fields name drums, bass, keys and synth folders, not gospel lead.

No gospel lead performance with real timing and velocity exists in the bank. Every figure is a structural idiom, not a measured performance.

## Books and teaching material the cards rely on

- Mark Harrison, *Gospel Keyboard Styles* (Hal Leonard, 2002): right-hand gospel phrasing, pentatonic and blues-inflected lines, approach notes and the shout lick. Supports `skeleton` and `harmony`.
- Mark Levine, *The Jazz Theory Book* (1995): the extension and approach vocabulary gospel lead lines share with jazz. Supports `harmony`.
- Anthony Heilbut, *The Gospel Sound: Good News and Bad Times* (1971): section behaviour and the call-and-answer role of the lead; history, so at most medium.
- No dedicated gospel lead-line method was found. Phrase placement, breath and the split between lead and choir are drawn from the keyboard method and the recordings listed in the cards. The field that rests on this gap, `interplay`, is marked `low` in every card.

## What I am unsure about, per style

- **traditional-gospel:** the lead can be a voice, an organ right hand or a piano line, and the three use different phrasing. The card writes one key-relative line; `interplay` is low.
- **quartet:** the lead is usually a voice, and a tenor sax doubling is an arrangement choice rather than a rule. `interplay` is low.
- **contemporary-gospel:** the lead is often a vocal ad-lib doubled by a synth or guitar, and the recorded line is improvised. The fixity of the figure is a structural device; `interplay` is low.
- **praise-break:** the shout lick is improvised and varies every 2 bars. The card fixes one common shape; `interplay` is low.
- **gospel-shuffle:** the triplet placement of the lead varies between the beat and the second triplet. The card uses the second triplet and holds the third; `interplay` is low.
- **worship:** the lead is often the congregation, not a soloist, and the written line is intentionally simple. `interplay` is low.
- **All styles:** the figures use `degrees: key` in E flat major, so the same degree can be a chord tone or a colour tone depending on the bar. The harmony check in the build rejects a minor third over a major or dominant chord and a major third over a minor chord; a player must still choose the octave and the slide by ear.
