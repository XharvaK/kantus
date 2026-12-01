# Metal / Keys: Pattern Figures

Structure-only idiomatic keyboard figures for all twelve Metal styles. Metal keys are not a lead instrument: organ, piano, Rhodes and Mellotron double the riff, hold pads under it, or answer it in the gaps. The figures show how the left hand covers the missing guitar with power chords and octaves, and what the right hand adds. Real timing and velocity come from recordings (see `_datasets/`); no dataset lists Metal/Keys.

## 1. doom-metal

```pattern
style: doom-metal
card: Metal/Keys/doom-metal
genre: Metal
subgenre: doom-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
register: MIDI 36..67
keysLH[unison+12] : | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel         : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[open5]     : | . . . . ' . . . . ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel         : | . . . . ' . . . . ' 6 . . . ' . . . . |
```
Organ or Mellotron doubling the doom riff: left hand holds open octaves on the chord root, right hand holds a power chord from beat 3, both sustaining through the guitar's chord changes. Register 36..67.

```pattern
style: doom-metal
card: Metal/Keys/doom-metal
genre: Metal
subgenre: doom-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
register: MIDI 36..67
keysLH[unison+12] : | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ 8 |
keysLHVel         : | 7 . . . ' . . . . ' 6 . . . ' . . . 6 |
keysRH[open5]     : | . . . . ' . . . . ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
keysRHVel         : | . . . . ' . . . . ' 6 . . . ' 6 . . . |
```
Varies verseCell1 in 2 steps: the right hand adds a power-chord stab on beat 4 and the left hand answers with an octave on the last 16th.

```pattern
style: doom-metal
card: Metal/Keys/doom-metal
genre: Metal
subgenre: doom-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
register: MIDI 36..67
keysLH[unison+12] : | R+8 ~ ~ ~ ' R+8 ~ ~ ~ ' R+8 ~ ~ ~ ' R+8 ~ ~ ~ |
keysLHVel         : | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . . |
keysRH[open5]     : | . . . . ' . . . . ' R+5 ~ . . ' R+5 ~ . . |
keysRHVel         : | . . . . ' . . . . ' 6 . . . ' 6 . . . |
```
One bar: the sustained octave and power chord hold beats 1 and 2, then four quarter-note power chords turn the last two beats around.

```pattern
style: doom-metal
card: Metal/Keys/doom-metal
genre: Metal
subgenre: doom-metal
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
progression: | Em | Em | C | C | Em | Em | C | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..67
keysLH[unison+12] : | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ R+8 ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ R+8 ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ R+8 |
keysLHVel         : | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . 6 . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . 6 . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . 7 |
keysRH[open5]     : | . . . . ' . . . . ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | . . . . ' . . . . ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | . . . . ' . . . . ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ | . . . . ' . . . . ' R+5 ~ ~ ~ ' R+5 ~ R+5 ~ | . . . . ' . . . . ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | . . . . ' . . . . ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | . . . . ' . . . . ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ | . . . . ' . . . . ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ |
keysRHVel         : | . . . . ' . . . . ' 6 . . . ' . . . . | . . . . ' . . . . ' 6 . . . ' . . . . | . . . . ' . . . . ' 6 . . . ' 6 . . . | . . . . ' . . . . ' 6 . . . ' 6 . 6 . | . . . . ' . . . . ' 6 . . . ' . . . . | . . . . ' . . . . ' 6 . . . ' . . . . | . . . . ' . . . . ' 6 . . . ' 6 . . . | . . . . ' . . . . ' 6 . 6 . ' 6 . 6 . |```
Bars 1, 2, 5 and 6 hold the sustained octave and the beat-3 power chord; bar 3 adds a right-hand stab and a left-hand octave (2 steps); bar 4 answers in the last group with two power chords; bar 7 repeats the bar 3 lift; bar 8 adds three right-hand stabs and an octave on the last 16th.

