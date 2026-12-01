# Latin / Guitar: Pattern Figures

Structure-only idiomatic guitar figures for all eleven Latin styles. Pitched lanes use one token per step, with ' between groups and | between bars; every attack has a velocity token and every held note is written as ~ so Kantus knows its length. Voicings are chord-relative. The eight-bar salsa blocks avoid thirds in the anchor bars so the same cell sits safely over the minor, major and dominant chords of the chart.

```pattern
style: salsa
card: Latin/Guitar/salsa
genre: Latin
subgenre: salsa
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 172-196
register: MIDI 45..76
guitar[mono] : | R . 5 . ' 8 . 3 . ' 8 . 5 . ' 3 . 5 . | R . 5 . ' 8 . 5 . ' . 3 . 5 ' 8 . 3 . |
guitarVel    : | 7 . 5 . ' 8 . 5 . ' 8 . 6 . ' 5 . 6 . | 7 . 5 . ' 8 . 6 . ' . 5 . 6 ' 8 . 5 . |
```
The salsa guitar plays a two-bar tres guajeo, not a skank: the arpeggio runs root, 3, fifth and octave, with its accents on the 2-3 clave (beats 2 and 3 in bar 1; beat 1, the 'and' of 2 and beat 4 in bar 2) and the passing 16ths filling between. The right hand damps each note so the line stays crisp under the piano montuno.

```pattern
style: salsa
card: Latin/Guitar/salsa
genre: Latin
subgenre: salsa
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 172-196
register: MIDI 45..76
guitar[mono] : | R . 5 . ' 8 . 3 . ' 8 . 5 . ' 9 . 8 . | R . 5 . ' 8 . 5 . ' . 3 . 5 ' 8 . 3 . |
guitarVel    : | 7 . 5 . ' 8 . 5 . ' 8 . 6 . ' 7 . 8 . | 7 . 5 . ' 8 . 6 . ' . 5 . 6 ' 8 . 5 . |
```
Varies verseCell1 in 2 steps: the last group turns the 3 into a 9 and the fifth into the octave, the lift the guitar uses at the coro.

```pattern
style: salsa
card: Latin/Guitar/salsa
genre: Latin
subgenre: salsa
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 172-196
register: MIDI 45..76
guitar[mono] : | R . 5 . ' 8 . 5 . ' . 3 . 5 ' 8 . 3 . |
guitarVel    : | 7 . 5 . ' 8 . 6 . ' . 5 . 6 ' 8 . 5 . |
```
The turnaround is the second bar of the guajeo cell, the 3-side answer: root, fifth and octave in the first half, then the third and fifth across beat 3 and the octave and third into the next bar. The guitar stays single-note; no strummed chord.

```pattern
style: salsa
card: Latin/Guitar/salsa
genre: Latin
subgenre: salsa
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 172-196
progression: | Am | Dm | E7 | Am | F | Dm | E7 | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..76
guitar[mono] : | R . 5 . ' 8 . 3 . ' 8 . 5 . ' 3 . 5 . | R . 5 . ' 8 . 3 . ' 8 . 5 . ' 3 . 5 . | R . 5 . ' 8 . 3 . ' 8 . 5 . ' 9 . 8 . | R . 5 . ' 8 . 3 . ' 8 . 5 . ' 3 5 8 5 | R . 5 . ' 8 . 3 . ' 8 . 5 . ' 3 . 5 . | R . 5 . ' 8 . 3 . ' 8 . 5 . ' 3 . 5 . | R . 5 . ' 8 . 3 . ' 5 . 8 . ' 3 . 5 . | R . 5 . ' 8 . 3 . ' 8 . 5 . ' 9 8 3 5 |
guitarVel    : | 7 . 5 . ' 8 . 5 . ' 8 . 6 . ' 5 . 6 . | 7 . 5 . ' 8 . 5 . ' 8 . 6 . ' 5 . 6 . | 7 . 5 . ' 8 . 5 . ' 8 . 6 . ' 7 . 8 . | 7 . 5 . ' 8 . 5 . ' 8 . 6 . ' 6 6 7 5 | 7 . 5 . ' 8 . 5 . ' 8 . 6 . ' 5 . 6 . | 7 . 5 . ' 8 . 5 . ' 8 . 6 . ' 5 . 6 . | 7 . 5 . ' 8 . 5 . ' 6 . 8 . ' 5 . 6 . | 7 . 5 . ' 8 . 5 . ' 8 . 6 . ' 7 8 5 5 |```
Bars 1, 2, 5 and 6 are the anchor, the first bar of the guajeo cell: root, fifth, octave and third, with the accents on beats 2 and 3. Bar 3 turns the last group to 9 and 8, the lift the guitar uses at the coro. Bar 4 fills the last beat with 3-5-8-5. Bar 7 swaps the octave and fifth in the third group. Bar 8 fills the last beat with 9-8-3-5 and is louder than the verse. The third follows each chord, so the guajeo sits over Am, Dm, F and E7.

