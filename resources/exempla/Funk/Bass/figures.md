# Funk / Bass: Pattern Figures

Structure-only idiomatic bass figures for all seven Funk styles. Timing and velocity feel come from recorded performances (see `_datasets/`).

## 1. 70s-funk (Kantus id: `funkSlap`)

```pattern
style: funkSlap
card: Funk/Bass/70s-funk
genre: Funk
subgenre: 70s-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-110
register: MIDI 28..52
bass          : | R ~ x . ' . . 8 . ' R ~ x . ' . . 5 . |
bassVel       : | 9 . 4 . ' . . 7 . ' 8 . 4 . ' . . 6 . |
```
Main 70s funk bass cell: root on the One, dead note on the 'and' of 1, octave on the 'and' of 2, root on beat 3, dead note on the 'and' of 3, fifth on the 'and' of 4; the line answers the kick and leaves beats 2 and 4 open.

```pattern
style: funkSlap
card: Funk/Bass/70s-funk
genre: Funk
subgenre: 70s-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-110
register: MIDI 28..52
bass          : | R ~ x . ' . . 8 . ' R ~ 8 . ' . . b7 . |
bassVel       : | 9 . 4 . ' . . 7 . ' 8 . 5 . ' . . 6 . |
```
Varies verseCell1 in 2 steps: moves the answer note and one passing tone, leaving the One untouched.

```pattern
style: funkSlap
card: Funk/Bass/70s-funk
genre: Funk
subgenre: 70s-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-110
register: MIDI 28..52
bass          : | R ~ x . ' . . 8 . ' R . 5 . ' b7 . 6 A |
bassVel       : | 9 . 4 . ' . . 7 . ' 8 . 7 . ' 6 . 6 7 |
```
Keeps the groove in beats 1 and 2, then turns in the last 2 beats with a 5, flat seventh, sixth and chromatic approach into the next root.

```pattern
style: funkSlap
card: Funk/Bass/70s-funk
genre: Funk
subgenre: 70s-funk
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | Em9 | Em9 | Em9 | Em9 | A13 | A13 | Em9 | B7#9 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..52
bass          : | R ~ x . ' . . 8 . ' R ~ x . ' . . 5 . | R ~ x . ' . . 8 . ' R ~ x . ' . . 5 . | R ~ 5 . ' . . 8 . ' R ~ 8 . ' . . 5 . | R ~ x . ' . . 8 . ' R ~ x . ' 5 6 b7 A | R ~ x . ' . . 8 . ' R ~ x . ' . . 5 . | R ~ x . ' . . 8 . ' R ~ x . ' . . 5 . | R ~ x . ' 5 . 8 8 ' R ~ x . ' . . 5 . | R ~ x . ' . . 8 . ' R 5 6 b7 ' 8 . 6 A |
bassVel       : | 9 . 4 . ' . . 7 . ' 8 . 4 . ' . . 6 . | 9 . 4 . ' . . 7 . ' 8 . 4 . ' . . 6 . | 9 . 6 . ' . . 7 . ' 8 . 5 . ' . . 6 . | 9 . 4 . ' . . 7 . ' 8 . 4 . ' 7 6 6 7 | 9 . 4 . ' . . 7 . ' 8 . 4 . ' . . 6 . | 9 . 4 . ' . . 7 . ' 8 . 4 . ' . . 6 . | 9 . 4 . ' 6 . 7 6 ' 8 . 4 . ' . . 6 . | 9 . 4 . ' . . 7 . ' 8 6 6 7 ' 7 . 6 8 |```
Bars 1, 2, 5 and 6 are the identical anchor; bar 3 moves the dead note to a fifth and the second dead note to the octave (2 steps); bar 4 turns in its last beat with 5-6-b7-A (4 steps); bar 7 adds a fifth on beat 2 and an octave on the 'a' of 2 (2 steps); bar 8 runs 5-6-b7-8-5-6-A (6 steps) into the chorus.

