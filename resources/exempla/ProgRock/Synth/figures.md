# ProgRock / Synth: Pattern Figures

Structure-only idiomatic synthesizer figures for the six ProgRock styles. Real timing and velocity curves come from recorded performances (see `_datasets/`). The mono sequencer lines mark the meter's group starts; the 7/4 figure is a sustained poly pad rather than a sequence.

```pattern
style: prog-5-4
card: ProgRock/Synth/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: verseCell1
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 104-124
register: MIDI 40..96
synth[mono] : | R . 5 . R . 3 . R . 5 . ' R . b7 . 5 . R . |
synthVel  : | 8 . 6 . 7 . 6 . 7 . 6 . ' 9 . 6 . 6 . 6 . |
```
One-bar 5/4 synth anchor: a staccato eighth-note sequence that restates the root on beat 1, beat 3 (step 9) and the 2-group start (step 13), with the fifth and third filling the inside of each group.

```pattern
style: prog-5-4
card: ProgRock/Synth/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: verseCell2
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 104-124
register: MIDI 40..96
synth[mono] : | R . 5 . R . b7 . R . 5 . ' R . b7 . 8 . R . |
synthVel  : | 8 . 6 . 7 . 6 . 7 . 6 . ' 9 . 6 . 6 . 6 . |
```
Varies verseCell1 in 2 steps: turns the third inside the first group into b7 and the fifth in the 2-group into an octave, so the line opens up on the repeat.

```pattern
style: prog-5-4
card: ProgRock/Synth/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: turnaround
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 104-124
register: MIDI 40..96
synth[mono] : | R ~ 5 ~ R ~ 3 ~ R ~ 5 ~ ' R . 5 . b7 . A . |
synthVel  : | 8 . 6 . 7 . 6 . 7 . 6 . ' 9 . 7 . 7 . 8 . |
```
Runs the sequence through the 3-group, then climbs R-5-b7-A across the last two beats into the next section.

```pattern
style: prog-5-4
card: ProgRock/Synth/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: verse8
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 108-118
progression: | Am | F | C | G | Am | Dm7 | F | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..96
synth[mono] : | R . 5 . R . 3 . R . 5 . ' R . b7 . 5 . R . | R . 5 . R . 3 . R . 5 . ' R . b7 . 5 . R . | R . 5 . R . b7 . R . 5 . ' R . b7 . 8 . R . | R . 5 . R . 3 . R . 5 . ' R . b7 . 5 . 8 . | R . 5 . R . 3 . R . 5 . ' R . b7 . 5 . R . | R . 5 . R . 3 . R . 5 . ' R . b7 . 5 . R . | R . 5 . R . 3 . R . b7 . ' R . b7 . 5 . R . | R . 5 . R . . . R . . . ' R . 5 . b7 . A . |
synthVel  : | 8 . 6 . 7 . 6 . 7 . 6 . ' 9 . 6 . 6 . 6 . | 8 . 6 . 7 . 6 . 7 . 6 . ' 9 . 6 . 6 . 6 . | 8 . 6 . 7 . 6 . 7 . 6 . ' 9 . 6 . 6 . 6 . | 8 . 6 . 7 . 6 . 7 . 6 . ' 9 . 6 . 6 . 7 . | 8 . 6 . 7 . 6 . 7 . 6 . ' 9 . 6 . 6 . 6 . | 8 . 6 . 7 . 6 . 7 . 6 . ' 9 . 6 . 6 . 6 . | 8 . 6 . 7 . 6 . 7 . 6 . ' 9 . 6 . 6 . 6 . | 9 . 7 . 7 . . . 7 . . . ' 9 . 8 . 8 . 8 . |```
Bars 1, 2, 5 and 6 hold the 3+2 sequence; bar 3 changes the third to b7 and the last note to an octave (2 steps); bar 4 lifts the last note to an octave (1 step); bar 7 changes the fifth inside the 3-group to b7 (1 step); bar 8 thins the middle and climbs R-5-b7-A into the chorus (5 steps).

