# Hip-Hop / Guitar: Pattern Figures

Structure-only idiomatic guitar figures for all eight Hip-Hop styles. Boom-bap is on the 16th-triplet grid at 24 steps per bar with 6+6+6+6 grouping; every other style is on the 16th grid at 16 steps with 4+4+4+4 grouping. Pitched lanes use one token per step: `.` rest, `~` hold, a degree or `+` stack on an attack, `x` for a dead note. Each block has one `guitar[voicing]` lane and one `guitarVel` lane, groups separated by `'` and bars by `|`. The figures carry rhythm, voicing and register only; real timing and velocity feel come from recorded performances.

## 1. boom-bap

```pattern
style: boom-bap
card: Hip-Hop/Guitar/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
register: MIDI 45..76
guitar[shell] : | R+b3+b7 ~ ~ . . . ' . . . R+b3+b7 ~ ~ ' R+b3+b7 ~ ~ . . . ' . . . . . . |
guitarVel     : | 6 . . . . . ' . . . 5 . . ' 6 . . . . . ' . . . . . . |
```
Main boom-bap guitar chop: a three-note minor shell on beat 1, the '&' of 2 and beat 3, each held for two or three triplets and damped, with the last beat empty for the vocal.

```pattern
style: boom-bap
card: Hip-Hop/Guitar/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
register: MIDI 45..76
guitar[shell] : | R+b3+b7 ~ ~ . . . ' . . . R+5 ~ ~ ' R+b3+b7 ~ ~ . . . ' b3+5 . . . . . |
guitarVel     : | 6 . . . . . ' . . . 5 . . ' 6 . . . . . ' 4 . . . . . |
```
Varies verseCell1 in 2 steps: the '&' of 2 opens to a root and fifth, and beat 4 answers with a two-note b3 and 5.

```pattern
style: boom-bap
card: Hip-Hop/Guitar/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
register: MIDI 45..76
guitar[shell] : | R+b3+b7 ~ ~ . . . ' . . . R+b3+b7 ~ ~ ' R+b3+b7 ~ ~ . . . ' b3+5 . b3+b7 . . . |
guitarVel     : | 6 . . . . . ' . . . 5 . . ' 6 . . . . . ' 4 . 4 . . . |
```
Keeps the chop through beat 2, restates it on beat 3, then answers across beat 4 with a b3 and 5 and a b3 and b7.

```pattern
style: boom-bap
card: Hip-Hop/Guitar/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: verse8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
progression: | Am7 | Am7 | Fmaj7 | Fmaj7 | Dm7 | Dm7 | E7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..76
guitar[cluster] : | R+5+9 ~ ~ . . . ' . . . R+5+9 ~ ~ ' R+5+9 ~ ~ . . . ' . . . . . . | R+5+9 ~ ~ . . . ' . . . R+5+9 ~ ~ ' R+5+9 ~ ~ . . . ' . . . . . . | R+5+9 ~ ~ . . . ' . . . R+5+9 R+5+9 ~ ' R+5+9 ~ ~ . . . ' . . . . . R+5+9 | R+5+9 ~ ~ . . . ' . . . R+5+9 ~ ~ ' R+5+9 ~ ~ . . . ' R+5+9 . R+5+9 . . . | R+5+9 ~ ~ . . . ' . . . R+5+9 ~ ~ ' R+5+9 ~ ~ . . . ' . . . . . . | R+5+9 ~ ~ . . . ' . . . R+5+9 ~ ~ ' R+5+9 ~ ~ . . . ' . . . . . . | R+5+9 ~ ~ . . . ' . . . R+5+9 R+5+9 ~ ' R+5+9 ~ ~ . . . ' . . . . . R+5+9 | R+5+9 ~ ~ . . . ' . . . R+5+9 ~ ~ ' R+5+9 . R+5+9 . . . ' R+5+9 . R+5+9 . . . |
guitarVel       : | 6 . . . . . ' . . . 5 . . ' 6 . . . . . ' . . . . . . | 6 . . . . . ' . . . 5 . . ' 6 . . . . . ' . . . . . . | 6 . . . . . ' . . . 5 5 . ' 6 . . . . . ' . . . . . 5 | 6 . . . . . ' . . . 5 . . ' 6 . . . . . ' 5 . 4 . . . | 6 . . . . . ' . . . 5 . . ' 6 . . . . . ' . . . . . . | 6 . . . . . ' . . . 5 . . ' 6 . . . . . ' . . . . . . | 6 . . . . . ' . . . 5 5 . ' 6 . . . . . ' . . . . . 5 | 6 . . . . . ' . . . 5 . . ' 6 . 5 . . . ' 5 . 4 . . . |
```
Bars 1, 2, 5 and 6 anchor the chop. Bar 3 adds a second chop on the triplet after the '&' of 2 and an answer on the last triplet of beat 4 (2 steps). Bar 4 answers with two chops inside beat 4 (2 steps). Bar 7 adds the same triplet-after-the-'&' chop on beat 2 and the same answer on beat 4 (2 steps). Bar 8 adds a second chop inside beat 3 and two chops across beat 4 (4 steps).