```pattern
style: doom-metal
card: Metal/Keys/doom-metal
genre: Metal
subgenre: doom-metal
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
progression: | Em | C | G | D | Em | C | D | Em |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..67
keysLH[unison+12] : | R+8 ~ ~ ~ ' R+8 ~ ~ ~ ' R+8 ~ ~ ~ ' R+8 ~ ~ ~ | R+8 ~ ~ ~ ' R+8 ~ ~ ~ ' R+8 ~ ~ ~ ' R+8 ~ ~ ~ | R+8 ~ ~ ~ ' R+8 R+8 ~ ~ ' R+8 ~ ~ ~ ' R+8 ~ ~ ~ | R+8 ~ ~ ~ ' R+8 ~ ~ ~ ' R+8 ~ ~ ~ ' R+8 ~ ~ ~ | R+8 ~ ~ ~ ' R+8 ~ ~ ~ ' R+8 ~ ~ ~ ' R+8 ~ ~ ~ | R+8 ~ ~ ~ ' R+8 ~ ~ ~ ' R+8 ~ ~ ~ ' R+8 ~ ~ ~ | R+8 ~ ~ ~ ' R+8 R+8 ~ ~ ' R+8 ~ ~ ~ ' R+8 ~ ~ ~ | R+8 ~ ~ ~ ' R+8 ~ ~ ~ ' R+8 ~ ~ ~ ' R+8 R+8 ~ ~ |
keysLHVel         : | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . | 8 . . . ' 7 7 . . ' 8 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . | 8 . . . ' 7 7 . . ' 8 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 7 8 . . |
keysRH[open5]     : | . . R+5 ~ ' . . R+5 ~ ' . . R+5 ~ ' . . R+5 ~ | . . R+5 ~ ' . . R+5 ~ ' . . R+5 ~ ' . . R+5 ~ | . . R+5 ~ ' . . R+5 ~ ' R+5 . R+5 ~ ' . . R+5 ~ | . . R+5 ~ ' . . R+5 ~ ' . . R+5 ~ ' R+5 . R+5 ~ | . . R+5 ~ ' . . R+5 ~ ' . . R+5 ~ ' . . R+5 ~ | . . R+5 ~ ' . . R+5 ~ ' . . R+5 ~ ' . . R+5 ~ | . . R+5 ~ ' . . R+5 ~ ' R+5 . R+5 ~ ' . . R+5 ~ | . . R+5 ~ ' . . R+5 ~ ' R+5 . R+5 ~ ' R+5 . R+5 ~ |
keysRHVel         : | . . 7 . ' . . 7 . ' . . 7 . ' . . 7 . | . . 7 . ' . . 7 . ' . . 7 . ' . . 7 . | . . 7 . ' . . 7 . ' 7 . 7 . ' . . 7 . | . . 7 . ' . . 7 . ' . . 7 . ' 7 . 7 . | . . 7 . ' . . 7 . ' . . 7 . ' . . 7 . | . . 7 . ' . . 7 . ' . . 7 . ' . . 7 . | . . 7 . ' . . 7 . ' 7 . 7 . ' . . 7 . | . . 7 . ' . . 7 . ' 8 . 8 . ' 8 . 8 . |```
Chorus8 lifts over verse8 with quarter-note left-hand octaves and offbeat right-hand power chords at higher velocity; bar 3 adds an octave on the 'and' of 2 and a right-hand stab on beat 3 (2 steps), bar 4 answers with a single power chord in the last group, bar 7 repeats the bar 3 lift, bar 8 adds a stab on beat 3 and two octave-topped chords in the last group.

## 2. sludge

```pattern
style: sludge
card: Metal/Keys/sludge
genre: Metal
subgenre: sludge
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-86
register: MIDI 36..67
keysLH[open5] : | R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . |
keysLHVel     : | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . |
keysRH[mono]  : | R . R . ' R . R . ' 5 . R . ' b7 . 5 . |
keysRHVel     : | 6 . 6 . ' 6 . 6 . ' 7 . 6 . ' 6 . 6 . |
```
Distorted organ or e-piano doubling the sludge chug: left hand plays a power chord on every 8th, right hand plays the same single-note roots with dead-note space, both dirty enough to blend with the bass. Register 36..67.

