# Caribbean / Guitar: Pattern Figures

Structure-only idiomatic guitar figures for all ten Caribbean styles, in 4/4 with 16th-note steps and 4+4+4+4 grouping. Every bar carries its group separators. Voicings are `[triad]` (three notes) throughout; the fixed shapes avoid thirds because the test charts move between major and minor chords. Real timing and velocity curves are measured separately from recorded performances (see `_datasets/`).

## 1. ska

```pattern
style: ska
card: Caribbean/Guitar/ska
genre: Caribbean
subgenre: ska
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
register: MIDI 52..79 (skank 60-72, chorus to 76)
guitar[triad] : | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . |
guitarVel : | . . 7 . ' . . 6 . ' . . 7 . ' . . 6 . |
```
Ska anchor: the fretting hand holds R+5+8 and the right hand plays upstrokes on steps 3, 7, 11 and 15. Each chord is released before the next 16th, so the skank is shorter than an 8th and beat 1 stays silent.

```pattern
style: ska
card: Caribbean/Guitar/ska
genre: Caribbean
subgenre: ska
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
register: MIDI 52..79 (skank 60-72, chorus to 76)
guitar[triad] : | . . R+5+8 . ' . . R+5+9 . ' . . R+5+8 . ' . . 5+8+R . |
guitarVel : | . . 7 . ' . . 6 . ' . . 7 . ' . . 6 . |
```
Varies verseCell1 in 2 steps: the second skank gains a 9 and the fourth turns to a 5-8-R inversion.

```pattern
style: ska
card: Caribbean/Guitar/ska
genre: Caribbean
subgenre: ska
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
register: MIDI 52..79 (skank 60-72, chorus to 76)
guitar[triad] : | . . R+5+8 . ' . . R+5+8 . ' R+5+8 . R+5+9 . ' R+5+8 . R+5+8 . |
guitarVel : | . . 7 . ' . . 6 . ' 8 . 7 . ' 8 . 7 . |
```
Keeps the offbeat skank in beats 1 and 2, then turns the last two beats into four stabs, with a 9 on the 'and' of 3 and a closing R+5+8 on the 'and' of 4.

```pattern
style: ska
card: Caribbean/Guitar/ska
genre: Caribbean
subgenre: ska
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-165
progression: | Am | G | F | E7 | Am | G | F | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..79
guitar[triad] : | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+9 . ' . . R+5+8 . ' . . 5+8+R . | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' R+5+8 R+5+9 5+8+R R+5+8 | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . | . . R+5+9 . ' . . R+5+8 . ' . . R+5+6 . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+8 . ' R+5+8 R+5+9 5+8+R R+5+6 ' R+5+8 R+5+9 5+8+R R+5+8 |
guitarVel : | . . 7 . ' . . 6 . ' . . 7 . ' . . 6 . | . . 7 . ' . . 6 . ' . . 7 . ' . . 6 . | . . 7 . ' . . 6 . ' . . 7 . ' . . 6 . | . . 7 . ' . . 6 . ' . . 7 . ' 8 7 8 8 | . . 7 . ' . . 6 . ' . . 7 . ' . . 6 . | . . 7 . ' . . 6 . ' . . 7 . ' . . 6 . | . . 7 . ' . . 6 . ' . . 7 . ' . . 6 . | . . 7 . ' . . 6 . ' 8 7 8 7 ' 8 7 9 9 |```
Bars 1, 2, 5 and 6 are the same offbeat skank. Bar 3 opens the second skank to a 9 and turns the fourth to a 5-8-R (2 steps). Bar 4 fills its last beat with four stabs (4 steps). Bar 7 opens the first skank to a 9 and takes a 6 on the third (2 steps). Bar 8 runs eight stabs across beats 3 and 4 and ends on the top R+5+8.

