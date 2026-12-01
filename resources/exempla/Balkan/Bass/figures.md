# Balkan / Bass: Pattern Figures

Structure-only idiomatic bass figures for all twelve Balkan styles. Real timing and velocity feel come from recorded performances (see `_datasets/`).

## 1. kopanitsa

```pattern
style: kopanitsa
card: Balkan/Bass/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: verseCell1
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 132-150
register: MIDI 33..50
bass         : | R ~ . . ' 5 ~ . . ' R ~ . . 5 ~ ' R ~ . . ' 5 ~ . A |
bassVel      : | 8 . . . ' 6 . . . ' 7 . . . 5 . ' 7 . . . ' 6 . . 5 |
```
Main kopanitsa bass anchor: root on the first, third and fifth group heads, fifth on 5, 13 and 19, held through each group and closed by a chromatic approach.

```pattern
style: kopanitsa
card: Balkan/Bass/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: verseCell2
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 132-150
register: MIDI 33..50
bass         : | R ~ . . ' 5 ~ . . ' R ~ . . 8 ~ ' R ~ . . ' 5 ~ . x |
bassVel      : | 8 . . . ' 6 . . . ' 7 . . . 5 . ' 7 . . . ' 6 . . 4 |
```
Varies verseCell1 in 2 steps: pops to the octave on 13 and turns the final approach into a dead note.

```pattern
style: kopanitsa
card: Balkan/Bass/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: turnaround
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 132-150
register: MIDI 33..50
bass         : | R ~ . . ' 5 ~ . . ' R ~ . . . . ' R 5 b7 5 ' 4 3 A ~ |
bassVel      : | 8 . . . ' 6 . . . ' 7 . . . . . ' 8 6 5 5 ' 5 4 6 . |
```
Groove through the first two groups, then a descending turnaround from the third group head (R, 5, b7, 5, 4, 3, A) into the next bar.

```pattern
style: kopanitsa
card: Balkan/Bass/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: verse8
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 132-150
progression: | Dm | Dm | Gm | Dm | A7 | Dm | Gm | A7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 33..50
bass         : | R ~ . . ' 5 ~ . . ' R ~ . . 5 ~ ' R ~ . . ' 5 ~ . A | R ~ . . ' 5 ~ . . ' R ~ . . 5 ~ ' R ~ . . ' 5 ~ . A | R ~ . . ' 5 ~ . . ' R ~ . . 8 ~ ' R ~ . . ' 5 ~ . x | R ~ . . ' 5 ~ . . ' R ~ . . 5 ~ ' R ~ . . ' R 5 x A | R ~ . . ' 5 ~ . . ' R ~ . . 5 ~ ' R ~ . . ' 5 ~ . A | R ~ . . ' 5 ~ . . ' R ~ . . 5 ~ ' R ~ . . ' 5 ~ . A | R ~ . 4 ' 5 ~ . . ' R ~ . . 5 ~ ' R ~ . . ' R ~ . A | R ~ . . ' 5 ~ . . ' R ~ . . 5 ~ ' R 5 b7 6 ' 5 4 A ~ |
bassVel      : | 8 . . . ' 6 . . . ' 7 . . . 5 . ' 7 . . . ' 6 . . 5 | 8 . . . ' 6 . . . ' 7 . . . 5 . ' 7 . . . ' 6 . . 5 | 8 . . . ' 6 . . . ' 7 . . . 5 . ' 7 . . . ' 6 . . 4 | 8 . . . ' 6 . . . ' 7 . . . 5 . ' 7 . . . ' 8 6 4 5 | 8 . . . ' 6 . . . ' 7 . . . 5 . ' 7 . . . ' 6 . . 5 | 8 . . . ' 6 . . . ' 7 . . . 5 . ' 7 . . . ' 6 . . 5 | 8 . . 4 ' 6 . . . ' 7 . . . 5 . ' 7 . . . ' 7 . . 5 | 8 . . . ' 6 . . . ' 7 . . . 5 . ' 8 6 6 5 ' 5 5 6 . |```
Bars 1, 2, 5 and 6 hold the kick-locked anchor; bar 3 pops the octave on 13 and deadens the last approach; bar 4 fills only the last group with R, 5, dead note, A; bar 7 adds a fourth on 4 and lifts the last fifth to the root; bar 8 walks 5, b7, 6, 5, 4, A into the chorus.