```pattern
style: prog-5-4
card: ProgRock/Synth/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: chorus8
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 108-118
progression: | F | G | Am | Am | F | G | E7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..96
synth[mono] : | R 8 5 . R 8 3 . R 8 5 . ' R 8 b7 . 5 8 R . | R 8 5 . R 8 3 . R 8 5 . ' R 8 b7 . 5 8 R . | R 8 5 . R 8 3 . R 8 5 . ' R 8 b7 . 5 8 b7 . | R 8 5 . R 8 3 . R 8 5 . ' R 8 b7 . 5 8 A . | R 8 5 . R 8 3 . R 8 5 . ' R 8 b7 . 5 8 R . | R 8 5 . R 8 3 . R 8 5 . ' R 8 b7 . 5 8 R . | R 8 5 . R 8 3 . R 8 b7 . ' R 8 b7 . 5 8 R . | R . 5 . R . . . R . . . ' R . 5 8 b7 . A . |
synthVel  : | 9 5 7 . 8 5 7 . 8 5 7 . ' 9 5 7 . 8 5 7 . | 9 5 7 . 8 5 7 . 8 5 7 . ' 9 5 7 . 8 5 7 . | 9 5 7 . 8 5 7 . 8 5 7 . ' 9 5 7 . 8 5 8 . | 9 5 7 . 8 5 7 . 8 5 7 . ' 9 5 7 . 8 5 9 . | 9 5 7 . 8 5 7 . 8 5 7 . ' 9 5 7 . 8 5 7 . | 9 5 7 . 8 5 7 . 8 5 7 . ' 9 5 7 . 8 5 7 . | 9 5 7 . 8 5 7 . 8 5 7 . ' 9 5 7 . 8 5 7 . | 9 . 8 . 8 . . . 8 . . . ' 9 . 8 7 9 . 9 . |```
Chorus8 lifts over verse8 with an added upper-octave 16th on each beat and stronger velocities; bar 3 turns the last note to b7 (1 step), bar 4 resolves to an A (1 step), bar 7 changes the fifth inside the 3-group to b7 (1 step), and bar 8 thins to the group starts and climbs 5-8-b7-A into the next section.

```pattern
style: prog-7-8
card: ProgRock/Synth/prog-7-8
genre: ProgRock
subgenre: prog-7-8
part: verseCell1
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 112-138
register: MIDI 40..96
synth[mono] : | R . 5 . ' R . 3 . ' R . 5 . b7 . |
synthVel  : | 8 . 7 . ' 7 . 6 . ' 8 . 6 . 6 . |
```
One-bar 2+2+3 synth anchor: a staccato eighth sequence with the root on all three group starts and the fifth and third inside the groups, so the long group ends on b7.

```pattern
style: prog-7-8
card: ProgRock/Synth/prog-7-8
genre: ProgRock
subgenre: prog-7-8
part: verseCell2
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 112-138
register: MIDI 40..96
synth[mono] : | R . 5 . ' R . 8 . ' R . 5 . b7 . |
synthVel  : | 8 . 7 . ' 7 . 6 . ' 8 . 6 . 6 . |
```
Varies verseCell1 in 1 step: opens the third inside the second group to an octave, brightening the long group without losing the 2+2+3 shape.

```pattern
style: prog-7-8
card: ProgRock/Synth/prog-7-8
genre: ProgRock
subgenre: prog-7-8
part: turnaround
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 112-138
register: MIDI 40..96
synth[mono] : | R . 5 . ' R . 3 . ' R . 5 b7 A R |
synthVel  : | 8 . 7 . ' 7 . 6 . ' 8 . 7 6 7 8 |
```
Keeps the first two group roots, then turns the long group into 5-b7-A-R over its last four steps.