```pattern
style: boom-bap
card: Hip-Hop/Guitar/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: chorus8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
progression: | Am7 | Fmaj7 | Cmaj7 | G | Am7 | Fmaj7 | Dm7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..76
guitar[cluster] : | R+5+8 . . R+5+8 . . ' R+5+8 . . R+5+8 . . ' R+5+8 . . R+5+8 . . ' R+5+8 . . R+5+8 . . | R+5+8 . . R+5+8 . . ' R+5+8 . . R+5+8 . . ' R+5+8 . . R+5+8 . . ' R+5+8 . . R+5+8 . . | R+5+8 . . R+5+8 . . ' R+5+8 . . R+5+8 . . ' R+5+8 . . R+5+9 . . ' R+5+8 . . R+5+8 . . | R+5+8 . . R+5+8 . . ' R+5+8 . . R+5+8 . . ' R+5+8 . . R+5+8 . . ' R+5+8 . . R+5+8 . R+5+8 | R+5+8 . . R+5+8 . . ' R+5+8 . . R+5+8 . . ' R+5+8 . . R+5+8 . . ' R+5+8 . . R+5+8 . . | R+5+8 . . R+5+8 . . ' R+5+8 . . R+5+8 . . ' R+5+8 . . R+5+8 . . ' R+5+8 . . R+5+8 . . | R+5+8 . . R+5+8 . . ' R+5+8 . . R+5+9 . . ' R+5+8 . . R+5+8 . . ' R+5+8 . . R+5+8 . R+5+8 | R+5+8 . . R+5+8 . . ' R+5+8 . . R+5+8 . . ' R+5+9 . . R+5+8 . . ' R+5+9 . . R+5+8 . R+5+8 |
guitarVel       : | 7 . . 5 . . ' 6 . . 5 . . ' 7 . . 5 . . ' 6 . . 5 . . | 7 . . 5 . . ' 6 . . 5 . . ' 7 . . 5 . . ' 6 . . 5 . . | 7 . . 5 . . ' 6 . . 5 . . ' 7 . . 5 . . ' 6 . . 5 . . | 7 . . 5 . . ' 6 . . 5 . . ' 7 . . 5 . . ' 6 . . 5 . 6 | 7 . . 5 . . ' 6 . . 5 . . ' 7 . . 5 . . ' 6 . . 5 . . | 7 . . 5 . . ' 6 . . 5 . . ' 7 . . 5 . . ' 6 . . 5 . . | 7 . . 5 . . ' 6 . . 5 . . ' 7 . . 5 . . ' 6 . . 5 . 6 | 7 . . 5 . . ' 6 . . 5 . . ' 7 . . 5 . . ' 6 . . 5 . 6 |
```
Lifts over verse8 with 8th-note chops and louder velocities. Bars 1, 2, 5 and 6 are identical. Bar 3 moves the second chop of beat 3 to a ninth (1 step). Bar 4 adds a chop on the last triplet of beat 4 (1 step). Bar 7 moves the second chop of beat 2 to a ninth and adds a chop on the last triplet of beat 4 (2 steps). Bar 8 moves the first chop of beats 3 and 4 to a ninth and adds a chop on the last triplet of beat 4 (3 steps).

## 2. g-funk

```pattern
style: g-funk
card: Hip-Hop/Guitar/g-funk
genre: Hip-Hop
subgenre: g-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-98
register: MIDI 52..83
guitar[mono] : | R x x 5 ' x x R x ' R x x 5 ' x x 9 x |
guitarVel    : | 7 3 3 5 ' 3 3 5 3 ' 6 3 3 5 ' 3 3 5 3 |
```
Main G-funk guitar: single-note funk with the root on beat 1, dead notes on the 16ths, and the fifth and ninth pushed on the offbeats.

```pattern
style: g-funk
card: Hip-Hop/Guitar/g-funk
genre: Hip-Hop
subgenre: g-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-98
register: MIDI 52..83
guitar[mono] : | R x x 5 ' x x R 5 ' R x x 5 ' x x 9 R |
guitarVel    : | 7 3 3 5 ' 3 3 5 5 ' 6 3 3 5 ' 3 3 5 5 |
```
Varies verseCell1 in 2 steps: the 'a' of 2 opens from a dead note to a fifth, and the last 16th becomes a root instead of a mute.