```pattern
style: kopanitsa
card: Balkan/Bass/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: chorus8
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 132-150
progression: | Dm | Bb | Gm | A7 | Dm | Bb | Gm | A7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 33..50
bass         : | R ~ 8 ~ ' 5 ~ . . ' R ~ 8 ~ 5 ~ ' R ~ 5 ~ ' 5 ~ A ~ | R ~ 8 ~ ' 5 ~ . . ' R ~ 8 ~ 5 ~ ' R ~ 5 ~ ' 5 ~ A ~ | R ~ 8 ~ ' 5 ~ . . ' R ~ b7 ~ 5 ~ ' R ~ 5 ~ ' 5 ~ A 5 | R ~ 8 ~ ' 5 ~ . . ' R ~ 8 ~ 5 ~ ' R ~ 5 ~ ' R 8 A ~ | R ~ 8 ~ ' 5 ~ . . ' R ~ 8 ~ 5 ~ ' R ~ 5 ~ ' 5 ~ A ~ | R ~ 8 ~ ' 5 ~ . . ' R ~ 8 ~ 5 ~ ' R ~ 5 ~ ' 5 ~ A ~ | R ~ 8 ~ ' 5 ~ . . ' R ~ 8 ~ 5 ~ ' R 4 5 ~ ' R ~ A ~ | R ~ 8 ~ ' 5 ~ . . ' R ~ 8 ~ 5 ~ ' R 5 b7 6 ' 5 4 A ~ |
bassVel      : | 9 . 7 . ' 7 . . . ' 8 . 7 . 7 . ' 8 . 7 . ' 7 . 6 . | 9 . 7 . ' 7 . . . ' 8 . 7 . 7 . ' 8 . 7 . ' 7 . 6 . | 9 . 7 . ' 7 . . . ' 8 . 7 . 7 . ' 8 . 7 . ' 7 . 6 6 | 9 . 7 . ' 7 . . . ' 8 . 7 . 7 . ' 8 . 7 . ' 8 7 7 . | 9 . 7 . ' 7 . . . ' 8 . 7 . 7 . ' 8 . 7 . ' 7 . 6 . | 9 . 7 . ' 7 . . . ' 8 . 7 . 7 . ' 8 . 7 . ' 7 . 6 . | 9 . 7 . ' 7 . . . ' 8 . 7 . 7 . ' 8 5 7 . ' 8 . 6 . | 9 . 7 . ' 7 . . . ' 8 . 7 . 7 . ' 9 7 7 6 ' 6 6 7 . |```
Chorus lifts over the verse with octave bounces on 3 and 11 and a higher velocity throughout; bar 3 swaps the octave for b7 and adds a fifth on 22; bar 4 fills the last group only (R, 8, A); bar 7 adds a fourth on 16 and brings the last fifth to the root; bar 8 climbs 5, b7, 6, 5, 4, A.

## 2. ruchenitsa

```pattern
style: ruchenitsa
card: Balkan/Bass/ruchenitsa
genre: Balkan
subgenre: ruchenitsa
part: verseCell1
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 150-172
register: MIDI 33..50
bass         : | R ~ . . ' 5 ~ . . ' R ~ 5 ~ 8 A |
bassVel      : | 8 . . . ' 6 . . . ' 7 . 5 . 5 4 |
```
Main ruchenitsa bass anchor: root on 1 and 9, fifth on 5 and 11, octave on 13, chromatic approach on the last sixteenth.

```pattern
style: ruchenitsa
card: Balkan/Bass/ruchenitsa
genre: Balkan
subgenre: ruchenitsa
part: verseCell2
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 150-172
register: MIDI 33..50
bass         : | R ~ . x ' 5 ~ . . ' R ~ 5 ~ 5 A |
bassVel      : | 8 . . 4 ' 6 . . . ' 7 . 5 . 5 4 |
```
Varies verseCell1 in 2 steps: adds a dead note on 4 and brings the octave back to the fifth on 13.

