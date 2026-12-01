# Soul-RnB / Synth: Pattern Figures

Structure-only idiomatic synth figures for all eight Soul-RnB styles. Real timing and velocity curves come from recorded performances where available (see `_datasets/`). One lane carries the part: a pad, a mono lead or a bell stab. The new-jack-swing card is written on a 16th-triplet grid (24 steps); every other card is 4/4 on 16ths.

## 1. motown

```pattern
style: motown
card: Soul-RnB/Synth/motown
genre: Soul-RnB
subgenre: motown
part: verseCell1
same_as: African/Synth/mbalax
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 48..84
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel     : | 7 . . . ' . . . . ' 7 . . . ' . . . . |```
Motown string-synth anchor: a sustained triad on beat 1 and beat 3, soft attack, no rhythm beyond the chord changes. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: motown
card: Soul-RnB/Synth/motown
genre: Soul-RnB
subgenre: motown
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 48..84
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel     : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
```
Differs from verseCell1 in 1 step: the second chord moves to a first inversion.

```pattern
style: motown
card: Soul-RnB/Synth/motown
genre: Soul-RnB
subgenre: motown
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 48..84
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' 5+8+9 ~ ~ ~ |
synthVel     : | 7 . . . ' . . . . ' 7 . . . ' 7 . . . |
```
Holds the first chord through beats 1 and 2, then climbs through a first inversion and an add9 in the last two beats.

```pattern
style: motown
card: Soul-RnB/Synth/motown
genre: Soul-RnB
subgenre: motown
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Cm7 | F7 | Bbmaj7 | Ebmaj7 | Cm7 | F7 | Gm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..84
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ | 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8+9 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ 3+5+8 ~ ' 5+8+9 ~ 3+5+9 ~ |
synthVel     : | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' 7 . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . 6 . ' 7 . 6 . |```
Bars 1, 2, 5 and 6 hold the sustained triad; bar 3 moves the second chord to a first inversion (1 step); bar 4 adds a first inversion in beat 4; bar 7 opens to a first inversion on beat 1 and an add9 on beat 3 (2 steps); bar 8 climbs through a first inversion, an add9 and a second add9 across beats 3 and 4.

```pattern
style: motown
card: Soul-RnB/Synth/motown
genre: Soul-RnB
subgenre: motown
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Bbmaj7 | Gm7 | Cm7 | F7 | Ebmaj7 | Bb/D | Cm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..84
synth[triad] : | 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8+9 ~ ~ ~ ' ~ ~ ~ ~ | 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' 5+8+9 ~ ~ ~ | 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | 5+8+9 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8+9 ~ ~ ~ ' ~ ~ ~ ~ | 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ 5+8+9 ~ ' 3+5+9 ~ 5+8+9 ~ |
synthVel     : | 8 . . . ' . . . . ' 8 . . . ' . . . . | 8 . . . ' . . . . ' 8 . . . ' . . . . | 8 . . . ' . . . . ' 8 . . . ' . . . . | 8 . . . ' . . . . ' 8 . . . ' 8 . . . | 8 . . . ' . . . . ' 8 . . . ' . . . . | 8 . . . ' . . . . ' 8 . . . ' . . . . | 8 . . . ' . . . . ' 8 . . . ' . . . . | 8 . . . ' . . . . ' 8 . 7 . ' 8 . 7 . |```
Chorus lifts over verse with a higher, brighter first inversion and a wider top voice; bar 3 moves the second chord to an add9, bar 4 adds an add9 in beat 4, bar 7 opens with an add9 and closes on a second add9, and bar 8 climbs through three open voicings.

## 2. stax-southern-soul

```pattern
style: stax-southern-soul
card: Soul-RnB/Synth/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 48..84
synth[mono] : | R ~ ~ ~ ' 5 ~ ~ ~ ' R ~ ~ ~ ' b7 ~ ~ ~ |
synthVel    : | 8 . . . ' 8 . . . ' 8 . . . ' 8 . . . |
```
Stax Moog anchor: a single-note line that doubles the horn riff, one note per beat, long and vocal, with a fall at the end.

```pattern
style: stax-southern-soul
card: Soul-RnB/Synth/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 48..84
synth[mono] : | R ~ ~ ~ ' 3 ~ ~ ~ ' R ~ ~ ~ ' 5 ~ ~ ~ |
synthVel    : | 8 . . . ' 8 . . . ' 8 . . . ' 8 . . . |
```
Differs from verseCell1 in 2 steps: the second note drops to the third and the flat seventh rises to the fifth.

```pattern
style: stax-southern-soul
card: Soul-RnB/Synth/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 48..84
synth[mono] : | R ~ ~ ~ ' 5 ~ ~ ~ ' 6 ~ ~ ~ ' b7 ~ A ~ |
synthVel    : | 8 . . . ' 8 . . . ' 8 . . . ' 8 . 7 . |
```
Holds the riff through beats 1 and 2, then climbs 6-b7-A in the last two beats.

## 3. philly-soul

```pattern
style: philly-soul
card: Soul-RnB/Synth/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: verseCell1
same_as: African/Synth/mbalax
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-118
register: MIDI 48..88
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel     : | 7 . . . ' . . . . ' 7 . . . ' . . . . |```
Philly string-machine anchor: a wide sustained triad on beat 1 and beat 3, slow swell, doubling the real strings. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: philly-soul
card: Soul-RnB/Synth/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-118
register: MIDI 48..88
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel     : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
```
Differs from verseCell1 in 1 step: the second chord moves to a first inversion.

```pattern
style: philly-soul
card: Soul-RnB/Synth/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-118
register: MIDI 48..88
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' 5+8+9 ~ ~ ~ |
synthVel     : | 7 . . . ' . . . . ' 7 . . . ' 7 . . . |
```
Holds the bed through beats 1 and 2, then climbs through a first inversion and an add9 in the last two beats.

## 4. soul-ballad

```pattern
style: soul-ballad
card: Soul-RnB/Synth/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: verseCell1
same_as: Cinematic/Synth/emotional-piano
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-74
register: MIDI 48..84
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
synthVel     : | 6 . . . ' . . . . ' . . . . ' . . . . |```
Ballad pad anchor: one soft triad on beat 1, held through the bar. The pad is a bed and nothing else. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: soul-ballad
card: Soul-RnB/Synth/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-74
register: MIDI 48..84
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel     : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
Differs from verseCell1 in 1 step: a second soft chord enters on beat 3.

