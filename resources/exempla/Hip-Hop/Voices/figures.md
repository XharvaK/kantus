# Hip-Hop / Voices: Pattern Figures

Structure-only idiomatic backing-vocal figures for all eight Hip-Hop styles. Boom-bap is on the 16th-triplet grid at 24 steps per bar with 6+6+6+6 grouping; every other style is on the 16th grid at 16 steps with 4+4+4+4 grouping. Pitched lanes use one token per step: `.` rest, `~` hold, a degree or `+` stack on an attack. Each block has one `voices[voicing]` lane and one `voicesVel` lane, groups separated by `'` and bars by `|`. The figures carry entry, cut-off, voicing and density only; real breath and timing come from recorded performances.

## 1. boom-bap

```pattern
style: boom-bap
card: Hip-Hop/Voices/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
register: MIDI 48..72
voices[mono] : | R ~ ~ ~ ~ ~ ' . . . . . . ' b3 ~ ~ ~ ~ ~ ' . . . . . . |
voicesVel    : | 5 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . |
```
Main boom-bap vocal answer: a root held for a full beat, silence for a beat, then a b3 held for a full beat, answered after the rapper's line.

```pattern
style: boom-bap
card: Hip-Hop/Voices/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
register: MIDI 48..72
voices[mono] : | R ~ ~ ~ ~ ~ ' . . . . . 5 ' b3 ~ ~ ~ ~ ~ ' . . . . . 5 |
voicesVel    : | 5 . . . . . ' . . . . . 4 ' 4 . . . . . ' . . . . . 4 |
```
Varies verseCell1 in 2 steps: a 5 appears on the last triplet of beat 2 and another 5 on the last triplet of beat 4.

```pattern
style: boom-bap
card: Hip-Hop/Voices/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
register: MIDI 48..72
voices[mono] : | R ~ ~ ~ ~ ~ ' . . . . . . ' b3 ~ ~ ~ ~ ~ ' R ~ ~ ~ ~ ~ |
voicesVel    : | 5 . . . . . ' . . . . . . ' 4 . . . . . ' 5 . . . . . |
```
Keeps the root and silence through beat 2, then holds b3 on beat 3 and returns to the root for beat 4.

```pattern
style: boom-bap
card: Hip-Hop/Voices/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: verse8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
progression: | Am7 | Am7 | Fmaj7 | Fmaj7 | Dm7 | Dm7 | E7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..72
voices[mono] : | R ~ ~ ~ ~ ~ ' . . . . . . ' R ~ ~ ~ ~ ~ ' . . . . . . | R ~ ~ ~ ~ ~ ' . . . . . . ' R ~ ~ ~ ~ ~ ' . . . . . . | R ~ ~ ~ ~ ~ ' . . . . . 5 ' 5 ~ ~ ~ ~ ~ ' . . . . . . | R ~ ~ ~ ~ ~ ' . . . . . . ' R ~ ~ ~ ~ ~ ' 9 . R . . . | R ~ ~ ~ ~ ~ ' . . . . . . ' R ~ ~ ~ ~ ~ ' . . . . . . | R ~ ~ ~ ~ ~ ' . . . . . . ' R ~ ~ ~ ~ ~ ' . . . . . . | R ~ ~ ~ ~ ~ ' . . . . . 9 ' R ~ ~ ~ ~ ~ ' . . . . . 5 | R ~ ~ ~ ~ ~ ' . . . . . . ' 5 ~ ~ ~ ~ ~ ' R ~ 9 ~ R ~ |
voicesVel    : | 5 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . | 5 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . | 5 . . . . . ' . . . . . 4 ' 4 . . . . . ' . . . . . . | 5 . . . . . ' . . . . . . ' 4 . . . . . ' 4 . 4 . . . | 5 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . | 5 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . | 5 . . . . . ' . . . . . 4 ' 4 . . . . . ' . . . . . 4 | 5 . . . . . ' . . . . . . ' 6 . . . . . ' 5 . 5 . 5 . |
```
Bars 1, 2, 5 and 6 hold a root on beat 1 and beat 3. Bar 3 adds a 5 on the last triplet of beat 2 and moves the beat-3 root to 5 (2 steps). Bar 4 answers inside beat 4 with a 9 and a root (2 steps). Bar 7 adds a 9 on the last triplet of beat 2 and a 5 on the last triplet of beat 4 (2 steps). Bar 8 moves beat 3 to 5, then answers with a 9 and a root and holds both across beat 4.

