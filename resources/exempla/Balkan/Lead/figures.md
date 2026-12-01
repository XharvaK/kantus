# Balkan / Lead: Pattern Figures

Structure-only lead figures for the twelve Balkan styles: clarinet for the Bulgarian, cocek and Greek cards, trumpet for Serbian brass, violin for the Romanian cards. The lead ornaments the space between the group heads, lands the tonic where the dance lands, and leaves the dum to the rhythm section. All blocks carry `degrees: key`, so every degree is relative to the key tonic (D in the test charts); b3 is the key's minor third, b7 its flat seventh and 7 its raised leading tone. One degree per attack, never a stack. `.` is a rest, `~` holds, `'` separates groups and `|` bars. Real timing and velocity come from recorded players (see `sources.md`); these blocks carry phrasing, ornaments and register only.

## 1. kopanitsa

```pattern
style: kopanitsa
card: Balkan/Lead/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: verseCell1
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 124-146
register: MIDI 55..84
degrees: key
lead    : | 5 ~ 6 b7 ' 6 ~ 5 . ' R ~ b3 . 4 . ' 3 ~ 2 . ' R ~ b7 . |
leadVel : | 6 . 5 5 ' 5 . 5 . ' 7 . 5 . 5 . ' 5 . 5 . ' 6 . 5 . |
```
Kopanitsa clarinet: the line starts on 5, ornaments 6 and b7 over the first two groups, lands on the tonic at the long group (9), falls through b3 and 4 to 2, and answers on the fifth at 19 before a b7 pickup.

```pattern
style: kopanitsa
card: Balkan/Lead/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: verseCell2
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 124-146
register: MIDI 55..84
degrees: key
lead    : | 5 ~ 6 b7 ' 6 ~ 5 . ' R ~ b3 . 4 . ' 3 ~ 2 . ' R ~ 5 . |
leadVel : | 6 . 5 5 ' 5 . 5 . ' 7 . 5 . 5 . ' 5 . 5 . ' 6 . 5 . |
```
Varies verseCell1 in 1 step: the last pickup at 21 drops from b7 to 5, so the phrase ends on the fifth instead of the flat seventh.

```pattern
style: kopanitsa
card: Balkan/Lead/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: turnaround
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 124-146
register: MIDI 55..84
degrees: key
lead    : | 5 ~ 6 b7 ' 6 ~ 5 . ' R ~ b3 . 4 . ' 3 ~ 3 . ' R ~ b7 7 |
leadVel : | 6 . 5 5 ' 5 . 5 . ' 7 . 5 . 5 . ' 5 . 5 . ' 6 . 5 6 |
```
The first three groups keep the line; the fourth group lifts 2 to 3 and the last group closes on the leading tone 7 at 22, pointing into the next section.

```pattern
style: kopanitsa
card: Balkan/Lead/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: verse8
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 124-146
progression: | Dm | Dm | Gm | Dm | A7 | Dm | Gm | A7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..84
degrees: key
lead    : | 5 ~ 6 b7 ' 6 ~ 5 . ' R ~ b3 . 4 . ' 3 ~ 2 . ' R ~ b7 . | 5 ~ 6 b7 ' 6 ~ 5 . ' R ~ b3 . 4 . ' 3 ~ 2 . ' R ~ b7 . | 5 ~ 6 b7 ' 6 ~ 5 . ' R ~ b3 . 5 . ' 3 ~ 3 . ' R ~ b7 . | 5 ~ 6 b7 ' 6 ~ 5 . ' R ~ b3 . 4 . ' 3 ~ 2 . ' R ~ b7 2 | 5 ~ 6 b7 ' 6 ~ 5 . ' R ~ b3 . 4 . ' 3 ~ 2 . ' R ~ b7 . | 5 ~ 6 b7 ' 6 ~ 5 . ' R ~ b3 . 4 . ' 3 ~ 2 . ' R ~ b7 . | 5 ~ 6 b7 ' 6 ~ 5 . ' R ~ b3 . 3 . ' 3 ~ 2 . ' R ~ 5 . | 5 ~ 6 b7 ' 6 ~ 5 . ' R ~ b3 . 4 . ' 4 . 3 . ' 5 . 7 R |
leadVel : | 6 . 5 5 ' 5 . 5 . ' 7 . 5 . 5 . ' 5 . 5 . ' 6 . 5 . | 6 . 5 5 ' 5 . 5 . ' 7 . 5 . 5 . ' 5 . 5 . ' 6 . 5 . | 6 . 5 5 ' 5 . 5 . ' 7 . 5 . 5 . ' 5 . 5 . ' 6 . 5 . | 6 . 5 5 ' 5 . 5 . ' 7 . 5 . 5 . ' 5 . 5 . ' 6 . 5 5 | 6 . 5 5 ' 5 . 5 . ' 7 . 5 . 5 . ' 5 . 5 . ' 6 . 5 . | 6 . 5 5 ' 5 . 5 . ' 7 . 5 . 5 . ' 5 . 5 . ' 6 . 5 . | 6 . 5 5 ' 5 . 5 . ' 7 . 5 . 5 . ' 5 . 5 . ' 6 . 6 . | 6 . 5 5 ' 5 . 5 . ' 7 . 5 . 5 . ' 6 . 5 . ' 6 . 6 6 |
```
Bars 1, 2, 5 and 6 hold the clarinet anchor. Bar 3 lifts 4 to 5 at 13 and 2 to 3 at 17 (2 steps). Bar 4 answers on 2 at 22 inside the last group (1 step). Bar 7 drops 4 to 3 at 13 and the b7 pickup to 5 at 21 (2 steps). Bar 8 fills the last two groups: 3 to 4 at 15, 2 to 3 at 17, the tonic to 5 at 19, b7 to 7 at 21 and a tonic at 22, cutting the holds at 16 and 20.

```pattern
style: kopanitsa
card: Balkan/Lead/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: chorus8
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 124-146
progression: | Dm | Bb | Gm | A7 | Dm | Bb | Gm | A7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..84
degrees: key
lead    : | 8 ~ 9 8 ' b7 6 6 . ' 5 ~ 6 . b7 . ' 8 ~ 6 . ' 5 5 4 . | 8 ~ 9 8 ' b7 6 6 . ' 5 ~ 6 . b7 . ' 8 ~ 6 . ' 5 5 4 . | 8 ~ 9 8 ' b7 6 6 . ' 5 ~ 6 . 8 . ' 8 ~ 6 . ' 5 5 4 . | 8 ~ 9 8 ' b7 6 6 . ' 5 ~ 6 . b7 . ' 8 ~ 6 . ' 5 5 4 R | 8 ~ 9 8 ' b7 6 6 . ' 5 ~ 6 . b7 . ' 8 ~ 6 . ' 5 5 4 . | 8 ~ 9 8 ' b7 6 6 . ' 5 ~ 6 . b7 . ' 8 ~ 6 . ' 5 5 4 . | 8 ~ 9 8 ' b7 6 6 . ' 5 ~ 6 . b7 . ' 8 ~ 6 . ' 5 5 5 . | 8 ~ 9 8 ' b7 6 6 . ' 5 ~ 6 . b7 . ' 9 ~ 8 . ' 8 5 7 8 |
leadVel : | 8 . 7 7 ' 7 7 7 . ' 7 . 7 . 7 . ' 7 . 7 . ' 7 7 7 . | 8 . 7 7 ' 7 7 7 . ' 7 . 7 . 7 . ' 7 . 7 . ' 7 7 7 . | 8 . 7 7 ' 7 7 7 . ' 7 . 7 . 6 . ' 7 . 7 . ' 7 7 7 . | 8 . 7 7 ' 7 7 7 . ' 7 . 7 . 7 . ' 7 . 7 . ' 7 7 7 6 | 8 . 7 7 ' 7 7 7 . ' 7 . 7 . 7 . ' 7 . 7 . ' 7 7 7 . | 8 . 7 7 ' 7 7 7 . ' 7 . 7 . 7 . ' 7 . 7 . ' 7 7 7 . | 8 . 7 7 ' 7 7 7 . ' 7 . 7 . 6 . ' 7 . 7 . ' 7 7 7 . | 8 . 7 7 ' 7 7 7 . ' 7 . 7 . 7 . ' 7 . 6 . ' 7 7 6 7 |
```
The chorus takes the clarinet an octave up into a shout on 8 and 9, with the flat seventh as colour and the fifth as the answer. Bars 1, 2, 5 and 6 are identical. Bar 3 lifts the b7 at 13 to 8. Bar 4 lands on the tonic at 22. Bar 7 restates 5 at 21. Bar 8 fills 15, 17, 19, 21 and 22 with 9, 8, 8, 7 and 8. Total velocity is above the verse.

## 2. ruchenitsa

```pattern
style: ruchenitsa
card: Balkan/Lead/ruchenitsa
genre: Balkan
subgenre: ruchenitsa
part: verseCell1
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 150-172
register: MIDI 57..86
degrees: key
lead    : | 5 ~ 6 . ' b7 ~ 6 . ' R ~ b3 . 4 3 |
leadVel : | 6 . 5 . ' 5 . 5 . ' 7 . 5 . 5 5 |
```
Ruchenitsa clarinet: 5 with a 6 grace, b7 with a 6 answer, then a tonic-to-b3 descent that ends on 4 and 3 in the 3-group.

```pattern
style: ruchenitsa
card: Balkan/Lead/ruchenitsa
genre: Balkan
subgenre: ruchenitsa
part: verseCell2
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 150-172
register: MIDI 57..86
degrees: key
lead    : | 5 ~ 6 . ' b7 ~ 6 . ' R ~ b3 . 4 2 |
leadVel : | 6 . 5 . ' 5 . 5 . ' 7 . 5 . 5 5 |
```
Varies verseCell1 in 1 step: the last note falls from 3 to 2, softening the cadence before the repeat.

```pattern
style: ruchenitsa
card: Balkan/Lead/ruchenitsa
genre: Balkan
subgenre: ruchenitsa
part: turnaround
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 150-172
register: MIDI 57..86
degrees: key
lead    : | 5 ~ 6 . ' b7 ~ 6 . ' R ~ b3 4 2 R |
leadVel : | 6 . 5 . ' 5 . 5 . ' 7 . 5 5 6 6 |
```
The first two groups keep the line; the 3-group turns with b3, 4, 2 and a tonic landing at 14.

## 3. lesnoto

```pattern
style: lesnoto
card: Balkan/Lead/lesnoto
genre: Balkan
subgenre: lesnoto
part: verseCell1
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 96-118
register: MIDI 55..82
degrees: key
lead    : | 5 ~ ~ ~ b7 ~ ' ~ ~ R ~ ' b3 ~ 4 ~ |
leadVel : | 5 . . . 5 . ' . . 6 . ' 5 . 5 . |
```
Lesnoto clarinet: long notes on 5, b7, R, b3 and 4, one per group, with no ornament inside the long first group; the line floats across the bar line.

```pattern
style: lesnoto
card: Balkan/Lead/lesnoto
genre: Balkan
subgenre: lesnoto
part: verseCell2
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 96-118
register: MIDI 55..82
degrees: key
lead    : | 5 ~ ~ ~ b7 ~ ' ~ ~ R ~ ' b3 ~ 3 ~ |
leadVel : | 5 . . . 5 . ' . . 6 . ' 5 . 5 . |
```
Varies verseCell1 in 1 step: the last note falls from 4 to 3, closing the phrase inside the key.

```pattern
style: lesnoto
card: Balkan/Lead/lesnoto
genre: Balkan
subgenre: lesnoto
part: turnaround
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 96-118
register: MIDI 55..82
degrees: key
lead    : | 5 ~ ~ ~ b7 ~ ' ~ ~ R ~ ' b3 ~ 2 ~ |
leadVel : | 5 . . . 5 . ' . . 6 . ' 5 . 5 . |
```
The first two groups keep their long notes; the last group falls from b3 through 2 and holds, leaving the bar line to the voice.

## 4. daichovo

```pattern
style: daichovo
card: Balkan/Lead/daichovo
genre: Balkan
subgenre: daichovo
part: verseCell1
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 128-148
register: MIDI 57..86
degrees: key
lead    : | 5 ~ 6 . ' b7 ~ 6 . ' R ~ b3 . ' 4 . 3 2 R ~ |
leadVel : | 6 . 5 . ' 5 . 5 . ' 7 . 5 . ' 5 . 5 5 6 . |
```
Daichovo clarinet: 5 and b7 over the first two groups, a tonic landing at 9, then a descent through b3, 4, 3 and 2 into the long group.

```pattern
style: daichovo
card: Balkan/Lead/daichovo
genre: Balkan
subgenre: daichovo
part: verseCell2
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 128-148
register: MIDI 57..86
degrees: key
lead    : | 5 ~ 6 . ' b7 ~ 6 . ' R ~ b3 . ' 4 . 4 2 R ~ |
leadVel : | 6 . 5 . ' 5 . 5 . ' 7 . 5 . ' 5 . 5 5 6 . |
```
Varies verseCell1 in 1 step: 3 rises to 4 at 15, so the long group starts a step higher.

```pattern
style: daichovo
card: Balkan/Lead/daichovo
genre: Balkan
subgenre: daichovo
part: turnaround
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 128-148
register: MIDI 57..86
degrees: key
lead    : | 5 ~ 6 . ' b7 ~ 6 . ' R ~ b3 . ' 4 . 3 2 7 R |
leadVel : | 6 . 5 . ' 5 . 5 . ' 7 . 5 . ' 5 . 5 5 6 6 |
```
The first three groups keep the line; the long group ends on the leading tone 7 and the tonic at 18, pointing into the next strain.

## 5. elenino-horo

```pattern
style: elenino-horo
card: Balkan/Lead/elenino-horo
genre: Balkan
subgenre: elenino-horo
part: verseCell1
meter: 13/8
grouping: 4+4+4+4+4+6
grid: 16th
tempo: 138-160
register: MIDI 58..88
degrees: key
lead    : | 5 ~ 6 . ' b7 ~ 6 . ' 5 ~ 4 . ' 3 ~ 2 . ' R ~ b3 . ' 4 . 3 2 R ~ |
leadVel : | 6 . 5 . ' 5 . 5 . ' 5 . 5 . ' 5 . 5 . ' 7 . 5 . ' 5 . 5 5 6 . |
```
Elenino clarinet: a fast descent from 5 through b7 and 4 to a tonic landing at 17, then b3, 4, 3 and 2 through the long group.

```pattern
style: elenino-horo
card: Balkan/Lead/elenino-horo
genre: Balkan
subgenre: elenino-horo
part: verseCell2
meter: 13/8
grouping: 4+4+4+4+4+6
grid: 16th
tempo: 138-160
register: MIDI 58..88
degrees: key
lead    : | 5 ~ 6 . ' b7 ~ 6 . ' 5 ~ 4 . ' 3 ~ 2 . ' R ~ b3 . ' 4 . 3 2 3 ~ |
leadVel : | 6 . 5 . ' 5 . 5 . ' 5 . 5 . ' 5 . 5 . ' 7 . 5 . ' 5 . 5 5 5 . |
```
Varies verseCell1 in 1 step: the long group closes on 3 instead of the tonic, leaving the phrase open.

```pattern
style: elenino-horo
card: Balkan/Lead/elenino-horo
genre: Balkan
subgenre: elenino-horo
part: turnaround
meter: 13/8
grouping: 4+4+4+4+4+6
grid: 16th
tempo: 138-160
register: MIDI 58..88
degrees: key
lead    : | 5 ~ 6 . ' b7 ~ 6 . ' 5 ~ 4 . ' 3 ~ 2 . ' R ~ 4 . ' 4 . 3 2 7 R |
leadVel : | 6 . 5 . ' 5 . 5 . ' 5 . 5 . ' 5 . 5 . ' 7 . 5 . ' 5 . 5 5 6 6 |
```
The first four groups keep the descent; the fifth group adds 4 and the long group climbs through 3, 2, 7 and the tonic at 26.

## 6. paidushko

```pattern
style: paidushko
card: Balkan/Lead/paidushko
genre: Balkan
subgenre: paidushko
part: verseCell1
meter: 5/8
grouping: 4+6
grid: 16th
tempo: 150-172
register: MIDI 55..84
degrees: key
lead    : | 5 ~ 6 . ' b7 ~ R . b3 . |
leadVel : | 7 . 6 . ' 5 . 6 . 5 . |
```
Paidushko clarinet: a short shout on 5 with a 6, a b7, a tonic landing at 7, and a b3 pickup at the end of the long group.

```pattern
style: paidushko
card: Balkan/Lead/paidushko
genre: Balkan
subgenre: paidushko
part: verseCell2
meter: 5/8
grouping: 4+6
grid: 16th
tempo: 150-172
register: MIDI 55..84
degrees: key
lead    : | 5 ~ 6 . ' b7 ~ R . b3 2 |
leadVel : | 7 . 6 . ' 5 . 6 . 5 5 |
```
Varies verseCell1 in 1 step: the pickup at 10 falls to 2 instead of b3, softening the repeat.

```pattern
style: paidushko
card: Balkan/Lead/paidushko
genre: Balkan
subgenre: paidushko
part: turnaround
meter: 5/8
grouping: 4+6
grid: 16th
tempo: 150-172
register: MIDI 55..84
degrees: key
lead    : | 5 ~ 6 . ' b7 ~ R . 7 R |
leadVel : | 7 . 6 . ' 5 . 6 . 6 6 |
```
The short group keeps the shout; the long group turns with the leading tone 7 and the tonic at 10.

## 7. pravo-horo

```pattern
style: pravo-horo
card: Balkan/Lead/pravo-horo
genre: Balkan
subgenre: pravo-horo
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
register: MIDI 57..86
degrees: key
lead    : | 5 . 6 . ' b7 . R . |
leadVel : | 6 . 5 . ' 6 . 6 . |
```
Pravo clarinet: 5, 6, b7 and the tonic on the two beats, one note per eighth with the lift on beat 2.

```pattern
style: pravo-horo
card: Balkan/Lead/pravo-horo
genre: Balkan
subgenre: pravo-horo
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
register: MIDI 57..86
degrees: key
lead    : | 5 . 6 . ' b7 . R 2 |
leadVel : | 6 . 5 . ' 6 . 6 5 |
```
Varies verseCell1 in 1 step: the last note falls to 2, so the phrase can repeat without a full cadence.

```pattern
style: pravo-horo
card: Balkan/Lead/pravo-horo
genre: Balkan
subgenre: pravo-horo
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
register: MIDI 57..86
degrees: key
lead    : | 5 . 6 . ' b7 . 7 R |
leadVel : | 6 . 5 . ' 6 . 5 6 |
```
The first beat keeps 5 and 6; the second beat turns through b7 to the leading tone and the tonic at 8.

## 8. cocek

```pattern
style: cocek
card: Balkan/Lead/cocek
genre: Balkan
subgenre: cocek
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 55..84
degrees: key
lead    : | 5 . 6 b7 ' 6 . 5 . ' R . b3 . ' 4 . 3 . |
leadVel : | 6 . 5 5 ' 5 . 5 . ' 7 . 5 . ' 5 . 5 . |
```
Cocek clarinet: a syncopated opening on 5, 6 and b7, a tonic at 9, and a b3-to-3 descent on the last two beats.

```pattern
style: cocek
card: Balkan/Lead/cocek
genre: Balkan
subgenre: cocek
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 55..84
degrees: key
lead    : | 5 . 6 b7 ' 6 . 5 . ' R . b3 . ' 4 . 3 2 |
leadVel : | 6 . 5 5 ' 5 . 5 . ' 7 . 5 . ' 5 . 5 5 |
```
Varies verseCell1 in 1 step: the last note falls to 2 instead of 3, leaving the phrase open for the repeat.

```pattern
style: cocek
card: Balkan/Lead/cocek
genre: Balkan
subgenre: cocek
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 55..84
degrees: key
lead    : | 5 . 6 b7 ' 6 . 5 . ' R . b3 . ' 2 . 7 R |
leadVel : | 6 . 5 5 ' 5 . 5 . ' 7 . 5 . ' 5 . 5 6 |
```
The first two beats keep the line; the last two beats turn through 2, the leading tone 7 and the tonic at 16.

## 9. serbian-brass

```pattern
style: serbian-brass
card: Balkan/Lead/serbian-brass
genre: Balkan
subgenre: serbian-brass
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 120-140
register: MIDI 58..88
degrees: key
lead    : | R . 3 . ' 5 . 3 . |
leadVel : | 7 . 6 . ' 7 . 5 . |
```
Serbian brass trumpet: a call on the tonic, third and fifth, one note per eighth, with the third as the answer.

```pattern
style: serbian-brass
card: Balkan/Lead/serbian-brass
genre: Balkan
subgenre: serbian-brass
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 120-140
register: MIDI 58..88
degrees: key
lead    : | R . 3 . ' 5 . 3 R |
leadVel : | 7 . 6 . ' 7 . 5 6 |
```
Varies verseCell1 in 1 step: the call closes on the tonic at 8 instead of the third.

```pattern
style: serbian-brass
card: Balkan/Lead/serbian-brass
genre: Balkan
subgenre: serbian-brass
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 120-140
register: MIDI 58..88
degrees: key
lead    : | R . 3 . ' 5 . 3 R |
leadVel : | 7 . 6 . ' 7 . 6 6 |
```
The first beat keeps the call; the second beat adds a third on 7 and a tonic at 8, pushing into the next tune.

## 10. romanian-hora

```pattern
style: romanian-hora
card: Balkan/Lead/romanian-hora
genre: Balkan
subgenre: romanian-hora
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-116
register: MIDI 55..84
degrees: key
lead    : | 5 ~ ~ ~ ' 6 ~ ~ ~ ' b7 ~ R ~ |
leadVel : | 6 . . . ' 5 . . . ' 6 . 5 . |
```
Romanian hora violin: long notes on 5, 6, b7 and the tonic, one per beat, with a lifted tonic at the end of the bar.

```pattern
style: romanian-hora
card: Balkan/Lead/romanian-hora
genre: Balkan
subgenre: romanian-hora
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-116
register: MIDI 55..84
degrees: key
lead    : | 5 ~ ~ ~ ' 6 ~ ~ ~ ' b7 ~ b3 ~ |
leadVel : | 6 . . . ' 5 . . . ' 6 . 5 . |
```
Varies verseCell1 in 1 step: the lift on 11 falls to b3, giving the phrase a minor colour.

```pattern
style: romanian-hora
card: Balkan/Lead/romanian-hora
genre: Balkan
subgenre: romanian-hora
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-116
register: MIDI 55..84
degrees: key
lead    : | 5 ~ ~ ~ ' 6 ~ ~ ~ ' b7 ~ R R |
leadVel : | 6 . . . ' 5 . . . ' 6 . 5 6 |
```
The first two beats keep their long notes; the third beat adds a tonic on 12 and holds it through the bar line.

## 11. sirba

```pattern
style: sirba
card: Balkan/Lead/sirba
genre: Balkan
subgenre: sirba
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-164
register: MIDI 60..89
degrees: key
lead    : | 5 6 b7 6 ' 5 4 3 2 |
leadVel : | 7 6 6 5 ' 5 5 5 5 |
```
Sirba violin: a running eighth line from 5 down through 6, b7, 6, 5, 4, 3 and 2, all inside one bar.

```pattern
style: sirba
card: Balkan/Lead/sirba
genre: Balkan
subgenre: sirba
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-164
register: MIDI 60..89
degrees: key
lead    : | 5 6 b7 6 ' 5 4 3 R |
leadVel : | 7 6 6 5 ' 5 5 5 6 |
```
Varies verseCell1 in 1 step: the line closes on the tonic at 8 instead of 2.

```pattern
style: sirba
card: Balkan/Lead/sirba
genre: Balkan
subgenre: sirba
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-164
register: MIDI 60..89
degrees: key
lead    : | 5 6 b7 6 ' 5 4 7 R |
leadVel : | 7 6 6 5 ' 5 5 6 7 |
```
The first beat keeps the run; the second beat turns through the leading tone 7 and lands on the tonic at 8.

## 12. kalamatianos

```pattern
style: kalamatianos
card: Balkan/Lead/kalamatianos
genre: Balkan
subgenre: kalamatianos
part: verseCell1
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 108-132
register: MIDI 55..84
degrees: key
lead    : | 5 . 6 . b7 ~ ' R . b3 . ' 4 3 R ~ |
leadVel : | 6 . 5 . 5 . ' 6 . 5 . ' 5 5 6 . |
```
Kalamatianos clarinet: 5 and 6 over the long first group, a b7-to-tonic answer at 5 and 7, then b3, 4 and 3 into the last group.

```pattern
style: kalamatianos
card: Balkan/Lead/kalamatianos
genre: Balkan
subgenre: kalamatianos
part: verseCell2
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 108-132
register: MIDI 55..84
degrees: key
lead    : | 5 . 6 . b7 ~ ' R . b3 . ' 4 2 R ~ |
leadVel : | 6 . 5 . 5 . ' 6 . 5 . ' 5 5 6 . |
```
Varies verseCell1 in 1 step: the last note before the tonic falls to 2, softening the cadence.

```pattern
style: kalamatianos
card: Balkan/Lead/kalamatianos
genre: Balkan
subgenre: kalamatianos
part: turnaround
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 108-132
register: MIDI 55..84
degrees: key
lead    : | 5 . 6 . b7 ~ ' R 2 b3 . ' 4 7 R ~ |
leadVel : | 6 . 5 . 5 . ' 6 5 5 . ' 5 6 6 . |
```
The long first group keeps its line; the second group adds a 2 and b3 answer, and the last group turns through 7 to the tonic at 13.
