# ProgRock / Lead: Pattern Figures

Structure-only idiomatic lead-guitar figures for the six ProgRock styles. One degree per attack, relative to the key tonic A; no stacks, no comping. The six styles are split by meter: 5/4 as 12+8, 7/8 as 4+4+6, 7/4 as 16+12, 9/8 as 4+4+4+6, 11/8 as 4+4+6+4+4 and the 4/4+7/8 cycle. Held notes use `~`; bends and slides are described, not encoded. Real timing and velocity curves come from recordings, not from these grids.

```pattern
style: prog-5-4
card: ProgRock/Lead/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: verseCell1
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 104-124
register: MIDI 62..88
degrees: key
lead          : | R ~ ~ ~ b3 ~ ~ ~ 5 ~ ~ ~ ' b3 ~ ~ ~ 9 ~ ~ ~ |
leadVel       : | 8 . . . 7 . . . 7 . . . ' 6 . . . 6 . . . |
```
One-bar 5/4 lead cell: a long root on beat 1, b3 on the 'and' of 1 (step 3), 5 on beat 2 (step 5), then b3 on beat 3 (step 9), R on the 'and' of 3 (step 11) and a 5-b3-9 answer across beats 4 and 5 (steps 13, 17 and 19).

```pattern
style: prog-5-4
card: ProgRock/Lead/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: verseCell2
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 104-124
register: MIDI 62..88
degrees: key
lead          : | R ~ ~ ~ b3 ~ ~ ~ 4 ~ ~ ~ ' b3 ~ ~ ~ 5 ~ ~ ~ |
leadVel       : | 8 . . . 7 . . . 7 . . . ' 6 . . . 6 . . . |
```
Varies the cell in two steps: the beat-3 5 at step 9 drops to 4, and the beat-5 9 at step 17 drops to 5.

```pattern
style: prog-5-4
card: ProgRock/Lead/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: turnaround
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 104-124
register: MIDI 62..88
degrees: key
lead          : | R ~ ~ ~ ~ ~ ~ ~ . . . . ' 5 . b3 . R . 9 . |
leadVel       : | 7 . . . . . . . . . . . ' 8 . 6 . 6 . 7 . |
```
Holds the root through beats 1 and 2, rests through beat 3, then answers with 5, b3, R and 9 across the last two beats (steps 13, 15, 17 and 19).

```pattern
style: prog-5-4
card: ProgRock/Lead/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: verse8
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 104-124
progression: | Am | F | C | G | Am | Dm7 | F | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 62..88
degrees: key
lead          : | R ~ b3 ~ 5 ~ ~ ~ b3 ~ R ~ ' 5 ~ ~ ~ b3 ~ 9 ~ | R ~ b3 ~ 5 ~ ~ ~ b3 ~ R ~ ' 5 ~ ~ ~ b3 ~ 9 ~ | R ~ b3 ~ 5 ~ ~ ~ 4 ~ R ~ ' 5 ~ ~ ~ b3 ~ 5 ~ | R ~ b3 ~ 5 ~ ~ ~ b3 ~ R ~ ' b7 ~ 9 ~ 11 ~ 9 ~ | R ~ b3 ~ 5 ~ ~ ~ b3 ~ R ~ ' 5 ~ ~ ~ b3 ~ 9 ~ | R ~ b3 ~ 5 ~ ~ ~ b3 ~ R ~ ' 5 ~ ~ ~ b3 ~ 9 ~ | R ~ b3 ~ 5 ~ ~ ~ b3 ~ R ~ ' b7 ~ ~ ~ b3 ~ 4 ~ | R ~ b3 ~ 5 ~ ~ ~ 5 ~ 7 ~ ' 9 ~ 11 ~ 9 ~ 7 5 |
leadVel       : | 7 . 6 . 7 . . . 6 . 6 . ' 8 . . . 6 . 6 . | 7 . 6 . 7 . . . 6 . 6 . ' 8 . . . 6 . 6 . | 7 . 6 . 7 . . . 6 . 6 . ' 8 . . . 6 . 6 . | 7 . 6 . 7 . . . 6 . 6 . ' 7 . 6 . 6 . 6 . | 7 . 6 . 7 . . . 6 . 6 . ' 8 . . . 6 . 6 . | 7 . 6 . 7 . . . 6 . 6 . ' 8 . . . 6 . 6 . | 7 . 6 . 7 . . . 6 . 6 . ' 8 . . . 6 . 6 . | 7 . 6 . 7 . . . 8 . 8 . ' 9 . 8 . 9 . 8 8 |
```
Bars 1, 2, 5 and 6 keep the same A-C-E cell; bar 3 drops step 9 to 4 and step 19 to 5 (two steps); bar 4 turns the last group into b7-9-11-9 over the G chord (three steps); bar 7 moves the last group to b7 and 4 over the F chord (two steps); bar 8 runs 5-7-9-11-9-7-5 across the E7 bar and lands on the fifth.

