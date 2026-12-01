# Funk / Guitar: Pattern Figures

Structure-only idiomatic rhythm-guitar figures for all seven Funk styles. The registers are working ranges and the velocity lanes are structural, not measured; timing feel comes from recorded performances (see `_datasets/`).


```pattern
style: 70s-funk
card: Funk/Guitar/70s-funk
genre: Funk
subgenre: 70s-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 45..84
guitar[shell] : | x . R+b7 . ' . x . x ' x . R+b7 . ' . x . x |
guitarVel     : | 7 . 8 . ' . 6 . 6 ' 6 . 8 . ' . 6 . 6 |
```
Chicken-scratch anchor: the One is a dead scratch, the 'and' of 1 and the 'and' of 3 are two-note root-flat7 stabs, and dead 16ths fall on the 'e' and 'a' of 2 and the 'e' and 'a' of 4.

```pattern
style: 70s-funk
card: Funk/Guitar/70s-funk
genre: Funk
subgenre: 70s-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 45..84
guitar[shell] : | x . R+b7 . ' . R+b7 . x ' x . R+b7 . ' . x . R+b7 |
guitarVel     : | 7 . 8 . ' . 7 . 6 ' 6 . 8 . ' . 6 . 7 |
```
Varies verseCell1 in 2 steps: the 'e' of 2 and the 'a' of 4 become stabs instead of dead notes.

```pattern
style: 70s-funk
card: Funk/Guitar/70s-funk
genre: Funk
subgenre: 70s-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 45..84
guitar[shell] : | x . R+b7 . ' . x . x ' R+b7 . x . ' R+b7 . x R+b7 |
guitarVel     : | 7 . 8 . ' . 6 . 6 ' 8 . 6 . ' 7 . 6 8 |
```
Keeps the scratch in beats 1 and 2, then turns in the last 2 beats with stabs on beat 3, beat 4 and the 'a' of 4, the last two rising in velocity into the next section.

```pattern
style: 70s-funk
card: Funk/Guitar/70s-funk
genre: Funk
subgenre: 70s-funk
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | Em9 | Em9 | Em9 | Em9 | A13 | A13 | Em9 | B7#9 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..84
guitar[cluster] : | x . R+b7+9 . ' . x . x ' x . R+b7+9 . ' . x . x | x . R+b7+9 . ' . x . x ' x . R+b7+9 . ' . x . x | x . R+b7+9 R+b7+9 ' . x . x ' x x R+b7+9 . ' . x . x | x . R+b7+9 . ' . x . x ' x . R+b7+9 . ' R+b7+9 . R+b7+9 x | x . R+b7+9 . ' . x . x ' x . R+b7+9 . ' . x . x | x . R+b7+9 . ' . x . x ' x . R+b7+9 . ' . x . x | x . R+b7+9 . ' . x . R+b7+9 ' x . R+b7+9 . ' . . . x | x . R+b7+9 . ' . x . x ' R+b7+9 . R+5+9 . ' R+b7+9 R+b7+13 R+b7+9 R+b7+9 |
guitarVel       : | 7 . 8 . ' . 6 . 6 ' 6 . 8 . ' . 6 . 6 | 7 . 8 . ' . 6 . 6 ' 6 . 8 . ' . 6 . 6 | 7 . 8 7 ' . 6 . 6 ' 6 5 8 . ' . 6 . 6 | 7 . 8 . ' . 6 . 6 ' 6 . 8 . ' 8 . 7 6 | 7 . 8 . ' . 6 . 6 ' 6 . 8 . ' . 6 . 6 | 7 . 8 . ' . 6 . 6 ' 6 . 8 . ' . 6 . 6 | 7 . 8 . ' . 6 . 8 ' 6 . 8 . ' . . . 6 | 7 . 8 . ' . 6 . 6 ' 9 . 8 . ' 9 8 9 9 |```
Bars 1, 2, 5 and 6 are the identical chicken-scratch cell; bar 3 adds a stab on the 'a' of 1 and a dead note on the 'e' of 3 (2 steps); bar 4 turns the last beat into two stabs and drops the dead note on the 'e' of 4 (3 steps, all in the last beat); bar 7 adds a stab on the 'a' of 2 and drops the 'e' of 4 (2 steps); bar 8 climbs through beats 3 and 4 with four stabs and a thirteenth colour (6 steps) into the chorus.