```pattern
style: funkSlap
card: Funk/Bass/70s-funk
genre: Funk
subgenre: 70s-funk
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | Em9 | A13 | Em9 | A13 | Em9 | A13 | B7#9 | B7#9 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..55
bass          : | R ~ x 8 ' . 5 . x ' R ~ x 8 ' . b7 5 x | R ~ x 8 ' . 5 . x ' R ~ x 8 ' . b7 5 x | R ~ x 8 ' . 8 . x ' R ~ x 8 ' . 6 5 x | R ~ x 8 ' . 5 . x ' R ~ x 8 ' 5 6 b7 A | R ~ x 8 ' . 5 . x ' R ~ x 8 ' . b7 5 x | R ~ x 8 ' . 5 . x ' R ~ x 8 ' . b7 5 x | R ~ 5 8 ' . 5 . 8 ' R ~ x 8 ' . b7 5 x | R ~ x 8 ' . 5 . x ' R 5 6 b7 ' 8 5 6 A |
bassVel       : | 9 . 4 6 ' . 6 . 4 ' 9 . 4 7 ' . 6 5 4 | 9 . 4 6 ' . 6 . 4 ' 9 . 4 7 ' . 6 5 4 | 9 . 4 6 ' . 6 . 4 ' 9 . 4 7 ' . 6 5 4 | 9 . 4 6 ' . 6 . 4 ' 9 . 4 7 ' 7 6 7 8 | 9 . 4 6 ' . 6 . 4 ' 9 . 4 7 ' . 6 5 4 | 9 . 4 6 ' . 6 . 4 ' 9 . 4 7 ' . 6 5 4 | 9 . 5 6 ' . 6 . 6 ' 9 . 4 7 ' . 6 5 4 | 9 . 4 6 ' . 6 . 4 ' 9 6 6 7 ' 7 6 6 8 |```
Chorus lifts over verse8 with octave pops on the 'a' of 1, more attacks and higher velocity; bar 3 moves the fifth to the octave and the flat seventh to the sixth (2 steps); bar 4 turns in its last beat with 5-6-b7-A (4 steps); bar 7 adds a fifth on the 'and' of 1 and an octave on the 'a' of 2 (2 steps); bar 8 runs 5-6-b7-8-5-6-A (7 steps) into the next section.


## 2. p-funk

```pattern
style: p-funk
card: Funk/Bass/p-funk
genre: Funk
subgenre: p-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-108
register: MIDI 28..52
bass          : | R ~ ~ x ' . . 8 ~ ' R ~ ~ . ' b7 5 ~ . |
bassVel       : | 9 . . 3 ' . . 6 . ' 8 . . . ' 5 6 . . |
```
Laid-back P-Funk cell: long root on the One, dead note on the 'a' of 1, octave on the 'and' of 2, root on beat 3, flat seventh and fifth at the end of the bar, with wide space.

```pattern
style: p-funk
card: Funk/Bass/p-funk
genre: Funk
subgenre: p-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-108
register: MIDI 28..52
bass          : | R ~ ~ x ' . . b7 ~ ' R ~ ~ . ' 6 5 ~ . |
bassVel       : | 9 . . 3 ' . . 6 . ' 8 . . . ' 5 6 . . |
```
Varies verseCell1 in 2 steps: moves the answer note and one passing tone, leaving the One untouched.

```pattern
style: p-funk
card: Funk/Bass/p-funk
genre: Funk
subgenre: p-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-108
register: MIDI 28..52
bass          : | R ~ ~ x ' . . 8 ~ ' R . 5 . ' b7 . 6 A |
bassVel       : | 9 . . 3 ' . . 6 . ' 8 . 7 . ' 6 . 6 7 |
```
Keeps the groove in beats 1 and 2, then turns in the last 2 beats with a 5, flat seventh, sixth and chromatic approach into the next root.


## 3. minneapolis-funk