```pattern
style: sludge
card: Metal/Keys/sludge
genre: Metal
subgenre: sludge
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-86
register: MIDI 36..67
keysLH[open5] : | R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . |
keysLHVel     : | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . |
keysRH[mono]  : | R . R . ' R . R . ' 5 . R . ' 6 . 8 . |
keysRHVel     : | 6 . 6 . ' 6 . 6 . ' 7 . 6 . ' 6 . 6 . |
```
Varies verseCell1 in 2 steps: right hand moves the flat seventh to a sixth and the last fifth to the octave.

```pattern
style: sludge
card: Metal/Keys/sludge
genre: Metal
subgenre: sludge
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-86
register: MIDI 36..67
keysLH[open5] : | R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . |
keysLHVel     : | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . |
keysRH[mono]  : | R . R . ' R . R . ' 5 . b7 . ' 6 . A . |
keysRHVel     : | 6 . 6 . ' 6 . 6 . ' 7 . 6 . ' 6 . 6 . |
```
One bar: the 8th-note power chords and the single-note riff hold beats 1 and 2, then the fifth, flat seventh, sixth and approach note turn the last two beats around.

## 3. thrash

```pattern
style: thrash
card: Metal/Keys/thrash
genre: Metal
subgenre: thrash
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-210
register: MIDI 40..79
keysLH[open5] : | R+5 . R+5 R+5 ' R+5 . R+5 R+5 ' R+5 . R+5 R+5 ' R+5 . R+5 R+5 |
keysLHVel     : | 8 . 6 6 ' 7 . 6 6 ' 7 . 6 6 ' 7 . 6 6 |
keysRH[mono]  : | 5 . . . ' 5 . . . ' 5 . . . ' b7 . A . |
keysRHVel     : | 6 . . . ' 6 . . . ' 6 . . . ' 6 . 6 . |
```
Piano or organ doubling the thrash riff: left hand pounds power chords on the gallop, right hand adds a single-note fifth line on the phrase points. Register 40..79.

```pattern
style: thrash
card: Metal/Keys/thrash
genre: Metal
subgenre: thrash
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-210
register: MIDI 40..79
keysLH[open5] : | R+5 . R+5 R+5 ' R+5 . R+5 R+5 ' R+5 . R+5 R+5 ' R+5 . R+5 R+5 |
keysLHVel     : | 8 . 6 6 ' 7 . 6 6 ' 7 . 6 6 ' 7 . 6 6 |
keysRH[mono]  : | 5 . . . ' 5 . . . ' 8 . . . ' 6 . A . |
keysRHVel     : | 6 . . . ' 6 . . . ' 6 . . . ' 6 . 6 . |
```
Varies verseCell1 in 2 steps: right hand takes the beat-3 fifth up an octave and the flat seventh down to a sixth.

```pattern
style: thrash
card: Metal/Keys/thrash
genre: Metal
subgenre: thrash
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-210
register: MIDI 40..79
keysLH[open5] : | R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . |
keysLHVel     : | 8 . 6 . ' 7 . 6 . ' 8 . 6 . ' 7 . 6 . |
keysRH[mono]  : | 5 . . . ' 5 . . . ' 5 . b7 . ' 6 . A . |
keysRHVel     : | 6 . . . ' 6 . . . ' 6 . 6 . ' 6 . 6 . |
```
One bar: the gallop power chords hold beats 1 and 2, then right-hand fifth, flat seventh, sixth and approach note turn the last two beats around.

## 4. death-metal

```pattern
style: death-metal
card: Metal/Keys/death-metal
genre: Metal
subgenre: death-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 190-244
register: MIDI 36..72
keysLH[open5] : | R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . |
keysLHVel     : | 8 . 6 . ' 8 . 6 . ' 8 . 6 . ' 8 . 6 . |
keysRH[mono]  : | R R R R ' R R R R ' b5 b5 b5 b5 ' R R R b7 |
keysRHVel     : | 7 5 6 5 ' 7 5 6 5 ' 7 5 6 5 ' 7 5 6 5 |
```
Distorted organ doubling the death metal tremolo: left hand stabs a power chord on every 8th, right hand plays the 16th tremolo line an octave above the bass. Register 36..72.