```pattern
style: soul-ballad
card: Soul-RnB/Synth/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-74
register: MIDI 48..84
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8+9 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel     : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
Holds the first chord through beats 1 and 2, then opens to a second-inversion add9 in the last two beats.

## 5. new-jack-swing

```pattern
style: new-jack-swing
card: Soul-RnB/Synth/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
register: MIDI 52..92
synth[triad] : | R+3+5 ~ ~ ~ ~ ~ ' ~ ~ 3+5+8 ~ ~ ~ ' R+3+5 ~ ~ ~ ~ ~ ' ~ ~ 5+8+9 ~ ~ ~ |
synthVel     : | 8 . . . . . ' . . 7 . . . ' 8 . . . . . ' . . 7 . . . |
```
New jack swing bell anchor: short triads on beat 1, the 'and' of 2, beat 3 and the 'and' of 4, all on the swung grid.

```pattern
style: new-jack-swing
card: Soul-RnB/Synth/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
register: MIDI 52..92
synth[triad] : | R+3+5 ~ ~ ~ ~ ~ ' ~ ~ 3+5+8 ~ ~ ~ ' R+3+5 ~ ~ 3+5+8 ~ ~ ' ~ ~ 5+8+9 3+5+9 ~ ~ |
synthVel     : | 8 . . . . . ' . . 7 . . . ' 8 . . 6 . . ' . . 7 6 . . |
```
Differs from verseCell1 in 2 steps: the 'a' of 3 and the 'and' of 4 move to first inversions.

```pattern
style: new-jack-swing
card: Soul-RnB/Synth/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
register: MIDI 52..92
synth[triad] : | R+3+5 ~ ~ ~ ~ ~ ' ~ ~ 3+5+8 ~ ~ ~ ' 5+8+9 ~ ~ ~ ~ ~ ' ~ ~ 3+5+8 ~ ~ ~ |
synthVel     : | 8 . . . . . ' . . 7 . . . ' 8 . . . . . ' . . 7 . . . |
```
Holds the stab pattern through beats 1 and 2, then answers with two open voicings in beats 3 and 4.

## 6. 90s-rnb

```pattern
style: 90s-rnb
card: Soul-RnB/Synth/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
register: MIDI 50..90
synth[cluster] : | 3+b7+9 ~ ~ ~ ' ~ ~ ~ ~ ' 3+b7+9 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel       : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
90s R&B pad anchor: a soft 7th and 9th cluster on beat 1 and beat 3, held under the Rhodes.