```pattern
style: boom-bap
card: Hip-Hop/Voices/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: chorus8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
progression: | Am7 | Fmaj7 | Cmaj7 | G | Am7 | Fmaj7 | Dm7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..72
voices[mono] : | R . . R . . ' R . . R . . ' R . . R . . ' R . . R . . | R . . R . . ' R . . R . . ' R . . R . . ' R . . R . . | R . . R . . ' R . . R . . ' R . . 5 . . ' R . . R . . | R . . R . . ' R . . R . . ' R . . R . . ' R . . R . R | R . . R . . ' R . . R . . ' R . . R . . ' R . . R . . | R . . R . . ' R . . R . . ' R . . R . . ' R . . R . . | R . . R . . ' R . . 9 . . ' R . . R . . ' R . . R . R | R . . R . . ' R . . R . . ' 5 . . R . . ' 9 . . R . R |
voicesVel    : | 7 . . 5 . . ' 6 . . 5 . . ' 7 . . 5 . . ' 6 . . 5 . . | 7 . . 5 . . ' 6 . . 5 . . ' 7 . . 5 . . ' 6 . . 5 . . | 7 . . 5 . . ' 6 . . 5 . . ' 7 . . 5 . . ' 6 . . 5 . . | 7 . . 5 . . ' 6 . . 5 . . ' 7 . . 5 . . ' 6 . . 5 . 6 | 7 . . 5 . . ' 6 . . 5 . . ' 7 . . 5 . . ' 6 . . 5 . . | 7 . . 5 . . ' 6 . . 5 . . ' 7 . . 5 . . ' 6 . . 5 . . | 7 . . 5 . . ' 6 . . 5 . . ' 7 . . 5 . . ' 6 . . 5 . 6 | 7 . . 5 . . ' 6 . . 5 . . ' 7 . . 5 . . ' 7 . . 5 . 6 |
```
Lifts over verse8 with 8th-note answers on every beat pair and louder velocities. Bars 1, 2, 5 and 6 are identical. Bar 3 moves the second answer of beat 3 to 5 (1 step). Bar 4 adds a root on the last triplet of beat 4 (1 step). Bar 7 moves the second answer of beat 2 to 9 and adds a root on the last triplet of beat 4 (2 steps). Bar 8 moves the first answer of beat 3 to 5, the first answer of beat 4 to 9, and adds a root on the last triplet (3 steps).

## 2. g-funk

```pattern
style: g-funk
card: Hip-Hop/Voices/g-funk
genre: Hip-Hop
subgenre: g-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-98
register: MIDI 43..79
voices[cluster] : | R+b3+5 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' . . . . |
voicesVel       : | 4 . . . ' . . . . ' . . . . ' . . . . |
```
Main G-funk 'ooh' stack: a root-b3-5 chord held for two beats, then silence; the group is a pad, not a lead.

```pattern
style: g-funk
card: Hip-Hop/Voices/g-funk
genre: Hip-Hop
subgenre: g-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-98
register: MIDI 43..79
voices[cluster] : | R+b3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' b3+5+b7 . . . |
voicesVel       : | 4 . . . ' . . . . ' . . . . ' 3 . . . |
```
Varies verseCell1 in 2 steps: the first stack opens to a ninth and beat 4 answers with a short three-note shell.

```pattern
style: g-funk
card: Hip-Hop/Voices/g-funk
genre: Hip-Hop
subgenre: g-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-98
register: MIDI 43..79
voices[cluster] : | R+b3+5 ~ ~ ~ ' ~ ~ ~ ~ ' b3+5+b7 ~ ~ ~ ' R+b3+5 ~ ~ ~ |
voicesVel       : | 4 . . . ' . . . . ' 3 . . . ' 4 . . . |
```
Keeps the first stack through beat 2, then answers with a b3-5-b7 shell on beat 3 and returns to the root stack on beat 4.

## 3. southern-bounce

```pattern
style: southern-bounce
card: Hip-Hop/Voices/southern-bounce
genre: Hip-Hop
subgenre: southern-bounce
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-102
register: MIDI 48..72
voices[mono] : | . . R . ' . R . 5 ' . . R . ' . R . 5 |
voicesVel    : | . . 7 . ' . 6 . 7 ' . . 7 . ' . 6 . 7 |
```
Main bounce chant: a shouted root on the '&' of 1 and the 'e' of 2, a 5 on the 'a' of 2, and the same pair on the '&' of 3 and the 'e' of 4 with a 5 on the 'a' of 4.

