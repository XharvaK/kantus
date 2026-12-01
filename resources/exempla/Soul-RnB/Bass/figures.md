# Soul-RnB / Bass: Pattern Figures

Structure-only idiomatic bass figures for all eight Soul-RnB styles. Real timing and velocity feel come from recorded performances (see `_datasets/`). Degrees are relative to each bar's chord; `A` is a chromatic approach to the next chord's root. The new-jack-swing card is written on a 16th-triplet grid (24 steps); every other card is 4/4 on 16ths.

## 1. motown (Kantus id: `motownSoul`)

```pattern
style: motownSoul
card: Soul-RnB/Bass/motown
genre: Soul-RnB
subgenre: motown
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 28..50
bass    : | R ~ . 5 ' . 8 . R ' 5 ~ . x ' b7 . A ~ |
bassVel : | 7 . . 5 ' . 5 . 5 ' 7 . . 2 ' 7 . 6 . |
```
Main Motown bass anchor: root on 1, a fifth on the 'a' of 1, an octave and root across beat 2, a ghost on the 'a' of 3, then a flat seventh and a chromatic approach in beat 4.

```pattern
style: motownSoul
card: Soul-RnB/Bass/motown
genre: Soul-RnB
subgenre: motown
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 28..50
bass    : | R ~ . 8 ' . 8 . R ' 5 ~ . x ' b7 . 6 ~ |
bassVel : | 7 . . 5 ' . 5 . 5 ' 7 . . 2 ' 7 . 6 . |
```
Varies verseCell1 in 2 steps: the 'a' of 1 moves up to the octave and the approach in beat 4 becomes a sixth.

```pattern
style: motownSoul
card: Soul-RnB/Bass/motown
genre: Soul-RnB
subgenre: motown
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 28..50
bass    : | R ~ . 5 ' . 8 . R ' 8 . 5 . ' b7 . A ~ |
bassVel : | 7 . . 5 ' . 5 . 5 ' 7 . 6 . ' 7 . 6 . |
```
Holds the groove in beats 1 and 2, then turns around with an octave, a fifth, a flat seventh and a chromatic approach in the last two beats.

```pattern
style: motownSoul
card: Soul-RnB/Bass/motown
genre: Soul-RnB
subgenre: motown
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Cm7 | F7 | Bbmaj7 | Ebmaj7 | Cm7 | F7 | Gm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..50
bass: R ~ . 5 ' . 8 . R ' 5 ~ . x ' b7 . A ~ | R ~ . 5 ' . 8 . R ' 5 ~ . x ' b7 . A ~ | R ~ . 8 ' . 8 . R ' 5 ~ . x ' 7 . 6 ~ | R ~ . 5 ' . 8 . R ' 5 ~ . x ' 5 . 7 A | R ~ . 5 ' . 8 . R ' 5 ~ . x ' b7 . A ~ | R ~ . 5 ' . 8 . R ' 5 ~ . x ' b7 . A ~ | R ~ . 5 ' . 5 . R ' 5 ~ . x ' b7 6 A ~ | R ~ . 5 ' . 8 . R ' 8 . 5 . ' 6 . b7 A |
bassVel : | 7 . . 5 ' . 5 . 5 ' 7 . . 2 ' 7 . 6 . | 7 . . 5 ' . 5 . 5 ' 7 . . 2 ' 7 . 6 . | 7 . . 5 ' . 5 . 5 ' 7 . . 2 ' 7 . 6 . | 7 . . 5 ' . 5 . 5 ' 7 . . 2 ' 7 . 6 5 | 7 . . 5 ' . 5 . 5 ' 7 . . 2 ' 7 . 6 . | 7 . . 5 ' . 5 . 5 ' 7 . . 2 ' 7 . 6 . | 7 . . 5 ' . 5 . 5 ' 7 . . 2 ' 7 5 6 . | 7 . . 5 ' . 5 . 5 ' 7 . 6 . ' 7 . 6 5 |```
Bars 1, 2, 5 and 6 hold the Jamerson anchor; bar 3 moves the 'a' of 1 to the octave and the approach in beat 4 to a sixth; bar 4 replaces beat 4 with a fifth, a flat seventh and an approach; bar 7 moves the octave on the 'e' of 2 down to a fifth and adds a sixth on the 'e' of 4; bar 8 opens into an octave-fifth-sixth-flat seventh run.

