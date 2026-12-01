# World-Europe / Bass: Pattern Figures

Structure-only idiomatic bass figures for all six World-Europe styles. Real timing and velocity feel come from recorded performances; no dataset in the bank covers World-Europe/Bass (see `sources.md`). In flamenco, musette, klezmer and fado the bass doubles what the guitar, accordion or double bass already plays, so the figures stay close to those roles instead of inventing a pop line.

## 1. flamenco-buleria

```pattern
style: flamenco-buleria
card: World-Europe/Bass/flamenco-buleria
genre: World-Europe
subgenre: flamenco-buleria
part: verseCell1
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 96-132
register: MIDI 28..48
bass    : | R ~ . ' R ~ . ' 5 ~ . ' . b7 A |
bassVel : | 8 . . ' 6 . . ' 7 . . ' . 6 5 |
```
The thumb line of the compas: root on counts 12 and 3 (steps 1 and 4), fifth on count 6 (step 7), then b7 and a chromatic approach across counts 10 and 11 (steps 11 and 12) to turn the cycle.

```pattern
style: flamenco-buleria
card: World-Europe/Bass/flamenco-buleria
genre: World-Europe
subgenre: flamenco-buleria
part: verseCell2
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 96-132
register: MIDI 28..48
bass    : | R ~ . ' R ~ . ' 5 . 4 ' . b7 A |
bassVel : | 8 . . ' 6 . . ' 7 . 6 ' . 6 5 |
```
Varies verseCell1 in 1 step: a fourth fills count 8 (step 9) on the way down to b7.

```pattern
style: flamenco-buleria
card: World-Europe/Bass/flamenco-buleria
genre: World-Europe
subgenre: flamenco-buleria
part: turnaround
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 96-132
register: MIDI 28..48
bass    : | R ~ . ' R ~ . ' 5 . b7 ' . A . |
bassVel : | 8 . . ' 6 . . ' 7 . 6 ' . 6 . |
```
Keeps the thumb on counts 12 and 3, then turns in the last two counts with fifth, b7 and the chromatic approach.

```pattern
style: flamenco-buleria
card: World-Europe/Bass/flamenco-buleria
genre: World-Europe
subgenre: flamenco-buleria
part: verse8
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 96-132
progression: | Am | G | F | E | Am | G | F | E |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..48
bass    : | R ~ . ' R ~ . ' 5 ~ . ' . b7 A | R ~ . ' R ~ . ' 5 ~ . ' . b7 A | R ~ . ' R ~ . ' 5 . 4 ' . b7 A | R ~ . ' R ~ . ' 5 ~ . ' 6 b7 A | R ~ . ' R ~ . ' 5 ~ . ' . b7 A | R ~ . ' R ~ . ' 5 ~ . ' . b7 A | R ~ . ' R ~ . ' 5 . 6 ' . b7 A | R ~ . ' R ~ . ' 5 8 5 ' 4 b7 A |
bassVel : | 8 . . ' 6 . . ' 7 . . ' . 6 5 | 8 . . ' 6 . . ' 7 . . ' . 6 5 | 8 . . ' 6 . . ' 7 . 6 ' . 6 5 | 8 . . ' 6 . . ' 7 . . ' 5 6 5 | 8 . . ' 6 . . ' 7 . . ' . 6 5 | 8 . . ' 6 . . ' 7 . . ' . 6 5 | 8 . . ' 6 . . ' 7 . 6 ' . 6 5 | 8 . . ' 6 . . ' 7 5 6 ' 5 6 5 |```
Bars 1, 2, 5 and 6 hold the thumb line. Bar 3 adds the fourth on count 8 (step 9, one step). Bar 4 keeps counts 12 and 3 and puts a sixth pickup in the last group on count 9 (step 10). Bar 7 adds the sixth on count 8 (step 9). Bar 8 runs fifth, octave, fifth, fourth across counts 6 to 9 (steps 7 to 10) before b7 and the approach.