```pattern
style: salsa
card: Latin/Guitar/salsa
genre: Latin
subgenre: salsa
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 172-196
progression: | Am | F | C | G | Am | F | E7 | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..79
guitar[triad] : | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+9 . ' R+5+8 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 R+5+8 R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+9 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 R+5+8 R+5+8 R+5+8 |
guitarVel    : | 8 . 6 . ' 7 . 6 . ' 8 . 6 . ' 7 . 6 . | 8 . 6 . ' 7 . 6 . ' 8 . 6 . ' 7 . 6 . | 8 . 6 . ' 7 . 6 . ' 8 . 7 . ' 7 . 6 . | 8 . 6 . ' 7 . 6 . ' 8 . 6 . ' 7 7 6 . | 8 . 6 . ' 7 . 6 . ' 8 . 6 . ' 7 . 6 . | 8 . 6 . ' 7 . 6 . ' 8 . 6 . ' 7 . 6 . | 8 . 7 . ' 7 . 6 . ' 8 . 6 . ' 7 . 7 . | 8 . 6 . ' 7 . 6 . ' 8 . 6 . ' 8 7 8 7 |```
The coro doubles the guitar to 8th-note strums, with accents on beats 1 and 3. Bars 1, 2, 5 and 6 are the anchor. Bar 3 lifts the 'and' of 3 to an add9 (1 step). Bar 4 closes its last beat with an extra strum on the 'e' of 4 (1 step). Bar 7 accents the strum on the 'and' of 1 and opens the 'and' of 4 to an add9 (2 steps). Bar 8 fills the last beat with four attacks across that beat (4 steps) and is louder than the verse in every bar.

```pattern
style: son-montuno
card: Latin/Guitar/son-montuno
genre: Latin
subgenre: son-montuno
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 45..76
guitar[mono] : | . . . . ' R ~ 5 ~ ' 8 ~ . . ' . 5 ~ ~ | R ~ 5 ~ ' . . 8 ~ ' . . 3 ~ ' 8 ~ ~ ~ |
guitarVel    : | . . . . ' 6 . 5 . ' 7 . . . ' . 5 . . | 6 . 5 . ' . . 7 . ' . . 5 . ' 7 . . . |
```
The son tres guajeo is a sparse two-bar line: root, fifth, octave and 3, held across the beat, with its accents on the 2-3 clave (beats 2 and 3 in bar 1; beat 1, the 'and' of 2 and beat 4 in bar 2). The guitar repeats the cell under the voice and hands the guajeo to the piano at the montuno.

