# Hip-Hop / Lead: Pattern Figures

Structure-only idiomatic lead figures for all eight Hip-Hop styles. Boom-bap is on the 16th-triplet grid at 24 steps per bar with 6+6+6+6 grouping; every other style is on the 16th grid at 16 steps with 4+4+4+4 grouping. The lead is a single line: one degree per attack, `~` to hold, `.` to rest, no stacks. Every block carries `degrees: key` because the line is written relative to the key tonic, and one `leadVel` lane under the `lead` lane. The figures carry phrasing, rests and contour only; real bends, timing and velocity feel come from recorded performances.

## 1. boom-bap

```pattern
style: boom-bap
card: Hip-Hop/Lead/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
register: MIDI 48..84
degrees: key
lead    : | R ~ ~ . . . ' . b3 ~ . . . ' 4 ~ . . . . ' . . . . . . |
leadVel : | 5 . . . . . ' . 4 . . . . ' 4 . . . . . ' . . . . . . |
```
Main boom-bap lead motif: a root on beat 1, a b3 on the second triplet of beat 2, and a 4 on beat 3, with the last beat left for the vocal.

```pattern
style: boom-bap
card: Hip-Hop/Lead/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
register: MIDI 48..84
degrees: key
lead    : | R ~ ~ . . . ' . b3 ~ . . . ' 4 ~ . . . . ' . 2 . . . . |
leadVel : | 5 . . . . . ' . 4 . . . . ' 4 . . . . . ' . 4 . . . . |
```
Varies verseCell1 in 1 step: a 2 appears on the second triplet of beat 4.

```pattern
style: boom-bap
card: Hip-Hop/Lead/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
register: MIDI 48..84
degrees: key
lead    : | R ~ ~ . . . ' . b3 ~ . . . ' 4 ~ b3 ~ . . ' R ~ . . . . |
leadVel : | 5 . . . . . ' . 4 . . . . ' 4 . 4 . . . ' 5 . . . . . |
```
Keeps the first two beats, then turns beat 3 into 4 and b3 and lands on the root for beat 4.

```pattern
style: boom-bap
card: Hip-Hop/Lead/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: verse8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
progression: | Am7 | Am7 | Fmaj7 | Fmaj7 | Dm7 | Dm7 | E7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..84
degrees: key
lead    : | R ~ ~ . . . ' . . . . . . ' R ~ ~ . . . ' . . . . . . | R ~ ~ . . . ' . . . . . . ' R ~ ~ . . . ' . . . . . . | R ~ ~ . . . ' . b3 ~ . . . ' R ~ ~ . . . ' . . . . . . | R ~ ~ . . . ' . . . . . . ' R ~ ~ . . . ' b3 . R . . . | R ~ ~ . . . ' . . . . . . ' R ~ ~ . . . ' . . . . . . | R ~ ~ . . . ' . . . . . . ' R ~ ~ . . . ' . . . . . . | R ~ ~ . . . ' . . b7 ~ . . ' R ~ ~ . . . ' . . . . . 4 | R ~ ~ . . . ' . . . . . . ' R b3 4 5 . . ' b3 4 5 R . . |
leadVel : | 5 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . | 5 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . | 5 . . . . . ' . 4 . . . . ' 4 . . . . . ' . . . . . . | 5 . . . . . ' . . . . . . ' 4 . . . . . ' 4 . 4 . . . | 5 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . | 5 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . | 5 . . . . . ' . . 4 . . . ' 4 . . . . . ' . . . . . 4 | 5 . . . . . ' . . . . . . ' 6 5 5 5 . . ' 5 5 5 6 . . |
```
Bars 1, 2, 5 and 6 play a root on beat 1 and beat 3. Bar 3 adds and holds a b3 from the second triplet of beat 2. Bar 4 answers inside beat 4 with a b3 and a root (2 steps). Bar 7 adds and holds a b7 from the third triplet of beat 2 and a 4 on the last triplet of beat 4. Bar 8 turns beat 3 into a root-b3-4-5 run and beat 4 into a b3-4-5-root run into the next section.

