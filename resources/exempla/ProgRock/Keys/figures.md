# ProgRock / Keys: Pattern Figures

Structure-only idiomatic keyboard figures for the six ProgRock styles. Real timing and velocity curves come from recorded performances (see `_datasets/`). The left hand holds open fifths on the group boundaries; the right hand answers with triads and add9 stacks inside the groups.

```pattern
style: rhythmicChords
card: ProgRock/Keys/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: verseCell1
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 104-124
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ ~ . . . . R+5 ~ ~ ~ ' R+5 ~ ~ ~ . . . . |
keysLHVel     : | 7 . . . . . . . 6 . . . ' 7 . . . . . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ . . . . . . . . ' R+3+5 ~ . . 3+5+8 ~ . . |
keysRHVel     : | 7 . . . . . . . . . . . ' 7 . . . 6 . . . |
```
One-bar 5/4 keyboard anchor: open fifths on beat 1, beat 3 (step 9) and the 2-group start (step 13); right-hand triads land on beat 1, the 2-group and the last beat, leaving the middle of the 3-group open.

```pattern
style: rhythmicChords
card: ProgRock/Keys/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: verseCell2
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 104-124
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ ~ . . . . R+5 ~ ~ ~ ' R+5 ~ ~ ~ . . . . |
keysLHVel     : | 7 . . . . . . . 6 . . . ' 7 . . . . . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ . . . . . . 3+5+9 . ' R+3+5 ~ . . 5+8+9 ~ . . |
keysRHVel     : | 7 . . . . . . . . . 6 . ' 7 . . . 6 . . . |
```
Varies verseCell1 in 2 steps: adds an add9 stack inside the 3-group and lifts the last-beat voicing to a higher inversion, brightening the 2-group without changing the left hand.

```pattern
style: rhythmicChords
card: ProgRock/Keys/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: turnaround
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 104-124
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ ~ ~ ~ ~ ~ R+5 ~ ~ ~ ' R+5 ~ . . R+5 ~ . . |
keysLHVel     : | 7 . . . . . . . 6 . . . ' 7 . . . 6 . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ . . . . . . . . ' R+3+5 . 3+5+8 . 5+8+9 . 3+5+9 . |
keysRHVel     : | 7 . . . . . . . . . . . ' 7 . 6 . 7 . 6 . |
```
Holds the fifths through the 3-group, then walks the right hand up through inversions and an add9 across the last two beats into the next section.

