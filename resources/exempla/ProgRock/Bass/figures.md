# ProgRock / Bass: Pattern Figures

Structure-only idiomatic bass figures for the six ProgRock styles. Real timing and velocity feel come from recorded performances (see `_datasets/`). Bass roots and fifths sit on the meter's group boundaries so the odd grouping is felt, not counted.

```pattern
style: indiePick
card: ProgRock/Bass/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: verseCell1
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 104-124
register: MIDI 28..55
bass    : | R ~ ~ ~ . . . . R ~ ~ ~ ' R ~ ~ ~ . . 5 ~ |
bassVel : | 8 . . . . . . . 7 . . . ' 8 . . . . . 6 . |
```
One-bar 5/4 bass anchor: root on beat 1, beat 3 (step 9) and the 2-group start (step 13), with a fifth pickup on the last beat, so the bass shares the kick's 3+2 accent map.

```pattern
style: indiePick
card: ProgRock/Bass/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: verseCell2
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 104-124
register: MIDI 28..55
bass    : | R ~ ~ ~ . . . . R ~ 8 ~ ' R ~ ~ ~ . . b7 ~ |
bassVel : | 8 . . . . . . . 7 . 6 . ' 8 . . . . . 7 . |
```
Varies verseCell1 in 2 steps: adds an octave pop on the 'and' of 3 and turns the last beat into a b7, leaning into the next bar.

```pattern
style: indiePick
card: ProgRock/Bass/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: turnaround
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 104-124
register: MIDI 28..55
bass    : | R ~ ~ ~ ~ ~ ~ ~ R ~ ~ ~ ' R . 5 . b7 . A . |
bassVel : | 8 . . . . . . . 7 . . . ' 8 . 7 . 6 . 7 . |
```
Holds the group-start roots through beats 1 to 3, then walks R-5-b7-A across the last two beats into the next section.

```pattern
style: indiePick
card: ProgRock/Bass/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: verse8
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 108-118
progression: | Am | F | C | G | Am | Dm7 | F | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..55
bass    : | R ~ ~ ~ . . . . R ~ ~ ~ ' R ~ ~ ~ . . 5 ~ | R ~ ~ ~ . . . . R ~ ~ ~ ' R ~ ~ ~ . . 5 ~ | R ~ ~ ~ . . . . R ~ 8 . ' R ~ ~ ~ . . b7 ~ | R ~ ~ ~ . . . . R ~ ~ ~ ' R ~ ~ ~ 5 . b7 . | R ~ ~ ~ . . . . R ~ ~ ~ ' R ~ ~ ~ . . 5 ~ | R ~ ~ ~ . . . . R ~ ~ ~ ' R ~ ~ ~ . . 5 ~ | R ~ ~ ~ . . 5 . R ~ ~ ~ ' R ~ ~ ~ . . 5 ~ | R ~ ~ ~ . . . . R ~ . . ' R . 5 . b7 . A . |
bassVel : | 8 . . . . . . . 7 . . . ' 8 . . . . . 6 . | 8 . . . . . . . 7 . . . ' 8 . . . . . 6 . | 8 . . . . . . . 7 . 6 . ' 8 . . . . . 7 . | 8 . . . . . . . 7 . . . ' 8 . . . 7 . 7 . | 8 . . . . . . . 7 . . . ' 8 . . . . . 6 . | 8 . . . . . . . 7 . . . ' 8 . . . . . 6 . | 8 . . . . . 5 . 7 . . . ' 8 . . . . . 6 . | 9 . . . . . . . 7 . . . ' 9 . 8 . 8 . 8 . |```
Bars 1, 2, 5 and 6 hold the 3+2 anchor; bar 3 adds an octave pop on the 'and' of 3 and a b7 on the last beat (3 steps); bar 4 answers with a fifth and b7 inside its last beat (3 steps); bar 7 adds a fifth pickup on the 'and' of 2 (1 step); bar 8 walks R-5-b7-A into the chorus (8 steps).

