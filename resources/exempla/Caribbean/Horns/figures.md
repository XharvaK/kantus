# Caribbean / Horns: Pattern Figures

Structure-only idiomatic horn-section figures for all ten Caribbean styles, in 4/4 with 16th-note steps and 4+4+4+4 grouping. Every bar carries its group separators. Voicings are `[triad]`, `[shell]` and `[cluster]`, and every stack matches its label. Real timing, breath and velocity curves are measured separately from recorded performances (see `_datasets/`).

## 1. ska

```pattern
style: ska
card: Caribbean/Horns/ska
genre: Caribbean
subgenre: ska
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
register: MIDI 55..79
horns[triad] : | . . R+5+8 . ' . . R+5+8 ~ ' . . 5+8+R . ' . . R+5+8 . |
hornsVel : | . . 8 . ' . . 7 . ' . . 7 . ' . . 6 . |
```
Ska anchor: a three-note stab on the 'and' of 1 and 3, a held chord on the 'and' of 2 (steps 7-8) and a rising answer on the 'and' of 4. The section is short, dry and written close.

```pattern
style: ska
card: Caribbean/Horns/ska
genre: Caribbean
subgenre: ska
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
register: MIDI 55..79
horns[triad] : | . . R+5+8 . ' . . R+5+9 ~ ' . . R+5+8 . ' . . R+5+8 . |
hornsVel : | . . 8 . ' . . 7 . ' . . 7 . ' . . 6 . |
```
Varies verseCell1 in 2 steps: the held chord gains a 9 and the answer on the 'and' of 3 turns to a plain R+5+8.

```pattern
style: ska
card: Caribbean/Horns/ska
genre: Caribbean
subgenre: ska
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
register: MIDI 55..79
horns[triad] : | . . R+5+8 . ' . . R+5+8 ~ ' 5+8+R . R+5+9 . ' R+5+8 ~ R+5+8 . |
hornsVel : | . . 8 . ' . . 7 . ' 8 . 7 . ' 8 . 8 . |
```
Keeps the first two stabs and the held chord, then turns the last two beats into four stabs, with a 9 on the 'and' of 3 and a held closing chord on the 'and' of 4.

```pattern
style: ska
card: Caribbean/Horns/ska
genre: Caribbean
subgenre: ska
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-165
progression: | Am | G | F | E7 | Am | G | F | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..79
horns[triad] : | . . R+5+8 . ' . . R+5+8 ~ ' . . 5+8+R . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+8 ~ ' . . 5+8+R . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+9 ~ ' . . R+5+8 . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+8 ~ ' . . 5+8+R . ' R+5+9 R+5+8 R+5+8 5+8+R | . . R+5+8 . ' . . R+5+8 ~ ' . . 5+8+R . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+8 ~ ' . . 5+8+R . ' . . R+5+8 . | . . R+5+9 . ' . . R+5+8 ~ ' . . R+5+6 . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+8 5+8+R ' R+5+9 R+5+8 R+5+6 R+5+8 ' R+5+9 5+8+R R+5+8 . |
hornsVel : | . . 8 . ' . . 7 . ' . . 7 . ' . . 6 . | . . 8 . ' . . 7 . ' . . 7 . ' . . 6 . | . . 8 . ' . . 7 . ' . . 7 . ' . . 6 . | . . 8 . ' . . 7 . ' . . 7 . ' 8 8 8 8 | . . 8 . ' . . 7 . ' . . 7 . ' . . 6 . | . . 8 . ' . . 7 . ' . . 7 . ' . . 6 . | . . 8 . ' . . 7 . ' . . 7 . ' . . 6 . | . . 8 . ' . . 7 8 ' 8 8 7 8 ' 8 8 9 . |```
Bars 1, 2, 5 and 6 are the same three-part answer. Bar 3 opens the held chord to a 9 and drops the answer on the 'and' of 3 to a plain R+5+8 (2 steps). Bar 4 fills its last beat with a four-note pickup (3 steps change). Bar 7 opens the first stab to a 9 and takes a 6 on the answer (2 steps). Bar 8 runs a rising line from the 'a' of 2 through beat 4 and holds the last chord.