```pattern
style: rhythmicChords
card: ProgRock/Keys/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: verse8
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 108-118
progression: | Am | F | C | G | Am | Dm7 | F | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ ~ . . . . R+5 ~ ~ ~ ' R+5 ~ ~ ~ . . . . | R+5 ~ ~ ~ . . . . R+5 ~ ~ ~ ' R+5 ~ ~ ~ . . . . | R+5 ~ ~ ~ . . . . R+5 ~ ~ ~ ' R+5 ~ ~ ~ . . . . | R+5 ~ ~ ~ . . . . R+5 ~ ~ ~ ' R+5 ~ ~ ~ . . . . | R+5 ~ ~ ~ . . . . R+5 ~ ~ ~ ' R+5 ~ ~ ~ . . . . | R+5 ~ ~ ~ . . . . R+5 ~ ~ ~ ' R+5 ~ ~ ~ . . . . | R+5 ~ ~ ~ . . . . R+5 ~ ~ ~ ' R+5 ~ ~ ~ . . . . | R+5 ~ ~ ~ . . . . R+5 ~ ~ ~ ' R+5 ~ ~ ~ . . . . |
keysLHVel     : | 7 . . . . . . . 6 . . . ' 7 . . . . . . . | 7 . . . . . . . 6 . . . ' 7 . . . . . . . | 7 . . . . . . . 6 . . . ' 7 . . . . . . . | 7 . . . . . . . 6 . . . ' 7 . . . . . . . | 7 . . . . . . . 6 . . . ' 7 . . . . . . . | 7 . . . . . . . 6 . . . ' 7 . . . . . . . | 7 . . . . . . . 6 . . . ' 7 . . . . . . . | 7 . . . . . . . 6 . . . ' 7 . . . . . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ . . . . . . . . ' R+3+5 ~ . . 3+5+8 ~ . . | R+3+5 ~ ~ ~ . . . . . . . . ' R+3+5 ~ . . 3+5+8 ~ . . | R+3+5 ~ ~ ~ . . . . . . 3+5+9 . ' R+3+5 ~ . . 5+8+9 ~ . . | R+3+5 ~ ~ ~ . . . . . . . . ' R+3+5 ~ . . 3+5+8 ~ 5+8+9 . | R+3+5 ~ ~ ~ . . . . . . . . ' R+3+5 ~ . . 3+5+8 ~ . . | R+3+5 ~ ~ ~ . . . . . . . . ' R+3+5 ~ . . 3+5+8 ~ . . | R+3+5 ~ ~ ~ . . . . . . . . ' R+3+5 ~ . . 3+5+8 . 3+5+9 . | R+3+5 ~ . . . . . . . . . . ' R+3+5 . 3+5+8 . 5+8+9 . 3+5+9 . |
keysRHVel     : | 7 . . . . . . . . . . . ' 7 . . . 6 . . . | 7 . . . . . . . . . . . ' 7 . . . 6 . . . | 7 . . . . . . . . . 6 . ' 7 . . . 6 . . . | 7 . . . . . . . . . . . ' 7 . . . 6 . 7 . | 7 . . . . . . . . . . . ' 7 . . . 6 . . . | 7 . . . . . . . . . . . ' 7 . . . 6 . . . | 7 . . . . . . . . . . . ' 7 . . . 6 . 7 . | 8 . . . . . . . . . . . ' 8 . 7 . 8 . 7 . |```
Bars 1, 2, 5 and 6 state the 3+2 chord anchor; bar 3 adds an add9 inside the 3-group (1 step); bar 4 adds a high inversion inside its last beat (1 step); bar 7 adds a top add9 on the last beat (2 steps); bar 8 climbs through inversions across the last two beats (7 steps).