```pattern
style: prog-7-4
card: ProgRock/Synth/prog-7-4
genre: ProgRock
subgenre: prog-7-4
part: verseCell1
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 92-112
register: MIDI 40..96
synth[triad] : | R+3+5 ~ ~ ~ ~ ~ ~ ~ . . . . . . . . ' 3+5+8 ~ ~ ~ ~ ~ ~ ~ . . . . |
synthVel  : | 6 . . . . . . . . . . . . . . . ' 7 . . . . . . . . . . . |
```
One-bar 4+3 synth pad: a low triad held across the first half of the 4-group and a first-inversion triad answered at the 3-group start, so the pad itself states the 4+3 split.

```pattern
style: prog-7-4
card: ProgRock/Synth/prog-7-4
genre: ProgRock
subgenre: prog-7-4
part: verseCell2
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 92-112
register: MIDI 40..96
synth[triad] : | R+3+5 ~ ~ ~ ~ ~ ~ ~ 5+8+9 ~ . . . . . . ' 3+5+8 ~ ~ ~ ~ ~ ~ ~ . . . . |
synthVel  : | 6 . . . . . . . 5 . . . . . . . ' 7 . . . . . . . . . . . |
```
Varies verseCell1 in 1 step: adds a short upper stack inside the 4-group, a two-step lift that keeps the long sustain of the anchor.

```pattern
style: prog-7-4
card: ProgRock/Synth/prog-7-4
genre: ProgRock
subgenre: prog-7-4
part: turnaround
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 92-112
register: MIDI 40..96
synth[triad] : | R+3+5 ~ ~ ~ ~ ~ ~ ~ 5+8+9 ~ ~ ~ . . . . ' 3+5+8 ~ ~ ~ R+3+5 ~ 5+8+9 ~ 3+5+9 ~ 5+8+9 ~ |
synthVel  : | 6 . . . . . . . 5 . . . . . . . ' 7 . . . 7 . 7 . 8 . 8 . |
```
Holds the 4-group pad, then walks the right-hand stack up through inversions across the last two beats of the 3-group.

```pattern
style: prog-9-8
card: ProgRock/Synth/prog-9-8
genre: ProgRock
subgenre: prog-9-8
part: verseCell1
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 104-132
register: MIDI 40..96
synth[mono] : | R . 5 . ' R . 3 . ' R . 5 . ' 3 . b7 . R . |
synthVel  : | 8 . 7 . ' 7 . 6 . ' 8 . 6 . ' 7 . 6 . 6 . |
```
One-bar 2+2+2+3 synth anchor: a staccato eighth sequence that restates the root on all four group starts, then answers the long group with 3-b7-R.

```pattern
style: prog-9-8
card: ProgRock/Synth/prog-9-8
genre: ProgRock
subgenre: prog-9-8
part: verseCell2
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 104-132
register: MIDI 40..96
synth[mono] : | R . 5 . ' R . 8 . ' R . b7 . ' 3 . b7 . R . |
synthVel  : | 8 . 7 . ' 7 . 6 . ' 8 . 6 . ' 7 . 6 . 6 . |
```
Varies verseCell1 in 2 steps: opens the third inside the second group to an octave and turns the fifth inside the third group into b7, so the long group leans harder.

```pattern
style: prog-9-8
card: ProgRock/Synth/prog-9-8
genre: ProgRock
subgenre: prog-9-8
part: turnaround
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 104-132
register: MIDI 40..96
synth[mono] : | R . 5 . ' R . 3 . ' R . . . ' R . 5 3 b7 A |
synthVel  : | 8 . 7 . ' 7 . 6 . ' 8 . . . ' 8 . 7 6 7 8 |
```
Keeps the four group roots through group three, then walks 5-3-b7-A across the long group into the next bar.

```pattern
style: prog-11-8
card: ProgRock/Synth/prog-11-8
genre: ProgRock
subgenre: prog-11-8
part: verseCell1
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 100-128
register: MIDI 40..96
synth[mono] : | R . 5 . ' R . 3 . ' R . 5 . R . ' 3 . b7 . ' R . 5 . |
synthVel  : | 8 . 7 . ' 7 . 6 . ' 8 . 6 . 7 . ' 7 . 6 . ' 8 . 6 . |
```
One-bar 2+2+3+2+2 synth anchor: a staccato eighth sequence with the root on all five group starts, the fifth and third inside the groups, and a b7 inside the long group.