```pattern
style: ska
card: Caribbean/Horns/ska
genre: Caribbean
subgenre: ska
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-165
progression: | C | Am | F | G | C | Am | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..82
horns[triad] : | . . R+5+8 . ' . . R+5+8 ~ ' . . 5+8+R . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+8 ~ ' . . 5+8+R . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+9 ~ ' . . R+5+8 . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+8 ~ ' . . 5+8+R . ' R+5+9 R+5+8 R+5+8 5+8+R | . . R+5+8 . ' . . R+5+8 ~ ' . . 5+8+R . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+8 ~ ' . . 5+8+R . ' . . R+5+8 . | . . R+5+9 . ' . . R+5+8 ~ ' . . R+5+6 . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+8 5+8+R ' R+5+9 R+5+8 R+5+6 R+5+8 ' R+5+9 5+8+R R+5+8 . |
hornsVel : | . . 9 . ' . . 9 . ' . . 9 . ' . . 9 . | . . 9 . ' . . 9 . ' . . 9 . ' . . 9 . | . . 9 . ' . . 9 . ' . . 9 . ' . . 9 . | . . 9 . ' . . 9 . ' . . 9 . ' 9 9 9 9 | . . 9 . ' . . 9 . ' . . 9 . ' . . 9 . | . . 9 . ' . . 9 . ' . . 9 . ' . . 9 . | . . 9 . ' . . 9 . ' . . 9 . ' . . 9 . | . . 9 . ' . . 9 9 ' 9 9 9 9 ' 9 9 9 . |```
The chorus lifts over verse8 with 9 on every stab and a fuller last beat. Bars 1, 2, 5 and 6 are identical. Bar 3 opens the held chord to a 9 and turns the answer to a 5-8-R (2 steps). Bar 4 fills its last beat with a four-note pickup (3 steps change). Bar 7 opens the first stab to a 9 and takes a 6 on the answer (2 steps). Bar 8 runs a rising line from the 'a' of 2 through beat 4 and holds the last chord.

## 2. rocksteady

```pattern
style: rocksteady
card: Caribbean/Horns/rocksteady
genre: Caribbean
subgenre: rocksteady
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
register: MIDI 50..74
horns[shell] : | . . . . ' . R+5 ~ ~ ' . . . . ' . R+5 ~ . |
hornsVel : | . . . . ' . 6 . . ' . . . . ' . 6 . . |
```
Rocksteady anchor: a two-note shell on the 'e' of 2 (steps 6-8) and a second shell on the 'e' of 4 (steps 14-15), both soft and round. The line moves by step, not by leap.

```pattern
style: rocksteady
card: Caribbean/Horns/rocksteady
genre: Caribbean
subgenre: rocksteady
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
register: MIDI 50..74
horns[shell] : | . . . . ' . R+5 ~ ~ ' . . . . ' R+5 ~ . . |
hornsVel : | . . . . ' . 6 . . ' . . . . ' 6 . . . |
```
Varies verseCell1 in 2 steps: the second answer moves one 16th earlier, to the 'a' of 3, and holds through the 'e' of 4.

```pattern
style: rocksteady
card: Caribbean/Horns/rocksteady
genre: Caribbean
subgenre: rocksteady
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
register: MIDI 50..74
horns[shell] : | . . . . ' . R+5 ~ ~ ' R+5 ~ . . ' R+5 ~ . . |
hornsVel : | . . . . ' . 6 . . ' 6 . . . ' 6 . . . |
```
Keeps the first shell in beats 1 and 2, then adds a shell on beat 3 and a second on the 'and' of 4, both held, to turn into the chorus.