```pattern
style: southern-bounce
card: Hip-Hop/Voices/southern-bounce
genre: Hip-Hop
subgenre: southern-bounce
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-102
register: MIDI 48..72
voices[mono] : | . . R . ' . R 5 5 ' . . R . ' . R . R |
voicesVel    : | . . 7 . ' . 6 7 7 ' . . 7 . ' . 6 . 6 |
```
Varies verseCell1 in 2 steps: a 5 appears on the '&' of 2, and the last 16th adds a root shout.

```pattern
style: southern-bounce
card: Hip-Hop/Voices/southern-bounce
genre: Hip-Hop
subgenre: southern-bounce
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-102
register: MIDI 48..72
voices[mono] : | . . R . ' . R . 5 ' 5 . 5 9 ' R . 4 . |
voicesVel    : | . . 7 . ' . 6 . 7 ' 7 . 7 8 ' 6 . 5 . |
```
Keeps the offbeat chant through beat 2, then lifts to 5 and 9 across beat 3 and lands on root and 4 across beat 4.

## 4. trap

```pattern
style: trap
card: Hip-Hop/Voices/trap
genre: Hip-Hop
subgenre: trap
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 45..74
voices[mono] : | R ~ ~ ~ ' . . . . ' . . 5 ~ ' . . . . |
voicesVel    : | 5 . . . ' . . . . ' . . 4 . ' . . . . |
```
Main trap ad-lib: a root held one beat, a 5 on beat 3, and the rest open for the lead vocal.

```pattern
style: trap
card: Hip-Hop/Voices/trap
genre: Hip-Hop
subgenre: trap
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 45..74
voices[mono] : | R ~ ~ ~ ' . . . b3 ' . . 5 ~ ' . . . R |
voicesVel    : | 5 . . . ' . . . 4 ' . . 4 . ' . . . 5 |
```
Varies verseCell1 in 2 steps: a b3 ad-lib on the 'a' of 2 and a root on the last 16th.

```pattern
style: trap
card: Hip-Hop/Voices/trap
genre: Hip-Hop
subgenre: trap
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 45..74
voices[mono] : | R ~ ~ ~ ' . . . . ' 5 ~ 4 ~ ' R ~ . . |
voicesVel    : | 5 . . . ' . . . . ' 4 . 4 . ' 5 . . . |
```
Holds the root through beat 2, answers with 5 and 4 on beat 3, and returns to the root on beat 4.

## 5. drill

```pattern
style: drill
card: Hip-Hop/Voices/drill
genre: Hip-Hop
subgenre: drill
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 45..72
voices[mono] : | R ~ . . ' . . . . ' b3 ~ . . ' . . . . |
voicesVel    : | 4 . . . ' . . . . ' 3 . . . ' . . . . |
```
Main drill answer: one root held half a beat, one b3 on beat 3, and long gaps for the lead.

```pattern
style: drill
card: Hip-Hop/Voices/drill
genre: Hip-Hop
subgenre: drill
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 45..72
voices[mono] : | R ~ . . ' . . . 5 ' b3 ~ . . ' . . . 4 |
voicesVel    : | 4 . . . ' . . . 4 ' 3 . . . ' . . . 4 |
```
Varies verseCell1 in 2 steps: a 5 on the 'a' of 2 and a 4 on the last 16th.

```pattern
style: drill
card: Hip-Hop/Voices/drill
genre: Hip-Hop
subgenre: drill
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 45..72
voices[mono] : | R ~ . . ' . . . . ' b3 ~ . . ' 4 ~ . . |
voicesVel    : | 4 . . . ' . . . . ' 3 . . . ' 4 . . . |
```
Keeps the root through beat 2, answers with b3 on beat 3 and 4 on beat 4.

## 6. lo-fi

```pattern
style: lo-fi
card: Hip-Hop/Voices/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-84
register: MIDI 48..76
voices[cluster] : | R+b3+5+b7 ~ ~ ~ ' ~ ~ ~ ~ ' b3+5+b7 ~ ~ ~ ' . . . . |
voicesVel       : | 3 . . . ' . . . . ' 2 . . . ' . . . . |
```
Main lo-fi 'ooh' pad: a four-note minor seventh stack on beat 1, held into beat 2, then a three-note upper shell re-attacked on beat 3; the voice is a soft texture under the loop.