```pattern
style: son-montuno
card: Latin/Guitar/son-montuno
genre: Latin
subgenre: son-montuno
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 45..76
guitar[mono] : | . . . . ' R ~ 8 ~ ' 8 ~ . . ' . 9 ~ ~ | R ~ 5 ~ ' . . 8 ~ ' . . 3 ~ ' 8 ~ ~ ~ |
guitarVel    : | . . . . ' 6 . 5 . ' 7 . . . ' . 7 . . | 6 . 5 . ' . . 7 . ' . . 5 . ' 7 . . . |
```
Varies verseCell1 in 2 steps: the fifth in bar 1 moves to the octave and the last note to the ninth, the lift the tres uses at the montuno.

```pattern
style: son-montuno
card: Latin/Guitar/son-montuno
genre: Latin
subgenre: son-montuno
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 45..76
guitar[mono] : | R . 5 . ' 8 . 5 . ' 5 . 8 . ' 9 . R . |
guitarVel    : | 6 . 5 . ' 5 . 5 . ' 5 . 6 . ' 5 . 6 . |
```
Beats 1 and 2 keep the guajeo; the last two beats turn it around with the fifth on beat 3, the octave on the 'and' of 3, the ninth on beat 4 and the root on the 'and' of 4.

```pattern
style: cha-cha-cha
card: Latin/Guitar/cha-cha-cha
genre: Latin
subgenre: cha-cha-cha
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 48..79
guitar[triad] : | R+5+8 ~ ~ ~ ' . . R+5+8 . ' R+5+8 ~ ~ ~ ' . . R+5+8 . |
guitarVel    : | 6 . . . ' . . 5 . ' 6 . . . ' . . 5 . |
```
The guajira comp holds a triad through beat 1, pushes on the 'and' of 2, holds another triad through beat 3 and answers on the 'and' of 4; the fretting hand keeps each shape and the right hand damps between chords.

```pattern
style: cha-cha-cha
card: Latin/Guitar/cha-cha-cha
genre: Latin
subgenre: cha-cha-cha
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 48..79
guitar[triad] : | R+5+8 ~ ~ ~ ' . . . R+5+8 ' R+5+8 ~ ~ ~ ' . . R+5+8 . |
guitarVel    : | 6 . . . ' . . . 5 ' 6 . . . ' . . 5 . |
```
Varies verseCell1 in 2 steps: the push moves from the 'and' of 2 to the 'a' of 2, so the comp leans later into beat 3.

```pattern
style: cha-cha-cha
card: Latin/Guitar/cha-cha-cha
genre: Latin
subgenre: cha-cha-cha
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 48..79
guitar[triad] : | R+5+8 ~ ~ ~ ' . . R+5+8 . ' R+5+9 ~ ~ ~ ' R+5+8 . R+5+9 . |
guitarVel    : | 6 . . . ' . . 5 . ' 6 . . . ' 6 . 5 . |
```
Beats 1 and 2 keep the held chord and the push; the last two beats add an add9 on beat 3, a triad on beat 4 and an add9 pickup on the 'and' of 4.

```pattern
style: mambo
card: Latin/Guitar/mambo
genre: Latin
subgenre: mambo
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 176-202
register: MIDI 45..76
guitar[shell] : | . . x . ' . . R+5 . ' . . x . ' R+5 . x . |
guitarVel    : | . . 4 . ' . . 6 . ' . . 4 . ' 7 . 4 . |
```
Percussive shell voicings on the 'and' of 2 and beat 4, with dead-string strokes between; the guitar is a rhythm layer under the bell and the brass, not a melody.

```pattern
style: mambo
card: Latin/Guitar/mambo
genre: Latin
subgenre: mambo
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 176-202
register: MIDI 45..76
guitar[shell] : | . . x . ' . . R+5 . ' . . R+5 . ' R+5 . x . |
guitarVel    : | . . 4 . ' . . 6 . ' . . 6 . ' 7 . 4 . |
```
Varies verseCell1 in 1 step: the dead stroke on the 'and' of 3 becomes a short fifth, so the bar answers the bell twice.

