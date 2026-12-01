# Country / Bass: Sources and Datasets

## Real-Player Datasets Covering Country/Bass (from `_datasets/datasets.jsonl`)

1. **MoisesDB** (`https://github.com/moises-ai/moises-db`): 240 unreleased studio multitrack songs by 47 artists across 12 genres, including country, recorded live with isolated bass stems. Notes were not transcribed: the release is real multitrack audio with no symbolic MIDI, so pitch and onset have to be measured from the audio. Genre labels and stem activity flags are supplied. Licence quote: "MoisesDB is distributed under the Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International License (CC BY-NC-SA 4.0)." Commercial use: no.

*(Note: MedleyDB also records country sessions but its `covers` array does not name `Country/Bass`, so it is not counted for this folder.)*

## Books, Courses, and References Cited in `playbook.json`

- Glenn Letsch, *Country Bass: A Guide to the Essential Styles and Techniques* (Hal Leonard, 2006), `https://www.halleonard.com/product/695928`
- Keith Rosier, *The Lost Art of Country Bass* (Hal Leonard, 1996), `https://www.halleonard.com/product/695107`
- Ed Friedland, *Building Walking Bass Lines* (Hal Leonard, 1995), used for the honky-tonk and western-swing walking lines

## Uncertainties and Gaps

- **No open live-MIDI country bass corpus with real velocities**: MoisesDB supplies real audio stems, not played MIDI, so every velocity in these figures is structural.
- **Bluegrass, americana and folk-rock**: no dedicated bass method for these three idioms was found. The root-fifth principle comes from the country methods above; each card is marked `low` on skeleton and interplay.
- **Western swing**: the walking line is covered by the general walking-bass method, not by a western-swing-specific text, so the card is marked `medium` throughout.