## 3. reggae-one-drop

```pattern
style: reggae-one-drop
card: Caribbean/Horns/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 50..74
horns[shell] : | . . . . ' . . R+5 ~ ' ~ ~ . . ' . . R+5 ~ |
hornsVel : | . . . . ' . . 5 . ' . . . . ' . . 4 . |
```
One-drop anchor: a two-note shell on the 'and' of 2, held four steps, and a single note on the 'and' of 4. Beat 1 and beat 3 stay empty.

```pattern
style: reggae-one-drop
card: Caribbean/Horns/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 50..74
horns[shell] : | . . . . ' . R+5 ~ ~ ' ~ . . . ' . . R+5 ~ |
hornsVel : | . . . . ' . 5 . . ' . . . . ' . . 4 . |
```
Varies verseCell1 in 3 steps: the shell moves one 16th earlier, to the 'e' of 2, and holds through beat 3, which opens the gap before the drop.

```pattern
style: reggae-one-drop
card: Caribbean/Horns/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 50..74
horns[shell] : | . . . . ' . . R+5 ~ ' ~ ~ . . ' R+5 ~ ~ ~ |
hornsVel : | . . . . ' . . 5 . ' . . . . ' 5 . . . |
```
Keeps the beat-2 shell, then adds a long shell from beat 3 through the 'a' of 4, and stops before the next section.

## 4. rockers

```pattern
style: rockers
card: Caribbean/Horns/rockers
genre: Caribbean
subgenre: rockers
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
register: MIDI 52..79
horns[triad] : | . . R+5+8 . ' . . R+5+8 . ' . . 5+8+R . ' R+5+9 ~ . . |
hornsVel : | . . 8 . ' . . 7 . ' . . 7 . ' 8 . . . |
```
Rockers anchor: three short stabs on the 'and' of 1, 2 and 3, then a held R+5+9 on beat 4. Denser than a one-drop, but beat 1 is still empty.

```pattern
style: rockers
card: Caribbean/Horns/rockers
genre: Caribbean
subgenre: rockers
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
register: MIDI 52..79
horns[triad] : | . . R+5+8 . ' . . R+5+9 . ' . . R+5+8 . ' R+5+9 ~ . . |
hornsVel : | . . 8 . ' . . 7 . ' . . 7 . ' 8 . . . |
```
Varies verseCell1 in 2 steps: the second stab gains a 9 and the 'and' of 3 drops to a plain R+5+8.

```pattern
style: rockers
card: Caribbean/Horns/rockers
genre: Caribbean
subgenre: rockers
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
register: MIDI 52..79
horns[triad] : | . . R+5+8 . ' . . R+5+9 . ' 5+8+R . R+5+9 . ' R+5+b7 ~ R+5+8 . |
hornsVel : | . . 8 . ' . . 7 . ' 8 . 8 . ' 8 . 8 . |
```
Keeps the first three stabs, then turns the last two beats into a four-note run with a b7 on beat 4.

## 5. steppers

```pattern
style: steppers
card: Caribbean/Horns/steppers
genre: Caribbean
subgenre: steppers
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
register: MIDI 52..79
horns[triad] : | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . |
hornsVel : | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . |
```
Steppers anchor: four clipped R+5+8 stabs on the offbeat 8ths (steps 3, 7, 11 and 15), one step each. The section is a rhythm instrument.

```pattern
style: steppers
card: Caribbean/Horns/steppers
genre: Caribbean
subgenre: steppers
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
register: MIDI 52..79
horns[triad] : | . . R+5+8 . ' . . R+5+9 . ' . . R+5+8 . ' . . R+5+6 . |
hornsVel : | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . |
```
Varies verseCell1 in 2 steps: the second stab gains a 9 and the last takes a 6.

