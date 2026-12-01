# Metal / Bass: Pattern Figures

Structure-only idiomatic bass figures for all twelve Metal styles. The bass covers the guitar riff in every one of them: drop tuning and octave doubling, palm-muted chugging, tremolo picking, gallop or power-chord doubling. Real timing and velocity come from recorded performances (see `_datasets/`).

## 1. doom-metal

```pattern
style: doom-metal
card: Metal/Bass/doom-metal
genre: Metal
subgenre: doom-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
register: MIDI 28..50
bass    : | R ~ ~ ~ ' R ~ ~ ~ ' 5 ~ ~ ~ ' b7 ~ A . |
bassVel : | 8 . . . ' 7 . . . ' 6 . . . ' 7 . 6 . |
```
Slow quarter-note doom line: root on beat 1, root again on beat 2, fifth on beat 3, flat seventh on beat 4 with a chromatic approach at the end. Written an octave below the guitar and held through its power-chord changes.

```pattern
style: doom-metal
card: Metal/Bass/doom-metal
genre: Metal
subgenre: doom-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
register: MIDI 28..50
bass    : | R ~ ~ ~ ' 8 ~ ~ ~ ' 5 ~ ~ ~ ' 6 ~ A . |
bassVel : | 8 . . . ' 7 . . . ' 6 . . . ' 6 . 6 . |
```
Varies verseCell1 in 2 steps: lifts the beat-2 root to the octave (8) and turns the beat-4 flat seventh into a sixth, so the line moves without adding notes.

```pattern
style: doom-metal
card: Metal/Bass/doom-metal
genre: Metal
subgenre: doom-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
register: MIDI 28..50
bass    : | R ~ ~ ~ ' R ~ ~ ~ ' 5 ~ 8 ~ ' b7 ~ A . |
bassVel : | 8 . . . ' 7 . . . ' 6 . 7 . ' 7 . 8 . |
```
One bar: root pulses hold beats 1 and 2, then the fifth, octave and flat seventh turn the last two beats around into the next section.

```pattern
style: doom-metal
card: Metal/Bass/doom-metal
genre: Metal
subgenre: doom-metal
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
progression: | Em | Em | C | C | Em | Em | C | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..50
bass    : | R ~ ~ ~ ' R ~ ~ ~ ' 5 ~ ~ ~ ' b7 ~ A . | R ~ ~ ~ ' R ~ ~ ~ ' 5 ~ ~ ~ ' b7 ~ A . | R ~ ~ ~ ' 8 ~ ~ ~ ' 5 ~ ~ ~ ' b7 ~ 5 . | R ~ ~ ~ ' R ~ ~ ~ ' 5 ~ ~ ~ ' 6 ~ 8 R | R ~ ~ ~ ' R ~ ~ ~ ' 5 ~ ~ ~ ' b7 ~ A . | R ~ ~ ~ ' R ~ ~ ~ ' 5 ~ ~ ~ ' b7 ~ A . | R ~ ~ ~ ' 8 ~ ~ ~ ' 5 ~ ~ ~ ' b7 ~ 5 . | R ~ ~ ~ ' 8 ~ ~ ~ ' 8 ~ ~ ~ ' 8 ~ A A |
bassVel : | 8 . . . ' 7 . . . ' 6 . . . ' 7 . 6 . | 8 . . . ' 7 . . . ' 6 . . . ' 7 . 6 . | 8 . . . ' 7 . . . ' 6 . . . ' 7 . 6 . | 8 . . . ' 7 . . . ' 6 . . . ' 6 . 6 7 | 8 . . . ' 7 . . . ' 6 . . . ' 7 . 6 . | 8 . . . ' 7 . . . ' 6 . . . ' 7 . 6 . | 8 . . . ' 7 . . . ' 6 . . . ' 7 . 6 . | 8 . . . ' 7 . . . ' 7 . . . ' 7 . 6 7 |```
Bars 1, 2, 5 and 6 hold the slow root-fifth line; bar 3 lifts the beat-2 root and answers on the fifth (2 steps); bar 4 turns the last beat with a sixth, an octave and a root (3 steps); bar 7 repeats the lift; bar 8 lifts every accent to the octave and lands on a doubled approach note.