```pattern
style: minneapolis-funk
card: Funk/Bass/minneapolis-funk
genre: Funk
subgenre: minneapolis-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 28..52
bass          : | R ~ x 8 ' . . 5 x ' R ~ x 8 ' . b7 5 x |
bassVel       : | 9 . 4 5 ' . . 5 3 ' 8 . 4 6 ' . 5 4 3 |
```
Clipped Minneapolis cell: root on the One, dead notes and octave pops through beat 2, root on beat 3, octave on the 'a' of 3, flat seventh and fifth in beat 4.

```pattern
style: minneapolis-funk
card: Funk/Bass/minneapolis-funk
genre: Funk
subgenre: minneapolis-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 28..52
bass          : | R ~ x 8 ' . . 5 8 ' R ~ x 8 ' . 6 b7 x |
bassVel       : | 9 . 4 5 ' . . 5 5 ' 8 . 4 6 ' . 5 5 3 |
```
Varies verseCell1 in 2 steps: moves the answer note and one passing tone, leaving the One untouched.

```pattern
style: minneapolis-funk
card: Funk/Bass/minneapolis-funk
genre: Funk
subgenre: minneapolis-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 28..52
bass          : | R ~ x 8 ' . . 5 x ' R . 5 . ' b7 . 6 A |
bassVel       : | 9 . 4 5 ' . . 5 3 ' 8 . 7 . ' 6 . 6 7 |
```
Keeps the groove in beats 1 and 2, then turns in the last 2 beats with a 5, flat seventh, sixth and chromatic approach into the next root.


## 4. funk-rock

```pattern
style: funk-rock
card: Funk/Bass/funk-rock
genre: Funk
subgenre: funk-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-126
register: MIDI 28..52
bass          : | R . R . ' 5 . R . ' R . 8 . ' 5 . R . |
bassVel       : | 9 . 6 . ' 6 . 6 . ' 9 . 7 . ' 6 . 6 . |
```
Driving funk-rock cell: root on the One, fifth on 2, root on the 'and' of 2, root on beat 3, octave on the 'and' of 3, fifth on beat 4 and root on the 'and' of 4.

```pattern
style: funk-rock
card: Funk/Bass/funk-rock
genre: Funk
subgenre: funk-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-126
register: MIDI 28..52
bass          : | R . R . ' 8 . R . ' R . 8 . ' b7 . R . |
bassVel       : | 9 . 6 . ' 6 . 6 . ' 9 . 7 . ' 6 . 6 . |
```
Varies verseCell1 in 2 steps: moves the answer note and one passing tone, leaving the One untouched.

```pattern
style: funk-rock
card: Funk/Bass/funk-rock
genre: Funk
subgenre: funk-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-126
register: MIDI 28..52
bass          : | R . R . ' 5 . R . ' R . 5 . ' b7 . 6 A |
bassVel       : | 9 . 6 . ' 6 . 6 . ' 8 . 7 . ' 6 . 6 7 |
```
Keeps the groove in beats 1 and 2, then turns in the last 2 beats with a 5, flat seventh, sixth and chromatic approach into the next root.


## 5. go-go

```pattern
style: go-go
card: Funk/Bass/go-go
genre: Funk
subgenre: go-go
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 94-106
register: MIDI 28..52
bass          : | R . x 8 . . ' R . . 8 . . ' R . x 5 . . ' R . . 8 . . |
bassVel       : | 9 . 3 6 . . ' 7 . . 6 . . ' 8 . 3 6 . . ' 7 . . 6 . . |
```
Swung go-go cell: root on each beat, a dead note and octave in beat 1, octave answers in beat 2 and beat 3, and a fifth in beat 4, all placed on the triplet grid.