```pattern
style: boom-bap
card: Hip-Hop/Lead/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: chorus8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
progression: | Am7 | Fmaj7 | Cmaj7 | G | Am7 | Fmaj7 | Dm7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..84
degrees: key
lead    : | R . . 8 . . ' R . . 8 . . ' R . . 8 . . ' R . . 8 . . | R . . 8 . . ' R . . 8 . . ' R . . 8 . . ' R . . 8 . . | R . . 8 . . ' R . . 8 . . ' R . . 5 . . ' R . . 8 . . | R . . 8 . . ' R . . 8 . . ' R . . 8 . . ' R . . 8 . 8 | R . . 8 . . ' R . . 8 . . ' R . . 8 . . ' R . . 8 . . | R . . 8 . . ' R . . 8 . . ' R . . 8 . . ' R . . 8 . . | R . . 8 . . ' R . . 9 . . ' R . . 8 . . ' R . . 8 . 8 | R . . 8 . . ' R . . 8 . . ' 9 . . 8 . . ' 5 . . R . 8 |
leadVel : | 6 . . 5 . . ' 6 . . 5 . . ' 6 . . 5 . . ' 6 . . 5 . . | 6 . . 5 . . ' 6 . . 5 . . ' 6 . . 5 . . ' 6 . . 5 . . | 6 . . 5 . . ' 6 . . 5 . . ' 6 . . 5 . . ' 6 . . 5 . . | 6 . . 5 . . ' 6 . . 5 . . ' 6 . . 5 . . ' 6 . . 5 . 6 | 6 . . 5 . . ' 6 . . 5 . . ' 6 . . 5 . . ' 6 . . 5 . . | 6 . . 5 . . ' 6 . . 5 . . ' 6 . . 5 . . ' 6 . . 5 . . | 6 . . 5 . . ' 6 . . 5 . . ' 6 . . 5 . . ' 6 . . 5 . 6 | 6 . . 5 . . ' 6 . . 5 . . ' 7 . . 5 . . ' 7 . . 6 . 7 |
```
Lifts over verse8 with an 8th-note riff on root and octave and louder velocities. Bars 1, 2, 5 and 6 are identical. Bar 3 moves the second note of beat 3 to 5 (1 step). Bar 4 adds an octave on the last triplet of beat 4 (1 step). Bar 7 moves the second note of beat 2 to 9 and adds an octave on the last triplet of beat 4 (2 steps). Bar 8 moves beat 3 to 9, moves beat 4 to 5 and root, and adds an octave on the last triplet.

## 2. g-funk

```pattern
style: g-funk
card: Hip-Hop/Lead/g-funk
genre: Hip-Hop
subgenre: g-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-98
register: MIDI 55..88
degrees: key
lead    : | 8 ~ ~ ~ ' . . 5 ~ ' b3 ~ ~ ~ ' . . . . |
leadVel : | 5 . . . ' . . 4 . ' 4 . . . ' . . . . |
```
Main G-funk lead: an octave held for a beat, a fifth on the '&' of 2, and a b3 on beat 3 held through beat 4, all connected by portamento.

```pattern
style: g-funk
card: Hip-Hop/Lead/g-funk
genre: Hip-Hop
subgenre: g-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-98
register: MIDI 55..88
degrees: key
lead    : | 8 ~ ~ ~ ' . . b7 ~ ' b3 ~ ~ ~ ' . . 4 . |
leadVel : | 5 . . . ' . . 4 . ' 4 . . . ' . . 4 . |
```
Varies verseCell1 in 2 steps: the '&' of 2 moves from 5 to b7 and the '&' of 4 adds a short 4.

```pattern
style: g-funk
card: Hip-Hop/Lead/g-funk
genre: Hip-Hop
subgenre: g-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-98
register: MIDI 55..88
degrees: key
lead    : | 8 ~ ~ ~ ' . . 5 ~ ' 4 ~ 5 ~ ' b3 ~ . . |
leadVel : | 5 . . . ' . . 4 . ' 4 . 4 . ' 4 . . . |
```
Keeps the octave and fifth through beat 2, then glides 4, 5 and b3 across beats 3 and 4 before the next section.

## 3. southern-bounce

```pattern
style: southern-bounce
card: Hip-Hop/Lead/southern-bounce
genre: Hip-Hop
subgenre: southern-bounce
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-102
register: MIDI 52..84
degrees: key
lead    : | R . R 5 ' . R . 5 ' R . R 5 ' . 4 . . |
leadVel : | 7 . 6 5 ' . 5 . 5 ' 7 . 6 5 ' . 4 . . |
```
Main bounce lead: a short root and fifth riff across beats 1 to 3, doubling the chant, with a 4 pickup on the 'e' of 4.