```pattern
style: doom-metal
card: Metal/Bass/doom-metal
genre: Metal
subgenre: doom-metal
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
progression: | Em | C | G | D | Em | C | D | Em |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..50
bass    : | R 8 ~ ~ ' R 8 ~ ~ ' 5 8 ~ ~ ' b7 ~ A . | R 8 ~ ~ ' R 8 ~ ~ ' 5 8 ~ ~ ' b7 ~ A . | R 8 ~ ~ ' 8 8 ~ ~ ' 5 8 ~ ~ ' 6 ~ A . | R 8 ~ ~ ' R 8 ~ ~ ' 5 8 ~ ~ ' 8 ~ 5 R | R 8 ~ ~ ' R 8 ~ ~ ' 5 8 ~ ~ ' b7 ~ A . | R 8 ~ ~ ' R 8 ~ ~ ' 5 8 ~ ~ ' b7 ~ A . | R 8 ~ ~ ' 8 8 ~ ~ ' 5 8 ~ ~ ' 6 ~ A . | R 8 ~ ~ ' R 8 ~ ~ ' 8 8 ~ ~ ' 8 ~ b7 R |
bassVel : | 9 7 . . ' 8 7 . . ' 7 7 . . ' 7 . 6 . | 9 7 . . ' 8 7 . . ' 7 7 . . ' 7 . 6 . | 9 7 . . ' 8 7 . . ' 7 7 . . ' 6 . 6 . | 9 7 . . ' 8 7 . . ' 7 7 . . ' 8 . 7 8 | 9 7 . . ' 8 7 . . ' 7 7 . . ' 7 . 6 . | 9 7 . . ' 8 7 . . ' 7 7 . . ' 7 . 6 . | 9 7 . . ' 8 7 . . ' 7 7 . . ' 6 . 6 . | 9 7 . . ' 8 7 . . ' 8 7 . . ' 8 . 7 8 |```
Chorus8 lifts over verse8 with octave doubling on every root and higher velocity, without getting faster; bar 3 lifts the beat-2 root to the octave and turns the flat seventh into a sixth (2 steps), bar 4 turns the last group with an octave, a fifth and a root, bar 7 repeats the lift, bar 8 opens the beat-3 fifth and the beat-4 flat seventh to the octave and resolves on the flat seventh and the root.

## 2. sludge

```pattern
style: sludge
card: Metal/Bass/sludge
genre: Metal
subgenre: sludge
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-86
register: MIDI 28..50
bass    : | R x R x ' R x R x ' 5 x R x ' b7 x 5 x |
bassVel : | 9 4 7 4 ' 8 4 6 4 ' 8 4 7 4 ' 7 4 6 4 |
```
Distorted sludge line: 8th-note roots with dead notes in every gap, so the bass doubles the palm-muted riff instead of playing through it.

```pattern
style: sludge
card: Metal/Bass/sludge
genre: Metal
subgenre: sludge
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-86
register: MIDI 28..50
bass    : | R x R x ' R x R x ' 5 x R x ' 6 x 8 x |
bassVel : | 9 4 7 4 ' 8 4 6 4 ' 8 4 7 4 ' 7 4 6 4 |
```
Varies verseCell1 in 2 steps: moves the flat seventh to a sixth and the closing fifth to the octave, the two bends a sludge player would add.

```pattern
style: sludge
card: Metal/Bass/sludge
genre: Metal
subgenre: sludge
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-86
register: MIDI 28..50
bass    : | R x R x ' R x R x ' 5 . b7 . ' 5 . A . |
bassVel : | 9 4 7 4 ' 8 4 6 4 ' 8 . 7 . ' 7 . 8 . |
```
One bar: the dead-note chug holds beats 1 and 2, then the fifth, flat seventh, fifth and approach note turn the last two beats around.

## 3. thrash