```pattern
style: death-metal
card: Metal/Keys/death-metal
genre: Metal
subgenre: death-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 190-244
register: MIDI 36..72
keysLH[open5] : | R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . |
keysLHVel     : | 8 . 6 . ' 8 . 6 . ' 8 . 6 . ' 8 . 6 . |
keysRH[mono]  : | R R R R ' R R R b5 ' b5 b5 b5 b5 ' R R R b5 |
keysRHVel     : | 7 5 6 5 ' 7 5 6 5 ' 7 5 6 5 ' 7 5 6 5 |
```
Varies verseCell1 in 2 steps: the right-hand tremolo shifts to the tritone one 16th early and ends on the tritone.

```pattern
style: death-metal
card: Metal/Keys/death-metal
genre: Metal
subgenre: death-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 190-244
register: MIDI 36..72
keysLH[open5] : | R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . |
keysLHVel     : | 8 . 6 . ' 8 . 6 . ' 8 . 6 . ' 8 . 6 . |
keysRH[mono]  : | R R R R ' R R R R ' b5 b5 5 5 ' b7 b7 A . |
keysRHVel     : | 7 5 6 5 ' 7 5 6 5 ' 7 5 6 5 ' 7 5 6 . |
```
One bar: the 8th power chords and the tremolo hold beats 1 and 2, then tritone, fifth, flat seventh and approach note turn the last two beats around.

## 5. black-metal

```pattern
style: black-metal
card: Metal/Keys/black-metal
genre: Metal
subgenre: black-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-212
register: MIDI 43..79
keysLH[open5] : | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
keysLHVel     : | 6 . . . ' 5 . . . ' 6 . . . ' 5 . . . |
keysRH[mono]  : | R R R R ' b5 b5 b5 b5 ' R R R R ' 8 8 b5 b5 |
keysRHVel     : | 6 4 5 4 ' 6 4 5 4 ' 6 4 5 4 ' 5 4 5 4 |
```
Cold organ or choir pad doubling the black metal tremolo: left hand holds a power chord on each quarter, right hand plays the 16th tonic and tritone line high and thin. Register 43..79.

```pattern
style: black-metal
card: Metal/Keys/black-metal
genre: Metal
subgenre: black-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-212
register: MIDI 43..79
keysLH[open5] : | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
keysLHVel     : | 6 . . . ' 5 . . . ' 6 . . . ' 5 . . . |
keysRH[mono]  : | R R R R ' b5 b5 b5 b5 ' R R R R ' R 8 5 b5 |
keysRHVel     : | 6 4 5 4 ' 6 4 5 4 ' 6 4 5 4 ' 5 4 5 4 |
```
Varies verseCell1 in 2 steps: the octave drops back to the tonic and the last tritone becomes a fifth.

```pattern
style: black-metal
card: Metal/Keys/black-metal
genre: Metal
subgenre: black-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-212
register: MIDI 43..79
keysLH[open5] : | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
keysLHVel     : | 6 . . . ' 5 . . . ' 6 . . . ' 5 . . . |
keysRH[mono]  : | R R R R ' b5 b5 b5 b5 ' 5 5 b7 b7 ' A A . . |
keysRHVel     : | 6 4 5 4 ' 6 4 5 4 ' 5 4 5 4 ' 5 4 . . |
```
One bar: the held power chords and tremolo drone hold beats 1 and 2, then fifth, flat seventh and approach note turn the last two beats around.

## 6. power-metal

```pattern
style: power-metal
card: Metal/Keys/power-metal
genre: Metal
subgenre: power-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-188
register: MIDI 40..84
keysLH[open5] : | R+5 R+5 R+5 . ' R+5 R+5 R+5 . ' R+5 R+5 R+5 . ' R+5 R+5 R+5 . |
keysLHVel     : | 8 6 5 . ' 8 6 5 . ' 8 6 5 . ' 8 6 5 . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ |
keysRHVel     : | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . . |
```
Piano or synth brass doubling the power metal gallop: left hand plays the power-chord gallop with the guitar, right hand stabs block triads on each beat. Register 40..84.