```pattern
style: southern-bounce
card: Hip-Hop/Lead/southern-bounce
genre: Hip-Hop
subgenre: southern-bounce
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-102
register: MIDI 52..84
degrees: key
lead    : | R . R 5 ' . R 5 5 ' R . R 5 ' . 4 5 . |
leadVel : | 7 . 6 5 ' . 5 6 5 ' 7 . 6 5 ' . 4 5 . |
```
Varies verseCell1 in 2 steps: the '&' of 2 adds a fifth and the '&' of 4 adds another fifth.

```pattern
style: southern-bounce
card: Hip-Hop/Lead/southern-bounce
genre: Hip-Hop
subgenre: southern-bounce
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-102
register: MIDI 52..84
degrees: key
lead    : | R . R 5 ' . R . 5 ' 5 . 9 . ' R . 4 . |
leadVel : | 7 . 6 5 ' . 5 . 5 ' 7 . 6 . ' 6 . 5 . |
```
Keeps the riff through beat 2, lifts to 5 and 9 on beat 3, and lands on root and 4 across beat 4.

## 4. trap

```pattern
style: trap
card: Hip-Hop/Lead/trap
genre: Hip-Hop
subgenre: trap
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 55..88
degrees: key
lead    : | 8 ~ . . ' . . . . ' 5 ~ . . ' . . b3 ~ |
leadVel : | 5 . . . ' . . . . ' 4 . . . ' . . 4 . |
```
Main trap lead: an octave on beat 1, a fifth on beat 3 and a b3 on the '&' of 4, with the middle of the bar empty.

```pattern
style: trap
card: Hip-Hop/Lead/trap
genre: Hip-Hop
subgenre: trap
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 55..88
degrees: key
lead    : | 8 ~ . . ' . . . 4 ' 5 ~ . . ' . . b3 ~ |
leadVel : | 5 . . . ' . . . 4 ' 4 . . . ' . . 4 . |
```
Varies verseCell1 in 1 step: the 'a' of 2 adds a fourth.

```pattern
style: trap
card: Hip-Hop/Lead/trap
genre: Hip-Hop
subgenre: trap
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 55..88
degrees: key
lead    : | 8 ~ . . ' . . . . ' 4 ~ 5 ~ ' b3 ~ . . |
leadVel : | 5 . . . ' . . . . ' 4 . 4 . ' 4 . . . |
```
Holds the octave through beat 2, answers with 4 and 5 on beat 3, and lands on b3 for beat 4.

## 5. drill

