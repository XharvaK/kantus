# ProgRock / Guitar: Pattern Figures

Structure-only idiomatic rhythm-guitar figures for the six ProgRock styles. The six styles are split by meter: 5/4 as 12+8, 7/8 as 4+4+6, 7/4 as 16+12, 9/8 as 4+4+4+6, 11/8 as 4+4+6+4+4 and the 4/4+7/8 cycle. Chords are chord-relative; held chords use `~` on every held step so the strum length is visible. Real timing and velocity curves come from recordings, not from these grids.

```pattern
style: prog-5-4
card: ProgRock/Guitar/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: verseCell1
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 104-124
register: MIDI 45..84
guitar[triad] : | R+3+5 ~ ~ ~ . . . . R+3+5 ~ ~ ~ ' R+3+5 ~ ~ . 3+5+8 ~ ~ . |
guitarVel     : | 7 . . . . . . . 6 . . . ' 7 . . . 6 . . . |
```
One-bar 5/4 triad anchor: stabs on beat 1, beat 3 (step 9) and the 2-group start (step 13), with a higher inversion on beat 5 (step 17).

```pattern
style: prog-5-4
card: ProgRock/Guitar/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: verseCell2
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 104-124
register: MIDI 45..84
guitar[triad] : | R+3+5 ~ ~ ~ . . . . R+3+5 ~ ~ ~ ' R+3+5 ~ ~ . 5+8+9 ~ 3+5+9 . |
guitarVel     : | 7 . . . . . . . 6 . . . ' 7 . . . 6 . 6 . |
```
Varies the anchor in two steps: the beat-5 triad at step 17 becomes 5+8+9 and step 19 (the 'and' of beat 5) adds a 3+5+9 stab, so the 2-group answers the 3-group.

```pattern
style: prog-5-4
card: ProgRock/Guitar/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: turnaround
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 104-124
register: MIDI 45..84
guitar[triad] : | R+3+5 ~ ~ ~ ~ ~ ~ ~ . . . . ' R+3+5 . 3+5+8 . 5+8+9 . 3+5+9 . |
guitarVel     : | 7 . . . . . . . . . . . ' 7 . 6 . 6 . 7 . |
```
Holds the triad through beats 1 and 2, rests through beat 3, then walks 5-8-9 inversions across the last two beats (steps 13 to 20).

```pattern
style: prog-5-4
card: ProgRock/Guitar/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: verse8
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 104-124
progression: | Am | F | C | G | Am | Dm7 | F | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..84
guitar[triad] : | R+3+5 ~ ~ ~ . . . . R+3+5 ~ ~ ~ ' R+3+5 ~ ~ . 3+5+8 ~ ~ . | R+3+5 ~ ~ ~ . . . . R+3+5 ~ ~ ~ ' R+3+5 ~ ~ . 3+5+8 ~ ~ . | R+3+5 ~ ~ ~ . . . . R+3+5 ~ ~ ~ ' R+3+5 ~ ~ . 5+8+9 ~ 3+5+9 . | R+3+5 ~ ~ ~ . . . . R+3+5 ~ ~ ~ ' R+3+5 ~ ~ . 5+8+9 ~ 3+5+9 x | R+3+5 ~ ~ ~ . . . . R+3+5 ~ ~ ~ ' R+3+5 ~ ~ . 3+5+8 ~ ~ . | R+3+5 ~ ~ ~ . . . . R+3+5 ~ ~ ~ ' R+3+5 ~ ~ . 3+5+8 ~ ~ . | R+3+5 ~ ~ ~ x . . . R+3+5 ~ ~ ~ ' R+3+5 ~ ~ . 3+5+9 ~ 5+8+9 . | R+3+5 ~ ~ ~ . . . . 5+8+9 3+5+9 3+5+9 . ' R+3+5 ~ 3+5+8 5+8+9 3+5+9 5+8+9 3+5+9 x |
guitarVel     : | 7 . . . . . . . 6 . . . ' 7 . . . 6 . . . | 7 . . . . . . . 6 . . . ' 7 . . . 6 . . . | 7 . . . . . . . 6 . . . ' 7 . . . 6 . 6 . | 7 . . . . . . . 6 . . . ' 7 . . . 6 . 6 3 | 7 . . . . . . . 6 . . . ' 7 . . . 6 . . . | 7 . . . . . . . 6 . . . ' 7 . . . 6 . . . | 7 . . . 3 . . . 6 . . . ' 7 . . . 6 . 6 . | 7 . . . . . . . 8 8 8 . ' 8 . 8 8 9 8 9 3 |```
Bars 1, 2, 5 and 6 hold the three-stab anchor; bar 3 lifts step 17 to 5+8+9 and adds a 3+5+9 at step 19 (two steps); bar 4 adds 5+8+9 at step 17, 3+5+9 at step 19 and a dead-note chuck at step 20 (three steps, all inside the last group); bar 7 adds a chuck at step 5 and re-voices steps 17 and 19 (three steps); bar 8 turns steps 9 to 20 into a rising run of inversions that ends on a dead-note cut.