```pattern
style: power-metal
card: Metal/Keys/power-metal
genre: Metal
subgenre: power-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-188
register: MIDI 40..84
keysLH[open5] : | R+5 R+5 R+5 . ' R+5 R+5 R+5 . ' R+5 R+5 R+5 . ' R+5 R+5 R+5 . |
keysLHVel     : | 8 6 5 . ' 8 6 5 . ' 8 6 5 . ' 8 6 5 . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ |
keysRHVel     : | 7 . . . ' 6 . . . ' 7 . . . ' 7 . . . |
```
Varies verseCell1 in 1 step: right hand opens the beat-4 triad to a brighter first-inversion voicing.

```pattern
style: power-metal
card: Metal/Keys/power-metal
genre: Metal
subgenre: power-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-188
register: MIDI 40..84
keysLH[open5] : | R+5 R+5 R+5 . ' R+5 R+5 R+5 . ' R+5 . R+5 . ' R+5 . R+5 . |
keysLHVel     : | 8 6 5 . ' 8 6 5 . ' 8 . 6 . ' 8 . 6 . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ |
keysRHVel     : | 7 . . . ' 6 . . . ' 7 . . . ' 7 . . . |
```
One bar: the gallop and block triads hold beats 1 and 2, then the left-hand gallop and the bright inversion turn the last two beats around.

## 7. metalcore

```pattern
style: metalcore
card: Metal/Keys/metalcore
genre: Metal
subgenre: metalcore
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-190
register: MIDI 36..72
keysLH[open5] : | R+5 R+5 R+5 R+5 ' R+5 R+5 R+5 . ' R+5 R+5 R+5 . ' R+5 R+5 R+5 . |
keysLHVel     : | 8 6 7 6 ' 8 6 7 . ' 8 6 7 . ' 8 6 7 . |
keysRH[mono]  : | R . . . ' . . b7 . ' . . 5 . ' . . A . |
keysRHVel     : | 6 . . . ' . . 5 . ' . . 6 . ' . . 6 . |
```
Low organ or synth doubling the metalcore chug: left hand chugs power chords on every 16th of the riff, right hand answers with a sparse single-note line in the gaps. Register 36..72.

```pattern
style: metalcore
card: Metal/Keys/metalcore
genre: Metal
subgenre: metalcore
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-190
register: MIDI 36..72
keysLH[open5] : | R+5 R+5 R+5 R+5 ' R+5 R+5 R+5 . ' R+5 R+5 R+5 . ' R+5 R+5 R+5 . |
keysLHVel     : | 8 6 7 6 ' 8 6 7 . ' 8 6 7 . ' 8 6 7 . |
keysRH[mono]  : | R . . . ' . . b7 . ' . . 8 . ' . . b7 . |
keysRHVel     : | 6 . . . ' . . 5 . ' . . 6 . ' . . 6 . |
```
Varies verseCell1 in 2 steps: right hand takes the beat-3 answer up an octave and the last approach note down to the flat seventh.

```pattern
style: metalcore
card: Metal/Keys/metalcore
genre: Metal
subgenre: metalcore
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-190
register: MIDI 36..72
keysLH[open5] : | R+5 R+5 R+5 R+5 ' R+5 R+5 R+5 . ' R+5 R+5 R+5 . ' R+5 R+5 R+5 . |
keysLHVel     : | 8 6 7 6 ' 8 6 7 . ' 8 6 7 . ' 8 6 7 . |
keysRH[mono]  : | R . . . ' . . b7 . ' 5 . b7 . ' 6 . A . |
keysRHVel     : | 6 . . . ' . . 5 . ' 6 . 6 . ' 6 . 6 . |
```
One bar: the chugging power chords hold beats 1 and 2, then fifth, flat seventh, sixth and approach note turn the last two beats around.

## 8. djent

```pattern
style: djent
card: Metal/Keys/djent
genre: Metal
subgenre: djent
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-150
register: MIDI 36..72
keysLH[open5] : | R+5 . . R+5 ' . . R+5 . ' . R+5 . . ' R+5 . . R+5 |
keysLHVel     : | 8 . . 7 ' . . 7 . ' . 8 . . ' 7 . . 6 |
keysRH[mono]  : | 8 . . . ' . . . . ' . . . . ' 5 . . . |
keysRHVel     : | 7 . . . ' . . . . ' . . . . ' 6 . . . |
```
Gated pad or clean electric piano doubling the djent group starts: left hand holds a power chord on each of the 3+3+3+3+4 accents, right hand answers with a single high note in the gaps. Register 36..72.

