# Germanic / Keys: Sources and Datasets

## Real-Player Datasets Covering Germanic/Keys (from `_datasets/datasets.jsonl`)

**None.** No dataset in `_datasets/datasets.jsonl` covers Germanic at all: no row has a `Germanic/Keys` entry in its `covers` array, and no row lists a Germanic dance form under any other folder. The keys datasets in the file cover Pop, Ballad-Songwriter, Jazz, Cinematic, Funk and Soul-RnB folders; none of them contains accordion, Germanic dance-band piano or brass-band accompaniment. This folder therefore has no measured timing or velocity data from real Germanic keyboard players.

## Books, Courses, and References Cited in `playbook.json`

- David DiGiuseppe, *The Mighty Accordion* (Mel Bay, 2015)
- Mark Harrison, *The Pop Piano Book* (1995)
- Don Michael Randel (ed.), *The Harvard Dictionary of Music* (4th ed., 2003)
- Timothy Rice, James Porter and Chris Goertzen (eds.), *The Garland Encyclopedia of World Music, Volume 8: Europe* (2000)
- Charles Keil and Angeliki V. Keil, *Polka Happiness* (1992)
- Felix Hoerburger, *Die Zwiefachen: Gestaltung und Umgestaltung der Tanzmelodien im nördlichen Altbayern* (1956)

## Uncertainties and Gaps

- **No dedicated Germanic keyboard or accordion method.** Every card carries an explicit no-dedicated note, and the fields that rest on it (`skeleton`, and `interplay` except in the polka card) are marked `low`. The left-hand bass/chord mechanics rest on DiGiuseppe, voicings on Harrison, and both are marked `medium`.
- **Voice is a reduction.** The cards state the voice in the setup: piano accordion, piano, or brass-band block chords. The written `keysLH` / `keysRH` split is a keyboard reduction of the accordion's Stradella bass buttons and chord buttons, not a literal button map. A diatonic button accordion (Steirische Harmonika) has a different bass layout and is not modelled.
- **No measured feel.** The figures are structure only. Timing and velocity for a real Germanic keyboard player still need to be measured from recordings; the `_datasets` file offers no such corpus.
- **Regional variation.** The voiced chords, the use of the third, and the amount of right-hand filling vary by region and by instrument. The cards present a common dance-band reduction and keep the harmony to triads, first inversions and open fifths.
- **Polka repertoire.** Keil and Keil document the American polka scene; it supports the band roles and section behaviour at `medium`, not the exact voicings of a Bavarian or Bohemian accordionist.