```pattern
style: motownSoul
card: Soul-RnB/Bass/motown
genre: Soul-RnB
subgenre: motown
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Bbmaj7 | Gm7 | Cm7 | F7 | Ebmaj7 | Bb/D | Cm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..50
bass: R . 8 . ' 5 . R . ' R . 8 . ' 5 . 3 A | R . 8 . ' 5 . R . ' R . 8 . ' 5 . 3 A | R . 8 x ' 5 . R . ' R . 8 . ' 5 6 b7 A | R . 8 . ' 5 . R . ' R . 8 . ' 5 6 6 A | R . 8 . ' 5 . R . ' R . 8 . ' 5 . 3 A | R . 8 . ' 5 . R . ' R . 8 . ' 5 . 3 A | R . 8 . ' 5 8 R . ' R . x . ' 5 . b7 A | R . 8 . ' 5 . R . ' 8 5 5 . ' 6 . b7 A |
bassVel: 8 . 7 . ' 8 . 7 . ' 8 . 7 . ' 8 . 7 6 | 8 . 7 . ' 8 . 7 . ' 8 . 7 . ' 8 . 7 6 | 8 . 7 3 ' 8 . 7 . ' 8 . 7 . ' 8 6 7 6 | 8 . 7 . ' 8 . 7 . ' 8 . 7 . ' 8 6 7 6 | 8 . 7 . ' 8 . 7 . ' 8 . 7 . ' 8 . 7 6 | 8 . 7 . ' 8 . 7 . ' 8 . 7 . ' 8 . 7 6 | 8 . 7 . ' 8 6 7 . ' 8 . 3 . ' 8 . 7 6 | 8 . 7 . ' 8 . 7 . ' 8 6 7 . ' 8 . 7 6 |```
Chorus lifts over verse with 8th-note octave motion on every beat, a higher register and a chromatic close; bar 3 adds a ghost and a sixth, bar 4 turns the last beat into a fifth-sixth lift, bar 7 adds an octave on the 'e' of 2 and replaces the octave on the 'e' of 3 with a ghost, and bar 8 runs octave-fifth-sixth-flat seventh-approach.

## 2. stax-southern-soul

```pattern
style: stax-southern-soul
card: Soul-RnB/Bass/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 28..48
bass    : | R ~ ~ . ' . . 5 ~ ' R ~ ~ . ' . ~ b7 ~ |
bassVel : | 7 . . . ' . . 6 . ' 7 . . . ' . . 6 . |
```
Duck Dunn anchor: root on 1, a short fifth on the 'and' of 2, root on 3, then a low flat seventh and a sustain. Two notes per bar do most of the work.

```pattern
style: stax-southern-soul
card: Soul-RnB/Bass/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 28..48
bass    : | R ~ ~ . ' . . 5 ~ ' R ~ 5 . ' . ~ 6 ~ |
bassVel : | 7 . . . ' . . 6 . ' 7 . 6 . ' . . 6 . |
```
Varies verseCell1 in 2 steps: a fifth appears on the 'and' of 3 and the flat seventh becomes a sixth.

```pattern
style: stax-southern-soul
card: Soul-RnB/Bass/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 28..48
bass    : | R ~ ~ . ' . . 5 ~ ' 5 ~ 6 ~ ' b7 ~ A ~ |
bassVel : | 7 . . . ' . . 6 . ' 7 . 6 . ' 7 . 6 . |
```
Keeps the deep root-fifth motion in beats 1 and 2, then walks 5-6-b7-A in the last two beats.