```pattern
style: djent
card: Metal/Keys/djent
genre: Metal
subgenre: djent
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-150
register: MIDI 36..72
keysLH[open5] : | R+5 . . R+5 ' . . R+5 . ' . R+5 . . ' R+5 . . R+5 |
keysLHVel     : | 8 . . 7 ' . . 7 . ' . 8 . . ' 7 . . 6 |
keysRH[mono]  : | 8 . . . ' . . . . ' b7 . . . ' 8 . . . |
keysRHVel     : | 7 . . . ' . . . . ' 6 . . . ' 6 . . . |
```
Varies verseCell1 in 2 steps: the right-hand answer moves to the flat seventh in the third group and the fifth becomes an octave.

```pattern
style: djent
card: Metal/Keys/djent
genre: Metal
subgenre: djent
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-150
register: MIDI 36..72
keysLH[open5] : | R+5 . . R+5 ' . . R+5 . ' . R+5 . . ' R+5 . . R+5 |
keysLHVel     : | 8 . . 7 ' . . 7 . ' . 8 . . ' 7 . . 6 |
keysRH[mono]  : | 8 . . . ' . . . . ' 5 . b7 . ' 6 . A . |
keysRHVel     : | 7 . . . ' . . . . ' 6 . 6 . ' 6 . 6 . |
```
One bar: the group-start power chords hold beats 1 and 2, then fifth, flat seventh, sixth and approach note turn the last two beats around.

## 9. nu-metal

```pattern
style: nu-metal
card: Metal/Keys/nu-metal
genre: Metal
subgenre: nu-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-106
register: MIDI 36..72
keysLH[open5] : | R+5 R+5 . R+5 ' . . R+5 R+5 ' . R+5 . R+5 ' . . R+5 . |
keysLHVel     : | 8 6 . 7 ' . . 8 6 ' . 7 . 8 ' . . 7 . |
keysRH[mono]  : | R . . . ' . . b7 . ' . . 8 . ' . . A . |
keysRHVel     : | 6 . . . ' . . 5 . ' . . 6 . ' . . 6 . |
```
Lo-fi e-piano or pad doubling the nu-metal drop-tuned riff: left hand follows the syncopated power chords, right hand plays a sparse minor-key answer. Register 36..72.

```pattern
style: nu-metal
card: Metal/Keys/nu-metal
genre: Metal
subgenre: nu-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-106
register: MIDI 36..72
keysLH[open5] : | R+5 R+5 . R+5 ' . . R+5 R+5 ' . R+5 . R+5 ' . . R+5 . |
keysLHVel     : | 8 6 . 7 ' . . 8 6 ' . 7 . 8 ' . . 7 . |
keysRH[mono]  : | R . . . ' . . b7 . ' . . 5 . ' . . b7 . |
keysRHVel     : | 6 . . . ' . . 5 . ' . . 6 . ' . . 6 . |
```
Varies verseCell1 in 2 steps: the right-hand flat seventh becomes the root and the octave answer drops to the fifth.

```pattern
style: nu-metal
card: Metal/Keys/nu-metal
genre: Metal
subgenre: nu-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-106
register: MIDI 36..72
keysLH[open5] : | R+5 R+5 . R+5 ' . . R+5 R+5 ' . R+5 . R+5 ' . . R+5 . |
keysLHVel     : | 8 6 . 7 ' . . 8 6 ' . 7 . 8 ' . . 7 . |
keysRH[mono]  : | R . . . ' . . b7 . ' 5 . b7 . ' 6 . A . |
keysRHVel     : | 6 . . . ' . . 5 . ' 6 . 6 . ' 6 . 6 . |
```
One bar: the syncopated power chords hold beats 1 and 2, then fifth, flat seventh, sixth and approach note turn the last two beats around.

## 10. prog-metal-7-8