```pattern
style: rhythmicChords
card: ProgRock/Keys/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: chorus8
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 108-118
progression: | F | G | Am | Am | F | G | E7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..90
keysLH[unison+12] : | R+8 ~ ~ . . . . . R+8 ~ ~ . ' R+8 ~ ~ . R+8 ~ . . | R+8 ~ ~ . . . . . R+8 ~ ~ . ' R+8 ~ ~ . R+8 ~ . . | R+8 ~ ~ . . . . . R+8 ~ ~ . ' R+8 ~ ~ . R+8 ~ . . | R+8 ~ ~ . . . . . R+8 ~ ~ . ' R+8 ~ ~ . R+8 ~ . . | R+8 ~ ~ . . . . . R+8 ~ ~ . ' R+8 ~ ~ . R+8 ~ . . | R+8 ~ ~ . . . . . R+8 ~ ~ . ' R+8 ~ ~ . R+8 ~ . . | R+8 ~ ~ . . . . . R+8 ~ ~ . ' R+8 ~ ~ . R+8 ~ . . | R+8 ~ ~ . . . . . R+8 ~ ~ . ' R+8 ~ ~ . R+8 ~ . . |
keysLHVel     : | 8 . . . . . . . 8 . . . ' 8 . . . 7 . . . | 8 . . . . . . . 8 . . . ' 8 . . . 7 . . . | 8 . . . . . . . 8 . . . ' 8 . . . 7 . . . | 8 . . . . . . . 8 . . . ' 8 . . . 7 . . . | 8 . . . . . . . 8 . . . ' 8 . . . 7 . . . | 8 . . . . . . . 8 . . . ' 8 . . . 7 . . . | 8 . . . . . . . 8 . . . ' 8 . . . 7 . . . | 8 . . . . . . . 8 . . . ' 8 . . . 7 . . . |
keysRH[triad] : | 3+5+8 ~ ~ . 3+5+9 . . . 3+5+8 ~ ~ . ' 3+5+9 . 3+5+8 . 5+8+9 . 3+5+9 . | 3+5+8 ~ ~ . 3+5+9 . . . 3+5+8 ~ ~ . ' 3+5+9 . 3+5+8 . 5+8+9 . 3+5+9 . | 3+5+8 ~ ~ . 3+5+9 . . . 3+5+8 ~ ~ . ' 5+8+9 . 3+5+8 . 5+8+9 . 3+5+9 . | 3+5+8 ~ ~ . 3+5+9 . . . 3+5+8 ~ ~ . ' 3+5+9 . 3+5+8 . 3+5+9 . 5+8+9 . | 3+5+8 ~ ~ . 3+5+9 . . . 3+5+8 ~ ~ . ' 3+5+9 . 3+5+8 . 5+8+9 . 3+5+9 . | 3+5+8 ~ ~ . 3+5+9 . . . 3+5+8 ~ ~ . ' 3+5+9 . 3+5+8 . 5+8+9 . 3+5+9 . | 3+5+8 ~ ~ . 3+5+9 . . . 3+5+8 ~ ~ . ' 3+5+9 . 5+8+9 . 5+8+9 . 3+5+9 . | 5+8+9 ~ . . . . . . 5+8+9 ~ . . ' 3+5+9 . 5+8+9 . 3+5+9 . 5+8+9 . |
keysRHVel     : | 8 . . . 7 . . . 8 . . . ' 8 . 7 . 8 . 8 . | 8 . . . 7 . . . 8 . . . ' 8 . 7 . 8 . 8 . | 8 . . . 7 . . . 8 . . . ' 8 . 7 . 8 . 8 . | 8 . . . 7 . . . 8 . . . ' 8 . 7 . 8 . 9 . | 8 . . . 7 . . . 8 . . . ' 8 . 7 . 8 . 8 . | 8 . . . 7 . . . 8 . . . ' 8 . 7 . 8 . 8 . | 8 . . . 7 . . . 8 . . . ' 8 . 7 . 9 . 8 . | 9 . . . . . . . 9 . . . ' 9 . 9 . 9 . 9 . |```
Chorus8 lifts over verse8 with left-hand octaves, higher right-hand voicings and stronger velocities; bar 3 raises the last beat to 5+8+9 (1 step), bar 4 adds a high add9 in the last beat (2 steps), bar 7 lifts the last two beats (1 step), and bar 8 climbs to the top voicing across the 2-group.

```pattern
style: prog-7-8
card: ProgRock/Keys/prog-7-8
genre: ProgRock
subgenre: prog-7-8
part: verseCell1
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 112-138
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ . ' . . . . ' R+5 ~ ~ . . . |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . . . |
keysRH[triad] : | R+3+5 ~ ~ . ' 3+5+8 ~ ~ . ' R+3+5 ~ ~ . 3+5+8 . |
keysRHVel     : | 7 . . . ' 6 . . . ' 7 . . . 6 . |
```
One-bar 2+2+3 keyboard anchor: left-hand fifths on the first and third group starts; right-hand triads on all three group starts with a higher inversion closing the long group.

```pattern
style: prog-7-8
card: ProgRock/Keys/prog-7-8
genre: ProgRock
subgenre: prog-7-8
part: verseCell2
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 112-138
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ . ' . . . . ' R+5 ~ ~ . . . |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . . . |
keysRH[triad] : | R+3+5 ~ ~ . ' 3+5+8 ~ 5+8+9 ~ ' R+3+5 ~ ~ . 3+5+9 . |
keysRHVel     : | 7 . . . ' 6 . 5 . ' 7 . . . 6 . |
```
Varies verseCell1 in 2 steps: inserts an add9 inside the second group and turns the closing inversion into a 3+5+9 stack, tightening the push into the next 2-group.

