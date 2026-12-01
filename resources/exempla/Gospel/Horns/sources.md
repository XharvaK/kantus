# Gospel / Horns: Sources and Datasets

## Real-player datasets covering this folder

No row in `_datasets/datasets.jsonl` names `Gospel/Horns` in its `covers` field, so this folder has no direct real-player dataset support. The horn rows cover other folders:

- **Weimar Jazz Database** covers Jazz/Horns and Jazz/Lead only.
- **Charlie Parker Aligned Digital Omnibook** covers Jazz/Horns and Jazz/Lead only.
- **MedleyDB** and **MoisesDB** contain horn and brass instruments in their mixes, but their `covers` fields name drums, bass, keys and synth folders, not gospel horns.

No gospel horn performance with real timing and velocity exists in the bank. Every figure is a structural idiom, not a measured performance.

## Books and teaching material the cards rely on

- Samuel Adler, *The Study of Orchestration*, 3rd ed. (2002): section size, written voicing, register and balance. Supports `register`, `setup` and `dynamics`.
- Philip Farkas, *The Art of Brass Playing* (1962): breath, attack, cut-off and mute practice. Supports `skeleton` and `dynamics`.
- Mark Levine, *The Jazz Theory Book* (1995): the extension vocabulary (9, 11, 13 and altered dominants) that gospel horn voicings share with jazz. Supports `harmony`.
- No dedicated gospel horn-section method was found. Section placement, call and response with the organ, and the shout break are drawn from arranging practice and the recordings listed in the cards. The fields that rest on this gap, `sections` and `interplay`, are marked `low` in every card.

## What I am unsure about, per style

- **traditional-gospel:** the horn section is optional in traditional gospel and many churches use organ and piano only. The three-horn reading is a common church-band arrangement, not a fixed rule; `sections` and `interplay` are low.
- **quartet:** most quartet recordings have no horns at all, and the few that do use a single tenor or a two-horn answer section. The card describes that optional practice; `sections` and `interplay` are low.
- **contemporary-gospel:** the section is often replaced or doubled by synth brass. The acoustic voicing here is the written part, not a claim about the final mix; `sections` and `interplay` are low.
- **praise-break:** the shout section varies from four to six horns and the stops are arranged live. The figures describe the common pattern; `sections` and `interplay` are low.
- **gospel-shuffle:** whether the answer sits on the second or third triplet varies by arrangement. The card uses the second triplet because it leaves the third triplet to the tambourine; `sections` and `interplay` are low.
- **worship:** a horn is an optional colour and many worship bands use no horn at all. The skeleton is therefore marked `low`, and `sections` and `interplay` are low as well.
- **All styles:** the figures use chord-relative degrees. A player must map 3 and b3 to the chord quality, never keep one shape through a minor bar.