```pattern
style: 70s-funk
card: Funk/Guitar/70s-funk
genre: Funk
subgenre: 70s-funk
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | Em9 | A13 | Em9 | A13 | Em9 | A13 | B7#9 | B7#9 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..84
guitar[cluster] : | x x R+b7+9 x ' x x R+b7+9 x ' x x R+b7+9 x ' x x R+b7+9 x | x x R+b7+9 x ' x x R+b7+9 x ' x x R+b7+9 x ' x x R+b7+9 x | x x R+b7+9 R+b7+9 ' x x R+b7+9 x ' x x R+b7+9 x ' x . R+b7+9 x | x x R+b7+9 x ' x x R+b7+9 x ' x x R+b7+9 x ' R+b7+9 . R+b7+9 . | x x R+b7+9 x ' x x R+b7+9 x ' x x R+b7+9 x ' x x R+b7+9 x | x x R+b7+9 x ' x x R+b7+9 x ' x x R+b7+9 x ' x x R+b7+9 x | x x R+b7+9 x ' x x R+3+b7 x ' x x R+b7+9 x ' x x R+3+b7 x | x x R+b7+9 x ' x x R+3+b7 x ' R+3+b7 . R+b7+9 . ' R+3+5 R+b7+9 R+3+b7 R+b7+9 |
guitarVel       : | 5 5 8 5 ' 5 5 8 5 ' 5 5 8 5 ' 5 5 8 5 | 5 5 8 5 ' 5 5 8 5 ' 5 5 8 5 ' 5 5 8 5 | 5 5 8 8 ' 5 5 8 5 ' 5 5 8 5 ' 5 . 8 5 | 5 5 8 5 ' 5 5 8 5 ' 5 5 8 5 ' 8 . 8 . | 5 5 8 5 ' 5 5 8 5 ' 5 5 8 5 ' 5 5 8 5 | 5 5 8 5 ' 5 5 8 5 ' 5 5 8 5 ' 5 5 8 5 | 5 5 8 5 ' 5 5 8 5 ' 5 5 8 5 ' 5 5 8 5 | 5 5 8 5 ' 5 5 8 5 ' 9 . 8 . ' 9 9 9 9 |```
Chorus doubles the scratch to 16ths and puts a stab on every 'and'; bar 3 adds a stab on the 'a' of 1 and drops the 'e' of 4 (2 steps); bar 4 turns the last beat into two stabs (3 steps, all in the last beat); bar 7 swaps the 'and' of 2 and the 'and' of 4 to a root-third-flat7 shell (2 steps); bar 8 turns the 'and' of 2 and beats 3 and 4 into a dominant climb (8 steps) into the next section.

```pattern
style: p-funk
card: Funk/Guitar/p-funk
genre: Funk
subgenre: p-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-110
register: MIDI 45..84
guitar[cluster] : | R+b7+9 ~ ~ ~ ' ~ ~ . x ' x . x . ' . x . x |
guitarVel       : | 7 . . . ' . . . 5 ' 4 . 5 . ' . 5 . 4 |
```
Laid-back P-Funk anchor: one root-flat7-ninth chord held for beats 1 and 2, then four sparse dead scratches in the second half of the bar.

```pattern
style: p-funk
card: Funk/Guitar/p-funk
genre: Funk
subgenre: p-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-110
register: MIDI 45..84
guitar[cluster] : | R+b7+9 ~ ~ ~ ' ~ ~ . x ' x . x . ' x x R+b7+13 x |
guitarVel       : | 7 . . . ' . . . 5 ' 4 . 5 . ' 4 4 6 4 |
```
Varies verseCell1 in 2 steps: beat 4 gains a dead scratch and the 'and' of 4 opens to a thirteenth colour.

```pattern
style: p-funk
card: Funk/Guitar/p-funk
genre: Funk
subgenre: p-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-110
register: MIDI 45..84
guitar[cluster] : | R+b7+9 ~ ~ ~ ' ~ ~ . x ' R+b7+9 ~ ~ ~ ' ~ ~ . x |
guitarVel       : | 7 . . . ' . . . 5 ' 8 . . . ' . . . 5 |
```
Keeps the held chord in beats 1 and 2, then moves the same voicing to beat 3 and holds it through beat 4, leaving one dead answer on the 'a' of each half.