```pattern
style: indiePick
card: ProgRock/Bass/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: chorus8
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 108-118
progression: | F | G | Am | Am | F | G | E7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..55
bass    : | R ~ ~ . 8 . . . R ~ ~ . ' R . 5 . 5 . . . | R ~ ~ . 8 . . . R ~ ~ . ' R . 5 . 5 . . . | R ~ ~ . 5 . . . R ~ ~ . ' R . 5 . b7 . . . | R ~ ~ . 8 . . . R ~ ~ . ' R . 5 . b7 . A . | R ~ ~ . 8 . . . R ~ ~ . ' R . 5 . 5 . . . | R ~ ~ . 8 . . . R ~ ~ . ' R . 5 . 5 . . . | R ~ ~ . 8 . 8 . R ~ ~ . ' R . 5 . 5 . . . | R ~ ~ . 8 . . . R ~ . . ' R . 5 . b7 . A 8 |
bassVel : | 9 . . . 6 . . . 8 . . . ' 9 . 7 . 7 . . . | 9 . . . 6 . . . 8 . . . ' 9 . 7 . 7 . . . | 9 . . . 6 . . . 8 . . . ' 9 . 7 . 7 . . . | 9 . . . 6 . . . 8 . . . ' 9 . 7 . 7 . 8 . | 9 . . . 6 . . . 8 . . . ' 9 . 7 . 7 . . . | 9 . . . 6 . . . 8 . . . ' 9 . 7 . 7 . . . | 9 . . . 6 . 5 . 8 . . . ' 9 . 7 . 7 . . . | 9 . . . 6 . . . 8 . . . ' 9 . 8 . 8 . 8 9 |```
Chorus8 lifts over verse8 with octave pops on beat 2, higher velocities and a fuller last beat; bar 3 drops the octave to the fifth and turns the last beat to b7 (2 steps), bar 4 adds a b7 and an A approach in the last beat (2 steps), bar 7 adds an octave on the 'and' of 2 (1 step), and bar 8 climbs R-5-b7-A-8 into the next section (4 steps).

```pattern
style: prog-7-8
card: ProgRock/Bass/prog-7-8
genre: ProgRock
subgenre: prog-7-8
part: verseCell1
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 112-138
register: MIDI 28..55
bass    : | R ~ ~ . ' R ~ ~ . ' R ~ ~ 8 . 5 |
bassVel : | 8 . . . ' 7 . . . ' 8 . . 6 . 6 |
```
One-bar 2+2+3 bass anchor: root on all three group starts (steps 1, 5 and 9), an octave inside the long group and a fifth on the last eighth, so the 3-group is the melodic turn.

```pattern
style: prog-7-8
card: ProgRock/Bass/prog-7-8
genre: ProgRock
subgenre: prog-7-8
part: verseCell2
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 112-138
register: MIDI 28..55
bass    : | R ~ ~ . ' R ~ b7 ~ ' R ~ ~ 8 . 5 |
bassVel : | 8 . . . ' 7 . 4 . ' 8 . . 6 . 6 |
```
Varies verseCell1 in 2 steps: inserts a short b7 inside the second group and holds the second root, making the long group lean forward.

```pattern
style: prog-7-8
card: ProgRock/Bass/prog-7-8
genre: ProgRock
subgenre: prog-7-8
part: turnaround
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 112-138
register: MIDI 28..55
bass    : | R ~ ~ . ' R ~ ~ . ' R . 5 . b7 A |
bassVel : | 8 . . . ' 7 . . . ' 8 . 7 . 6 7 |
```
Keeps the first two group roots, then turns the long group into 5-b7-A over its last two eighths and final sixteenth, pointing at the next downbeat.