```pattern
style: prog-metal-7-8
card: Metal/Keys/prog-metal-7-8
genre: Metal
subgenre: prog-metal-7-8
part: verseCell1
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 104-142
register: MIDI 36..84
keysLH[unison+12] : | R+8 . . . ' R+8 . . . ' R+8 . . R+8 . . |
keysLHVel         : | 8 . . . ' 7 . . . ' 8 . . 7 . . |
keysRH[mono]      : | 5 . b7 . ' 8 . 5 . ' b7 . 6 . A . |
keysRHVel         : | 6 . 5 . ' 6 . 6 . ' 5 . 6 . 6 . |
```
7/8 Rhodes or piano doubling: left hand plays root octaves on the group starts and on the turn inside the 6-group, right hand plays a single-note counter-line through the groups. Register 36..84.

```pattern
style: prog-metal-7-8
card: Metal/Keys/prog-metal-7-8
genre: Metal
subgenre: prog-metal-7-8
part: verseCell2
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 104-142
register: MIDI 36..84
keysLH[unison+12] : | R+8 . . . ' R+8 . . . ' R+8 . . R+8 . . |
keysLHVel         : | 8 . . . ' 7 . . . ' 8 . . 7 . . |
keysRH[mono]      : | 5 . 6 . ' 8 . 5 . ' b7 . 8 . A . |
keysRHVel         : | 6 . 5 . ' 6 . 6 . ' 5 . 6 . 6 . |
```
Varies verseCell1 in 2 steps: right hand flattens the second answer to a sixth and lifts the last run a whole step.

```pattern
style: prog-metal-7-8
card: Metal/Keys/prog-metal-7-8
genre: Metal
subgenre: prog-metal-7-8
part: turnaround
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 104-142
register: MIDI 36..84
keysLH[unison+12] : | R+8 . . . ' R+8 . . . ' R+8 . . R+8 . . |
keysLHVel         : | 8 . . . ' 7 . . . ' 8 . . 7 . . |
keysRH[mono]      : | 5 . b7 . ' 8 . 5 . ' b7 . 6 . A . |
keysRHVel         : | 6 . 5 . ' 6 . 6 . ' 5 . 6 . 6 . |
```
One bar: octaves and counter-line hold the 4+4 opening, then the 6-group turns around on fifth, flat seventh, sixth and approach note.

## 11. prog-metal-11-8

```pattern
style: prog-metal-11-8
card: Metal/Keys/prog-metal-11-8
genre: Metal
subgenre: prog-metal-11-8
part: verseCell1
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 92-136
register: MIDI 36..84
keysLH[unison+12] : | R+8 . . . ' R+8 . . . ' R+8 . . . . . ' R+8 . . . ' R+8 . . . |
keysLHVel         : | 8 . . . ' 7 . . . ' 8 . . . . . ' 8 . . . ' 7 . . . |
keysRH[mono]      : | 5 . b7 . ' 8 . 5 . ' b7 . R . 5 . ' b7 . 8 . ' 5 . A . |
keysRHVel         : | 6 . 5 . ' 6 . 6 . ' 5 . 6 . 6 . ' 5 . 6 . ' 6 . 6 . |
```
11/8 keyboard doubling in 4+4+6+4+4: left hand plays root octaves on each group start, right hand runs a single-note line that turns inside the 6-group. Register 36..84.

```pattern
style: prog-metal-11-8
card: Metal/Keys/prog-metal-11-8
genre: Metal
subgenre: prog-metal-11-8
part: verseCell2
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 92-136
register: MIDI 36..84
keysLH[unison+12] : | R+8 . . . ' R+8 . . . ' R+8 . . . . . ' R+8 . . . ' R+8 . . . |
keysLHVel         : | 8 . . . ' 7 . . . ' 8 . . . . . ' 8 . . . ' 7 . . . |
keysRH[mono]      : | 5 . b7 . ' 8 . 6 . ' b7 . R . 5 . ' b7 . 8 . ' 8 . A . |
keysRHVel         : | 6 . 5 . ' 6 . 6 . ' 5 . 6 . 6 . ' 5 . 6 . ' 6 . 6 . |
```
Varies verseCell1 in 2 steps: right hand turns the 6-group answer to a sixth and opens the last fifth to the octave.