```pattern
style: ruchenitsa
card: Balkan/Bass/ruchenitsa
genre: Balkan
subgenre: ruchenitsa
part: turnaround
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 150-172
register: MIDI 33..50
bass         : | R ~ 5 . ' R ~ 5 . ' R 5 b7 5 4 A |
bassVel      : | 8 . 5 . ' 7 . 5 . ' 7 5 5 5 4 6 |
```
Groove through the first two groups, then a running turnaround R, 5, b7, 5, 4, A across the long 3-group.

## 3. lesnoto

```pattern
style: lesnoto
card: Balkan/Bass/lesnoto
genre: Balkan
subgenre: lesnoto
part: verseCell1
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 96-118
register: MIDI 33..50
bass         : | R ~ . . 5 ~ ' R ~ . . ' 5 ~ 8 A |
bassVel      : | 8 . . . 5 . ' 7 . . . ' 6 . 5 4 |
```
Main lesnoto bass anchor: root on 1, fifth on 5 inside the long group, root on 7, fifth on 11, octave and approach in the last group.

```pattern
style: lesnoto
card: Balkan/Bass/lesnoto
genre: Balkan
subgenre: lesnoto
part: verseCell2
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 96-118
register: MIDI 33..50
bass         : | R ~ . . 8 ~ ' R ~ . . ' 5 ~ 5 A |
bassVel      : | 8 . . . 5 . ' 7 . . . ' 6 . 5 4 |
```
Varies verseCell1 in 2 steps: takes the octave on 5 and brings 13 down to the fifth.

```pattern
style: lesnoto
card: Balkan/Bass/lesnoto
genre: Balkan
subgenre: lesnoto
part: turnaround
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 96-118
register: MIDI 33..50
bass         : | R ~ . . 5 ~ ' R ~ . . ' R 5 b7 A |
bassVel      : | 8 . . . 5 . ' 7 . . . ' 7 6 5 5 |
```
Holds the long first group and the second group, then turns around R, 5, b7, A in the last group.

## 4. daichovo

```pattern
style: daichovo
card: Balkan/Bass/daichovo
genre: Balkan
subgenre: daichovo
part: verseCell1
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 128-148
register: MIDI 33..50
bass         : | R ~ . . ' 5 ~ . . ' R ~ . . ' 5 ~ 8 ~ A ~ |
bassVel      : | 8 . . . ' 6 . . . ' 7 . . . ' 6 . 6 . 5 . |
```
Main daichovo bass anchor: root on 1 and 9, fifth on 5, fifth on 13, octave on 15 and approach on 17 inside the long group.

```pattern
style: daichovo
card: Balkan/Bass/daichovo
genre: Balkan
subgenre: daichovo
part: verseCell2
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 128-148
register: MIDI 33..50
bass         : | R ~ . x ' 5 ~ . . ' R ~ . . ' 8 ~ 8 ~ A ~ |
bassVel      : | 8 . . 4 ' 6 . . . ' 7 . . . ' 6 . 6 . 5 . |
```
Varies verseCell1 in 2 steps: adds a dead note on 4 and moves the long-group fifth up to the octave.

```pattern
style: daichovo
card: Balkan/Bass/daichovo
genre: Balkan
subgenre: daichovo
part: turnaround
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 128-148
register: MIDI 33..50
bass         : | R ~ . . ' 5 ~ . . ' R ~ 5 ~ ' b7 ~ 6 ~ A ~ |
bassVel      : | 8 . . . ' 6 . . . ' 7 . 5 . ' 5 . 5 . 5 . |
```
Groove through the first two groups, then a turnaround across the long group: R, 5, b7, 6, A.

## 5. elenino-horo