```pattern
style: stax-southern-soul
card: Soul-RnB/Bass/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
progression: | Cm7 | F7 | Bbmaj7 | Ebmaj7 | Cm7 | F7 | Gm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..48
bass: R ~ ~ . ' . . 5 ~ ' R ~ ~ . ' . ~ b7 ~ | R ~ ~ . ' . . 5 ~ ' R ~ ~ . ' . ~ b7 ~ | R ~ ~ . ' . . 5 ~ ' R ~ 5 . ' . ~ 6 ~ | R ~ ~ . ' . . 5 ~ ' R ~ ~ . ' 5 ~ 7 A | R ~ ~ . ' . . 5 ~ ' R ~ ~ . ' . ~ b7 ~ | R ~ ~ . ' . . 5 ~ ' R ~ ~ . ' . ~ b7 ~ | R ~ ~ . ' . . 6 ~ ' R ~ ~ . ' . 4 b7 ~ | R ~ ~ . ' . . 5 ~ ' 5 ~ 6 ~ ' b7 ~ A ~ |
bassVel : | 7 . . . ' . . 6 . ' 7 . . . ' . . 6 . | 7 . . . ' . . 6 . ' 7 . . . ' . . 6 . | 7 . . . ' . . 6 . ' 7 . 6 . ' . . 6 . | 7 . . . ' . . 6 . ' 7 . . . ' 7 . 6 5 | 7 . . . ' . . 6 . ' 7 . . . ' . . 6 . | 7 . . . ' . . 6 . ' 7 . . . ' . . 6 . | 7 . . . ' . . 6 . ' 7 . . . ' . 5 6 . | 7 . . . ' . . 6 . ' 7 . 6 . ' 7 . 6 . |```
Bars 1, 2, 5 and 6 hold the two-note anchor; bar 3 adds a fifth on the '&' of 3 and turns the flat seventh into a sixth; bar 4 turns beat 4 into a fifth, flat seventh and approach; bar 7 moves the fifth on the '&' of 2 to a sixth and adds a low fourth on the 'e' of 4; bar 8 opens into a two-beat 5-6-b7-A climb.

```pattern
style: stax-southern-soul
card: Soul-RnB/Bass/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
progression: | Bbmaj7 | Gm7 | Cm7 | F7 | Ebmaj7 | Bb/D | Cm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..48
bass: R ~ ~ . ' . . 5 ~ ' R ~ 8 ~ ' . 6 3 ~ | R ~ ~ . ' . . 5 ~ ' R ~ 8 ~ ' . 6 3 ~ | R ~ ~ . ' . . 5 ~ ' R ~ 8 x ' . 6 6 ~ | R ~ ~ . ' . . 5 ~ ' R ~ 8 ~ ' 8 ~ b7 A | R ~ ~ . ' . . 5 ~ ' R ~ 8 ~ ' . 6 3 ~ | R ~ ~ . ' . . 5 ~ ' R ~ 8 ~ ' . 6 3 ~ | R ~ ~ . ' . . 6 ~ ' R ~ 8 ~ ' . 6 6 ~ | R ~ ~ . ' . . 5 ~ ' 8 ~ 6 ~ ' b7 ~ A ~ |
bassVel: 8 . . . ' . . 7 . ' 8 . 7 . ' . 6 7 . | 8 . . . ' . . 7 . ' 8 . 7 . ' . 6 7 . | 8 . . . ' . . 7 . ' 8 . 7 3 ' . 6 7 . | 8 . . . ' . . 7 . ' 8 . 7 . ' 8 . 7 6 | 8 . . . ' . . 7 . ' 8 . 7 . ' . 6 7 . | 8 . . . ' . . 7 . ' 8 . 7 . ' . 6 7 . | 8 . . . ' . . 7 . ' 8 . 7 . ' . 6 7 . | 8 . . . ' . . 7 . ' 8 . 7 . ' 8 . 7 . |```
Chorus lifts over verse with the same deep figure played harder and slightly higher, plus an octave on the 'e' of 3; bar 3 adds a ghost and a sixth, bar 4 turns beat 4 into an octave-sixth-flat seventh-approach lift, bar 7 moves the fifth on the '&' of 2 to a sixth and the flat seventh to a sixth, and bar 8 climbs 5-6-b7-A.

## 3. philly-soul