```pattern
style: prog-7-4
card: ProgRock/Bass/prog-7-4
genre: ProgRock
subgenre: prog-7-4
part: verseCell1
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 92-112
register: MIDI 28..55
bass    : | R ~ ~ ~ . . . . R ~ ~ ~ . . . . ' R ~ ~ ~ 5 ~ . . R ~ . . |
bassVel : | 8 . . . . . . . 7 . . . . . . . ' 9 . . . 6 . . . 6 . . . |
```
One-bar 4+3 bass anchor: long roots on beat 1, beat 3 and beat 5 (the 3-group start), then a fifth and root answer inside the three-beat group.

```pattern
style: prog-7-4
card: ProgRock/Bass/prog-7-4
genre: ProgRock
subgenre: prog-7-4
part: verseCell2
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 92-112
register: MIDI 28..55
bass    : | R ~ ~ ~ . . . . R ~ ~ ~ 8 . . . ' R ~ ~ ~ b7 ~ . . R ~ . . |
bassVel : | 8 . . . . . . . 7 . . . 6 . . . ' 9 . . . 6 . . . 6 . . . |
```
Varies verseCell1 in 2 steps: adds an octave on beat 4 and changes the 3-group answer to b7, so the second half turns instead of repeating.

```pattern
style: prog-7-4
card: ProgRock/Bass/prog-7-4
genre: ProgRock
subgenre: prog-7-4
part: turnaround
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 92-112
register: MIDI 28..55
bass    : | R ~ ~ ~ ~ ~ ~ ~ R ~ ~ ~ ~ ~ ~ ~ ' R ~ ~ ~ 5 . b7 . A . R . |
bassVel : | 8 . . . . . . . 7 . . . . . . . ' 9 . . . 7 . 7 . 8 . 8 . |
```
Holds the 4-group roots, then walks 5-b7-A-R across the last two beats of the 3-group into the next section.

```pattern
style: prog-9-8
card: ProgRock/Bass/prog-9-8
genre: ProgRock
subgenre: prog-9-8
part: verseCell1
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 104-132
register: MIDI 28..55
bass    : | R ~ ~ . ' R ~ ~ . ' R ~ ~ . ' R ~ ~ . 5 ~ |
bassVel : | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . 6 . |
```
One-bar 2+2+2+3 bass anchor: root on all four group starts, then a fifth on the last eighth, so the short groups drive and the long group answers.

```pattern
style: prog-9-8
card: ProgRock/Bass/prog-9-8
genre: ProgRock
subgenre: prog-9-8
part: verseCell2
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 104-132
register: MIDI 28..55
bass    : | R ~ 8 . ' R ~ ~ . ' R ~ 5 . ' R ~ ~ . 5 ~ |
bassVel : | 8 . 5 . ' 7 . . . ' 8 . 6 . ' 7 . . . 6 . |
```
Varies verseCell1 in 2 steps: adds an octave inside the first group and a fifth inside the third, keeping every group start rooted.

```pattern
style: prog-9-8
card: ProgRock/Bass/prog-9-8
genre: ProgRock
subgenre: prog-9-8
part: turnaround
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 104-132
register: MIDI 28..55
bass    : | R ~ ~ . ' R ~ ~ . ' R ~ ~ . ' R . 5 . b7 A |
bassVel : | 8 . . . ' 7 . . . ' 8 . . . ' 7 . 6 . 7 7 |
```
Keeps the four group roots through group three, then walks 5-b7-A across the long group into the next bar.

```pattern
style: prog-11-8
card: ProgRock/Bass/prog-11-8
genre: ProgRock
subgenre: prog-11-8
part: verseCell1
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 100-128
register: MIDI 28..55
bass    : | R ~ ~ . ' R ~ ~ . ' R ~ ~ 5 . . ' R ~ ~ . ' R ~ ~ . |
bassVel : | 8 . . . ' 7 . . . ' 8 . . 6 . . ' 8 . . . ' 7 . . . |
```
One-bar 2+2+3+2+2 bass anchor: root on all five group starts, a fifth inside the long group, and a held root through the last pair, so the single long group is the only stretch with a melodic answer.