```pattern
style: prog-7-8
card: ProgRock/Keys/prog-7-8
genre: ProgRock
subgenre: prog-7-8
part: turnaround
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 112-138
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ . ' . . . . ' R+5 . . . R+5 . |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . 7 . |
keysRH[triad] : | R+3+5 ~ ~ . ' 3+5+8 ~ ~ . ' . . 5+8+9 . 3+5+9 . |
keysRHVel     : | 7 . . . ' 6 . . . ' . . 7 . 7 . |
```
Keeps the first two group chords, then answers the long group with 5+8+9 and 3+5+9 across its last two eighths.

```pattern
style: prog-7-4
card: ProgRock/Keys/prog-7-4
genre: ProgRock
subgenre: prog-7-4
part: verseCell1
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 92-112
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ ~ ~ ~ ~ ~ . . . . . . . . ' R+5 ~ ~ ~ . . . . R+5 ~ ~ ~ |
keysLHVel     : | 7 . . . . . . . . . . . . . . . ' 8 . . . . . . . 7 . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ . . . . 3+5+8 ~ ~ ~ . . . . ' R+3+5 ~ ~ ~ . . . . 5+8+9 ~ ~ ~ |
keysRHVel     : | 7 . . . . . . . 6 . . . . . . . ' 8 . . . . . . . 7 . . . |
```
One-bar 4+3 keyboard anchor: fifths on beat 1, beat 5 and beat 7; right-hand triads mark the 4-group with a lower and upper inversion, then answer the 3-group with a high stack on beat 7.

```pattern
style: prog-7-4
card: ProgRock/Keys/prog-7-4
genre: ProgRock
subgenre: prog-7-4
part: verseCell2
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 92-112
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ ~ ~ ~ ~ ~ . . . . . . . . ' R+5 ~ ~ ~ . . . . R+5 ~ ~ ~ |
keysLHVel     : | 7 . . . . . . . . . . . . . . . ' 8 . . . . . . . 7 . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ . . . . 3+5+8 ~ ~ ~ 3+5+9 . . . ' R+3+5 ~ ~ ~ 3+5+8 . . . 5+8+9 ~ ~ ~ |
keysRHVel     : | 7 . . . . . . . 6 . . . 6 . . . ' 8 . . . 6 . . . 7 . . . |
```
Varies verseCell1 in 2 steps: adds an add9 on the last beat of the 4-group and a higher inversion on beat 6 of the 3-group, so the second half turns.

```pattern
style: prog-7-4
card: ProgRock/Keys/prog-7-4
genre: ProgRock
subgenre: prog-7-4
part: turnaround
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 92-112
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ ~ ~ ~ ~ ~ R+5 ~ ~ ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ R+5 ~ ~ ~ R+5 ~ ~ ~ |
keysLHVel     : | 7 . . . . . . . 6 . . . . . . . ' 8 . . . 7 . . . 7 . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ . . . . 3+5+8 ~ ~ ~ . . . . ' R+3+5 ~ ~ ~ 3+5+8 ~ 5+8+9 ~ 3+5+9 ~ R+3+5 ~ |
keysRHVel     : | 7 . . . . . . . 6 . . . . . . . ' 8 . . . 7 . 6 . 7 . 8 . |
```
Holds the 4-group fifths, then walks the right hand up through inversions across the last two beats of the 3-group into the next section.

```pattern
style: prog-9-8
card: ProgRock/Keys/prog-9-8
genre: ProgRock
subgenre: prog-9-8
part: verseCell1
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 104-132
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ . ' . . . . ' R+5 ~ ~ . ' R+5 ~ ~ . . . |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . ' 7 . . . . . |
keysRH[triad] : | R+3+5 ~ ~ . ' 3+5+8 ~ ~ . ' R+3+5 ~ ~ . ' 3+5+8 ~ ~ . . . |
keysRHVel     : | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . . . . |
```
One-bar 2+2+2+3 keyboard anchor: fifths on groups 1, 3 and 4; right-hand triads alternate low and high inversions across the three short groups, then hold a low stack into the long group.