```pattern
style: philly-soul
card: Soul-RnB/Bass/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-118
register: MIDI 28..55
bass    : | R . 8 . ' 5 . R . ' 8 . 5 . ' 6 . b7 . |
bassVel : | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . |
```
Philly bass anchor: continuous 8ths with octave leaps, root on 1, octave on the 'and' of 1, fifth on 2, root on the 'and' of 2, octave on 3, then a sixth and flat seventh into the next bar.

```pattern
style: philly-soul
card: Soul-RnB/Bass/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-118
register: MIDI 28..55
bass    : | R . 8 . ' 5 . R . ' 8 . 8 . ' 6 . 6 . |
bassVel : | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . |
```
Varies verseCell1 in 2 steps: the fifth on the 'and' of 3 rises to the octave and the flat seventh becomes a sixth.

```pattern
style: philly-soul
card: Soul-RnB/Bass/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-118
register: MIDI 28..55
bass    : | R . 8 . ' 5 . R . ' 8 . 5 . ' 6 . b7 A |
bassVel : | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 7 . 6 5 |
```
Keeps the octave flow in beats 1 and 2, then walks up through the octave, fifth, sixth and flat seventh, ending on an approach.

## 4. soul-ballad

```pattern
style: soul-ballad
card: Soul-RnB/Bass/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-74
register: MIDI 28..45
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ A ~ |
bassVel : | 6 . . . ' . . . . ' 6 . . . ' . . 5 . |
```
Ballad anchor: a whole-note root on 1, a fifth on 3, and a single chromatic approach at the end of the bar. Long decay, no motion in between.

```pattern
style: soul-ballad
card: Soul-RnB/Bass/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-74
register: MIDI 28..45
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ 6 b7 |
bassVel : | 6 . . . ' . . . . ' 6 . . . ' . . 5 4 |
```
Varies verseCell1 in 2 steps: the approach becomes a sixth and the sustain after it becomes a flat seventh.

```pattern
style: soul-ballad
card: Soul-RnB/Bass/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-74
register: MIDI 28..45
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ 6 ~ ' b7 ~ A ~ |
bassVel : | 6 . . . ' . . . . ' 6 . 5 . ' 6 . 5 . |
```
Holds the root through beats 1 and 2, then moves to the fifth, sixth, flat seventh and approach in the last two beats.

## 5. new-jack-swing

```pattern
style: new-jack-swing
card: Soul-RnB/Bass/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
register: MIDI 28..55
bass    : | R ~ . 8 . x ' . . . R . 5 ' 5 ~ . 8 . . ' . . . R . 5 |
bassVel : | 7 . . 5 . 2 ' . . . 5 . 5 ' 7 . . 5 . . ' . . . 5 . 5 |
```
New jack swing anchor: root on 1, an octave on the '&' of 1, a ghost on the 'a' of 1, a root on the '&' of 2, a fifth on the 'a' of 2, a fifth on beat 3, an octave on the '&' of 3, then a root and fifth on the '&' and 'a' of 4.

```pattern
style: new-jack-swing
card: Soul-RnB/Bass/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
register: MIDI 28..55
bass    : | R ~ . 8 . 8 ' . . . R . 5 ' 5 ~ . 8 . . ' . . . R . 6 |
bassVel : | 7 . . 5 . 5 ' . . . 5 . 5 ' 7 . . 5 . . ' . . . 5 . 5 |
```
Varies verseCell1 in 2 steps: the ghost on the 'a' of 1 becomes an octave and the fifth on the 'a' of 4 becomes a sixth.

```pattern
style: new-jack-swing
card: Soul-RnB/Bass/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
register: MIDI 28..55
bass    : | R ~ . 8 . x ' . . . R . 5 ' 5 ~ . 8 . . ' . b7 . A ~ ~ |
bassVel : | 7 . . 5 . 2 ' . . . 5 . 5 ' 7 . . 5 . . ' . 5 . 5 . . |
```
Keeps the swung root-octave pattern through beat 2, then turns around with a fifth, octave, flat seventh and chromatic approach across beats 3 and 4.

## 6. 90s-rnb