```pattern
style: prog-5-4
card: ProgRock/Guitar/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: chorus8
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 104-124
progression: | F | G | Am | Am | F | G | E7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..84
guitar[triad] : | 3+5+8 ~ ~ . 3+5+9 . . . 3+5+8 ~ ~ . ' 3+5+9 . 3+5+8 . 5+8+9 . 3+5+9 . | 3+5+8 ~ ~ . 3+5+9 . . . 3+5+8 ~ ~ . ' 3+5+9 . 3+5+8 . 5+8+9 . 3+5+9 . | 3+5+8 ~ ~ . 3+5+9 . . . 3+5+8 ~ ~ . ' 5+8+9 . 3+5+8 . 3+5+9 . 3+5+9 . | 3+5+8 ~ ~ . 3+5+9 . . . 3+5+8 ~ ~ . ' 3+5+9 . 3+5+8 3+5+9 5+8+9 . 3+5+9 3+5+9 | 3+5+8 ~ ~ . 3+5+9 . . . 3+5+8 ~ ~ . ' 3+5+9 . 3+5+8 . 5+8+9 . 3+5+9 . | 3+5+8 ~ ~ . 3+5+9 . . . 3+5+8 ~ ~ . ' 3+5+9 . 3+5+8 . 5+8+9 . 3+5+9 . | 3+5+8 ~ ~ . 3+5+9 . 5+8+9 . 3+5+8 ~ ~ . ' 3+5+9 . 3+5+9 . 5+8+9 . 3+5+9 . | 5+8+9 ~ . . 3+5+9 . . . 5+8+9 ~ . . ' 3+5+9 5+8+9 3+5+9 5+8+9 3+5+9 5+8+9 3+5+9 x |
guitarVel     : | 8 . . . 7 . . . 8 . . . ' 8 . 7 . 8 . 8 . | 8 . . . 7 . . . 8 . . . ' 8 . 7 . 8 . 8 . | 8 . . . 7 . . . 8 . . . ' 8 . 7 . 8 . 8 . | 8 . . . 7 . . . 8 . . . ' 8 . 7 7 8 . 8 8 | 8 . . . 7 . . . 8 . . . ' 8 . 7 . 8 . 8 . | 8 . . . 7 . . . 8 . . . ' 8 . 7 . 8 . 8 . | 8 . . . 7 . 7 . 8 . . . ' 8 . 7 . 8 . 8 . | 9 . . . 8 . . . 9 . . . ' 8 8 8 8 9 8 9 4 |```
Chorus8 lifts the shape with higher inversions, more attacks and louder velocities: bar 3 moves the step-13 stab to 5+8+9 and the step-17 stab to 3+5+9; bar 4 adds 3+5+9 at steps 16 and 20; bar 7 adds 5+8+9 at step 7 and re-voices steps 15 and 19; bar 8 runs a full-bar climb and cuts on step 20.

```pattern
style: prog-7-8
card: ProgRock/Guitar/prog-7-8
genre: ProgRock
subgenre: prog-7-8
part: verseCell1
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 112-138
register: MIDI 45..84
guitar[open5] : | R+5 ~ . . ' R+5 ~ . . ' R+5 ~ ~ ~ x . |
guitarVel     : | 8 . . . ' 7 . . . ' 8 . . . 4 . |
```
One-bar 2+2+3 power-chord anchor: R+5 on the first eighth of each group (steps 1, 5 and 9), held two sixteenths in the short groups and four in the long group, with a dead-note chuck on the last eighth (step 13).

```pattern
style: prog-7-8
card: ProgRock/Guitar/prog-7-8
genre: ProgRock
subgenre: prog-7-8
part: verseCell2
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 112-138
register: MIDI 45..84
guitar[open5] : | R+5 ~ . . ' R+5 ~ . x ' R+5 ~ ~ x R+5 . |
guitarVel     : | 8 . . . ' 7 . . 3 ' 8 . . 3 7 . |
```
Varies the anchor in three steps: step 8 becomes a chuck, the long-group hold is cut by a chuck at step 12, and step 13 re-strikes R+5.