```pattern
style: thrash
card: Metal/Bass/thrash
genre: Metal
subgenre: thrash
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-210
register: MIDI 28..52
bass    : | R . R R ' R . R R ' 5 . 5 5 ' R . b7 A |
bassVel : | 9 . 7 6 ' 8 . 7 6 ' 8 . 7 6 ' 8 . 7 6 |
```
Picked thrash line in unison with the riff: gallop on the root in beats 1 and 2, fifth in beat 3, root and flat seventh in beat 4, with a chromatic approach on the last 16th.

```pattern
style: thrash
card: Metal/Bass/thrash
genre: Metal
subgenre: thrash
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-210
register: MIDI 28..52
bass    : | R . R R ' R . R R ' 8 . 5 5 ' R . 6 A |
bassVel : | 9 . 7 6 ' 8 . 7 6 ' 8 . 7 6 ' 8 . 7 6 |
```
Varies verseCell1 in 2 steps: takes the beat-3 fifth up an octave and turns the flat seventh into a sixth for the run back to the root.

```pattern
style: thrash
card: Metal/Bass/thrash
genre: Metal
subgenre: thrash
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-210
register: MIDI 28..52
bass    : | R . R . ' R . R . ' 5 . b7 . ' 6 . A . |
bassVel : | 9 . 7 . ' 8 . 7 . ' 8 . 7 . ' 7 . 8 . |
```
One bar: 8th-note roots hold beats 1 and 2, then the fifth, flat seventh, sixth and approach note turn the last two beats around.

## 4. death-metal

```pattern
style: death-metal
card: Metal/Bass/death-metal
genre: Metal
subgenre: death-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 190-244
register: MIDI 28..50
bass    : | R R R R ' R R R R ' b5 b5 b5 b5 ' R R R b7 |
bassVel : | 9 7 8 7 ' 9 7 8 7 ' 9 7 8 7 ' 9 7 8 7 |
```
Tremolo-picked death metal line: straight 16ths on the root, a tritone shift in the second half, back to the root and a flat seventh at the end, matching the guitar note for note.

```pattern
style: death-metal
card: Metal/Bass/death-metal
genre: Metal
subgenre: death-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 190-244
register: MIDI 28..50
bass    : | R R R R ' R R R b5 ' b5 b5 b5 b5 ' R R R b5 |
bassVel : | 9 7 8 7 ' 9 7 8 7 ' 9 7 8 7 ' 9 7 8 7 |
```
Varies verseCell1 in 2 steps: starts the tritone one 16th early and closes on the tritone instead of the flat seventh.

```pattern
style: death-metal
card: Metal/Bass/death-metal
genre: Metal
subgenre: death-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 190-244
register: MIDI 28..50
bass    : | R R R R ' R R R R ' b5 b5 5 5 ' b7 b7 A . |
bassVel : | 9 7 8 7 ' 9 7 8 7 ' 9 7 7 6 ' 7 6 8 . |
```
One bar: tremolo 16ths hold beats 1 and 2, then the tritone, fifth, flat seventh and approach note turn the last two beats around.

## 5. black-metal

```pattern
style: black-metal
card: Metal/Bass/black-metal
genre: Metal
subgenre: black-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-212
register: MIDI 33..50
degrees: key
bass    : | R R R R ' b5 b5 b5 b5 ' R R R R ' 8 8 b5 b5 |
bassVel : | 9 7 8 7 ' 9 7 8 7 ' 9 7 8 7 ' 8 7 7 6 |
```
Tremolo black metal line in the upper register: 16ths alternating the tonic and the tritone, then the octave and tritone again. Degrees are relative to the key tonic (E), so the line drones across the chord changes.

```pattern
style: black-metal
card: Metal/Bass/black-metal
genre: Metal
subgenre: black-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-212
register: MIDI 33..50
degrees: key
bass    : | R R R R ' b5 b5 b5 b5 ' R R R R ' R 8 5 b5 |
bassVel : | 9 7 8 7 ' 9 7 8 7 ' 9 7 8 7 ' 8 7 7 6 |
```
Varies verseCell1 in 2 steps: the octave drops back to the tonic and the last tritone becomes a fifth.