```pattern
style: prog-5-4
card: ProgRock/Lead/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: chorus8
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 104-124
progression: | F | G | Am | Am | F | G | E7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 62..88
degrees: key
lead          : | 5 ~ b7 ~ 11 ~ R ~ 5 ~ b7 ~ ' 11 ~ R ~ 5 ~ 11 ~ | 5 ~ b7 ~ 11 ~ R ~ 5 ~ b7 ~ ' 11 ~ R ~ 5 ~ 11 ~ | 5 ~ b7 ~ 11 ~ b3 ~ 5 ~ b7 ~ ' 11 ~ R ~ 9 ~ 11 ~ | 5 ~ b7 ~ 11 ~ R ~ 5 ~ b7 ~ ' 11 ~ R ~ R ~ b3 9 | 5 ~ b7 ~ 11 ~ R ~ 5 ~ b7 ~ ' 11 ~ R ~ 5 ~ 11 ~ | 5 ~ b7 ~ 11 ~ R ~ 5 ~ b7 ~ ' 11 ~ R ~ 5 ~ 11 ~ | 5 ~ b7 ~ 11 ~ R ~ 5 ~ 9 ~ ' 11 ~ R ~ 5 ~ b7 ~ | 5 ~ b7 ~ 11 ~ R ~ 5 ~ 7 ~ ' 9 ~ 11 ~ 9 ~ 7 5 |
leadVel       : | 8 . 7 . 8 . 8 . 8 . 7 . ' 8 . 8 . 8 . 8 . | 8 . 7 . 8 . 8 . 8 . 7 . ' 8 . 8 . 8 . 8 . | 8 . 7 . 8 . 8 . 8 . 7 . ' 8 . 8 . 8 . 8 . | 8 . 7 . 8 . 8 . 8 . 7 . ' 8 . 8 . 8 . 8 8 | 8 . 7 . 8 . 8 . 8 . 7 . ' 8 . 8 . 8 . 8 . | 8 . 7 . 8 . 8 . 8 . 7 . ' 8 . 8 . 8 . 8 . | 8 . 7 . 8 . 8 . 8 . 8 . ' 8 . 8 . 8 . 8 . | 8 . 7 . 8 . 8 . 8 . 8 . ' 9 . 8 . 9 . 8 8 |
```
Chorus8 moves the whole line up: higher degrees, ten attacks per bar and velocities at 8-9. Bar 3 uses b3 and 9 over A minor (two steps); bar 4 closes the last group with R-b3-9 (three steps); bar 7 uses 9 and b7 over G (two steps); bar 8 runs 5-7-9-11-9-7-5 over E7 and lands on the fifth.

```pattern
style: prog-7-8
card: ProgRock/Lead/prog-7-8
genre: ProgRock
subgenre: prog-7-8
part: verseCell1
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 112-138
register: MIDI 62..88
degrees: key
lead          : | R . b3 . ' 5 . b3 . ' R . 5 . b3 . |
leadVel       : | 8 . 6 . ' 7 . 6 . ' 7 . 6 . 5 . |
```
One-bar 2+2+3 lead cell: R-b3 on the first group, 5-b3 on the second and R-5-b3 across the long group, every note a sixteenth or an eighth.

```pattern
style: prog-7-8
card: ProgRock/Lead/prog-7-8
genre: ProgRock
subgenre: prog-7-8
part: verseCell2
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 112-138
register: MIDI 62..88
degrees: key
lead          : | R . b3 . ' 5 . b3 . ' R . 4 . 5 . |
leadVel       : | 8 . 6 . ' 7 . 6 . ' 7 . 5 . 6 . |
```
Varies the cell in two steps: the long group's 5 at step 11 drops to 4 and its b3 at step 13 rises to 5.