```pattern
style: 90s-rnb
card: Soul-RnB/Synth/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
register: MIDI 50..90
synth[cluster] : | 3+b7+9 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel       : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
Differs from verseCell1 in 1 step: the second cluster moves to a plain 9th triad.

```pattern
style: 90s-rnb
card: Soul-RnB/Synth/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
register: MIDI 50..90
synth[cluster] : | 3+b7+9 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8+9 ~ ~ ~ ' 3+b7+9 ~ ~ ~ |
synthVel       : | 6 . . . ' . . . . ' 6 . . . ' 6 . . . |
```
Holds the bed through beats 1 and 2, then moves through a second inversion and a 7th cluster in the last two beats.

## 7. neo-soul

```pattern
style: neo-soul
card: Soul-RnB/Synth/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: verseCell1
same_as: Soul-RnB/Synth/90s-rnb
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
register: MIDI 48..88
synth[cluster] : | 3+b7+9 ~ ~ ~ ' ~ ~ ~ ~ ' 3+b7+9 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel       : | 6 . . . ' . . . . ' 6 . . . ' . . . . |```
Neo-soul pad anchor: a soft 7th and 9th cluster on beat 1 and beat 3, low-pass filtered under the Rhodes. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: neo-soul
card: Soul-RnB/Synth/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
register: MIDI 48..88
synth[cluster] : | 3+b7+9 ~ ~ ~ ' ~ ~ ~ ~ ' b3+5+b7+9 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel       : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
Differs from verseCell1 in 1 step: the second chord opens to a four-note dirty cluster.

```pattern
style: neo-soul
card: Soul-RnB/Synth/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
register: MIDI 48..88
synth[cluster] : | 3+b7+9 ~ ~ ~ ' ~ ~ ~ ~ ' b3+5+b7+9 ~ ~ ~ ' 3+5+9 ~ ~ ~ |
synthVel       : | 6 . . . ' . . . . ' 6 . . . ' 6 . . . |
```
Holds the bed through beats 1 and 2, then slides through a four-note cluster and a 9th in the last two beats.

## 8. contemporary-rnb

```pattern
style: contemporary-rnb
card: Soul-RnB/Synth/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-88
register: MIDI 48..90
synth[cluster] : | 3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
synthVel       : | 5 . . . ' . . . . ' . . . . ' . . . . |
```
Contemporary pad anchor: one wide add9 cluster on beat 1, held for the bar, filtered and distant.

```pattern
style: contemporary-rnb
card: Soul-RnB/Synth/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-88
register: MIDI 48..90
synth[cluster] : | 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
synthVel       : | 5 . . . ' . . . . ' . . . . ' . . . . |
```
Differs from verseCell1 in 1 step: the cluster moves to a sus voicing.

```pattern
style: contemporary-rnb
card: Soul-RnB/Synth/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-88
register: MIDI 48..90
synth[cluster] : | 3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8+9 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel       : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
Holds the cluster through beats 1 and 2, then swells to a second inversion in the last two beats.
