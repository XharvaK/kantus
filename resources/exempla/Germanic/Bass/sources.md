# Germanic / Bass: Sources and Datasets

## Real-Player Datasets Covering Germanic/Bass (from `_datasets/datasets.jsonl`)

**None.** No dataset in `_datasets/datasets.jsonl` covers Germanic at all: no row has a `Germanic/Bass` entry in its `covers` array, and no row lists a Germanic dance form under any other folder. The bass datasets in the file cover Jazz, Brazilian, Pop, Rock, Funk, Blues, Soul-RnB, Country and Metal folders; none of them contains waltz, Landler, polka, zwiefacher or march bass lines. This folder therefore has no measured timing or velocity data from real Germanic bass players.

## Books, Courses, and References Cited in `playbook.json`

- Ed Friedland, *Hal Leonard Bass Method* (1998)
- Don Michael Randel (ed.), *The Harvard Dictionary of Music* (4th ed., 2003)
- Timothy Rice, James Porter and Chris Goertzen (eds.), *The Garland Encyclopedia of World Music, Volume 8: Europe* (2000)
- Charles Keil and Angeliki V. Keil, *Polka Happiness* (1992)
- Felix Hoerburger, *Die Zwiefachen: Gestaltung und Umgestaltung der Tanzmelodien im nördlichen Altbayern* (1956)

## Uncertainties and Gaps

- **No dedicated Germanic bass method or dataset.** Every card carries an explicit no-dedicated note, and the fields that rest on it (`skeleton`, and `interplay` except in the polka card) are marked `low`. Harmony and register rest on Friedland and general theory, and are marked `medium`.
- **No measured feel.** The figures are structure only. Timing and velocity for a real Germanic dance-band bassist still need to be measured from recordings; the `_datasets` file offers no such corpus.
- **Instrument doubling.** In a folk or brass band the line may be played by tuba, bass accordion or electric bass. The figures are written for electric or upright bass and describe the doubling in the setup; the exact articulation of a tuba or a Stradella bass button is not modelled.
- **Regional variation.** The choice of fifth, root or octave on beat 2 varies by region and by tune. The cards present the common two-beat and oom-pah forms, not a single authoritative version.
- **Polka repertoire.** Keil and Keil document the American polka scene rather than a Bavarian or Bohemian dance band; it supports the band roles and section behaviour at `medium`, not the exact bass notes.