```pattern
style: prog-metal-11-8
card: Metal/Keys/prog-metal-11-8
genre: Metal
subgenre: prog-metal-11-8
part: turnaround
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 92-136
register: MIDI 36..84
keysLH[unison+12] : | R+8 . . . ' R+8 . . . ' R+8 . . . . . ' R+8 . . . ' R+8 . . . |
keysLHVel         : | 8 . . . ' 7 . . . ' 8 . . . . . ' 8 . . . ' 7 . . . |
keysRH[mono]      : | 5 . b7 . ' 8 . 5 . ' b7 . R . 5 . ' b7 . 8 . ' 5 . A . |
keysRHVel         : | 6 . 5 . ' 6 . 6 . ' 5 . 6 . 6 . ' 5 . 6 . ' 6 . 6 . |
```
One bar: octaves and counter-line hold the first three groups, then the last two 4-groups turn around on fifth, flat seventh, sixth and approach note.

## 12. prog-metal-13-8

```pattern
style: prog-metal-13-8
card: Metal/Keys/prog-metal-13-8
genre: Metal
subgenre: prog-metal-13-8
part: verseCell1
meter: 13/8
grouping: 6+6+6+8
grid: 16th
tempo: 92-136
register: MIDI 36..84
keysLH[unison+12] : | R+8 . . . . . ' R+8 . . . . . ' R+8 . . . . . ' R+8 . . . . . . . |
keysLHVel         : | 8 . . . . . ' 7 . . . . . ' 8 . . . . . ' 7 . . . . . . . |
keysRH[mono]      : | 5 . b7 . 8 . ' 5 . b7 . R . ' 5 . b7 . 8 . ' 5 . b7 . R . A . |
keysRHVel         : | 6 . 5 . 6 . ' 6 . 5 . 6 . ' 6 . 5 . 6 . ' 6 . 5 . 6 . 6 . |
```
13/8 keyboard doubling in 6+6+6+8: left hand holds root octaves on the four group starts, right hand plays a single-note line that turns on the second 6-group and lands on the long last group. Register 36..84.

```pattern
style: prog-metal-13-8
card: Metal/Keys/prog-metal-13-8
genre: Metal
subgenre: prog-metal-13-8
part: verseCell2
meter: 13/8
grouping: 6+6+6+8
grid: 16th
tempo: 92-136
register: MIDI 36..84
keysLH[unison+12] : | R+8 . . . . . ' R+8 . . . . . ' R+8 . . . . . ' R+8 . . . . . . . |
keysLHVel         : | 8 . . . . . ' 7 . . . . . ' 8 . . . . . ' 7 . . . . . . . |
keysRH[mono]      : | 5 . b7 . 8 . ' 6 . b7 . R . ' 5 . b7 . 8 . ' 8 . b7 . R . A . |
keysRHVel         : | 6 . 5 . 6 . ' 6 . 5 . 6 . ' 6 . 5 . 6 . ' 6 . 5 . 6 . 6 . |
```
Varies verseCell1 in 2 steps: right hand turns the second group to a sixth and opens the fifth before the close to an octave.

```pattern
style: prog-metal-13-8
card: Metal/Keys/prog-metal-13-8
genre: Metal
subgenre: prog-metal-13-8
part: turnaround
meter: 13/8
grouping: 6+6+6+8
grid: 16th
tempo: 92-136
register: MIDI 36..84
keysLH[unison+12] : | R+8 . . . . . ' R+8 . . . . . ' R+8 . . . . . ' R+8 . . . . . . . |
keysLHVel         : | 8 . . . . . ' 7 . . . . . ' 8 . . . . . ' 7 . . . . . . . |
keysRH[mono]      : | 5 . b7 . 8 . ' 5 . b7 . R . ' 5 . b7 . 8 . ' 5 . b7 . R . A . |
keysRHVel         : | 6 . 5 . 6 . ' 6 . 5 . 6 . ' 6 . 5 . 6 . ' 6 . 5 . 6 . 6 . |
```
One bar: octaves and counter-line hold the first 6-groups, then the last 8-group turns around on fifth, flat seventh, sixth and approach note.
