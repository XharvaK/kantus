# Country / Guitar: Sources and Datasets

## Real-player datasets covering this folder

None. No row in `_datasets/datasets.jsonl` has `Country/Guitar` in its `covers` array, so this folder has no played country-guitar data behind it. The nearest guitar rows are GuitarSet (Rock, Ballad-Songwriter, Brazilian, Jazz, Funk), GAPS (classical guitar), and EGDB (Rock, Pop, Metal); none of them covers the country folder. MedleyDB and MoisesDB contain country songs with guitar stems, but their `covers` arrays name other folders (MoisesDB names `Country/Bass` only), so they are adjacent audio at best and are not claimed here.

What that means: every figure in this folder is an idiomatic structure written from the methods below, not a measured performance. Timing, microtiming and velocity feel must come from real recordings when Kantus plays these parts.

## Books and methods the cards rely on

- Fred Sokolow, *Complete Country Guitar* (Mel Bay, 1983; 2015 edition with online audio). A dedicated country-guitar method covering Carter-style backup and lead, bluegrass backup, Travis/Atkins fingerpicking, rockabilly, Nashville lead styles and western swing. It supports the skeleton, harmony and register fields across the folder, and the style chapters are the reason the boom-chuck, four-to-the-bar and gap-fill cards differ from one another.
- Chas Williams, *The Nashville Number System*, 11th ed. (2023). The bar-by-bar number chart that country bands read; it supports the section arcs and the one-chord-per-bar test charts.
- Ralph Denyer, *The Guitar Handbook* (1982). Instrument setup, string gauge, action and amplification for the acoustic and electric cards.

## What I am unsure about, per style

- **country-two-beat and honky-tonk:** the boom-chuck and the shuffle comp are well documented in Sokolow's Carter and shuffle chapters, but no dataset measures how hard the booms and chucks are hit. The velocity split (booms louder than chucks) is idiomatic, not measured.
- **train-beat:** the chop-only guitar is a session convention rather than a chapter in the method. The skeleton is marked high because the chop itself is simple, but its exact length against a 16th snare roll is an arranging inference.
- **western-swing:** the four-to-the-bar comp follows Sokolow's western-swing chapter and standard Freddie Green practice; the balance against a horn section is from listening, not from a dataset.
- **bluegrass:** the bass-run and G-run shapes are in the bluegrass backup chapter; the tempo range and the absence of a drummer are style facts, not measured.
- **outlaw-country and modern-country:** no dedicated method covers these production-era idioms as such. Sokolow's Nashville lead chapter supports the clipped Telecaster lines, but the modern loop and double-track layering are drawn from production practice, which is why modern-country is the folder's one `low` card (interplay).
- **americana and folk-rock:** Sokolow's Carter and Travis chapters support the picking shapes, but the loose timing and the 12-string jangle are stylistic descriptions, not measured values.
- **country-ballad:** the 3/4 arpeggio is a common Nashville shape in the method and on the records cited; no dataset measures its velocity curve.
- **All styles:** mute or damping, pick versus fingers, and the exact pickup are setup choices that vary by player and by record, so the setup field is typical rather than definitive.