```pattern
style: 90s-rnb
card: Soul-RnB/Bass/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
register: MIDI 28..50
bass    : | R ~ ~ . ' . . 5 ~ ' R ~ 8 ~ ' . 5 . b7 |
bassVel : | 7 . . . ' . . 6 . ' 7 . 6 . ' . 5 . 5 |
```
Programmed 90s anchor: root on 1, a fifth on the '&' of 2, root on 3, an octave on the 'e' of 3, and a fifth into a flat seventh in beat 4. Long notes, soft attack.

```pattern
style: 90s-rnb
card: Soul-RnB/Bass/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
register: MIDI 28..50
bass    : | R ~ ~ . ' . . 5 ~ ' R ~ 5 ~ ' . 5 . 6 |
bassVel : | 7 . . . ' . . 6 . ' 7 . 6 . ' . 5 . 5 |
```
Varies verseCell1 in 2 steps: the octave on the 'e' of 3 drops to the fifth and the flat seventh becomes a sixth.

```pattern
style: 90s-rnb
card: Soul-RnB/Bass/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
register: MIDI 28..50
bass    : | R ~ ~ . ' . . 5 ~ ' 8 ~ 5 ~ ' b7 ~ A ~ |
bassVel : | 7 . . . ' . . 6 . ' 7 . 6 . ' 7 . 6 . |
```
Holds the smooth root-fifth motion in beats 1 and 2, then lifts through the octave, fifth, flat seventh and approach in the last two beats.

## 7. neo-soul (Kantus id: `neoSoul`)

```pattern
style: neoSoul
card: Soul-RnB/Bass/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
register: MIDI 28..52
bass    : | R ~ . 5 ' ~ . 8 . ' 5 ~ . R ' . b7 . A |
bassVel : | 7 . . 5 ' . . 6 . ' 7 . . 5 ' . 5 . 5 |
```
Neo-soul anchor: root on 1, a fifth on the 'a' of 1, an octave on the '&' of 2, a fifth on 3, a root on the 'a' of 3, and a flat seventh and approach in beat 4. Holes and slides, not density.

```pattern
style: neoSoul
card: Soul-RnB/Bass/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
register: MIDI 28..52
bass    : | R ~ . 5 ' ~ . R . ' 5 ~ . R ' . 6 . A |
bassVel : | 7 . . 5 ' . . 6 . ' 7 . . 5 ' . 5 . 5 |
```
Varies verseCell1 in 2 steps: the octave on the '&' of 2 becomes a root and the flat seventh becomes a sixth.

```pattern
style: neoSoul
card: Soul-RnB/Bass/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
register: MIDI 28..52
bass    : | R ~ . 5 ' ~ . 8 . ' 5 ~ 6 ~ ' b7 ~ A ~ |
bassVel : | 7 . . 5 ' . . 6 . ' 7 . 6 . ' 7 . 6 . |
```
Keeps the late root-fifth figure in beats 1 and 2, then answers with a fifth, sixth, flat seventh and chromatic approach in the last two beats.

```pattern
style: neoSoul
card: Soul-RnB/Bass/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
progression: | Cm7 | F7 | Bbmaj7 | Ebmaj7 | Cm7 | F7 | Gm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..52
bass    : | R ~ . 5 ' ~ . 8 . ' 5 ~ . R ' . b7 . A | R ~ . 5 ' ~ . 8 . ' 5 ~ . R ' . b7 . A | R ~ . 5 ' ~ . R . ' 5 ~ . R ' . 6 . A | R ~ . 5 ' ~ . 8 . ' 5 ~ . R ' 5 . 6 A | R ~ . 5 ' ~ . 8 . ' 5 ~ . R ' . b7 . A | R ~ . 5 ' ~ . 8 . ' 5 ~ . R ' . b7 . A | R ~ . 8 ' ~ . 8 . ' 5 ~ 6 R ' . b7 . A | R ~ . 5 ' ~ . 8 . ' 8 . 5 . ' 6 . b7 A |
bassVel : | 7 . . 5 ' . . 6 . ' 7 . . 5 ' . 5 . 5 | 7 . . 5 ' . . 6 . ' 7 . . 5 ' . 5 . 5 | 7 . . 5 ' . . 6 . ' 7 . . 5 ' . 5 . 5 | 7 . . 5 ' . . 6 . ' 7 . . 5 ' 7 . 6 5 | 7 . . 5 ' . . 6 . ' 7 . . 5 ' . 5 . 5 | 7 . . 5 ' . . 6 . ' 7 . . 5 ' . 5 . 5 | 7 . . 5 ' . . 6 . ' 7 . 6 5 ' . 5 . 5 | 7 . . 5 ' . . 6 . ' 7 . 6 . ' 7 . 6 5 |```
Bars 1, 2, 5 and 6 keep the late, unhurried anchor; bar 3 adds a fifth on the 'a' of 3 and a flat seventh; bar 4 lifts through a fifth and sixth in beat 4; bar 7 moves the 'a' of 1 to the octave and adds a sixth on the '&' of 3; bar 8 runs octave-fifth-sixth-flat seventh-approach.