```pattern
style: flamenco-buleria
card: World-Europe/Bass/flamenco-buleria
genre: World-Europe
subgenre: flamenco-buleria
part: chorus8
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 96-132
progression: | F | G | Am | E7 | F | G | Am | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..48
bass    : | R ~ . ' R ~ . ' 8 ~ . ' b7 5 A | R ~ . ' R ~ . ' 8 ~ . ' b7 5 A | R ~ . ' R ~ . ' 8 . 6 ' b7 5 A | R ~ . ' R ~ . ' 8 ~ . ' b7 8 A | R ~ . ' R ~ . ' 8 ~ . ' b7 5 A | R ~ . ' R ~ . ' 8 ~ . ' b7 5 A | R ~ . ' R 5 . ' 8 ~ . ' b7 5 A | R ~ . ' R ~ . ' 8 5 4 ' b7 5 A |
bassVel : | 9 . . ' 7 . . ' 8 . . ' 6 7 6 | 9 . . ' 7 . . ' 8 . . ' 6 7 6 | 9 . . ' 7 . . ' 8 . 6 ' 6 7 6 | 9 . . ' 7 . . ' 8 . . ' 6 7 6 | 9 . . ' 7 . . ' 8 . . ' 6 7 6 | 9 . . ' 7 . . ' 8 . . ' 6 7 6 | 9 . . ' 7 6 . ' 8 . . ' 6 7 6 | 9 . . ' 7 . . ' 8 5 6 ' 6 7 6 |```
Chorus lifts over verse8 with the octave on count 6 instead of the fifth, a louder root, and a fifth on count 10. Bar 3 adds the sixth on count 8 (1 step), bar 4 turns the last group by replacing the fifth with the octave on count 10 (step 11, 1 step), bar 7 adds a fifth on count 4 (1 step), and bar 8 runs octave, fifth, fourth across counts 6 to 8 before b7 and the approach.

## 2. flamenco-rumba

```pattern
style: flamenco-rumba
card: World-Europe/Bass/flamenco-rumba
genre: World-Europe
subgenre: flamenco-rumba
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-118
register: MIDI 28..48
bass    : | R ~ . . ' . . 5 . ' R ~ . . ' . . 5 . |
bassVel : | 8 . . . ' . . 6 . ' 7 . . . ' . . 6 . |
```
Rumba bass locks to the kick: root on 1, fifth on the 'and' of 2 (step 7), root on 3 and fifth on the 'and' of 4 (step 15). It marks the 4/4, not a 12-count.

```pattern
style: flamenco-rumba
card: World-Europe/Bass/flamenco-rumba
genre: World-Europe
subgenre: flamenco-rumba
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-118
register: MIDI 28..48
bass    : | R . x . ' . . 5 . ' R ~ . . ' . . 8 . |
bassVel : | 8 . 4 . ' . . 6 . ' 7 . . . ' . . 6 . |
```
Varies verseCell1 in 2 steps: a dead-note ghost on the 'e' of 1 and an octave pop on the 'and' of 4.

```pattern
style: flamenco-rumba
card: World-Europe/Bass/flamenco-rumba
genre: World-Europe
subgenre: flamenco-rumba
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-118
register: MIDI 28..48
bass    : | R ~ . . ' 5 ~ . . ' R . b7 . ' 6 . A . |
bassVel : | 8 . . . ' 6 . . . ' 8 . 6 . ' 6 . 5 . |
```
Holds the rumba pulse through beat 2, then walks down b7, 6 and the chromatic approach across beats 3 and 4.

## 3. musette-waltz

```pattern
style: musette-waltz
card: World-Europe/Bass/musette-waltz
genre: World-Europe
subgenre: musette-waltz
part: verseCell1
same_as: Nordic/Bass/waltz
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 168-204
register: MIDI 28..48
bass    : | R ~ . . ' 5 ~ . . ' 5 ~ . . |
bassVel : | 8 . . . ' 6 . . . ' 5 . . . |```
The double bass plays the accordion's left hand: root on beat 1 (the 'oom') and fifth on beats 2 and 3 (the 'pah-pah'). Three even beats, no backbeat. Both styles share the same root-and-fifth scaffold; tempo, note length and the surrounding fills carry the style difference.

```pattern
style: musette-waltz
card: World-Europe/Bass/musette-waltz
genre: World-Europe
subgenre: musette-waltz
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 168-204
register: MIDI 28..48
bass    : | R ~ . . ' 5 ~ . . ' 5 . 8 . |
bassVel : | 8 . . . ' 6 . . . ' 5 . 5 . |
```
Varies verseCell1 in 1 step: an octave lift on the 'and' of 3 pushes into the next bar.

```pattern
style: musette-waltz
card: World-Europe/Bass/musette-waltz
genre: World-Europe
subgenre: musette-waltz
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 168-204
register: MIDI 28..48
bass    : | R ~ . . ' 5 ~ . . ' 5 b7 A . |
bassVel : | 8 . . . ' 6 . . . ' 5 5 5 . |
```
Keeps the oom-pah-pah in beat 1 and the first half of beat 2, then turns with b7 and a chromatic approach across the last two beats.