```pattern
style: black-metal
card: Metal/Bass/black-metal
genre: Metal
subgenre: black-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-212
register: MIDI 33..50
degrees: key
bass    : | R R R R ' b5 b5 b5 b5 ' 5 5 b7 b7 ' A A . . |
bassVel : | 9 7 8 7 ' 9 7 8 7 ' 8 7 7 6 ' 8 6 . . |
```
One bar: the tremolo drone holds beats 1 and 2, then fifth, flat seventh and chromatic approach turn the last two beats around.

## 6. power-metal

```pattern
style: power-metal
card: Metal/Bass/power-metal
genre: Metal
subgenre: power-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-188
register: MIDI 28..52
bass    : | R R R . ' R R R . ' 8 8 8 . ' 5 b7 A . |
bassVel : | 9 7 6 . ' 8 7 6 . ' 8 7 6 . ' 7 7 6 . |
```
Power metal gallop: three 16ths on the root, a rest, the same gallop again, an octave gallop on beat 3, then the fifth, flat seventh and approach note in beat 4.

```pattern
style: power-metal
card: Metal/Bass/power-metal
genre: Metal
subgenre: power-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-188
register: MIDI 28..52
bass    : | R R R . ' R R R . ' 5 8 8 . ' 5 b7 8 . |
bassVel : | 9 7 6 . ' 8 7 6 . ' 8 7 6 . ' 7 7 6 . |
```
Varies verseCell1 in 2 steps: drops the beat-3 octave gallop to the fifth and takes the approach note up an octave.

```pattern
style: power-metal
card: Metal/Bass/power-metal
genre: Metal
subgenre: power-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-188
register: MIDI 28..52
bass    : | R R R . ' R R R . ' 5 5 5 . ' b7 b7 A . |
bassVel : | 9 7 6 . ' 8 7 6 . ' 8 7 6 . ' 7 6 8 . |
```
One bar: two root gallops hold beats 1 and 2, then the fifth, flat seventh and approach note turn the last two beats around.

## 7. metalcore

```pattern
style: metalcore
card: Metal/Bass/metalcore
genre: Metal
subgenre: metalcore
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-190
register: MIDI 28..50
bass    : | R x R x ' R x R . ' 5 x 5 x ' R x b7 x |
bassVel : | 9 4 8 4 ' 8 4 7 . ' 8 4 7 4 ' 8 4 7 4 |
```
Drop-tuned metalcore chug line: open-string root with dead notes in every gap, fifth on beat 3, root and flat seventh on beat 4, all palm-muted so the riff stays tight.

```pattern
style: metalcore
card: Metal/Bass/metalcore
genre: Metal
subgenre: metalcore
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-190
register: MIDI 28..50
bass    : | R x R x ' R x R . ' 5 x 5 x ' 8 x 5 x |
bassVel : | 9 4 8 4 ' 8 4 7 . ' 8 4 7 4 ' 8 4 7 4 |
```
Varies verseCell1 in 2 steps: takes the beat-4 root up an octave and the flat seventh down to the fifth.

```pattern
style: metalcore
card: Metal/Bass/metalcore
genre: Metal
subgenre: metalcore
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-190
register: MIDI 28..50
bass    : | R x R x ' R x R x ' 5 . b7 . ' A . . . |
bassVel : | 9 4 8 4 ' 8 4 7 4 ' 7 . 7 . ' 8 . . . |
```
One bar: dead-note chugs hold beats 1 and 2, then the fifth, flat seventh and approach note turn the last two beats around.

## 8. djent

```pattern
style: djent
card: Metal/Bass/djent
genre: Metal
subgenre: djent
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-150
register: MIDI 28..52
bass    : | R x . R ' x . R x ' . R x . ' R x x . |
bassVel : | 9 4 . 8 ' 4 . 7 4 ' . 8 4 . ' 8 4 4 . |
```
Djent chug line against the 3+3+3+3+4 kick: root and dead note at each group start, silence inside the groups, and a dead-note pair in the last four 16ths.