```pattern
style: g-funk
card: Hip-Hop/Guitar/g-funk
genre: Hip-Hop
subgenre: g-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-98
register: MIDI 52..83
guitar[mono] : | R x x 5 ' x x R x ' 5 x 9 x ' 4 9 2 x |
guitarVel    : | 7 3 3 5 ' 3 3 5 3 ' 6 3 5 3 ' 5 5 4 3 |
```
Keeps the scratch through beat 2, then walks fifth, ninth, fourth, ninth and second across beats 3 and 4 into the next bar.

## 3. southern-bounce

```pattern
style: southern-bounce
card: Hip-Hop/Guitar/southern-bounce
genre: Hip-Hop
subgenre: southern-bounce
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-102
register: MIDI 48..79
guitar[mono] : | . . R . ' . R . 5 ' . . R . ' . R . 5 |
guitarVel    : | . . 6 . ' . 5 . 6 ' . . 6 . ' . 5 . 6 |
```
Main bounce guitar: a chicken-picked root on the '&' of 1 and the 'e' of 2, with a fifth on the 'a' of 2; the same pair repeats on the '&' of 3 and the 'e' of 4.

```pattern
style: southern-bounce
card: Hip-Hop/Guitar/southern-bounce
genre: Hip-Hop
subgenre: southern-bounce
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-102
register: MIDI 48..79
guitar[mono] : | . . R . ' . R . 4 ' . . R . ' . R . R |
guitarVel    : | . . 6 . ' . 5 . 4 ' . . 6 . ' . 5 . 6 |
```
Varies verseCell1 in 2 steps: the 'a' of 2 moves from 5 to 4, and the last 16th returns to the root instead of the fifth.

```pattern
style: southern-bounce
card: Hip-Hop/Guitar/southern-bounce
genre: Hip-Hop
subgenre: southern-bounce
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-102
register: MIDI 48..79
guitar[mono] : | . . R . ' . R . 5 ' . . 5 . ' . 9 . R |
guitarVel    : | . . 6 . ' . 5 . 6 ' . . 6 . ' . 5 . 6 |
```
Keeps the offbeat pair through beat 2, then lifts to 5 on the '&' of 3, 9 on the 'e' of 4, and the root on the 'a' of 4.

## 4. trap

```pattern
style: trap
card: Hip-Hop/Guitar/trap
genre: Hip-Hop
subgenre: trap
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 45..76
guitar[mono] : | R ~ ~ ~ ' . . . . ' b3 ~ ~ ~ ' . . . . |
guitarVel    : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Main trap guitar: a root held for a beat, a b3 held for a beat, and the rest of the bar empty for the vocal and 808.

```pattern
style: trap
card: Hip-Hop/Guitar/trap
genre: Hip-Hop
subgenre: trap
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 45..76
guitar[mono] : | R ~ ~ ~ ' . . . 5 ' b3 ~ ~ ~ ' . . . 4 |
guitarVel    : | 5 . . . ' . . . 4 ' 4 . . . ' . . . 4 |
```
Varies verseCell1 in 2 steps: the 'a' of 2 answers with a fifth and the last 16th answers with a fourth.

```pattern
style: trap
card: Hip-Hop/Guitar/trap
genre: Hip-Hop
subgenre: trap
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 45..76
guitar[mono] : | R ~ ~ ~ ' . . . . ' 4 ~ ~ ~ ' R ~ ~ ~ |
guitarVel    : | 5 . . . ' . . . . ' 4 . . . ' 4 . . . |
```
Holds the root through beat 2, then answers on beat 3 with a fourth and returns to the root for beat 4.

## 5. drill

```pattern
style: drill
card: Hip-Hop/Guitar/drill
genre: Hip-Hop
subgenre: drill
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 45..79
guitar[mono] : | R ~ . . ' . . . . ' 4 ~ . . ' . . . . |
guitarVel    : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Main drill guitar: one root on beat 1, one fourth on beat 3, and long gaps; the guitar is a cold colour, not a riff.

```pattern
style: drill
card: Hip-Hop/Guitar/drill
genre: Hip-Hop
subgenre: drill
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 45..79
guitar[mono] : | R ~ . . ' . . . b3 ' 4 ~ . . ' . . . 5 |
guitarVel    : | 5 . . . ' . . . 4 ' 4 . . . ' . . . 4 |
```
Varies verseCell1 in 2 steps: a b3 appears on the 'a' of 2 and a fifth on the last 16th.

```pattern
style: drill
card: Hip-Hop/Guitar/drill
genre: Hip-Hop
subgenre: drill
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 45..79
guitar[mono] : | R ~ . . ' . . . . ' b3 ~ . . ' 4 ~ . . |
guitarVel    : | 5 . . . ' . . . . ' 4 . . . ' 4 . . . |
```
Keeps the root through beat 2, then answers with b3 on beat 3 and fourth on beat 4.

## 6. lo-fi