```pattern
style: prog-7-8
card: ProgRock/Guitar/prog-7-8
genre: ProgRock
subgenre: prog-7-8
part: turnaround
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 112-138
register: MIDI 45..84
guitar[open5] : | R+5 ~ . . ' R+5 ~ . . ' R+5 ~ . x R+5 . |
guitarVel     : | 8 . . . ' 7 . . . ' 8 . . 3 7 . |
```
Keeps the first two power chords, then answers inside the long group with a clipped R+5 at step 13 after a chuck on step 12.

```pattern
style: prog-7-4
card: ProgRock/Guitar/prog-7-4
genre: ProgRock
subgenre: prog-7-4
part: verseCell1
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 92-112
register: MIDI 45..84
guitar[triad] : | R+3+5 ~ ~ ~ . . . . R+3+5 ~ ~ ~ . . . . ' R+3+5 ~ ~ ~ . . . . 3+5+8 ~ ~ ~ |
guitarVel     : | 7 . . . . . . . 6 . . . . . . . ' 8 . . . . . . . 7 . . . |
```
One-bar 4+3 triad anchor: triads on beat 1 and beat 3, a first inversion on beat 5 (step 17) and a second inversion on beat 7 (step 25); the 4-group is low and even, the 3-group answers higher and lighter.

```pattern
style: prog-7-4
card: ProgRock/Guitar/prog-7-4
genre: ProgRock
subgenre: prog-7-4
part: verseCell2
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 92-112
register: MIDI 45..84
guitar[triad] : | R+3+5 ~ ~ ~ . . . . R+3+5 ~ ~ ~ R+3+5 . . . ' R+3+5 ~ ~ ~ . . . . 5+8+9 ~ ~ ~ |
guitarVel     : | 7 . . . . . . . 6 . . . 6 . . . ' 8 . . . . . . . 7 . . . |
```
Varies the anchor in two steps: beat 4 (step 13) gains a triad and beat 7 (step 25) lifts to 5+8+9.

```pattern
style: prog-7-4
card: ProgRock/Guitar/prog-7-4
genre: ProgRock
subgenre: prog-7-4
part: turnaround
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 92-112
register: MIDI 45..84
guitar[triad] : | R+3+5 ~ ~ ~ ~ ~ ~ ~ . . . . . . . . ' R+3+5 . . . R+3+5 . 3+5+8 . 5+8+9 . 3+5+9 . |
guitarVel     : | 7 . . . . . . . . . . . . . . . ' 8 . . . 7 . 6 . 6 . 7 . |
```
Holds the beat-1 triad through beats 1 and 2, then walks R+3+5, 3+5+8, 5+8+9 and 3+5+9 across the last two beats (steps 21 to 28).

```pattern
style: prog-9-8
card: ProgRock/Guitar/prog-9-8
genre: ProgRock
subgenre: prog-9-8
part: verseCell1
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 104-132
register: MIDI 45..84
guitar[mono]  : | R . 5 . ' R . 8 . ' 5 . R . ' 5 . b3 . R . |
guitarVel     : | 7 . 5 . ' 6 . 6 . ' 6 . 6 . ' 6 . 5 . 6 . |
```
One-bar 2+2+2+3 arpeggio: R-5 in the first group, R-8 in the second and 5-R in the third (group starts at steps 1, 5 and 9), then a 5-b3-R descent in the long group (steps 13, 15 and 17).

```pattern
style: prog-9-8
card: ProgRock/Guitar/prog-9-8
genre: ProgRock
subgenre: prog-9-8
part: verseCell2
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 104-132
register: MIDI 45..84
guitar[mono]  : | R . 5 . ' R . 4 . ' 5 . R . ' 5 . 8 . R . |
guitarVel     : | 7 . 5 . ' 6 . 5 . ' 6 . 6 . ' 6 . 6 . 6 . |
```
Varies the anchor in two steps: the second group's fifth at step 7 becomes a fourth, and the long group's b3 at step 15 climbs to the octave.

```pattern
style: prog-9-8
card: ProgRock/Guitar/prog-9-8
genre: ProgRock
subgenre: prog-9-8
part: turnaround
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 104-132
register: MIDI 45..84
guitar[mono]  : | R . 5 . ' R . 8 . ' 5 . R . ' 5 . 4 . b3 . |
guitarVel     : | 7 . 5 . ' 6 . 6 . ' 6 . 6 . ' 6 . 5 . 5 . |
```
Keeps the first three group entries, then closes the long group with 5-4-b3 on steps 13, 15 and 17.