```pattern
style: djent
card: Metal/Bass/djent
genre: Metal
subgenre: djent
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-150
register: MIDI 28..52
bass    : | R x x R ' x . R x ' x R x . ' R x x . |
bassVel : | 9 4 4 8 ' 4 . 7 4 ' 4 8 4 . ' 8 4 4 . |
```
Varies verseCell1 in 2 steps: adds dead notes inside the first and third groups, so the riff feels displaced without changing tempo.

```pattern
style: djent
card: Metal/Bass/djent
genre: Metal
subgenre: djent
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-150
register: MIDI 28..52
bass    : | R x . R ' x . R x ' 5 . b7 . ' A . . . |
bassVel : | 9 4 . 8 ' 4 . 7 4 ' 7 . 7 . ' 8 . . . |
```
One bar: the displaced chugs hold beats 1 and 2, then the fifth, flat seventh and approach note turn the last two beats around.

## 9. nu-metal

```pattern
style: nu-metal
card: Metal/Bass/nu-metal
genre: Metal
subgenre: nu-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-106
register: MIDI 28..50
bass    : | R R . R ' . . b7 b7 ' . R . R ' . . 5 x |
bassVel : | 9 7 . 8 ' . . 7 6 ' . 8 . 7 ' . . 7 4 |
```
Drop-tuned nu-metal riff: doubled root on beat 1, a 16th push into beat 2 rest, a flat seventh pair on the 'and' of 2, then syncopated roots and a fifth with a dead note at the end.

```pattern
style: nu-metal
card: Metal/Bass/nu-metal
genre: Metal
subgenre: nu-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-106
register: MIDI 28..50
bass    : | R R . R ' . . R b7 ' . R . R ' . . 8 x |
bassVel : | 9 7 . 8 ' . . 7 6 ' . 8 . 7 ' . . 7 4 |
```
Varies verseCell1 in 2 steps: the second flat seventh becomes a root and the closing fifth jumps to the octave.

```pattern
style: nu-metal
card: Metal/Bass/nu-metal
genre: Metal
subgenre: nu-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-106
register: MIDI 28..50
bass    : | R R . R ' . . b7 b7 ' 5 . b7 . ' A . . . |
bassVel : | 9 7 . 8 ' . . 7 6 ' 8 . 7 . ' 8 . . . |
```
One bar: the syncopated riff holds beats 1 and 2, then the fifth, flat seventh and approach note turn the last two beats around.

## 10. prog-metal-7-8

```pattern
style: prog-metal-7-8
card: Metal/Bass/prog-metal-7-8
genre: Metal
subgenre: prog-metal-7-8
part: verseCell1
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 104-142
register: MIDI 28..52
bass    : | R . R 5 ' R . b7 . ' R 5 . b7 A . |
bassVel : | 9 . 7 7 ' 8 . 6 . ' 8 7 . 6 6 . |
```
7/8 bass in 4+4+6: root and fifth mark the first two groups, the flat seventh lands on the turn of the 6-group, then root, fifth and approach note close the bar.

```pattern
style: prog-metal-7-8
card: Metal/Bass/prog-metal-7-8
genre: Metal
subgenre: prog-metal-7-8
part: verseCell2
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 104-142
register: MIDI 28..52
bass    : | R . R 5 ' R . b7 . ' R 8 . 6 A . |
bassVel : | 9 . 7 7 ' 8 . 6 . ' 8 7 . 6 6 . |
```
Varies verseCell1 in 2 steps: takes the fifth in the 6-group up an octave and the flat seventh down to a sixth.

```pattern
style: prog-metal-7-8
card: Metal/Bass/prog-metal-7-8
genre: Metal
subgenre: prog-metal-7-8
part: turnaround
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 104-142
register: MIDI 28..52
bass    : | R . R 5 ' R . b7 . ' 5 . b7 . 6 A |
bassVel : | 9 . 7 7 ' 8 . 6 . ' 8 . 7 . 7 8 |
```
One bar: the 4+4 opening holds, then the 6-group turns around on the fifth, flat seventh, sixth and approach note.

## 11. prog-metal-11-8