```pattern
style: prog-7-8
card: ProgRock/Lead/prog-7-8
genre: ProgRock
subgenre: prog-7-8
part: turnaround
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 112-138
register: MIDI 62..88
degrees: key
lead          : | R . b3 . ' 5 . b3 . ' R . b3 . R . |
leadVel       : | 8 . 6 . ' 7 . 6 . ' 7 . 6 . 6 . |
```
Keeps the first two groups, then answers the long group with R, b3 and R on steps 9, 11 and 13.

```pattern
style: prog-7-4
card: ProgRock/Lead/prog-7-4
genre: ProgRock
subgenre: prog-7-4
part: verseCell1
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 92-112
register: MIDI 62..88
degrees: key
lead          : | R ~ ~ ~ ~ ~ ~ ~ b3 ~ ~ ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ~ ~ 9 ~ ~ ~ |
leadVel       : | 8 . . . . . . . 7 . . . . . . . ' 8 . . . . . . . 7 . . . |
```
One-bar 4+3 lead cell: a root held eight steps, b3 held eight, then 5 on beat 5 (step 17) and 9 on beat 7 (step 25), each note left to ring.

```pattern
style: prog-7-4
card: ProgRock/Lead/prog-7-4
genre: ProgRock
subgenre: prog-7-4
part: verseCell2
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 92-112
register: MIDI 62..88
degrees: key
lead          : | R ~ ~ ~ ~ ~ ~ ~ b3 ~ ~ ~ ~ ~ 4 ~ ' 5 ~ ~ ~ ~ ~ ~ ~ 9 ~ b3 ~ |
leadVel       : | 8 . . . . . . . 7 . . . . . 6 . ' 8 . . . . . . . 7 . 6 . |
```
Varies the cell in two steps: a 4 is added on the 'and' of beat 4 (step 15) and the last note at step 27 bends to b3.

```pattern
style: prog-7-4
card: ProgRock/Lead/prog-7-4
genre: ProgRock
subgenre: prog-7-4
part: turnaround
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 92-112
register: MIDI 62..88
degrees: key
lead          : | R ~ ~ ~ ~ ~ ~ ~ . . . . . . . . ' . . . . 5 . 4 . b3 . R . |
leadVel       : | 8 . . . . . . . . . . . . . . . ' . . . . 8 . 6 . 5 . 8 . |
```
Holds the root through beats 1 and 2, rests through beats 3 to 5, then descends 5-4-b3-R across the last two beats (steps 21, 23, 25 and 27).

```pattern
style: prog-9-8
card: ProgRock/Lead/prog-9-8
genre: ProgRock
subgenre: prog-9-8
part: verseCell1
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 104-132
register: MIDI 62..88
degrees: key
lead          : | R ~ b3 . ' 5 ~ 4 . ' b3 ~ R . ' 5 . 4 . b3 . |
leadVel       : | 7 . 5 . ' 7 . 5 . ' 6 . 5 . ' 6 . 5 . 5 . |
```
One-bar 2+2+2+3 lead cell: R-b3 on the first group, 5-4 on the second, b3-R on the third and 5-4-b3 across the long group.

```pattern
style: prog-9-8
card: ProgRock/Lead/prog-9-8
genre: ProgRock
subgenre: prog-9-8
part: verseCell2
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 104-132
register: MIDI 62..88
degrees: key
lead          : | R ~ b3 . ' 5 ~ 5 . ' b3 ~ R . ' 5 . b3 . b3 . |
leadVel       : | 7 . 5 . ' 7 . 5 . ' 6 . 5 . ' 6 . 5 . 5 . |
```
Varies the cell in two steps: the second group's 4 at step 7 rises to 5, and the long group's 4 at step 15 drops to b3.

```pattern
style: prog-9-8
card: ProgRock/Lead/prog-9-8
genre: ProgRock
subgenre: prog-9-8
part: turnaround
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 104-132
register: MIDI 62..88
degrees: key
lead          : | R ~ b3 . ' 5 ~ 4 . ' b3 ~ R . ' 5 . b3 . R . |
leadVel       : | 7 . 5 . ' 7 . 5 . ' 6 . 5 . ' 6 . 5 . 6 . |
```
Keeps the first two groups, then closes with 5-b3-R across the long group (steps 13, 15 and 17).