```pattern
style: minneapolis-funk
card: Funk/Guitar/minneapolis-funk
genre: Funk
subgenre: minneapolis-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 45..84
guitar[shell] : | x . x . ' x . x . ' R+b7 . x . ' x . R+b7 . |
guitarVel     : | 7 . 5 . ' 6 . 5 . ' 8 . 6 . ' 6 . 8 . |
```
Clipped Minneapolis anchor: dry 8th-note scratches with a root-flat7 stab on beat 3 and the 'and' of 4, every attack short enough to stop before the machine snare.

```pattern
style: minneapolis-funk
card: Funk/Guitar/minneapolis-funk
genre: Funk
subgenre: minneapolis-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 45..84
guitar[shell] : | x . x R+b7 ' x . x . ' R+b7 . x . ' x . R+b7 x |
guitarVel     : | 7 . 5 7 ' 6 . 5 . ' 8 . 6 . ' 6 . 8 5 |
```
Varies verseCell1 in 2 steps: a stab lands on the 'a' of 1 and a dead scratch closes the 'a' of 4.

```pattern
style: minneapolis-funk
card: Funk/Guitar/minneapolis-funk
genre: Funk
subgenre: minneapolis-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 45..84
guitar[shell] : | x . x . ' x . x . ' R+b7 . x . ' R+b7 . R+b7 x |
guitarVel     : | 7 . 5 . ' 6 . 5 . ' 8 . 6 . ' 7 . 8 5 |
```
Keeps the clipped 8ths in beats 1 and 2, then turns in the last 2 beats with three stabs and two dead scratches, the last stab accented into the next section.

```pattern
style: funk-rock
card: Funk/Guitar/funk-rock
genre: Funk
subgenre: funk-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 45..84
guitar[open5] : | R+5 . x . ' . x R+5 . ' R+5 . x . ' . x R+5 . |
guitarVel     : | 8 . 5 . ' . 5 8 . ' 8 . 6 . ' . 6 8 . |
```
Funk-rock riff anchor: root-fifth power chords on the One, the 'and' of 2, beat 3 and the 'and' of 4, with palm-muted dead notes between and the second half pushed harder.

```pattern
style: funk-rock
card: Funk/Guitar/funk-rock
genre: Funk
subgenre: funk-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 45..84
guitar[open5] : | R+5 . x R+5 ' . x R+5 . ' R+5 . x x ' . x R+5 . |
guitarVel     : | 8 . 5 7 ' . 5 8 . ' 8 . 6 5 ' . 6 8 . |
```
Varies verseCell1 in 2 steps: a power chord answers on the 'a' of 1 and the 'a' of 3 becomes a dead scratch.

```pattern
style: funk-rock
card: Funk/Guitar/funk-rock
genre: Funk
subgenre: funk-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 45..84
guitar[open5] : | R+5 . x . ' . x R+5 . ' R+5 . x . ' R+5 R+5 x R+5 |
guitarVel     : | 8 . 5 . ' . 5 8 . ' 8 . 6 . ' 8 7 6 9 |
```
Keeps the riff in beats 1 and 2, then turns in the last 2 beats with four power chords and two dead notes, ending on an accent for the next section.

```pattern
style: go-go
card: Funk/Guitar/go-go
genre: Funk
subgenre: go-go
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 94-106
register: MIDI 45..84
guitar[shell] : | x . x . x . ' R+b7 . x . x . ' x . R+b7 . x . ' x . x . R+b7 . |
guitarVel     : | 6 . 5 . 5 . ' 8 . 5 . 5 . ' 6 . 8 . 5 . ' 5 . 5 . 8 . |
```
Swung go-go anchor: dead scratches on the first, third and fifth triplets of each beat, a root-flat7 stab on the first triplet of beat 2, the third triplet of beat 3 and the fifth triplet of beat 4.

```pattern
style: go-go
card: Funk/Guitar/go-go
genre: Funk
subgenre: go-go
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 94-106
register: MIDI 45..84
guitar[shell] : | x . x x x . ' R+b7 . x . x . ' x . R+b7 . x . ' x . x R+b7 R+b7 . |
guitarVel     : | 6 . 5 4 5 . ' 8 . 5 . 5 . ' 6 . 8 . 5 . ' 5 . 5 7 8 . |
```
Varies verseCell1 in 2 steps: a dead scratch fills the 'a' of 1 and a stab lands on the fourth triplet of beat 4.