```pattern
style: lo-fi
card: Hip-Hop/Voices/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-84
register: MIDI 48..76
voices[cluster] : | R+b3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' b3+5+b7 ~ ~ ~ ' b3+5+b7 . . . |
voicesVel       : | 3 . . . ' . . . . ' 2 . . . ' 2 . . . |
```
Varies verseCell1 in 2 steps: the first stack opens to a ninth and beat 4 adds a short soft shell.

```pattern
style: lo-fi
card: Hip-Hop/Voices/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-84
register: MIDI 48..76
voices[cluster] : | R+b3+5 ~ ~ ~ ' ~ ~ ~ ~ ' b3+5+b7 ~ ~ ~ ' R+b3+5 ~ ~ ~ |
voicesVel       : | 3 . . . ' . . . . ' 2 . . . ' 3 . . . |
```
Keeps the first stack through beat 2, re-attacks a b3-5-b7 shell on beat 3, and returns to the root stack on beat 4.

## 7. jazz-rap

```pattern
style: jazz-rap
card: Hip-Hop/Voices/jazz-rap
genre: Hip-Hop
subgenre: jazz-rap
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-102
register: MIDI 43..79
voices[cluster] : | R+b3+5+b7 . . . ' . R+b3+5+b7 . . ' . . . . ' R+b3+5+b7 . . . |
voicesVel       : | 5 . . . ' . 4 . . ' . . . . ' 5 . . . |
```
Main jazz-rap vocal comp: a four-note minor seventh stack on beat 1, the 'e' of 2 and beat 4, light and short.

```pattern
style: jazz-rap
card: Hip-Hop/Voices/jazz-rap
genre: Hip-Hop
subgenre: jazz-rap
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-102
register: MIDI 43..79
voices[cluster] : | R+b3+5+b7 . . . ' . R+b3+5+b7 . . ' . . b3+5+b7 . ' . . . b3+5+b7+9 |
voicesVel       : | 5 . . . ' . 4 . . ' . . 3 . ' . . . 4 |
```
Varies verseCell1 in 2 steps: an upper shell appears on the '&' of 3 and a ninth stack on the last 16th.

```pattern
style: jazz-rap
card: Hip-Hop/Voices/jazz-rap
genre: Hip-Hop
subgenre: jazz-rap
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-102
register: MIDI 43..79
voices[cluster] : | R+b3+5+b7 . . . ' . R+b3+5+b7 . . ' R+b3+5+b7 . . . ' . b3+5+b7 . . |
voicesVel       : | 5 . . . ' . 4 . . ' 5 . . . ' . 3 . . |
```
Keeps the offbeat comp through beat 2, restates it on beat 3, and answers with an upper shell on the '&' of 4.

## 8. phonk

```pattern
style: phonk
card: Hip-Hop/Voices/phonk
genre: Hip-Hop
subgenre: phonk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 45..74
voices[mono] : | R . R . ' R . . R ' R . R . ' . . . . |
voicesVel    : | 7 . 6 . ' 6 . . 7 ' 7 . 6 . ' . . . . |
```
Main phonk chop: a one-word root chop on beats 1, 2 and 3 and their '&'s, with the last beat empty.

```pattern
style: phonk
card: Hip-Hop/Voices/phonk
genre: Hip-Hop
subgenre: phonk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 45..74
voices[mono] : | R . R . ' R . . b7 ' R . R . ' . . . R |
voicesVel    : | 7 . 6 . ' 6 . . 4 ' 7 . 6 . ' . . . 6 |
```
Varies verseCell1 in 2 steps: the last 16th of beat 2 drops to b7 and the last 16th of beat 4 returns to the root.

```pattern
style: phonk
card: Hip-Hop/Voices/phonk
genre: Hip-Hop
subgenre: phonk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 45..74
voices[mono] : | R . R . ' R . . R ' R . b7 . ' R . . . |
voicesVel    : | 7 . 6 . ' 6 . . 7 ' 7 . 4 . ' 7 . . . |
```
Keeps the chop through beat 2, drops the second chop of beat 3 to b7, and lands on the root on beat 4.