```pattern
style: prog-11-8
card: ProgRock/Lead/prog-11-8
genre: ProgRock
subgenre: prog-11-8
part: verseCell1
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 100-128
register: MIDI 62..88
degrees: key
lead          : | R . b3 . ' 5 . 4 . ' b3 ~ ~ . 5 . ' R . b3 . ' 5 . 4 . |
leadVel       : | 8 . 6 . ' 7 . 5 . ' 7 . . . 6 . ' 6 . 5 . ' 7 . 5 . |
```
One-bar 2+2+3+2+2 lead cell: R-b3, 5-4 and b3-5 in the first three groups, then R-b3 and 5-4 in the last two.

```pattern
style: prog-11-8
card: ProgRock/Lead/prog-11-8
genre: ProgRock
subgenre: prog-11-8
part: verseCell2
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 100-128
register: MIDI 62..88
degrees: key
lead          : | R . b3 . ' 5 . 4 . ' b3 ~ 4 . 5 . ' R . 5 . ' 5 . 4 . |
leadVel       : | 8 . 6 . ' 7 . 5 . ' 7 . 6 . 6 . ' 6 . 5 . ' 7 . 5 . |
```
Varies the cell in two steps: a 4 is added inside the long group at step 11 and the fourth group's b3 at step 16 rises to 5.

```pattern
style: prog-11-8
card: ProgRock/Lead/prog-11-8
genre: ProgRock
subgenre: prog-11-8
part: turnaround
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 100-128
register: MIDI 62..88
degrees: key
lead          : | R . b3 . ' 5 . 4 . ' b3 ~ ~ . 5 . ' R . b3 . ' 5 . R . |
leadVel       : | 8 . 6 . ' 7 . 5 . ' 7 . . . 6 . ' 6 . 5 . ' 8 . 7 . |
```
Keeps the first four groups, then ends the last group with 5-R on steps 19 and 21.

```pattern
style: math-rock-mixed
card: ProgRock/Lead/math-rock-mixed
genre: ProgRock
subgenre: math-rock-mixed
part: verseCell1
meter: 4/4+7/8
grouping: 4+4+4+4+4+4+6
grid: 16th
tempo: 120-144
register: MIDI 62..88
degrees: key
lead          : | R . 5 . ' b3 . 5 . ' R . 8 . ' 5 . b3 . ' R . 5 . ' b3 . 5 . ' R . 5 . . . |
leadVel       : | 7 . 5 . ' 6 . 5 . ' 6 . 5 . ' 5 . 5 . ' 7 . 5 . ' 6 . 5 . ' 5 . 6 . . . |
```
One written bar is a 4/4 bar then a 7/8 bar (the cycle is 16 steps then 14): the 4/4 groups start on R, b3, R and 5 (steps 1, 5, 9 and 13) with 5, 5, 8 and b3 as their upper notes; the 7/8 groups start on R, b3 and R (steps 17, 21 and 25) and the last six steps close R-5.

```pattern
style: math-rock-mixed
card: ProgRock/Lead/math-rock-mixed
genre: ProgRock
subgenre: math-rock-mixed
part: verseCell2
meter: 4/4+7/8
grouping: 4+4+4+4+4+4+6
grid: 16th
tempo: 120-144
register: MIDI 62..88
degrees: key
lead          : | R . 5 . ' b3 . 5 . ' R . 5 . ' 5 . b3 . ' R . 5 . ' b3 . 5 . ' R . b3 . . . |
leadVel       : | 7 . 5 . ' 6 . 5 . ' 6 . 5 . ' 5 . 5 . ' 7 . 5 . ' 6 . 5 . ' 5 . 6 . . . |
```
Varies the cell in two steps: the third 4/4 group's 8 at step 11 becomes 5 and the tail's 5 at step 27 becomes b3.

```pattern
style: math-rock-mixed
card: ProgRock/Lead/math-rock-mixed
genre: ProgRock
subgenre: math-rock-mixed
part: turnaround
meter: 4/4+7/8
grouping: 4+4+4+4+4+4+6
grid: 16th
tempo: 120-144
register: MIDI 62..88
degrees: key
lead          : | R . 5 . ' b3 . 5 . ' R . 8 . ' 5 . b3 . ' R . 5 . ' b3 . 5 . ' 5 . b3 . R . |
leadVel       : | 7 . 5 . ' 6 . 5 . ' 6 . 5 . ' 5 . 5 . ' 7 . 5 . ' 6 . 5 . ' 5 . 5 . 6 . |
```
Keeps the first eight steps, then turns the 7/8 tail into 5-b3-R across steps 25 to 29.