```pattern
style: prog-9-8
card: ProgRock/Keys/prog-9-8
genre: ProgRock
subgenre: prog-9-8
part: verseCell2
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 104-132
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ . ' . . . . ' R+5 ~ ~ . ' R+5 ~ ~ . . . |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . ' 7 . . . . . |
keysRH[triad] : | R+3+5 ~ 5+8+9 . ' 3+5+8 ~ ~ . ' R+3+5 ~ ~ . ' 3+5+8 ~ ~ . 3+5+9 . |
keysRHVel     : | 7 . 5 . ' 6 . . . ' 7 . . . ' 6 . . . 6 . |
```
Varies verseCell1 in 2 steps: adds an add9 inside the first group and a closing stack on the last eighth, so the long group points forward.

```pattern
style: prog-9-8
card: ProgRock/Keys/prog-9-8
genre: ProgRock
subgenre: prog-9-8
part: turnaround
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 104-132
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ . ' . . . . ' R+5 ~ ~ . ' R+5 . R+5 . . . |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . ' 7 . 7 . . . |
keysRH[triad] : | R+3+5 ~ ~ . ' 3+5+8 ~ ~ . ' 3+5+8 . . . ' . . 3+5+9 . 5+8+9 . |
keysRHVel     : | 7 . . . ' 6 . . . ' 7 . . . ' . . 7 . 8 . |
```
Keeps the first two group fifths, then answers the long group with 3+5+9 and 5+8+9 across its last two eighths.

```pattern
style: prog-11-8
card: ProgRock/Keys/prog-11-8
genre: ProgRock
subgenre: prog-11-8
part: verseCell1
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 100-128
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ . ' . . . . ' R+5 ~ ~ . . . ' R+5 ~ ~ . ' R+5 ~ ~ . |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . . . ' 8 . . . ' 7 . . . |
keysRH[triad] : | R+3+5 ~ ~ . ' 3+5+8 ~ ~ . ' R+3+5 ~ ~ . . . ' R+3+5 ~ ~ . ' 3+5+8 ~ ~ . |
keysRHVel     : | 7 . . . ' 6 . . . ' 7 . . . . . ' 8 . . . ' 7 . . . |
```
One-bar 2+2+3+2+2 keyboard anchor: fifths on groups 1, 3, 4 and 5 (steps 1, 9, 15 and 19), with the right hand covering group 2; right-hand triads mark groups 1, 2, 4 and 5, leaving the long group as a held answer.

```pattern
style: prog-11-8
card: ProgRock/Keys/prog-11-8
genre: ProgRock
subgenre: prog-11-8
part: verseCell2
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 100-128
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ . ' . . . . ' R+5 ~ ~ . . . ' R+5 ~ ~ . ' R+5 ~ ~ . |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . . . ' 8 . . . ' 7 . . . |
keysRH[triad] : | R+3+5 ~ ~ . ' 3+5+8 ~ ~ . ' R+3+5 ~ ~ . 3+5+9 . ' R+3+5 ~ ~ . ' 3+5+8 ~ 5+8+9 . |
keysRHVel     : | 7 . . . ' 6 . . . ' 7 . . . 6 . ' 8 . . . ' 7 . 7 . |
```
Varies verseCell1 in 2 steps: adds an add9 inside the long group and a higher inversion in the last group, so the last pair pushes into the next bar.