```pattern
style: mambo
card: Latin/Guitar/mambo
genre: Latin
subgenre: mambo
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 176-202
register: MIDI 45..76
guitar[shell] : | . . x . ' . . R+5 . ' x . R+5 . ' R+5+8 . x . |
guitarVel    : | . . 4 . ' . . 6 . ' 4 . 6 . ' 7 . 4 . |
```
Beats 1 and 2 keep the dead stroke and the fifth; the last two beats add a wider third shape on beat 4, with dead strokes on the 'a' of 2 and the 'a' of 4.

```pattern
style: bolero
card: Latin/Guitar/bolero
genre: Latin
subgenre: bolero
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 62-74
register: MIDI 45..79
guitar[mono] : | R . b3 . 5 . ' 8 . 5 . b3 . ' R . b3 . 5 . ' 8 . 5 . b3 . |
guitarVel    : | 6 . 5 . 5 . ' 5 . 5 . 4 . ' 6 . 5 . 5 . ' 5 . 4 . 4 . |
```
The bolero arpeggio runs 12 triplet notes per bar, thumb on the root and fingers on the third, fifth and octave; the fretting hand holds the chord through the bar and the right hand keeps even triplets with no strumming.

```pattern
style: bolero
card: Latin/Guitar/bolero
genre: Latin
subgenre: bolero
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 62-74
register: MIDI 45..79
guitar[mono] : | R . b3 . 5 . ' 8 . 5 . b3 . ' R . b3 . 5 . ' 8 . 5 . 9 . |
guitarVel    : | 6 . 5 . 5 . ' 5 . 5 . 4 . ' 6 . 5 . 5 . ' 5 . 4 . 4 . |
```
Varies verseCell1 in 1 step: the last arpeggio note on beat 4 moves from the minor third to the ninth, a colour tone that opens the arpeggio before the next chord.

```pattern
style: bolero
card: Latin/Guitar/bolero
genre: Latin
subgenre: bolero
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 62-74
register: MIDI 45..79
guitar[mono] : | R . b3 . 5 . ' 8 . 5 . b3 . ' R . b3 . 5 . ' 9 . 6 . b3 . |
guitarVel    : | 6 . 5 . 5 . ' 5 . 5 . 4 . ' 6 . 5 . 5 . ' 5 . 4 . 4 . |
```
The first half keeps the arpeggio unchanged; the last two beats climb to the ninth on beat 4 and answer on the sixth, so the phrase turns without a drum fill.

```pattern
style: cumbia
card: Latin/Guitar/cumbia
genre: Latin
subgenre: cumbia
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-106
register: MIDI 45..76
guitar[triad] : | R+5+8 ~ ~ ~ ' x . R+5+8 . |
guitarVel    : | 6 . . . ' 4 . 5 . |
```
The cumbia comp is a two-beat figure: a chord on beat 1 held for the beat, a dead-string chop on beat 2, and the chord again on the 'and' of 2 to push the next bar.

```pattern
style: cumbia
card: Latin/Guitar/cumbia
genre: Latin
subgenre: cumbia
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-106
register: MIDI 45..76
guitar[triad] : | R+5+8 ~ ~ ~ ' x . R+5+9 . |
guitarVel    : | 6 . . . ' 4 . 5 . |
```
Varies verseCell1 in 1 step: the 'and' of 2 moves to an add9 shape, so the push into the next bar is brighter.

```pattern
style: cumbia
card: Latin/Guitar/cumbia
genre: Latin
subgenre: cumbia
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-106
register: MIDI 45..76
guitar[triad] : | R+5+8 ~ ~ ~ ' R+5+9 . R+5+8 . |
guitarVel    : | 6 . . . ' 5 . 6 . |
```
Beat 1 keeps the held chord; beat 2 turns around with an add9 on the beat and a plain triad on the 'and' of 2.

```pattern
style: merengue
card: Latin/Guitar/merengue
genre: Latin
subgenre: merengue
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 138-160
register: MIDI 48..79
guitar[shell] : | R+5 x R+5 . ' R+5 . R+5+8 . |
guitarVel    : | 6 3 5 . ' 6 . 5 . |
```
Short muted chords on the 8th grid, the right hand damping immediately; the guitar chops with the guira and leaves beat 1 to the tambora.