```pattern
style: ska
card: Caribbean/Guitar/ska
genre: Caribbean
subgenre: ska
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-165
progression: | C | Am | F | G | C | Am | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..84
guitar[triad] : | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+9 . ' . . R+5+8 . ' . . 5+8+R . | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' R+5+8 R+5+9 5+8+R R+5+8 | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . | . . R+5+9 . ' . . R+5+8 . ' . . R+5+6 . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+8 . ' R+5+8 R+5+9 5+8+R R+5+6 ' R+5+8 R+5+9 5+8+R R+5+8 |
guitarVel : | . . 9 . ' . . 8 . ' . . 9 . ' . . 8 . | . . 9 . ' . . 8 . ' . . 9 . ' . . 8 . | . . 9 . ' . . 8 . ' . . 9 . ' . . 8 . | . . 9 . ' . . 8 . ' . . 9 . ' 9 9 9 9 | . . 9 . ' . . 8 . ' . . 9 . ' . . 8 . | . . 9 . ' . . 8 . ' . . 9 . ' . . 8 . | . . 9 . ' . . 8 . ' . . 9 . ' . . 8 . | . . 9 . ' . . 8 . ' 9 9 9 9 ' 9 9 9 9 |```
The chorus lifts over verse8 with 9 on the outer offbeats, 8 on the inner skanks and a wider last beat. Bars 1, 2, 5 and 6 are identical. Bar 3 opens the second skank to a 9 and turns the fourth to a 5-8-R (2 steps). Bar 4 fills its last beat with four stabs (4 steps). Bar 7 opens the first skank to a 9 and takes a 6 on the third (2 steps). Bar 8 runs eight stabs across beats 3 and 4 and ends on the top R+5+8.

## 2. rocksteady

```pattern
style: rocksteady
card: Caribbean/Guitar/rocksteady
genre: Caribbean
subgenre: rocksteady
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
register: MIDI 48..76 (skank 55-67)
guitar[triad] : | . . . . ' R+5+8 ~ . . ' . . . . ' R+5+8 ~ . . |
guitarVel : | . . . . ' 6 . . . ' . . . . ' 6 . . . |
```
Rocksteady anchor: R+5+8 on beats 2 and 4 (steps 5 and 13), each held two steps and released before the next beat. Nothing on the offbeat 8ths; the guitar is a warm cushion for the vocal.

```pattern
style: rocksteady
card: Caribbean/Guitar/rocksteady
genre: Caribbean
subgenre: rocksteady
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
register: MIDI 48..76 (skank 55-67)
guitar[triad] : | . . . . ' R+5+9 ~ . . ' . . . . ' R+5+6 ~ . . |
guitarVel : | . . . . ' 6 . . . ' . . . . ' 6 . . . |
```
Varies verseCell1 in 2 steps: the beat-2 chord gains a 9 and the beat-4 chord takes a 6.

```pattern
style: rocksteady
card: Caribbean/Guitar/rocksteady
genre: Caribbean
subgenre: rocksteady
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
register: MIDI 48..76 (skank 55-67)
guitar[triad] : | . . . . ' R+5+8 ~ . . ' R+5+8 ~ . . ' R+5+9 ~ . . |
guitarVel : | . . . . ' 6 . . . ' 6 . . . ' 6 . . . |
```
Keeps the two skanks in beats 1 and 2, then adds a third chord on beat 3 and a 9 on beat 4, both held two steps, to turn the phrase.

## 3. reggae-one-drop

```pattern
style: reggae-one-drop
card: Caribbean/Guitar/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 48..76 (skank 55-67)
guitar[triad] : | . . . . ' R+5+8 . x . ' . . . . ' R+5+8 . . . |
guitarVel : | . . . . ' 6 . 4 . ' . . . . ' 6 . . . |
```
One-drop anchor: a clipped R+5+8 on beats 2 and 4 (steps 5 and 13), one step each, with a dead note x on the 'and' of 2. Beat 1 and beat 3 stay empty for the bass and the drop.