```pattern
style: steppers
card: Caribbean/Horns/steppers
genre: Caribbean
subgenre: steppers
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
register: MIDI 52..79
horns[triad] : | . . R+5+8 . ' . . R+5+9 . ' R+5+8 . R+5+9 . ' R+5+8 . R+5+b7 . |
hornsVel : | . . 8 . ' . . 8 . ' 9 . 9 . ' 9 . 9 . |
```
Keeps the offbeat stabs, then turns the last two beats into four stabs with a b7 on the 'and' of 4.

## 6. dub

```pattern
style: dub
card: Caribbean/Horns/dub
genre: Caribbean
subgenre: dub
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 48..72
horns[shell] : | . . . . ' . . . . ' R+5 ~ ~ ~ ' ~ ~ . R+5 |
hornsVel : | . . . . ' . . . . ' 5 . . . ' . . . 4 |
```
Dub anchor: one two-note shell on beat 3, held six steps, then a short fall on the 'a' of 4. No second phrase; the reverb tail is the event.

```pattern
style: dub
card: Caribbean/Horns/dub
genre: Caribbean
subgenre: dub
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 48..72
horns[shell] : | . . . . ' . . . . ' 5+R ~ ~ ~ ' ~ ~ . R+5+b7 |
hornsVel : | . . . . ' . . . . ' 5 . . . ' . . . 4 |
```
Varies verseCell1 in 2 steps: the long shell turns over to 5+R and the short fall takes a b7.

```pattern
style: dub
card: Caribbean/Horns/dub
genre: Caribbean
subgenre: dub
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 48..72
horns[shell] : | . . . . ' . . . . ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
hornsVel : | . . . . ' . . . . ' 5 . . . ' 5 . . . |
```
Keeps the long shell on beat 3, then adds a second shell on beat 4 and holds it through the 'a' of 4 into the next section.

## 7. dancehall

```pattern
style: dancehall
card: Caribbean/Horns/dancehall
genre: Caribbean
subgenre: dancehall
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
register: MIDI 52..79
horns[triad] : | . . . . ' . . . . ' . . R+5+8 . ' . . . . |
hornsVel : | . . . . ' . . . . ' . . 8 . ' . . . . |
```
Dancehall anchor: one clipped R+5+8 stab on the 'and' of 3, one step. The rest of the bar is empty; the riddim carries the groove.

```pattern
style: dancehall
card: Caribbean/Horns/dancehall
genre: Caribbean
subgenre: dancehall
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
register: MIDI 52..79
horns[triad] : | . . R+5+9 . ' . . . . ' . . . . ' . . . . |
hornsVel : | . . 8 . ' . . . . ' . . . . ' . . . . |
```
Varies verseCell1 in 2 steps: the stab moves to the 'and' of 1 and gains a 9.

```pattern
style: dancehall
card: Caribbean/Horns/dancehall
genre: Caribbean
subgenre: dancehall
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
register: MIDI 52..79
horns[triad] : | . . R+5+8 . ' . . R+5+9 . ' . . R+5+8 . ' . . R+5+b7 . |
hornsVel : | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . |
```
Keeps the stab, then adds a 9 on the 'and' of 2 and a b7 on the 'and' of 4 to turn into the next riddim.

## 8. soca

```pattern
style: soca
card: Caribbean/Horns/soca
genre: Caribbean
subgenre: soca
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
register: MIDI 52..82
horns[cluster] : | . . R+5+8+9 . ' . . R+5+8+9 . ' . . R+5+8+9 . ' . . R+5+8+9 . |
hornsVel : | . . 8 . ' . . 7 . ' . . 8 . ' . . 7 . |
```
Soca anchor: a four-note cluster on every offbeat 8th (steps 3, 7, 11 and 15), one step each. Bright, tight and forward.