```pattern
style: lo-fi
card: Hip-Hop/Guitar/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-84
register: MIDI 40..72
guitar[cluster] : | R+b3+5+b7 ~ ~ ~ ' . . . . ' b3+5+b7 ~ ~ ~ ' . . . . |
guitarVel       : | 4 . . . ' . . . . ' 3 . . . ' . . . . |
```
Main lo-fi guitar: a four-note minor seventh chord on beat 1 and a three-note upper shell on beat 3, both left to ring under the tape.

```pattern
style: lo-fi
card: Hip-Hop/Guitar/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-84
register: MIDI 40..72
guitar[cluster] : | R+b3+5+b7 ~ ~ ~ ' . . . . ' R+b3+5+b7+9 ~ ~ ~ ' . . . b3+5+b7 |
guitarVel       : | 4 . . . ' . . . . ' 3 . . . ' . . . 3 |
```
Varies verseCell1 in 2 steps: the beat-3 chord opens to a ninth and the last 16th adds a soft upper shell.

```pattern
style: lo-fi
card: Hip-Hop/Guitar/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-84
register: MIDI 40..72
guitar[cluster] : | R+b3+5+b7 ~ ~ ~ ' . . . . ' b3+5+b7+9 ~ ~ ~ ' R+b3+5+b7 ~ ~ ~ |
guitarVel       : | 4 . . . ' . . . . ' 3 . . . ' 4 . . . |
```
Keeps the two soft chords through beat 2, then opens the beat-3 chord to a ninth and returns to the full minor seventh on beat 4.

## 7. jazz-rap

```pattern
style: jazz-rap
card: Hip-Hop/Guitar/jazz-rap
genre: Hip-Hop
subgenre: jazz-rap
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-102
register: MIDI 45..84
guitar[shell] : | R+b3+b7 . . . ' . R+b3+b7 . . ' . . . . ' R+b3+b7 . . . |
guitarVel     : | 6 . . . ' . 4 . . ' . . . . ' 5 . . . |
```
Main jazz-rap guitar: a root-b3-b7 shell on beat 1, the 'e' of 2 and beat 4, with the offbeat comp left light and short.

```pattern
style: jazz-rap
card: Hip-Hop/Guitar/jazz-rap
genre: Hip-Hop
subgenre: jazz-rap
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-102
register: MIDI 45..84
guitar[shell] : | R+b3+b7 . . . ' . R+b3+b7 . . ' . . R+b3+b7 . ' . . . b3+5+b7 |
guitarVel     : | 6 . . . ' . 4 . . ' . . 4 . ' . . . 5 |
```
Varies verseCell1 in 2 steps: a shell appears on the '&' of 3 and a three-note upper shell answers on the last 16th.

```pattern
style: jazz-rap
card: Hip-Hop/Guitar/jazz-rap
genre: Hip-Hop
subgenre: jazz-rap
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-102
register: MIDI 45..84
guitar[shell] : | R+b3+b7 . . . ' . R+b3+b7 . . ' R+b3+b7 . . . ' . b3+5+b7 . . |
guitarVel     : | 6 . . . ' . 4 . . ' 5 . . . ' . 5 . . |
```
Keeps the offbeat comp through beat 2, restates the shell on beat 3, and answers with an upper shell on the '&' of 4.

## 8. phonk

```pattern
style: phonk
card: Hip-Hop/Guitar/phonk
genre: Hip-Hop
subgenre: phonk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 40..76
guitar[open5] : | R+5 . . x ' . . R+5 . ' R+5 . . x ' . . . . |
guitarVel     : | 7 . . 3 ' . . 6 . ' 7 . . 3 ' . . . . |
```
Main phonk guitar: root-fifth power chords on beat 1 and the '&' of 2, dead-note chucks on the 16ths, and beat 3 repeated.

```pattern
style: phonk
card: Hip-Hop/Guitar/phonk
genre: Hip-Hop
subgenre: phonk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 40..76
guitar[open5] : | R+5 . . x ' . . R+5 R+5 ' R+5 . . x ' . . . R+5 |
guitarVel     : | 7 . . 3 ' . . 6 7 ' 7 . . 3 ' . . . 6 |
```
Varies verseCell1 in 2 steps: the last 16th of beat 2 adds a power chord and the last 16th of beat 4 adds another.

```pattern
style: phonk
card: Hip-Hop/Guitar/phonk
genre: Hip-Hop
subgenre: phonk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 40..76
guitar[open5] : | R+5 . . x ' . . R+5 . ' R+5 . x . ' R+5 . . . |
guitarVel     : | 7 . . 3 ' . . 6 . ' 7 . 3 . ' 7 . . . |
```
Keeps the stabs through beat 2, turns beat 3 into a chord and a dead note, and lands on a low power chord on beat 4.