```pattern
style: reggae-one-drop
card: Caribbean/Guitar/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 48..76 (skank 55-67)
guitar[triad] : | . . . . ' R+5+9 . x . ' . . . . ' 5+8+R . . . |
guitarVel : | . . . . ' 6 . 4 . ' . . . . ' 6 . . . |
```
Varies verseCell1 in 2 steps: the beat-2 chord gains a 9 and the beat-4 chord turns to a 5-8-R inversion.

```pattern
style: reggae-one-drop
card: Caribbean/Guitar/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 48..76 (skank 55-67)
guitar[triad] : | . . . . ' R+5+8 . . . ' R+5+8 ~ . . ' R+5+b7 ~ . . |
guitarVel : | . . . . ' 6 . . . ' 6 . . . ' 6 . . . |
```
Keeps the beat-2 skank, then adds a chord on beat 3 and a b7 on beat 4, held two steps, to lean into the next section.

## 4. rockers

```pattern
style: rockers
card: Caribbean/Guitar/rockers
genre: Caribbean
subgenre: rockers
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
register: MIDI 48..79 (skank 55-70)
guitar[triad] : | . . . . ' R+5+8 . R+5+8 . ' . . . . ' 5+8+R . R+5+8 . |
guitarVel : | . . . . ' 7 . 5 . ' . . . . ' 7 . 5 . |
```
Rockers anchor: R+5+8 on beat 2 and a 5-8-R inversion on beat 4, plus a short R+5+8 push on the 'and' of 2 and 4. The inversion gives the skank its lift.

```pattern
style: rockers
card: Caribbean/Guitar/rockers
genre: Caribbean
subgenre: rockers
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
register: MIDI 48..79 (skank 55-70)
guitar[triad] : | . . . . ' R+5+8 . R+5+9 . ' . . . . ' 5+8+R . R+5+6 . |
guitarVel : | . . . . ' 7 . 5 . ' . . . . ' 7 . 5 . |
```
Varies verseCell1 in 2 steps: the first push gains a 9 and the last push takes a 6.

```pattern
style: rockers
card: Caribbean/Guitar/rockers
genre: Caribbean
subgenre: rockers
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
register: MIDI 48..79 (skank 55-70)
guitar[triad] : | . . . . ' R+5+8 . R+5+9 . ' R+5+8 . R+5+9 . ' R+5+b7 . R+5+8 . |
guitarVel : | . . . . ' 7 . 5 . ' 8 . 7 . ' 8 . 7 . |
```
Keeps the two skanks and the first push, then turns the last two beats into four stabs with a b7 on beat 4.

## 5. steppers

```pattern
style: steppers
card: Caribbean/Guitar/steppers
genre: Caribbean
subgenre: steppers
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
register: MIDI 48..79
guitar[triad] : | . . R+5+8 . ' R+5+8 . R+5+8 . ' . . R+5+8 . ' R+5+8 . R+5+8 . |
guitarVel : | . . 4 . ' 7 . 4 . ' . . 4 . ' 7 . 4 . |
```
Steppers anchor: accent R+5+8 on beats 2 and 4 and soft R+5+8 chops on every offbeat 8th. The fretting hand never lifts the shape; the right hand sets the two levels.

```pattern
style: steppers
card: Caribbean/Guitar/steppers
genre: Caribbean
subgenre: steppers
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
register: MIDI 48..79
guitar[triad] : | . . R+5+8 . ' R+5+8 . R+5+9 . ' . . R+5+8 . ' R+5+8 . R+5+6 . |
guitarVel : | . . 4 . ' 7 . 4 . ' . . 4 . ' 7 . 4 . |
```
Varies verseCell1 in 2 steps: the second chop gains a 9 and the last chop takes a 6.

```pattern
style: steppers
card: Caribbean/Guitar/steppers
genre: Caribbean
subgenre: steppers
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
register: MIDI 48..79
guitar[triad] : | . . R+5+8 . ' R+5+8 . R+5+9 . ' R+5+8 . R+5+9 . ' R+5+8 . R+5+b7 . |
guitarVel : | . . 4 . ' 7 . 4 . ' 8 . 7 . ' 8 . 7 . |
```
Keeps the accents and the first chops, then turns the last two beats into four stabs with a b7 on the 'and' of 4.