```pattern
style: neoSoul
card: Soul-RnB/Bass/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
progression: | Bbmaj7 | Gm7 | Cm7 | F7 | Ebmaj7 | Bb/D | Cm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..52
bass: R ~ 8 . ' . 5 . R ' 8 ~ . R ' . 3 6 A | R ~ 8 . ' . 5 . R ' 8 ~ . R ' . 3 6 A | R ~ 8 . ' x 5 . R ' 8 ~ . R ' 5 b7 6 A | R ~ 8 . ' . 5 . R ' 8 ~ . R ' 6 . b7 A | R ~ 8 . ' . 5 . R ' 8 ~ . R ' . 3 6 A | R ~ 8 . ' . 5 . R ' 8 ~ . R ' . 3 6 A | R ~ 8 . ' . 5 8 R ' 8 ~ . 5 ' . b7 6 A | R ~ 8 . ' . 5 . R ' 8 . 5 . ' 6 . b7 A |
bassVel: 8 . 7 . ' . 6 . 6 ' 8 . . 6 ' . 6 7 6 | 8 . 7 . ' . 6 . 6 ' 8 . . 6 ' . 6 7 6 | 8 . 7 . ' 3 6 . 6 ' 8 . . 6 ' 8 6 7 6 | 8 . 7 . ' . 6 . 6 ' 8 . . 6 ' 8 . 7 6 | 8 . 7 . ' . 6 . 6 ' 8 . . 6 ' . 6 7 6 | 8 . 7 . ' . 6 . 6 ' 8 . . 6 ' . 6 7 6 | 8 . 7 . ' . 6 7 6 ' 8 . . 6 ' . 6 7 6 | 8 . 7 . ' . 6 . 6 ' 8 . 7 . ' 8 . 7 6 |```
Chorus lifts over verse with a higher octave, more notes in beat 2 and a busier last beat; bar 3 adds a ghost and a fifth, bar 4 turns the last beat into a sixth-flat seventh lift, bar 7 adds an octave on the '&' of 2 and a fifth on the 'a' of 3, and bar 8 runs octave-fifth-sixth-flat seventh.

## 8. contemporary-rnb

```pattern
style: contemporary-rnb
card: Soul-RnB/Bass/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-88
register: MIDI 28..43
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ 5 ~ ' ~ ~ ~ x |
bassVel : | 6 . . . ' . . . . ' . . 5 . ' . . . 2 |
```
Contemporary anchor: a whole-note root with a slide to the fifth on the '&' of 3 and a dead note at the end of the bar. Two notes and a lot of sub.

```pattern
style: contemporary-rnb
card: Soul-RnB/Bass/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-88
register: MIDI 28..43
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ 5 6 ' ~ ~ 8 x |
bassVel : | 6 . . . ' . . . . ' . . 5 4 ' . . 5 2 |
```
Varies verseCell1 in 2 steps: the fifth on the '&' of 3 rises to the octave and a sixth appears on the 'a' of 3.

```pattern
style: contemporary-rnb
card: Soul-RnB/Bass/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-88
register: MIDI 28..43
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ 5 ~ ' ~ ~ A ~ |
bassVel : | 6 . . . ' . . . . ' . . 5 . ' . . 5 . |
```
Holds the sub through beats 1 and 2, then slides to the fifth, sixth and a chromatic approach in the last two beats.