```pattern
style: prog-11-8
card: ProgRock/Keys/prog-11-8
genre: ProgRock
subgenre: prog-11-8
part: turnaround
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 100-128
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ . ' . . . . ' R+5 ~ ~ . . . ' R+5 . . . ' R+5 . R+5 . |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . . . ' 7 . . . ' 7 . 7 . |
keysRH[triad] : | R+3+5 ~ ~ . ' . . . . ' R+3+5 . . . . . ' . . . . ' 3+5+9 . 5+8+9 . |
keysRHVel     : | 7 . . . ' . . . . ' 7 . . . . . ' . . . . ' 7 . 8 . |
```
Keeps the first two group fifths, then answers the last pair with 3+5+9 and 5+8+9 across the final four steps.

```pattern
style: math-rock-mixed
card: ProgRock/Keys/math-rock-mixed
genre: ProgRock
subgenre: math-rock-mixed
part: verseCell1
meter: 4/4+7/8
grouping: 4+4+4+4+4+4+6
grid: 16th
tempo: 120-144
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ . ' . . . . ' R+5 ~ ~ . ' . . . . ' R+5 ~ ~ . ' R+5 ~ ~ . ' R+5 ~ ~ . . . |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . ' . . . . ' 7 . . . ' 8 . . . ' 7 . . . . . |
keysRH[triad] : | R+3+5 ~ ~ . ' 3+5+8 . . . ' R+3+5 ~ ~ . ' 3+5+8 . . . ' R+3+5 ~ ~ . ' R+3+5 ~ ~ . ' 5+8+9 ~ ~ . . . |
keysRHVel     : | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . . ' 7 . . . ' 7 . . . ' 7 . . . . . |
```
One written bar is a 4/4 bar then a 7/8 bar: fifths on 1, 9 and the 7/8 group starts 17, 21 and 25; right-hand triads mark the 4/4 group starts and answer inside the 7/8 long group.

```pattern
style: math-rock-mixed
card: ProgRock/Keys/math-rock-mixed
genre: ProgRock
subgenre: math-rock-mixed
part: verseCell2
meter: 4/4+7/8
grouping: 4+4+4+4+4+4+6
grid: 16th
tempo: 120-144
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ . ' . . . . ' R+5 ~ ~ . ' . . . . ' R+5 ~ ~ . ' R+5 ~ ~ . ' R+5 ~ ~ . . . |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . ' . . . . ' 7 . . . ' 8 . . . ' 7 . . . . . |
keysRH[triad] : | R+3+5 ~ ~ . ' 5+8+9 . . . ' R+3+5 ~ ~ . ' 3+5+8 . . . ' R+3+5 ~ ~ . ' R+3+5 ~ 3+5+9 . ' 5+8+9 ~ ~ . . . |
keysRHVel     : | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . . ' 7 . . . ' 7 . 5 . ' 7 . . . . . |
```
Varies verseCell1 in 2 steps: opens the second 4/4 group to an add9 and adds a stack inside the second 7/8 group, tilting the cycle forward.

```pattern
style: math-rock-mixed
card: ProgRock/Keys/math-rock-mixed
genre: ProgRock
subgenre: math-rock-mixed
part: turnaround
meter: 4/4+7/8
grouping: 4+4+4+4+4+4+6
grid: 16th
tempo: 120-144
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ . ' . . . . ' R+5 ~ ~ . ' . . . . ' R+5 . . . ' R+5 . . . ' R+5 . . . . . |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . ' . . . . ' 7 . . . ' 7 . . . ' 7 . . . . . |
keysRH[triad] : | R+3+5 ~ ~ . ' 3+5+8 . . . ' R+3+5 . . . ' . . . . ' . . . . ' R+3+5 . . . ' 5+8+9 . 3+5+9 . 5+8+9 . |
keysRHVel     : | 7 . . . ' 6 . . . ' 7 . . . ' . . . . ' . . . . ' 7 . . . ' 7 . 7 . 8 . |
```
Keeps the 4/4 roots and the first 7/8 root, then walks the right hand up through 3+5+9 and 5+8+9 across the last four steps.
