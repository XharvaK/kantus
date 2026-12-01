# Nordic / Bass: Pattern Figures

Structure-only idiomatic bass figures for the five Nordic styles. Real timing and velocity feel must come from recorded performances; no dataset in `_datasets/datasets.jsonl` covers Nordic. The bass serves the dance pulse, not a pop or rock groove.

## 1. polska

```pattern
style: polska
card: Nordic/Bass/polska
genre: Nordic
subgenre: polska
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 104-124
register: MIDI 28..52
bass    : | R ~ ~ . ' . . . . ' 5 ~ . . |
bassVel : | 8 . . . ' . . . . ' 6 . . . |
```
Main polska bass anchor: root on the long beat 1, beat 2 open, fifth on the lift beat 3. The line leans across the bar instead of pumping all three beats.

```pattern
style: polska
card: Nordic/Bass/polska
genre: Nordic
subgenre: polska
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 104-124
register: MIDI 28..52
bass    : | R ~ ~ . ' . x . . ' 5 ~ . 8 |
bassVel : | 8 . . . ' . 3 . . ' 6 . . 6 |
```
Varies verseCell1 in 2 steps: adds a muted ghost on the 'e' of 2 and an octave pickup on the 'a' of 3.

```pattern
style: polska
card: Nordic/Bass/polska
genre: Nordic
subgenre: polska
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 104-124
register: MIDI 28..52
bass    : | R ~ ~ . ' 5 . 6 . ' b7 ~ A ~ |
bassVel : | 8 . . . ' 6 . 5 . ' 6 . 7 . |
```
Holds the long beat 1, then turns around across the last two beats with fifth, sixth, b7 and a chromatic approach into the next root.

```pattern
style: polska
card: Nordic/Bass/polska
genre: Nordic
subgenre: polska
part: verse8
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 104-120
progression: | Dm | Dm | C | Dm | Dm | Dm | Bb | A |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..52
bass    : | R ~ ~ . ' . . . . ' 5 ~ . . | R ~ ~ . ' . . . . ' 5 ~ . . | R ~ ~ . ' . x . . ' 5 ~ . 8 | R ~ ~ . ' . . . . ' 5 . 6 . | R ~ ~ . ' . . . . ' 5 ~ . . | R ~ ~ . ' . . . . ' 5 ~ . . | R ~ ~ . ' . . . . ' 5 ~ b7 8 | R ~ ~ . ' 5 . 6 . ' b7 . A . |
bassVel : | 8 . . . ' . . . . ' 6 . . . | 8 . . . ' . . . . ' 6 . . . | 8 . . . ' . 3 . . ' 6 . . 6 | 8 . . . ' . . . . ' 6 . 5 . | 8 . . . ' . . . . ' 6 . . . | 8 . . . ' . . . . ' 6 . . . | 8 . . . ' . . . . ' 6 . 5 6 | 8 . . . ' 6 . 5 . ' 6 . 7 . |```
Bars 1, 2, 5 and 6 hold the long-beat anchor; bar 3 adds a ghost and an octave (2 steps); bar 4 turns around in the last group (2 steps); bar 7 adds b7 and an octave pickup (2 steps); bar 8 walks 5-6-b7-A across the last two beats into the chorus.

```pattern
style: polska
card: Nordic/Bass/polska
genre: Nordic
subgenre: polska
part: chorus8
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 104-120
progression: | Dm | F | C | Dm | Dm | F | Bb | A |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..52
bass    : | R ~ ~ . ' . . x 8 ' ~ . . 5 | R ~ ~ . ' . . x 8 ' ~ . . 5 | R ~ ~ . ' . 5 x 8 ' ~ . . 6 | R ~ ~ . ' . . x 8 ' 8 . 6 . | R ~ ~ . ' . . x 8 ' ~ . . 5 | R ~ ~ . ' . . x 8 ' ~ . . 5 | R ~ ~ . ' . . x 8 ' ~ . b7 8 | R ~ ~ . ' 5 . 6 . ' b7 . A . |
bassVel : | 9 . . . ' . . 4 8 ' . . . 6 | 9 . . . ' . . 4 8 ' . . . 6 | 9 . . . ' . 5 4 8 ' . . . 6 | 9 . . . ' . . 4 8 ' 8 . 6 . | 9 . . . ' . . 4 8 ' . . . 6 | 9 . . . ' . . 4 8 ' . . . 6 | 9 . . . ' . . 4 8 ' . . 7 8 | 9 . . . ' 7 . 8 . ' 7 . 7 . |```
Chorus8 lifts over verse8 with a stronger long beat, a muted ghost and an octave on beat 2, and a fifth pickup on the 'a' of 3; bar 3 adds a fifth on the 'e' of 2 and lifts the pickup (2 steps), bar 4 fills the last group (3 steps), bar 7 adds b7 and an octave (2 steps), and bar 8 walks 5-6-b7-A into the next section.