```pattern
style: prog-11-8
card: ProgRock/Guitar/prog-11-8
genre: ProgRock
subgenre: prog-11-8
part: verseCell1
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 100-128
register: MIDI 45..84
guitar[open5] : | R+5 ~ . . ' R+5 ~ . . ' R+5 ~ ~ . . . ' R+5 ~ . . ' R+5 ~ . . |
guitarVel     : | 8 . . . ' 7 . . . ' 8 . . . . . ' 7 . . . ' 8 . . . |
```
One-bar 2+2+3+2+2 power-chord anchor: R+5 on all five group starts (steps 1, 5, 9, 15 and 19); the long third group holds three sixteenths and ends with a dead-note chuck on step 13.

```pattern
style: prog-11-8
card: ProgRock/Guitar/prog-11-8
genre: ProgRock
subgenre: prog-11-8
part: verseCell2
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 100-128
register: MIDI 45..84
guitar[open5] : | R+5 ~ . . ' R+5 ~ . . ' R+5 ~ ~ . x . ' R+5 ~ R+5 . ' R+5 ~ . . |
guitarVel     : | 8 . . . ' 7 . . . ' 8 . . . 3 . ' 7 . 7 . ' 8 . . . |
```
Varies the anchor in two steps: the long group adds a chuck at step 13 and the fourth group re-strikes R+5 at step 17.

```pattern
style: prog-11-8
card: ProgRock/Guitar/prog-11-8
genre: ProgRock
subgenre: prog-11-8
part: turnaround
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 100-128
register: MIDI 45..84
guitar[open5] : | R+5 ~ . . ' R+5 ~ . . ' R+5 ~ ~ . . . ' R+5 ~ . . ' R+5 . x . |
guitarVel     : | 8 . . . ' 7 . . . ' 8 . . . . . ' 7 . . . ' 8 . 3 . |
```
Keeps the first four groups, then ends the last group with a chuck on step 21 after the R+5 at step 19.

```pattern
style: math-rock-mixed
card: ProgRock/Guitar/math-rock-mixed
genre: ProgRock
subgenre: math-rock-mixed
part: verseCell1
meter: 4/4+7/8
grouping: 4+4+4+4+4+4+6
grid: 16th
tempo: 120-144
register: MIDI 45..84
guitar[mono]  : | R . 5 . ' 8 . 5 . ' R . b3 . ' 5 . 8 . ' R . 5 . ' 8 . 5 . ' b3 . 5 . R . |
guitarVel     : | 7 . 5 . ' 6 . 5 . ' 6 . 5 . ' 5 . 6 . ' 7 . 5 . ' 6 . 5 . ' 6 . 5 . 5 . |
```
One written bar is a 4/4 bar then a 7/8 bar (the cycle is 16 steps then 14): single notes on the 4/4 group starts (steps 1, 5, 9 and 13) and on the 7/8 groups (steps 17, 21 and 25), with a b3-5-R answer across the last six steps.

```pattern
style: math-rock-mixed
card: ProgRock/Guitar/math-rock-mixed
genre: ProgRock
subgenre: math-rock-mixed
part: verseCell2
meter: 4/4+7/8
grouping: 4+4+4+4+4+4+6
grid: 16th
tempo: 120-144
register: MIDI 45..84
guitar[mono]  : | R . 5 . ' 8 . 5 . ' R . 5 . ' 5 . 8 . ' R . 5 . ' 8 . 5 . ' b3 . 8 . R . |
guitarVel     : | 7 . 5 . ' 6 . 5 . ' 6 . 5 . ' 5 . 6 . ' 7 . 5 . ' 6 . 5 . ' 6 . 6 . 5 . |
```
Varies the anchor in two steps: the third 4/4 group's b3 at step 11 becomes the fifth, and the tail's fifth at step 27 becomes the octave.

```pattern
style: math-rock-mixed
card: ProgRock/Guitar/math-rock-mixed
genre: ProgRock
subgenre: math-rock-mixed
part: turnaround
meter: 4/4+7/8
grouping: 4+4+4+4+4+4+6
grid: 16th
tempo: 120-144
register: MIDI 45..84
guitar[mono]  : | R . 5 . ' 8 . 5 . ' R . b3 . ' 5 . 8 . ' R . 5 . ' 8 . 5 . ' 5 . b3 . R . |
guitarVel     : | 7 . 5 . ' 6 . 5 . ' 6 . 5 . ' 5 . 6 . ' 7 . 5 . ' 6 . 5 . ' 5 . 5 . 5 . |
```
Keeps the first eight steps, then turns the 7/8 tail into 5-b3-R across steps 25 to 29.