```pattern
style: drill
card: Hip-Hop/Lead/drill
genre: Hip-Hop
subgenre: drill
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 55..88
degrees: key
lead    : | 8 ~ . . ' . . . . ' 5 ~ . . ' . . . . |
leadVel : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Main drill lead: one octave on beat 1, one fifth on beat 3, and long gaps for the ad-lib.

```pattern
style: drill
card: Hip-Hop/Lead/drill
genre: Hip-Hop
subgenre: drill
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 55..88
degrees: key
lead    : | 8 ~ . . ' . . . b3 ' 5 ~ . . ' . . . 4 |
leadVel : | 5 . . . ' . . . 4 ' 4 . . . ' . . . 4 |
```
Varies verseCell1 in 2 steps: a b3 on the 'a' of 2 and a 4 on the last 16th.

```pattern
style: drill
card: Hip-Hop/Lead/drill
genre: Hip-Hop
subgenre: drill
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 55..88
degrees: key
lead    : | 8 ~ . . ' . . . . ' 4 ~ . . ' 5 ~ . . |
leadVel : | 5 . . . ' . . . . ' 4 . . . ' 4 . . . |
```
Keeps the octave through beat 2, answers with 4 on beat 3 and 5 on beat 4.

## 6. lo-fi

```pattern
style: lo-fi
card: Hip-Hop/Lead/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-84
register: MIDI 48..79
degrees: key
lead    : | R ~ . . ' b3 ~ . . ' 4 ~ . . ' . . . . |
leadVel : | 4 . . . ' 3 . . . ' 4 . . . ' . . . . |
```
Main lo-fi lead: a root on beat 1, a b3 on beat 2 and a 4 on beat 3, each held for a beat and left to decay.

```pattern
style: lo-fi
card: Hip-Hop/Lead/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-84
register: MIDI 48..79
degrees: key
lead    : | R ~ . . ' b3 ~ . 5 ' 4 ~ . . ' . . . 2 |
leadVel : | 4 . . . ' 3 . . 4 ' 4 . . . ' . . . 3 |
```
Varies verseCell1 in 2 steps: a 5 follows the b3 on the 'a' of 2, and a 2 appears on the last 16th.

```pattern
style: lo-fi
card: Hip-Hop/Lead/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-84
register: MIDI 48..79
degrees: key
lead    : | R ~ . . ' b3 ~ . . ' 5 ~ 4 ~ ' b3 ~ . . |
leadVel : | 4 . . . ' 3 . . . ' 4 . 4 . ' 3 . . . |
```
Keeps the root and b3 through beat 2, then answers with 5, 4 and b3 across beats 3 and 4.

## 7. jazz-rap

```pattern
style: jazz-rap
card: Hip-Hop/Lead/jazz-rap
genre: Hip-Hop
subgenre: jazz-rap
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-102
register: MIDI 52..86
degrees: key
lead    : | R . b3 . ' 4 . 5 . ' b7 ~ . . ' 4 . R . |
leadVel : | 5 . 4 . ' 4 . 4 . ' 4 . . . ' 4 . 5 . |
```
Main jazz-rap lead: root, b3, 4, 5 and b7 across the bar, with the b7 held on beat 3 and a short root answer on beat 4.

```pattern
style: jazz-rap
card: Hip-Hop/Lead/jazz-rap
genre: Hip-Hop
subgenre: jazz-rap
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-102
register: MIDI 52..86
degrees: key
lead    : | R . b3 . ' b3 . 5 . ' b7 ~ . . ' 4 . R 9 |
leadVel : | 5 . 4 . ' 4 . 4 . ' 4 . . . ' 4 . 5 4 |
```
Varies verseCell1 in 2 steps: beat 2 moves from 4 to b3 and the last 16th adds a 9.

```pattern
style: jazz-rap
card: Hip-Hop/Lead/jazz-rap
genre: Hip-Hop
subgenre: jazz-rap
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-102
register: MIDI 52..86
degrees: key
lead    : | R . b3 . ' 4 . 5 . ' b7 ~ 5 ~ ' 4 . R . |
leadVel : | 5 . 4 . ' 4 . 4 . ' 4 . 4 . ' 4 . 5 . |
```
Keeps the first two beats, then holds b7 and 5 on beat 3 and lands on 4 and the root across beat 4.

## 8. phonk

```pattern
style: phonk
card: Hip-Hop/Lead/phonk
genre: Hip-Hop
subgenre: phonk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 48..84
degrees: key
lead    : | R . R . ' b7 . R . ' R . R . ' b7 . 5 . |
leadVel : | 7 . 6 . ' 5 . 6 . ' 7 . 6 . ' 5 . 4 . |
```
Main phonk lead: a root riff on 1 and the '&' of 1, answered by b7 and root on beat 2, repeated on 3 and the '&' of 3, and answered by b7 and 5 on beat 4.

```pattern
style: phonk
card: Hip-Hop/Lead/phonk
genre: Hip-Hop
subgenre: phonk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 48..84
degrees: key
lead    : | R . R . ' 5 . R . ' R . R . ' b7 . b7 . |
leadVel : | 7 . 6 . ' 5 . 6 . ' 7 . 6 . ' 5 . 4 . |
```
Varies verseCell1 in 2 steps: beat 2 moves from b7 to 5 and the last 16th stays on b7 instead of 5.

```pattern
style: phonk
card: Hip-Hop/Lead/phonk
genre: Hip-Hop
subgenre: phonk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 48..84
degrees: key
lead    : | R . R . ' b7 . R . ' R . b7 . ' 5 . R . |
leadVel : | 7 . 6 . ' 5 . 6 . ' 7 . 4 . ' 5 . 6 . |
```
Keeps the riff through beat 2, drops the second note of beat 3 to b7, and lands on 5 and the root across beat 4.