## 6. dub

```pattern
style: dub
card: Caribbean/Guitar/dub
genre: Caribbean
subgenre: dub
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 45..72
guitar[triad] : | . . . . ' . . . . ' R+5+8 ~ ~ ~ ' . . . . |
guitarVel : | . . . . ' . . . . ' 5 . . . ' . . . . |
```
Dub anchor: one R+5+8 chord on beat 3, held four steps, then silence. No chord on beat 1 and no comp; the delay makes the tail.

```pattern
style: dub
card: Caribbean/Guitar/dub
genre: Caribbean
subgenre: dub
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 45..72
guitar[triad] : | . . . . ' . . . . ' R+5+9 ~ ~ ~ ' . . . R+5+8 |
guitarVel : | . . . . ' . . . . ' 5 . . . ' . . . 4 |
```
Varies verseCell1 in 2 steps: the long chord gains a 9 and a short R+5+8 answers on the 'a' of 4.

```pattern
style: dub
card: Caribbean/Guitar/dub
genre: Caribbean
subgenre: dub
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 45..72
guitar[triad] : | . . . . ' . . . . ' R+5+8 ~ ~ ~ ' . . . R+5+b7 |
guitarVel : | . . . . ' . . . . ' 5 . . . ' . . . 4 |
```
Keeps the long chord on beat 3 and moves the answer to a b7 on the 'a' of 4, which hangs into the next section.

## 7. dancehall

```pattern
style: dancehall
card: Caribbean/Guitar/dancehall
genre: Caribbean
subgenre: dancehall
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
register: MIDI 52..79
guitar[triad] : | . . R+5+8 . ' . . . . ' . . R+5+8 . ' . . . . |
guitarVel : | . . 7 . ' . . . . ' . . 7 . ' . . . . |
```
Dancehall anchor: a clipped R+5+8 on the 'and' of 1 and 3 (steps 3 and 11), one step each. The rest of the bar is empty; the riddim carries the groove.

```pattern
style: dancehall
card: Caribbean/Guitar/dancehall
genre: Caribbean
subgenre: dancehall
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
register: MIDI 52..79
guitar[triad] : | . . R+5+9 . ' . . . . ' . . 5+8+R . ' . . . . |
guitarVel : | . . 7 . ' . . . . ' . . 7 . ' . . . . |
```
Varies verseCell1 in 2 steps: the first stab gains a 9 and the second turns to a 5-8-R.

```pattern
style: dancehall
card: Caribbean/Guitar/dancehall
genre: Caribbean
subgenre: dancehall
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
register: MIDI 52..79
guitar[triad] : | . . R+5+8 . ' . . R+5+9 . ' . . R+5+8 . ' . . R+5+b7 . |
guitarVel : | . . 7 . ' . . 7 . ' . . 7 . ' . . 7 . |
```
Keeps the two stabs, adds a 9 on the 'and' of 2 and a b7 on the 'and' of 4 to turn into the next riddim.

## 8. soca