```pattern
style: merengue
card: Latin/Guitar/merengue
genre: Latin
subgenre: merengue
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 138-160
register: MIDI 48..79
guitar[shell] : | R+5 x R+5+8 . ' R+5 . R+5+8 . |
guitarVel    : | 6 3 5 . ' 6 . 5 . |
```
Varies verseCell1 in 1 step: the 'and' of 1 opens from a fifth to a triad, so the first chop of the bar is wider.

```pattern
style: merengue
card: Latin/Guitar/merengue
genre: Latin
subgenre: merengue
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 138-160
register: MIDI 48..79
guitar[shell] : | R+5 x . . ' R+5+8 . R+5 . |
guitarVel    : | 6 3 . . ' 6 . 6 . |
```
Beat 1 keeps the muted fifth and the dead stroke; beat 2 turns around with a triad on the beat and a fifth on the 'and' of 2.

```pattern
style: bachata
card: Latin/Guitar/bachata
genre: Latin
subgenre: bachata
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-136
register: MIDI 45..76
guitar[mono] : | R . x . ' x . x . ' 5 . x . ' R . x . |
guitarVel    : | 6 . 3 . ' 3 . 3 . ' 6 . 3 . ' 6 . 3 . |
```
The segunda plays bass notes on 1, 3 and 4 with muted strums between, the right hand keeping the guira grid; the requinto is a separate part and is not played here.

```pattern
style: bachata
card: Latin/Guitar/bachata
genre: Latin
subgenre: bachata
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-136
register: MIDI 45..76
guitar[mono] : | R . x . ' x . 8 . ' 5 . x . ' R . x . |
guitarVel    : | 6 . 3 . ' 3 . 4 . ' 6 . 3 . ' 6 . 3 . |
```
Varies verseCell1 in 1 step: a bass octave on the 'and' of 2 replaces one muted strum, a common segunda fill before the majao.

```pattern
style: bachata
card: Latin/Guitar/bachata
genre: Latin
subgenre: bachata
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-136
register: MIDI 45..76
guitar[mono] : | R . x . ' x . x . ' 5 . x . ' 8 x R . |
guitarVel    : | 6 . 3 . ' 3 . 3 . ' 6 . 3 . ' 6 3 6 . |
```
Beats 1 and 2 keep the bass note and the muted grid; the last two beats turn around with an octave on beat 4 and the root on the 'and' of 4.

```pattern
style: reggaeton
card: Latin/Guitar/reggaeton
genre: Latin
subgenre: reggaeton
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-98
register: MIDI 45..76
guitar[mono] : | R . 5 8 ' . 5 . R ' . 5 8 . ' . 5 . . | R . 5 8 ' . 5 . R ' . 5 8 . ' . 5 3 . |
guitarVel    : | 7 . 5 6 ' . 5 . 7 ' . 5 6 . ' . 5 . . | 7 . 5 6 ' . 5 . 7 ' . 5 6 . ' . 5 6 . |
```
Reggaeton guitar is a plucked, arpeggiated figure rather than a skank: root, fifth and octave in a running 16th pattern over the dembow, the low root left to the 808 and the top notes answering the vocal. It stays behind the snare pattern; the synth doubles it in the chorus.

```pattern
style: reggaeton
card: Latin/Guitar/reggaeton
genre: Latin
subgenre: reggaeton
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-98
register: MIDI 45..76
guitar[mono] : | R . 5 8 ' . 5 . 5 ' . 5 8 . ' . 3 . . | R . 5 8 ' . 5 . R ' . 5 8 . ' . 5 3 . |
guitarVel    : | 7 . 5 6 ' . 5 . 6 ' . 5 6 . ' . 6 . . | 7 . 5 6 ' . 5 . 7 ' . 5 6 . ' . 5 6 . |
```
Varies verseCell1 in 2 steps: the mid-bar root moves to the fifth and the last group turns to the 3, the colour the guitar adds before the chorus.