```pattern
style: elenino-horo
card: Balkan/Bass/elenino-horo
genre: Balkan
subgenre: elenino-horo
part: verseCell1
meter: 13/8
grouping: 4+4+4+4+4+6
grid: 16th
tempo: 138-160
register: MIDI 33..50
bass         : | R ~ . . ' 5 ~ . . ' R ~ . . ' 5 ~ . . ' R ~ . . ' 5 ~ 8 ~ A . |
bassVel      : | 8 . . . ' 6 . . . ' 7 . . . ' 6 . . . ' 7 . . . ' 5 . 5 . 4 . |
```
Main elenino bass anchor: root on the first, third and fifth group heads, fifth on the others, octave and approach inside the long last group.

```pattern
style: elenino-horo
card: Balkan/Bass/elenino-horo
genre: Balkan
subgenre: elenino-horo
part: verseCell2
meter: 13/8
grouping: 4+4+4+4+4+6
grid: 16th
tempo: 138-160
register: MIDI 33..50
bass         : | R ~ . . ' 5 ~ . . ' R ~ . . ' 5 x . . ' R ~ . . ' R ~ 8 ~ A . |
bassVel      : | 8 . . . ' 6 . . . ' 7 . . . ' 6 4 . . ' 7 . . . ' 5 . 5 . 4 . |
```
Varies verseCell1 in 2 steps: adds a dead note on 14 and brings the long-group fifth down to the root.

```pattern
style: elenino-horo
card: Balkan/Bass/elenino-horo
genre: Balkan
subgenre: elenino-horo
part: turnaround
meter: 13/8
grouping: 4+4+4+4+4+6
grid: 16th
tempo: 138-160
register: MIDI 33..50
bass         : | R ~ . . ' 5 ~ . . ' R ~ . . ' 5 ~ . . ' R ~ . . ' R 5 b7 5 4 A |
bassVel      : | 8 . . . ' 6 . . . ' 7 . . . ' 6 . . . ' 7 . . . ' 8 6 5 5 5 6 |
```
Groove through the first four groups, then a turnaround across the long group: R, 5, b7, 5, 4, A.

## 6. paidushko

```pattern
style: paidushko
card: Balkan/Bass/paidushko
genre: Balkan
subgenre: paidushko
part: verseCell1
meter: 5/8
grouping: 4+6
grid: 16th
tempo: 150-172
register: MIDI 33..50
bass         : | R ~ 5 . ' R ~ 5 . 8 A |
bassVel      : | 8 . 5 . ' 7 . 5 . 5 4 |
```
Main paidushko bass anchor: root on 1 and 5, fifth on 3 and 7, octave on 9 and approach on 10, so the 2+3 limp is doubled by the bass.

```pattern
style: paidushko
card: Balkan/Bass/paidushko
genre: Balkan
subgenre: paidushko
part: verseCell2
meter: 5/8
grouping: 4+6
grid: 16th
tempo: 150-172
register: MIDI 33..50
bass         : | R ~ 8 . ' R ~ 5 . 5 A |
bassVel      : | 8 . 5 . ' 7 . 5 . 5 4 |
```
Varies verseCell1 in 2 steps: takes the octave on 3 and the fifth on 9.

```pattern
style: paidushko
card: Balkan/Bass/paidushko
genre: Balkan
subgenre: paidushko
part: turnaround
meter: 5/8
grouping: 4+6
grid: 16th
tempo: 150-172
register: MIDI 33..50
bass         : | R ~ 5 . ' R 5 b7 5 4 A |
bassVel      : | 8 . 5 . ' 7 5 5 5 4 6 |
```
Groove through the short group, then a turnaround across the long group: R, 5, b7, 5, 4, A.

## 7. pravo-horo

```pattern
style: pravo-horo
card: Balkan/Bass/pravo-horo
genre: Balkan
subgenre: pravo-horo
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
register: MIDI 33..50
bass         : | R 5 . 8 ' R 5 . 8 |
bassVel      : | 8 5 . 5 ' 7 5 . 5 |
```
Main pravo bass anchor: root on 1, fifth on the second eighth, octave on the last sixteenth, repeated on beat 2.