```pattern
style: soca
card: Caribbean/Horns/soca
genre: Caribbean
subgenre: soca
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
register: MIDI 52..82
horns[cluster] : | . . R+5+8+9 . ' . . R+5+8+b7 . ' . . R+5+8+9 . ' . . R+5+8+6 . |
hornsVel : | . . 8 . ' . . 7 . ' . . 8 . ' . . 7 . |
```
Varies verseCell1 in 2 steps: the second stab gains a b7 and the last takes a 6.

```pattern
style: soca
card: Caribbean/Horns/soca
genre: Caribbean
subgenre: soca
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
register: MIDI 52..82
horns[cluster] : | . . R+5+8+9 . ' . . R+5+8+b7 . ' R+5+8+9 . R+5+8+b7 . ' R+5+8+9 . R+5+8+b7 . |
hornsVel : | . . 8 . ' . . 7 . ' 9 . 9 . ' 9 . 9 . |
```
Keeps the offbeat clusters, then turns the last two beats into four clusters with a b7 on the 'and' of 4.

## 9. calypso

```pattern
style: calypso
card: Caribbean/Horns/calypso
genre: Caribbean
subgenre: calypso
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 50..79
horns[triad] : | . . . . ' R+5+8 ~ . . ' . . 5+8+R ~ ' . . . . |
hornsVel : | . . . . ' 6 . . . ' . . 6 . ' . . . . |
```
Calypso anchor: a three-part answer on beat 2, held two steps, and a stepwise answer on the 'and' of 3, held two. The line is melodic, not a stab.

```pattern
style: calypso
card: Caribbean/Horns/calypso
genre: Caribbean
subgenre: calypso
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 50..79
horns[triad] : | . . . . ' R+5+9 ~ . . ' . . R+5+6 ~ ' . . . . |
hornsVel : | . . . . ' 6 . . . ' . . 6 . ' . . . . |
```
Varies verseCell1 in 2 steps: the beat-2 answer gains a 9 and the second answer takes a 6.

```pattern
style: calypso
card: Caribbean/Horns/calypso
genre: Caribbean
subgenre: calypso
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 50..79
horns[triad] : | . . . . ' R+5+8 ~ . . ' R+5+8 ~ . . ' R+5+b7 ~ . . |
hornsVel : | . . . . ' 6 . . . ' 6 . . . ' 6 . . . |
```
Keeps the first answer, then adds a chord on beat 3 and a b7 on beat 4, both held, into the tag.

## 10. zouk

```pattern
style: zouk
card: Caribbean/Horns/zouk
genre: Caribbean
subgenre: zouk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
register: MIDI 52..82
horns[cluster] : | . . . R+5+8+9 ' . . . R+5+8+9 ' . . . R+5+8+9 ' . . . R+5+8+9 |
hornsVel : | . . . 7 ' . . . 7 ' . . . 7 ' . . . 8 |
```
Zouk anchor: a four-note cluster on the 'a' of every beat (steps 4, 8, 12 and 16), one step each, with the last push accented. The section is part of the 16th layer.

```pattern
style: zouk
card: Caribbean/Horns/zouk
genre: Caribbean
subgenre: zouk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
register: MIDI 52..82
horns[cluster] : | . . . R+5+8+9 ' . . . R+5+8+9 ' . . . R+5+8+b7 ' . . . R+5+8+6 |
hornsVel : | . . . 7 ' . . . 7 ' . . . 7 ' . . . 8 |
```
Varies verseCell1 in 2 steps: the third push gains a b7 and the last takes a 6.

```pattern
style: zouk
card: Caribbean/Horns/zouk
genre: Caribbean
subgenre: zouk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
register: MIDI 52..82
horns[cluster] : | . . . R+5+8+9 ' . . . R+5+8+9 ' . R+5+8+9 . R+5+8+b7 ' . R+5+8+9 . R+5+8+b7 |
hornsVel : | . . . 7 ' . . . 7 ' . 8 . 8 ' . 8 . 8 |
```
Keeps the pushes in beats 1 and 2, then moves to steps 10, 12, 14 and 16 with a b7 on the last push.