```pattern
style: prog-11-8
card: ProgRock/Bass/prog-11-8
genre: ProgRock
subgenre: prog-11-8
part: verseCell2
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 100-128
register: MIDI 28..55
bass    : | R ~ ~ . ' R ~ ~ . ' R ~ ~ b7 . . ' R ~ ~ . ' R ~ 8 . |
bassVel : | 8 . . . ' 7 . . . ' 8 . . 6 . . ' 8 . . . ' 7 . 7 . |
```
Varies verseCell1 in 2 steps: turns the long-group fifth into b7 and adds an octave on the final sixteenth, pushing into the next bar.

```pattern
style: prog-11-8
card: ProgRock/Bass/prog-11-8
genre: ProgRock
subgenre: prog-11-8
part: turnaround
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 100-128
register: MIDI 28..55
bass    : | R ~ ~ . ' R ~ ~ . ' R ~ ~ . . . ' R . . . ' 5 b7 A R |
bassVel : | 8 . . . ' 7 . . . ' 8 . . . . . ' 9 . . . ' 7 6 7 8 |
```
Keeps the first three group roots, then walks 5-b7-A-R across the last four steps into the next section.

```pattern
style: math-rock-mixed
card: ProgRock/Bass/math-rock-mixed
genre: ProgRock
subgenre: math-rock-mixed
part: verseCell1
meter: 4/4+7/8
grouping: 4+4+4+4+4+4+6
grid: 16th
tempo: 120-144
register: MIDI 28..55
bass    : | R ~ ~ . ' 5 . . . ' R ~ ~ . ' 5 . . . ' R ~ ~ . ' R ~ ~ . ' R ~ ~ . 5 . |
bassVel : | 8 . . . ' 6 . . . ' 8 . . . ' 6 . . . ' 8 . . . ' 7 . . . ' 8 . . . 6 . |
```
One written bar is a 4/4 bar then a 7/8 bar: root on each 4/4 group start, then root on 17, 21 and 25 with a fifth on the last eighth of the 7/8 bar, so the meter cycle is played by the bass as well as the drums.

```pattern
style: math-rock-mixed
card: ProgRock/Bass/math-rock-mixed
genre: ProgRock
subgenre: math-rock-mixed
part: verseCell2
meter: 4/4+7/8
grouping: 4+4+4+4+4+4+6
grid: 16th
tempo: 120-144
register: MIDI 28..55
bass    : | R ~ ~ . ' 3 . . . ' R ~ ~ . ' 5 . . . ' R ~ ~ . ' R ~ b7 . ' R ~ ~ . 5 . |
bassVel : | 8 . . . ' 6 . . . ' 8 . . . ' 6 . . . ' 8 . . . ' 7 . 5 . ' 8 . . . 6 . |
```
Varies verseCell1 in 2 steps: changes the second 4/4 group to a third and adds a b7 inside the second 7/8 group, tilting the cycle toward the next 4/4 bar.

```pattern
style: math-rock-mixed
card: ProgRock/Bass/math-rock-mixed
genre: ProgRock
subgenre: math-rock-mixed
part: turnaround
meter: 4/4+7/8
grouping: 4+4+4+4+4+4+6
grid: 16th
tempo: 120-144
register: MIDI 28..55
bass    : | R ~ ~ . ' 5 . . . ' R ~ ~ . ' . . . . ' R . . . ' R . . . ' R . 5 . b7 A |
bassVel : | 8 . . . ' 6 . . . ' 8 . . . ' . . . . ' 8 . . . ' 7 . . . ' 8 . 7 . 6 8 |
```
Keeps the 4/4 roots and the first 7/8 root, then walks 5-b7-A across the last four steps of the 7/8 bar into the next 4/4 downbeat.