```pattern
style: pravo-horo
card: Balkan/Bass/pravo-horo
genre: Balkan
subgenre: pravo-horo
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
register: MIDI 33..50
bass         : | R 8 . 8 ' R x . 8 |
bassVel      : | 8 5 . 5 ' 7 4 . 5 |
```
Varies verseCell1 in 2 steps: moves the second-eighth fifth up to the octave and turns the beat-2 fifth into a dead note.

```pattern
style: pravo-horo
card: Balkan/Bass/pravo-horo
genre: Balkan
subgenre: pravo-horo
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
register: MIDI 33..50
bass         : | R 5 . 8 ' 5 b7 4 A |
bassVel      : | 8 6 . 5 ' 6 5 5 6 |
```
Two-beat groove, then a whole-bar turnaround (the 2/4 bar is the turnaround): R, 5, 8, 5, b7, 4, A.

## 8. cocek

```pattern
style: cocek
card: Balkan/Bass/cocek
genre: Balkan
subgenre: cocek
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 33..50
bass         : | R ~ . . ' 5 ~ 8 . ' R ~ . . ' 5 ~ b7 A |
bassVel      : | 8 . . . ' 6 . 6 . ' 7 . . . ' 6 . 6 5 |
```
Main cocek bass anchor: root on 1 and 9, fifth on 5, octave on the and of 2, fifth on 13, b7 and approach on 15 and 16.

```pattern
style: cocek
card: Balkan/Bass/cocek
genre: Balkan
subgenre: cocek
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 33..50
bass         : | R ~ . . ' 5 ~ 5 . ' R ~ . . ' 5 ~ 4 A |
bassVel      : | 8 . . . ' 6 . 6 . ' 7 . . . ' 6 . 5 5 |
```
Varies verseCell1 in 2 steps: brings the octave down to the fifth on 7 and the b7 down to the fourth on 15.

```pattern
style: cocek
card: Balkan/Bass/cocek
genre: Balkan
subgenre: cocek
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 33..50
bass         : | R ~ . . ' 5 ~ 8 . ' R 5 b7 5 ' 4 3 A ~ |
bassVel      : | 8 . . . ' 6 . 6 . ' 7 6 5 5 ' 5 4 6 . |
```
Groove through the first half, then a descending turnaround R, 5, b7, 5, 4, 3, A across beats 3 and 4.

## 9. serbian-brass

```pattern
style: serbian-brass
card: Balkan/Bass/serbian-brass
genre: Balkan
subgenre: serbian-brass
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 120-140
register: MIDI 33..50
bass         : | R ~ 5 5 ' 8 ~ 5 A |
bassVel      : | 8 . 6 5 ' 7 . 6 5 |
```
Main Serbian brass bass anchor: root on 1, fifth on 3 and 4, octave on 5, fifth on 7, approach on 8, the tuba oom-pah under the trumpets.

```pattern
style: serbian-brass
card: Balkan/Bass/serbian-brass
genre: Balkan
subgenre: serbian-brass
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 120-140
register: MIDI 33..50
bass         : | R ~ 5 x ' 8 ~ b7 A |
bassVel      : | 8 . 6 4 ' 7 . 5 5 |
```
Varies verseCell1 in 2 steps: turns the beat-2 fifth into a dead note and the beat-4 fifth into a b7.

```pattern
style: serbian-brass
card: Balkan/Bass/serbian-brass
genre: Balkan
subgenre: serbian-brass
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 120-140
register: MIDI 33..50
bass         : | R 5 5 8 ' 5 b7 4 A |
bassVel      : | 8 6 5 6 ' 5 5 5 6 |
```
Two-beat march, then a whole-bar turnaround (the 2/4 bar is the turnaround): R, 5, 5, 8, 5, b7, 4, A.

## 10. romanian-hora