## 2. halling

```pattern
style: halling
card: Nordic/Bass/halling
genre: Nordic
subgenre: halling
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
register: MIDI 28..52
bass    : | R ~ . . ' 5 ~ . . |
bassVel : | 8 . . . ' 6 . . . |
```
Main halling bass anchor: root on 1, fifth on 2, with the second beat short and light.

```pattern
style: halling
card: Nordic/Bass/halling
genre: Nordic
subgenre: halling
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
register: MIDI 28..52
bass    : | R ~ . . ' 5 ~ . 8 |
bassVel : | 8 . . . ' 6 . . 5 |
```
Varies verseCell1 in 1 step: adds an octave pickup on the 'a' of 2.

```pattern
style: halling
card: Nordic/Bass/halling
genre: Nordic
subgenre: halling
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
register: MIDI 28..52
bass    : | R ~ . . ' 5 . A . |
bassVel : | 8 . . . ' 6 . 7 . |
```
Holds the first beat, then turns around on beat 2 with a fifth and a chromatic approach into the next root.

## 3. waltz

```pattern
style: waltz
card: Nordic/Bass/waltz
genre: Nordic
subgenre: waltz
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 92-124
register: MIDI 28..52
bass    : | R ~ . . ' 5 ~ . . ' 5 ~ . . |
bassVel : | 7 . . . ' 5 . . . ' 5 . . . |
```
Main waltz bass anchor: root on 1, fifth on 2 and 3, light and even. This is the waltz, not the polska.

```pattern
style: waltz
card: Nordic/Bass/waltz
genre: Nordic
subgenre: waltz
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 92-124
register: MIDI 28..52
bass    : | R ~ . . ' 5 ~ . . ' 3 ~ . . |
bassVel : | 7 . . . ' 5 . . . ' 5 . . . |
```
Varies verseCell1 in 1 step: moves the third-beat fifth to the third, a light colour change.

```pattern
style: waltz
card: Nordic/Bass/waltz
genre: Nordic
subgenre: waltz
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 92-124
register: MIDI 28..52
bass    : | R ~ . . ' 5 . 6 . ' b7 ~ A ~ |
bassVel : | 7 . . . ' 6 . 5 . ' 6 . 7 . |
```
Holds the first beat, then turns around across the last two beats with fifth, sixth, b7 and a chromatic approach.

## 4. schottis

```pattern
style: schottis
card: Nordic/Bass/schottis
genre: Nordic
subgenre: schottis
part: verseCell1
same_as: Nordic/Bass/halling
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-128
register: MIDI 28..52
bass    : | R ~ . . ' 5 ~ . . |
bassVel : | 8 . . . ' 7 . . . |```
Main schottis bass anchor: root on 1, fifth on 2, with the second beat a lift. Both styles share the same root-and-fifth scaffold; tempo, note length and the surrounding fills carry the style difference.

```pattern
style: schottis
card: Nordic/Bass/schottis
genre: Nordic
subgenre: schottis
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-128
register: MIDI 28..52
bass    : | R ~ . . ' 5 ~ . 8 |
bassVel : | 8 . . . ' 7 . . 5 |
```
Varies verseCell1 in 1 step: adds an octave pickup on the 'a' of 2.

```pattern
style: schottis
card: Nordic/Bass/schottis
genre: Nordic
subgenre: schottis
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-128
register: MIDI 28..52
bass    : | R ~ . . ' 5 . A . |
bassVel : | 8 . . . ' 7 . 7 . |
```
Holds the first beat, then turns around on beat 2 with a fifth and a chromatic approach.

## 5. drone-tunes

```pattern
style: drone-tunes
card: Nordic/Bass/drone-tunes
genre: Nordic
subgenre: drone-tunes
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
register: MIDI 28..48
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ 5 |
bassVel : | 7 . . . ' . . . . ' . . . . ' . . . 5 |
```
Main drone-tune bass anchor: a continuous tonic drone, with the fifth only at the end of the bar. The tune is modal, not a chord progression.

```pattern
style: drone-tunes
card: Nordic/Bass/drone-tunes
genre: Nordic
subgenre: drone-tunes
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
register: MIDI 28..48
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ 5 |
bassVel : | 7 . . . ' . . . . ' 6 . . . ' . . . 5 |
```
Varies verseCell1 in 1 step: adds a fifth on beat 3, then returns to the drone.

```pattern
style: drone-tunes
card: Nordic/Bass/drone-tunes
genre: Nordic
subgenre: drone-tunes
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
register: MIDI 28..48
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ 8 ~ |
bassVel : | 7 . . . ' . . . . ' 6 . . . ' . . 5 . |
```
Holds the drone, then marks the last two beats with a fifth and an octave. No chord change and no cadence.