```pattern
style: reggaeton
card: Latin/Guitar/reggaeton
genre: Latin
subgenre: reggaeton
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-98
register: MIDI 45..76
guitar[mono] : | R . 5 8 ' . 5 . R ' . 5 8 . ' . 3 5 8 |
guitarVel    : | 7 . 5 6 ' . 5 . 7 ' . 5 6 . ' . 6 6 7 |
```
The turnaround stays a plucked arpeggio: root, fifth and octave through beats 1 and 2, then the fifth and octave across beat 3 and a rising 3-5-8 fill in the last beat that lifts into the next bar. It is not a skank.

```pattern
style: tango
card: Latin/Guitar/tango
genre: Latin
subgenre: tango
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 45..79
guitar[triad] : | R+5+8 . . . ' x . . . ' R+5+8 . . . ' R+5+8 . R+5+9 . |
guitarVel    : | 7 . . . ' 3 . . . ' 7 . . . ' 7 . 6 . |
```
Marcato comp: short chords on beats 1 and 3, a dead stroke on 2, and the chan-chan on beat 4 and the 'and' of 4, right-hand damping between every stroke.

```pattern
style: tango
card: Latin/Guitar/tango
genre: Latin
subgenre: tango
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 45..79
guitar[triad] : | R+5+8 . . . ' x . . . ' R+5+8 . . . ' R+5+8 . R+5+8 . |
guitarVel    : | 7 . . . ' 3 . . . ' 7 . . . ' 7 . 6 . |
```
Varies verseCell1 in 1 step: the 'and' of 4 drops the added ninth and closes on the plain triad, a drier end to the phrase.

```pattern
style: tango
card: Latin/Guitar/tango
genre: Latin
subgenre: tango
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 45..79
guitar[triad] : | R+5+8 . . . ' x . . . ' R+5+8 . . . ' R+5+9 . R+5+8 . |
guitarVel    : | 7 . . . ' 3 . . . ' 7 . . . ' 7 . 6 . |
```
Beats 1 and 2 keep the marcato and the dead stroke; the last two beats turn the chan-chan around with an add9 on beat 4 and a triad on the 'and' of 4.

```pattern
style: latin-pop
card: Latin/Guitar/latin-pop
genre: Latin
subgenre: latin-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 48..81
guitar[mono] : | R . 5 . ' 8 . 5 . ' R . 5 . ' 9 . 5 . |
guitarVel    : | 6 . 4 . ' 5 . 4 . ' 5 . 4 . ' 5 . 4 . |
```
The nylon-string hook runs a single-note arpeggio in the verse, root, fifth, octave and ninth on 8ths, and leaves the mid register to the vocal; the chorus doubles it with 8th-note strums.

```pattern
style: latin-pop
card: Latin/Guitar/latin-pop
genre: Latin
subgenre: latin-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 48..81
guitar[mono] : | R . 5 . ' 8 . 5 . ' R . 5 . ' b3 . 5 . |
guitarVel    : | 6 . 4 . ' 5 . 4 . ' 5 . 4 . ' 5 . 4 . |
```
Varies verseCell1 in 1 step: the ninth on beat 4 becomes the minor third, a darker turn at the end of the hook.

```pattern
style: latin-pop
card: Latin/Guitar/latin-pop
genre: Latin
subgenre: latin-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 48..81
guitar[mono] : | R . 5 . ' 8 . 5 . ' R . 5 . ' 8 . R . |
guitarVel    : | 6 . 4 . ' 5 . 4 . ' 5 . 4 . ' 5 . 6 . |
```
Beats 1 and 2 keep the hook; the last two beats turn it around with the octave on beat 4 and the root on the 'and' of 4, ready for the chorus.