```pattern
style: romanian-hora
card: Balkan/Bass/romanian-hora
genre: Balkan
subgenre: romanian-hora
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-116
register: MIDI 33..50
bass         : | R ~ . . ' 5 ~ . . ' 5 ~ 8 A |
bassVel      : | 8 . . . ' 6 . . . ' 5 . 5 4 |
```
Main Romanian hora bass anchor: root on 1, fifth on 5 and 9, octave and approach in the last beat, so the 3/4 rolls instead of waltzing.

```pattern
style: romanian-hora
card: Balkan/Bass/romanian-hora
genre: Balkan
subgenre: romanian-hora
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-116
register: MIDI 33..50
bass         : | R ~ . . ' 5 ~ . . ' R ~ 5 A |
bassVel      : | 8 . . . ' 6 . . . ' 5 . 5 4 |
```
Varies verseCell1 in 2 steps: brings the beat-3 fifth down to the root and the octave down to the fifth.

```pattern
style: romanian-hora
card: Balkan/Bass/romanian-hora
genre: Balkan
subgenre: romanian-hora
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-116
register: MIDI 33..50
bass         : | R ~ . . ' 5 ~ . . ' R 5 b7 A |
bassVel      : | 8 . . . ' 6 . . . ' 7 5 5 6 |
```
Holds the first two beats, then turns around R, 5, b7, A across the last beat.

## 11. sirba

```pattern
style: sirba
card: Balkan/Bass/sirba
genre: Balkan
subgenre: sirba
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-164
register: MIDI 33..50
bass         : | R ~ 5 . ' R ~ 8 A |
bassVel      : | 8 . 5 . ' 7 . 6 5 |
```
Main sirba bass anchor: root on 1, fifth on 3, root on 5, octave on 7 and approach on 8 at running dance tempo.

```pattern
style: sirba
card: Balkan/Bass/sirba
genre: Balkan
subgenre: sirba
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-164
register: MIDI 33..50
bass         : | R ~ 8 . ' R x 8 A |
bassVel      : | 8 . 5 . ' 7 4 6 5 |
```
Varies verseCell1 in 2 steps: moves the beat-1 fifth up to the octave and the beat-2 root to a dead note.

```pattern
style: sirba
card: Balkan/Bass/sirba
genre: Balkan
subgenre: sirba
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-164
register: MIDI 33..50
bass         : | R 5 5 8 ' R b7 4 A |
bassVel      : | 8 6 5 5 ' 6 5 5 6 |
```
Two-beat running groove, then a whole-bar turnaround (the 2/4 bar is the turnaround): R, 5, 5, 8, R, b7, 4, A.

## 12. kalamatianos

```pattern
style: kalamatianos
card: Balkan/Bass/kalamatianos
genre: Balkan
subgenre: kalamatianos
part: verseCell1
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 108-126
register: MIDI 33..50
bass         : | R ~ 5 8 5 ~ ' R 8 5 ~ ' R 8 5 A |
bassVel      : | 8 . 5 5 5 . ' 6 5 5 . ' 6 5 5 5 |
```
Main kalamatianos bass anchor: root on 1, 7 and 11, fifth on 3, 5, 9 and 13, octave on 4, 8 and 12, approach on 14; an eighth-note pulse, not long notes.

```pattern
style: kalamatianos
card: Balkan/Bass/kalamatianos
genre: Balkan
subgenre: kalamatianos
part: verseCell2
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 108-126
register: MIDI 33..50
bass         : | R ~ 5 5 5 ~ ' R 8 5 ~ ' R 5 5 A |
bassVel      : | 8 . 5 5 5 . ' 6 5 5 . ' 6 5 5 5 |
```
Varies verseCell1 in 2 steps: brings the octave on 4 down to the fifth and the octave on 12 down to the fifth.

```pattern
style: kalamatianos
card: Balkan/Bass/kalamatianos
genre: Balkan
subgenre: kalamatianos
part: turnaround
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 108-126
register: MIDI 33..50
bass         : | R ~ 5 8 5 ~ ' R 8 5 ~ ' R 5 b7 A |
bassVel      : | 8 . 5 5 5 . ' 6 5 5 . ' 7 6 5 6 |
```
Groove through the long group and the second group, then a R, 5, b7, A turnaround in the last group.