```pattern
style: prog-metal-11-8
card: Metal/Bass/prog-metal-11-8
genre: Metal
subgenre: prog-metal-11-8
part: verseCell1
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 92-136
register: MIDI 28..55
bass    : | R . R . ' R . 5 . ' b7 . R 5 . b7 ' R . 5 . ' R . b7 A |
bassVel : | 9 . 7 . ' 8 . 7 . ' 6 . 8 6 . 6 ' 7 . 7 . ' 8 . 6 7 |
```
11/8 bass in 4+4+6+4+4: root on each group, fifth in the first 4-group, flat seventh at the start of the 6-group, then root, fifth and approach note across the last two groups.

```pattern
style: prog-metal-11-8
card: Metal/Bass/prog-metal-11-8
genre: Metal
subgenre: prog-metal-11-8
part: verseCell2
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 92-136
register: MIDI 28..55
bass    : | R . R . ' R . 5 . ' b7 . R 8 . b7 ' R . 5 . ' R . 6 A |
bassVel : | 9 . 7 . ' 8 . 7 . ' 6 . 8 6 . 6 ' 7 . 7 . ' 8 . 6 7 |
```
Varies verseCell1 in 2 steps: opens the 6-group fifth to the octave and drops the last flat seventh to a sixth.

```pattern
style: prog-metal-11-8
card: Metal/Bass/prog-metal-11-8
genre: Metal
subgenre: prog-metal-11-8
part: turnaround
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 92-136
register: MIDI 28..55
bass    : | R . R . ' R . 5 . ' b7 . R 5 . b7 ' 5 . b7 . ' 5 . 6 A |
bassVel : | 9 . 7 . ' 8 . 7 . ' 6 . 8 6 . 6 ' 7 . 6 . ' 7 . 7 8 |
```
One bar: the first three groups hold, then the last two 4-groups turn around on the fifth, flat seventh, sixth and approach note.

## 12. prog-metal-13-8

```pattern
style: prog-metal-13-8
card: Metal/Bass/prog-metal-13-8
genre: Metal
subgenre: prog-metal-13-8
part: verseCell1
meter: 13/8
grouping: 6+6+6+8
grid: 16th
tempo: 92-136
register: MIDI 28..55
bass    : | R . R 5 . R ' . b7 . 5 R . ' . b7 5 . R . ' 5 . b7 . R . A . |
bassVel : | 9 . 7 7 . 8 ' . 6 . 6 8 . ' . 6 6 . 8 . ' 7 . 6 . 8 . 6 . |
```
13/8 bass in 6+6+6+8: root and fifth mark each 6-group, the flat seventh turns the second group, and the last 8-group climbs root, fifth, flat seventh and approach note.

```pattern
style: prog-metal-13-8
card: Metal/Bass/prog-metal-13-8
genre: Metal
subgenre: prog-metal-13-8
part: verseCell2
meter: 13/8
grouping: 6+6+6+8
grid: 16th
tempo: 92-136
register: MIDI 28..55
bass    : | R . R 5 . R ' . b7 . 8 R . ' . b7 5 . R . ' 5 . 6 . R . A . |
bassVel : | 9 . 7 7 . 8 ' . 6 . 6 8 . ' . 6 6 . 8 . ' 7 . 6 . 8 . 6 . |
```
Varies verseCell1 in 2 steps: takes the fifth in the second group up an octave and the flat seventh before the close down to a sixth.

```pattern
style: prog-metal-13-8
card: Metal/Bass/prog-metal-13-8
genre: Metal
subgenre: prog-metal-13-8
part: turnaround
meter: 13/8
grouping: 6+6+6+8
grid: 16th
tempo: 92-136
register: MIDI 28..55
bass    : | R . R 5 . R ' . b7 . 5 R . ' . b7 5 . R . ' 5 . b7 . 6 . A . |
bassVel : | 9 . 7 7 . 8 ' . 6 . 6 8 . ' . 6 6 . 8 . ' 7 . 6 . 7 . 8 . |
```
One bar: the first three 6-groups hold, then the last 8-group turns around on the fifth, flat seventh, sixth and approach note.