## 4. klezmer-freylekhs

```pattern
style: klezmer-freylekhs
card: World-Europe/Bass/klezmer-freylekhs
genre: World-Europe
subgenre: klezmer-freylekhs
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 28..48
bass    : | R ~ . . ' 5 ~ . . ' R ~ . . ' 5 ~ . . |
bassVel : | 8 . . . ' 6 . . . ' 8 . . . ' 6 . . . |
```
Freylekhs two-feel: root on 1 and 3, fifth on 2 and 4, both beats of each pair equal in weight. The bass and the tuba share this line in the old ensembles.

```pattern
style: klezmer-freylekhs
card: World-Europe/Bass/klezmer-freylekhs
genre: World-Europe
subgenre: klezmer-freylekhs
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 28..48
bass    : | R ~ . x ' 5 ~ . . ' R ~ . . ' 5 . 8 . |
bassVel : | 8 . . 4 ' 6 . . . ' 8 . . . ' 6 . 5 . |
```
Varies verseCell1 in 2 steps: a dead-note ghost on the 'a' of 1 and an octave lift on the 'and' of 4.

```pattern
style: klezmer-freylekhs
card: World-Europe/Bass/klezmer-freylekhs
genre: World-Europe
subgenre: klezmer-freylekhs
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 28..48
bass    : | R ~ . . ' 5 ~ . . ' R . b7 . ' 6 . A . |
bassVel : | 8 . . . ' 6 . . . ' 8 . 6 . ' 6 . 5 . |
```
Holds the two-feel through beat 2, then b7, 6 and the chromatic approach carry beats 3 and 4 into the next strain.

## 5. fado

```pattern
style: fado
card: World-Europe/Bass/fado
genre: World-Europe
subgenre: fado
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-84
register: MIDI 28..48
bass    : | R ~ . . ' . . . . ' R ~ . . ' . . . . |
bassVel : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
Fado bass is a double bass holding the root: one note on 1 and one on 3, both long. The voice and the guitarra carry the movement; the bass only anchors the chord.

```pattern
style: fado
card: World-Europe/Bass/fado
genre: World-Europe
subgenre: fado
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-84
register: MIDI 28..48
bass    : | R ~ . . ' . . . . ' b7 ~ . . ' 6 ~ . . |
bassVel : | 6 . . . ' . . . . ' 5 . . . ' 4 . . . |
```
Varies verseCell1 in 2 steps: the second root drops to b7 on beat 3 and to 6 on beat 4, the descending line that gives fado its sigh.

```pattern
style: fado
card: World-Europe/Bass/fado
genre: World-Europe
subgenre: fado
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-84
register: MIDI 28..48
bass    : | R ~ . . ' . . R . ' . . b7 . ' 6 . A . |
bassVel : | 6 . . . ' . . 5 . ' . . 5 . ' 4 . 4 . |
```
Keeps the root in beat 1 and the first half of beat 2, then descends b7, 6 and the chromatic approach through beats 3 and 4.

## 6. tarantella

```pattern
style: tarantella
card: World-Europe/Bass/tarantella
genre: World-Europe
subgenre: tarantella
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 152-184
register: MIDI 28..48
bass    : | R ~ . . . . ' 5 ~ . . . . |
bassVel : | 8 . . . . . ' 6 . . . . . |
```
Two dotted-quarter beats per bar: root on step 1 and fifth on step 7. The 6/8 is stated by the tambourine, so the bass can stay on two notes.

```pattern
style: tarantella
card: World-Europe/Bass/tarantella
genre: World-Europe
subgenre: tarantella
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 152-184
register: MIDI 28..48
bass    : | R ~ . . R . ' 5 ~ . . A . |
bassVel : | 8 . . . 6 . ' 6 . . . 5 . |
```
Varies verseCell1 in 2 steps: a root on step 5 and a chromatic approach on step 11 push into the next bar.

```pattern
style: tarantella
card: World-Europe/Bass/tarantella
genre: World-Europe
subgenre: tarantella
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 152-184
register: MIDI 28..48
bass    : | R ~ . . . . ' 5 . 8 . A . |
bassVel : | 8 . . . . . ' 6 . 6 . 5 . |
```
Keeps the two-beat root and fifth, then an octave lift and a chromatic approach fill the last three eighths.