```pattern
style: prog-11-8
card: ProgRock/Synth/prog-11-8
genre: ProgRock
subgenre: prog-11-8
part: verseCell2
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 100-128
register: MIDI 40..96
synth[mono] : | R . 5 . ' R . 3 . ' R . b7 . R . ' 3 . b7 . ' R . 8 . |
synthVel  : | 8 . 7 . ' 7 . 6 . ' 8 . 6 . 7 . ' 7 . 6 . ' 8 . 7 . |
```
Varies verseCell1 in 2 steps: turns the fifth inside the long group into b7 and adds an octave on the last eighth, pushing into the next bar.

```pattern
style: prog-11-8
card: ProgRock/Synth/prog-11-8
genre: ProgRock
subgenre: prog-11-8
part: turnaround
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 100-128
register: MIDI 40..96
synth[mono] : | R . 5 . ' R . . . ' R . . . . . ' R . . . ' R b7 A R |
synthVel  : | 8 . 7 . ' 7 . . . ' 8 . . . . . ' 8 . . . ' 8 7 7 9 |
```
Keeps the first three group roots, then walks R-b7-A-R across the last four steps into the next section.

```pattern
style: math-rock-mixed
card: ProgRock/Synth/math-rock-mixed
genre: ProgRock
subgenre: math-rock-mixed
part: verseCell1
meter: 4/4+7/8
grouping: 4+4+4+4+4+4+6
grid: 16th
tempo: 120-144
register: MIDI 40..96
synth[mono] : | R . 5 . ' 8 . 3 . ' R . 5 . ' 8 . 3 . ' R . 5 . ' 8 . 3 . ' R . 5 . b7 . |
synthVel  : | 8 . 6 . ' 6 . 6 . ' 8 . 6 . ' 6 . 6 . ' 8 . 6 . ' 7 . 6 . ' 8 . 6 . 6 . |
```
One written bar is a 4/4 bar then a 7/8 bar: a staccato eighth sequence with the root on 1, 9 and the 7/8 group starts 17, 21 and 25, and chord tones filling the groups so the cycle is audible in the line.

```pattern
style: math-rock-mixed
card: ProgRock/Synth/math-rock-mixed
genre: ProgRock
subgenre: math-rock-mixed
part: verseCell2
meter: 4/4+7/8
grouping: 4+4+4+4+4+4+6
grid: 16th
tempo: 120-144
register: MIDI 40..96
synth[mono] : | R . 5 . ' 8 . 3 . ' R . 5 . ' 8 . 3 . ' R . 5 . ' 8 . b7 . ' R . 5 . b7 . |
synthVel  : | 8 . 6 . ' 6 . 6 . ' 8 . 6 . ' 6 . 6 . ' 8 . 6 . ' 7 . 6 . ' 8 . 6 . 6 . |
```
Varies verseCell1 in 1 step: changes the third inside the second 7/8 group to b7, tilting the long group toward the next 4/4 bar.

```pattern
style: math-rock-mixed
card: ProgRock/Synth/math-rock-mixed
genre: ProgRock
subgenre: math-rock-mixed
part: turnaround
meter: 4/4+7/8
grouping: 4+4+4+4+4+4+6
grid: 16th
tempo: 120-144
register: MIDI 40..96
synth[mono] : | R . 5 . ' 8 . . . ' R . . . ' . . . . ' R . . . ' 8 . . . ' R . 5 . b7 A |
synthVel  : | 8 . 6 . ' 6 . . . ' 8 . . . ' . . . . ' 8 . . . ' 7 . . . ' 8 . 7 . 7 8 |
```
Keeps the 4/4 group starts and the first two 7/8 group starts, then walks 5-b7-A across the last four steps into the next 4/4 downbeat.