```pattern
style: go-go
card: Funk/Bass/go-go
genre: Funk
subgenre: go-go
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 94-106
register: MIDI 28..52
bass          : | R . x 8 . . ' R . . 8 . . ' R . x 8 . . ' R . 5 8 . . |
bassVel       : | 9 . 3 6 . . ' 7 . . 6 . . ' 8 . 3 7 . . ' 7 . 6 6 . . |
```
Varies verseCell1 in 2 steps: moves the answer note and one passing tone, leaving the One untouched.

```pattern
style: go-go
card: Funk/Bass/go-go
genre: Funk
subgenre: go-go
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 94-106
register: MIDI 28..52
bass          : | R . x 8 . . ' R . . 8 . . ' R . 5 6 . . ' b7 . 8 5 . A |
bassVel       : | 9 . 3 6 . . ' 7 . . 6 . . ' 8 . 6 6 . . ' 6 . 7 5 . 7 |
```
Keeps the groove in beats 1 and 2, then turns in the last 2 beats with a 5, flat seventh, sixth and chromatic approach into the next root.


## 6. jazz-funk

```pattern
style: jazz-funk
card: Funk/Bass/jazz-funk
genre: Funk
subgenre: jazz-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-116
register: MIDI 28..52
bass          : | R . 5 . ' 9 . b7 . ' R . 3 . ' 5 . 8 . |
bassVel       : | 8 . 5 . ' 6 . 5 . ' 8 . 5 . ' 6 . 6 . |
```
Melodic jazz-funk cell: root, fifth, ninth, flat seventh, third, fifth and octave across the bar, locked to the kick but moving through the chord.

```pattern
style: jazz-funk
card: Funk/Bass/jazz-funk
genre: Funk
subgenre: jazz-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-116
register: MIDI 28..52
bass          : | R . 5 . ' 9 . 6 . ' R . 3 . ' b7 . 8 . |
bassVel       : | 8 . 5 . ' 6 . 5 . ' 8 . 5 . ' 6 . 6 . |
```
Varies verseCell1 in 2 steps: moves the answer note and one passing tone, leaving the One untouched.

```pattern
style: jazz-funk
card: Funk/Bass/jazz-funk
genre: Funk
subgenre: jazz-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-116
register: MIDI 28..52
bass          : | R . 5 . ' 9 . b7 . ' R . 5 . ' b7 . 6 A |
bassVel       : | 8 . 5 . ' 6 . 5 . ' 8 . 7 . ' 6 . 6 7 |
```
Keeps the groove in beats 1 and 2, then turns in the last 2 beats with a 5, flat seventh, sixth and chromatic approach into the next root.


## 7. boogie

```pattern
style: boogie
card: Funk/Bass/boogie
genre: Funk
subgenre: boogie
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-118
register: MIDI 28..52
bass          : | R . 8 . ' R . 8 . ' R . 8 . ' 5 . 8 . |
bassVel       : | 9 . 7 . ' 8 . 7 . ' 8 . 7 . ' 6 . 6 . |
```
Octave boogie cell: root on the One, octave on the 'and' of 1, root on beat 2, octave on the 'and' of 2, repeated through beat 3, fifth and octave in beat 4.

```pattern
style: boogie
card: Funk/Bass/boogie
genre: Funk
subgenre: boogie
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-118
register: MIDI 28..52
bass          : | R . 8 . ' R . 8 . ' R . 8 . ' b7 . 5 . |
bassVel       : | 9 . 7 . ' 8 . 7 . ' 8 . 7 . ' 6 . 6 . |
```
Varies verseCell1 in 2 steps: moves the answer note and one passing tone, leaving the One untouched.

```pattern
style: boogie
card: Funk/Bass/boogie
genre: Funk
subgenre: boogie
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-118
register: MIDI 28..52
bass          : | R . 8 . ' R . 8 . ' R . 5 . ' b7 . 6 A |
bassVel       : | 9 . 7 . ' 8 . 7 . ' 8 . 7 . ' 6 . 6 7 |
```
Keeps the groove in beats 1 and 2, then turns in the last 2 beats with a 5, flat seventh, sixth and chromatic approach into the next root.