```pattern
style: soca
card: Caribbean/Guitar/soca
genre: Caribbean
subgenre: soca
part: verseCell1
same_as: Caribbean/Guitar/ska
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
register: MIDI 52..79
guitar[triad] : | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . |
guitarVel : | . . 8 . ' . . 7 . ' . . 8 . ' . . 7 . |```
Soca anchor: a short R+5+8 on every offbeat 8th (steps 3, 7, 11 and 15) with accents on the 'and' of 1 and 3. The comp doubles the synth brass and mutes immediately. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: soca
card: Caribbean/Guitar/soca
genre: Caribbean
subgenre: soca
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
register: MIDI 52..79
guitar[triad] : | . . R+5+8 . ' . . R+5+9 . ' . . R+5+8 . ' . . R+5+6 . |
guitarVel : | . . 8 . ' . . 7 . ' . . 8 . ' . . 7 . |
```
Varies verseCell1 in 2 steps: the second offbeat gains a 9 and the last takes a 6.

```pattern
style: soca
card: Caribbean/Guitar/soca
genre: Caribbean
subgenre: soca
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
register: MIDI 52..79
guitar[triad] : | . . R+5+8 . ' . . R+5+9 . ' R+5+8 . R+5+9 . ' R+5+8 . R+5+b7 . |
guitarVel : | . . 8 . ' . . 7 . ' 8 . 7 . ' 8 . 7 . |
```
Keeps the offbeat comp, then adds beats 3 and 4 as straight 8ths and lands on a b7 in the chorus.

## 9. calypso

```pattern
style: calypso
card: Caribbean/Guitar/calypso
genre: Caribbean
subgenre: calypso
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 48..76
guitar[triad] : | . . . . ' R+5+8 ~ R+5+8 . ' . . . . ' R+5+8 ~ . . |
guitarVel : | . . . . ' 6 . 4 . ' . . . . ' 6 . . . |
```
Calypso anchor: a warm R+5+8 on beats 2 and 4 (steps 5 and 13), each held two steps, with a light upstroke on the 'and' of 2. Beat 1 stays with the bass.

```pattern
style: calypso
card: Caribbean/Guitar/calypso
genre: Caribbean
subgenre: calypso
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 48..76
guitar[triad] : | . . . . ' R+5+9 ~ R+5+8 . ' . . . . ' R+5+6 ~ . . |
guitarVel : | . . . . ' 6 . 4 . ' . . . . ' 6 . . . |
```
Varies verseCell1 in 2 steps: the beat-2 chord gains a 9 and the beat-4 chord takes a 6.

```pattern
style: calypso
card: Caribbean/Guitar/calypso
genre: Caribbean
subgenre: calypso
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 48..76
guitar[triad] : | . . . . ' R+5+8 ~ . . ' R+5+8 ~ . . ' R+5+b7 ~ . . |
guitarVel : | . . . . ' 6 . . . ' 6 . . . ' 6 . . . |
```
Keeps the comp in beats 1 and 2, then adds a third chord on beat 3 and a b7 on beat 4, both held, into the tag.

## 10. zouk

```pattern
style: zouk
card: Caribbean/Guitar/zouk
genre: Caribbean
subgenre: zouk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
register: MIDI 52..84
guitar[triad] : | . . . R+5+8 ' . . . R+5+8 ' . . . R+5+8 ' . . . R+5+8 |
guitarVel : | . . . 7 ' . . . 7 ' . . . 7 ' . . . 7 |
```
Zouk anchor: a short R+5+8 on the 'a' of every beat (steps 4, 8, 12 and 16), one step each. The push is the guitar version of the ti-bwa.

```pattern
style: zouk
card: Caribbean/Guitar/zouk
genre: Caribbean
subgenre: zouk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
register: MIDI 52..84
guitar[triad] : | . . . R+5+8 ' . . . R+5+8 ' . . . R+5+9 ' . . . R+5+6 |
guitarVel : | . . . 7 ' . . . 7 ' . . . 7 ' . . . 7 |
```
Varies verseCell1 in 2 steps: the third push gains a 9 and the last takes a 6.

```pattern
style: zouk
card: Caribbean/Guitar/zouk
genre: Caribbean
subgenre: zouk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
register: MIDI 52..84
guitar[triad] : | . . . R+5+8 ' . . . R+5+8 ' . R+5+9 . R+5+8 ' . R+5+9 . R+5+b7 |
guitarVel : | . . . 7 ' . . . 7 ' . 7 . 7 ' . 7 . 7 |
```
Keeps the pushes in beats 1 and 2, then moves to steps 10, 12, 14 and 16 with a b7 on the last push.