```pattern
style: go-go
card: Funk/Guitar/go-go
genre: Funk
subgenre: go-go
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 94-106
register: MIDI 45..84
guitar[shell] : | x . x . x . ' R+b7 . x . x . ' R+b7 . x . R+b7 . ' x . R+b7 . x . |
guitarVel     : | 6 . 5 . 5 . ' 8 . 5 . 5 . ' 7 . 6 . 8 . ' 5 . 8 . 6 . |
```
Keeps the scratch in beats 1 and 2, then turns in the last 2 beats with stabs on the first and fifth triplets of beat 3 and the third triplet of beat 4.

```pattern
style: jazz-funk
card: Funk/Guitar/jazz-funk
genre: Funk
subgenre: jazz-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-114
register: MIDI 45..84
guitar[shell] : | R+b3+b7 ~ ~ ~ ' . . R+9 . ' . . R+b3+b7 ~ ' ~ ~ . . |
guitarVel     : | 6 . . . ' . . 5 . ' . . 6 . ' . . . . |
```
Jazz-funk comp anchor: a three-note minor-seventh shell held for beat 1, a ninth colour on the 'and' of 2, and the shell again on beat 3 held into beat 4, all left open for the Rhodes.

```pattern
style: jazz-funk
card: Funk/Guitar/jazz-funk
genre: Funk
subgenre: jazz-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-114
register: MIDI 45..84
guitar[shell] : | R+b3+b7 ~ ~ ~ ' . . R+9 b3+b7 ' . . R+b3+b7 ~ ' ~ ~ R+9 . |
guitarVel     : | 6 . . . ' . . 5 4 ' . . 6 . ' . . 5 . |
```
Varies verseCell1 in 2 steps: the 'a' of 2 gains a third-flat7 dyad and the 'and' of 4 answers with the ninth colour.

```pattern
style: jazz-funk
card: Funk/Guitar/jazz-funk
genre: Funk
subgenre: jazz-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-114
register: MIDI 45..84
guitar[shell] : | R+b3+b7 ~ ~ ~ ' . . R+9 . ' R+b3+b7 ~ . . ' . . R+b3+b7 ~ |
guitarVel     : | 6 . . . ' . . 5 . ' 7 . . . ' . . 6 . |
```
Keeps the shell in beats 1 and 2, then turns in the last 2 beats with a shell on beat 3 and a held shell on beat 4, the second accent softer than the first.

```pattern
style: boogie
card: Funk/Guitar/boogie
genre: Funk
subgenre: boogie
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-118
register: MIDI 45..84
guitar[shell] : | . . R+b7+9 . ' . . R+b7+9 . ' . . R+b7+9 . ' . . R+b7+9 . |
guitarVel     : | . . 7 . ' . . 6 . ' . . 7 . ' . . 6 . |
```
Boogie scrub anchor: a three-note root-flat7-ninth chord on the 'and' of every beat, clipped short, with no scratch between the stabs so the synth can own the offbeats.

```pattern
style: boogie
card: Funk/Guitar/boogie
genre: Funk
subgenre: boogie
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-118
register: MIDI 45..84
guitar[shell] : | . . R+b7+9 x ' . . R+b7+9 . ' . . R+b7+9 . ' . . R+b7+9 R+b7+9 |
guitarVel     : | . . 7 4 ' . . 6 . ' . . 7 . ' . . 6 6 |
```
Varies verseCell1 in 2 steps: a dead scratch fills the 'a' of 1 and the 'a' of 4 doubles the stab.

```pattern
style: boogie
card: Funk/Guitar/boogie
genre: Funk
subgenre: boogie
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-118
register: MIDI 45..84
guitar[shell] : | . . R+b7+9 . ' . . R+b7+9 . ' R+5+9 . R+b7+9 . ' R+b7+9 . R+b7+13 . |
guitarVel     : | . . 7 . ' . . 6 . ' 7 . 6 . ' 8 . 6 . |
```
Keeps the offbeat scrubs in beats 1 and 2, then turns in the last 2 beats with a fifth-ninth colour, two root-flat7-ninth stabs and a thirteenth answer, all clipped.
