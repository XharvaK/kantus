# Balkan / Guitar: Pattern Figures

Structure-only rhythm-guitar figures for the twelve Balkan styles, in each style's own meter and grouping. The guitar is a wedding-band and taraf layer, not the lead: it chops the offbeats, holds the chord where the dance needs weight, and leaves the group heads to the bass and accordion. Pitched lanes use one token per 16th step: `.` rest, `~` hold, a degree or `+` stack on an attack, `x` a dead note. Every lane has a `guitarVel` lane, `'` separates groups and `|` bars. Real timing and velocity come from recorded players (see `sources.md`); these blocks carry chord placement, voicing and register only.

## 1. kopanitsa

```pattern
style: kopanitsa
card: Balkan/Guitar/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: verseCell1
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 124-146
register: MIDI 45..72
guitar[triad] : | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . . . ' . . R+3+5 . ' . . R+3+5 . |
guitarVel     : | . . 6 . ' . . 5 . ' . . 5 . . . ' . . 5 . ' . . 6 . |
```
Anchor Balkan wedding-band guitar: short triad chops on the second eighth of each group (3, 7, 11, 17 and 21), no chord on the group heads, so the bass and accordion keep the dum clear.

```pattern
style: kopanitsa
card: Balkan/Guitar/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: verseCell2
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 124-146
register: MIDI 45..72
guitar[triad] : | R+3+5 . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . . . ' . . R+3+5 . ' . . R+3+5 . |
guitarVel     : | 6 . 6 . ' . . 5 . ' . . 5 . . . ' . . 5 . ' . . 6 . |
```
Varies verseCell1 in 1 step: a triad on the first group head (1) answers the accordion before the offbeat chops continue.

```pattern
style: kopanitsa
card: Balkan/Guitar/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: turnaround
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 124-146
register: MIDI 45..72
guitar[triad] : | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . . . ' R+3+5 ~ R+3+5 . ' . . R+3+5 ~ |
guitarVel     : | . . 6 . ' . . 5 . ' . . 5 . . . ' 6 . 5 . ' . . 6 . |
```
Beats 1 and 2 keep the offbeat chops; the last two groups turn with a triad on 15 held two steps and a second on 21 held into the next bar.

```pattern
style: kopanitsa
card: Balkan/Guitar/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: verse8
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 124-146
progression: | Dm | Dm | Gm | Dm | A7 | Dm | Gm | A7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..72
guitar[triad] : | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . . . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . . . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . . . ' . . R+3+5 . ' . R+3+5 R+3+5 R+3+5 | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . . . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . . . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . . . ' R+3+5 ~ R+3+5 . ' R+3+5 R+3+5 R+3+5 ~ |
guitarVel     : | . . 6 . ' . . 5 . ' . . 5 . . . ' . . 5 . ' . . 6 . | . . 6 . ' . . 5 . ' . . 5 . . . ' . . 5 . ' . . 6 . | . . 6 . ' . . 5 . ' . . 5 . 5 . ' . . 5 . ' . . 6 . | . . 6 . ' . . 5 . ' . . 5 . . . ' . . 5 . ' . 6 6 6 | . . 6 . ' . . 5 . ' . . 5 . . . ' . . 5 . ' . . 6 . | . . 6 . ' . . 5 . ' . . 5 . . . ' . . 5 . ' . . 6 . | . . 6 . ' . . 5 . ' . . 5 . 6 . ' 5 . 5 . ' . . 6 . | . . 6 . ' . . 5 . ' . . 5 . . . ' 6 . 5 . ' 6 6 5 . |
```
Bars 1, 2, 5 and 6 hold the offbeat anchor. Bar 3 adds a chop on 13 inside the 3-group. Bar 4 answers in the last group with chops on 20 and 22. Bar 7 adds chops on 13 and 15. Bar 8 fills the last two groups with a chord on 15 held two steps, chops on 19 and 20, and a held chord at 22.

```pattern
style: kopanitsa
card: Balkan/Guitar/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: chorus8
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 124-146
progression: | Dm | Bb | Gm | A7 | Dm | Bb | Gm | A7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..72
guitar[triad] : | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . R+5+8 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 R+5+8 R+3+5 . | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . R+5+8 . ' R+3+5 R+5+8 R+3+5 . ' R+3+5 . R+3+5 . | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . R+3+5 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . |
guitarVel     : | 7 . 5 . ' 7 . 5 . ' 7 . 5 . 5 . ' 7 . 5 . ' 7 . 5 . | 7 . 5 . ' 7 . 5 . ' 7 . 5 . 5 . ' 7 . 5 . ' 7 . 5 . | 7 . 5 . ' 7 . 5 . ' 7 . 5 . 5 . ' 7 . 5 . ' 7 . 5 . | 7 . 5 . ' 7 . 5 . ' 7 . 5 . 5 . ' 7 . 5 . ' 7 7 5 . | 7 . 5 . ' 7 . 5 . ' 7 . 5 . 5 . ' 7 . 5 . ' 7 . 5 . | 7 . 5 . ' 7 . 5 . ' 7 . 5 . 5 . ' 7 . 5 . ' 7 . 5 . | 7 . 5 . ' 7 . 5 . ' 7 . 5 . 6 . ' 7 5 5 . ' 7 . 5 . | 7 . 5 . ' 7 . 5 . ' 7 . 5 . 5 . ' 7 . 6 . ' 7 . 7 . |
```
The chorus turns the part into eighth-note chops on every group head and every second eighth, with the heads accented. Bars 1, 2, 5 and 6 are identical. Bar 3 changes the chop on 13 to a wider R+5+8. Bar 4 answers with the same wider shape on 20. Bar 7 moves 13 and 16 to R+5+8. Bar 8 runs R+5+8 through 15, 17, 19 and 21 for the lift.

## 2. ruchenitsa

```pattern
style: ruchenitsa
card: Balkan/Guitar/ruchenitsa
genre: Balkan
subgenre: ruchenitsa
part: verseCell1
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 150-172
register: MIDI 47..74
guitar[triad] : | R+3+5 ~ . . ' . . R+3+5 . ' . . R+3+5 . R+3+5 . |
guitarVel     : | 6 . . . ' . . 5 . ' . . 5 . 6 . |
```
Ruchenitsa guitar: a triad on 1 held two steps, then chops on 7, 11 and 13, so the long 3-group carries the densest part.

```pattern
style: ruchenitsa
card: Balkan/Guitar/ruchenitsa
genre: Balkan
subgenre: ruchenitsa
part: verseCell2
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 150-172
register: MIDI 47..74
guitar[triad] : | R+3+5 ~ . . ' . . R+3+5 . ' . . R+3+5 . R+3+5 R+3+5 |
guitarVel     : | 6 . . . ' . . 5 . ' . . 5 . 6 5 |
```
Varies verseCell1 in 1 step: an extra chop on 14 closes the 3-group at the bar line.

```pattern
style: ruchenitsa
card: Balkan/Guitar/ruchenitsa
genre: Balkan
subgenre: ruchenitsa
part: turnaround
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 150-172
register: MIDI 47..74
guitar[triad] : | R+3+5 ~ . . ' . . R+3+5 . ' R+3+5 ~ R+3+5 R+3+5 R+3+5 ~ |
guitarVel     : | 6 . . . ' . . 5 . ' 6 . 5 6 6 . |
```
The first two groups keep the anchor; the 3-group turns with a chord on 9 held two steps and a final chord on 13, which rings into the next bar.

## 3. lesnoto

```pattern
style: lesnoto
card: Balkan/Guitar/lesnoto
genre: Balkan
subgenre: lesnoto
part: verseCell1
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 96-118
register: MIDI 45..69
guitar[cluster] : | R+5+8 ~ ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ |
guitarVel       : | 5 . . . . . ' 4 . . . ' 4 . . . |
```
Lesnoto guitar: a three-note pad on 1 held through the long six-step group, a second on 7, and a third on 11 that adds the chord third; nothing is plucked inside the groups.

```pattern
style: lesnoto
card: Balkan/Guitar/lesnoto
genre: Balkan
subgenre: lesnoto
part: verseCell2
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 96-118
register: MIDI 45..69
guitar[cluster] : | R+5+8 ~ ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ |
guitarVel       : | 5 . . . . . ' 4 . . . ' 4 . . . |
```
Varies verseCell1 in 1 step: the last pad drops its third and holds a plain root, fifth and octave.

```pattern
style: lesnoto
card: Balkan/Guitar/lesnoto
genre: Balkan
subgenre: lesnoto
part: turnaround
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 96-118
register: MIDI 45..69
guitar[cluster] : | R+5+8 ~ ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+3+5+8 ~ . . |
guitarVel       : | 5 . . . . . ' 4 . . . ' 4 . . . |
```
The long first group and the second group keep their pads; the last group cuts off after two steps so the next verse starts in silence.

## 4. daichovo

```pattern
style: daichovo
card: Balkan/Guitar/daichovo
genre: Balkan
subgenre: daichovo
part: verseCell1
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 128-148
register: MIDI 48..76
guitar[triad] : | R+3+5 ~ . . ' R+3+5 . . . ' R+3+5 ~ . . ' R+3+5 ~ ~ . . . |
guitarVel     : | 6 . . . ' 5 . . . ' 5 . . . ' 6 . . . . . |
```
Daichovo guitar: a chord on each of the first three group heads (1, 5, 9) and a longer chord on 13 that rings through the long group.

```pattern
style: daichovo
card: Balkan/Guitar/daichovo
genre: Balkan
subgenre: daichovo
part: verseCell2
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 128-148
register: MIDI 48..76
guitar[triad] : | R+3+5 ~ . . ' R+3+5 . . . ' R+3+5 ~ . . ' R+3+5 ~ ~ . R+3+5 . |
guitarVel     : | 6 . . . ' 5 . . . ' 5 . . . ' 6 . . . 5 . |
```
Varies verseCell1 in 1 step: a short chord on 17 answers inside the long group.

```pattern
style: daichovo
card: Balkan/Guitar/daichovo
genre: Balkan
subgenre: daichovo
part: turnaround
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 128-148
register: MIDI 48..76
guitar[triad] : | R+3+5 ~ . . ' R+3+5 . . . ' R+3+5 ~ R+3+5 . ' R+3+5 ~ ~ . R+3+5 ~ |
guitarVel     : | 6 . . . ' 5 . . . ' 5 . 6 . ' 6 . . . 6 . |
```
Groups 1 and 2 keep the anchor; the third group adds a chord on 11 and the long group restates 13 and holds 17 into the next bar.

## 5. elenino-horo

```pattern
style: elenino-horo
card: Balkan/Guitar/elenino-horo
genre: Balkan
subgenre: elenino-horo
part: verseCell1
meter: 13/8
grouping: 4+4+4+4+4+6
grid: 16th
tempo: 138-160
register: MIDI 50..77
guitar[triad] : | R+3+5 ~ . . ' R+3+5 . . . ' R+3+5 ~ . . ' R+3+5 . . . ' R+3+5 ~ . . ' R+3+5 . . . . . |
guitarVel     : | 6 . . . ' 5 . . . ' 5 . . . ' 5 . . . ' 5 . . . ' 6 . . . . . |
```
Elenino guitar: a chord on each of the six group heads (1, 5, 9, 13, 17, 21), with the first and third heads held two steps so the five short groups breathe.

```pattern
style: elenino-horo
card: Balkan/Guitar/elenino-horo
genre: Balkan
subgenre: elenino-horo
part: verseCell2
meter: 13/8
grouping: 4+4+4+4+4+6
grid: 16th
tempo: 138-160
register: MIDI 50..77
guitar[triad] : | R+3+5 ~ . . ' R+3+5 . . . ' R+3+5 ~ . . ' R+3+5 . . . ' R+3+5 ~ . . ' R+3+5 . . . R+3+5 . |
guitarVel     : | 6 . . . ' 5 . . . ' 5 . . . ' 5 . . . ' 5 . . . ' 6 . . . 5 . |
```
Varies verseCell1 in 1 step: a short chord on 25 closes the long last group at the bar line.

```pattern
style: elenino-horo
card: Balkan/Guitar/elenino-horo
genre: Balkan
subgenre: elenino-horo
part: turnaround
meter: 13/8
grouping: 4+4+4+4+4+6
grid: 16th
tempo: 138-160
register: MIDI 50..77
guitar[triad] : | R+3+5 ~ . . ' R+3+5 . . . ' R+3+5 ~ . . ' R+3+5 . . . ' R+3+5 ~ R+3+5 . ' R+3+5 ~ . . R+3+5 ~ |
guitarVel     : | 6 . . . ' 5 . . . ' 5 . . . ' 5 . . . ' 5 . 6 . ' 6 . . . 5 . |
```
Groups 1 to 4 keep the anchor; the fifth group adds a chord on 19 and the long group restates 21 and 25 and holds 25 into the next bar.

## 6. paidushko

```pattern
style: paidushko
card: Balkan/Guitar/paidushko
genre: Balkan
subgenre: paidushko
part: verseCell1
meter: 5/8
grouping: 4+6
grid: 16th
tempo: 150-172
register: MIDI 45..72
guitar[open5] : | R+5 . R+5 . ' R+5 . R+5 . . . |
guitarVel     : | 7 . 5 . ' 6 . 5 . . . |
```
Paidushko guitar: power chords on 1 and 3 in the short group, then on 5 and 7 in the long group, with the second half of the long group left empty so the limp is heard.

```pattern
style: paidushko
card: Balkan/Guitar/paidushko
genre: Balkan
subgenre: paidushko
part: verseCell2
meter: 5/8
grouping: 4+6
grid: 16th
tempo: 150-172
register: MIDI 45..72
guitar[open5] : | R+5 . R+5 . ' R+5 . R+5 . R+5 . |
guitarVel     : | 7 . 5 . ' 6 . 5 . 5 . |
```
Varies verseCell1 in 1 step: a fifth power chord on 9 answers the long group before the next bar.

```pattern
style: paidushko
card: Balkan/Guitar/paidushko
genre: Balkan
subgenre: paidushko
part: turnaround
meter: 5/8
grouping: 4+6
grid: 16th
tempo: 150-172
register: MIDI 45..72
guitar[open5] : | R+5 . R+5 . ' R+5 ~ R+5 . R+5 ~ |
guitarVel     : | 7 . 5 . ' 6 . 5 . 7 . |
```
The short group keeps the anchor; the long group holds 5 for two steps and lands on a power chord on 9 that rings through the bar line.

## 7. pravo-horo

```pattern
style: pravo-horo
card: Balkan/Guitar/pravo-horo
genre: Balkan
subgenre: pravo-horo
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
register: MIDI 47..74
guitar[triad] : | . . R+3+5 . ' . . R+3+5 ~ |
guitarVel     : | . . 5 . ' . . 6 . |
```
Pravo guitar: a chop on 3 and a lifted chord on 7 held two steps, with the first beat left to the bass and accordion.

```pattern
style: pravo-horo
card: Balkan/Guitar/pravo-horo
genre: Balkan
subgenre: pravo-horo
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
register: MIDI 47..74
guitar[triad] : | . . R+3+5 . ' R+3+5 . R+3+5 ~ |
guitarVel     : | . . 5 . ' 5 . 6 . |
```
Varies verseCell1 in 1 step: a short chord on 5 marks the second beat before the lifted chord on 7.

```pattern
style: pravo-horo
card: Balkan/Guitar/pravo-horo
genre: Balkan
subgenre: pravo-horo
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
register: MIDI 47..74
guitar[triad] : | . . R+3+5 . ' . . R+3+5 R+3+5 |
guitarVel     : | . . 5 . ' . . 6 5 |
```
The first beat keeps the chop on 3; the turnaround adds a second chord on 8, so the last two eighths push into the next bar.

## 8. cocek

```pattern
style: cocek
card: Balkan/Guitar/cocek
genre: Balkan
subgenre: cocek
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 45..72
guitar[triad] : | R+3+5 . . . ' . . R+3+5 . ' R+3+5 . . . ' R+3+5 . R+3+5 . |
guitarVel     : | 7 . . . ' . . 6 . ' 6 . . . ' 5 . 6 . |
```
Cocek guitar: the displaced strum, with chords on 1, 7 and 9 and a short pair on 13 and 15; the chord on 7 is the limp that makes the dance.

```pattern
style: cocek
card: Balkan/Guitar/cocek
genre: Balkan
subgenre: cocek
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 45..72
guitar[triad] : | R+3+5 . . . ' R+3+5 . R+3+5 . ' R+3+5 . . . ' R+3+5 . R+3+5 . |
guitarVel     : | 7 . . . ' 6 . 6 . ' 6 . . . ' 5 . 6 . |
```
Varies verseCell1 in 1 step: a chord on 5 fills the gap between the first and second accents.

```pattern
style: cocek
card: Balkan/Guitar/cocek
genre: Balkan
subgenre: cocek
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 45..72
guitar[triad] : | R+3+5 . . . ' . . R+3+5 . ' R+3+5 . R+3+5 . ' ~ . . . |
guitarVel     : | 7 . . . ' . . 6 . ' 6 . 6 . ' . . . . |
```
Beats 1 and 2 keep the strum; the last two beats turn with a chord on 11, a held chord on 13 and silence on 14 and 15 before the next downbeat.

## 9. serbian-brass

```pattern
style: serbian-brass
card: Balkan/Guitar/serbian-brass
genre: Balkan
subgenre: serbian-brass
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 120-140
register: MIDI 52..79
guitar[triad] : | . . R+3+5 . ' . . R+3+5 . |
guitarVel     : | . . 5 . ' . . 6 . |
```
Serbian brass guitar, an optional layer: offbeat chops on 3 and 7 that double the tenor horns, with the first beat left to the tuba.

```pattern
style: serbian-brass
card: Balkan/Guitar/serbian-brass
genre: Balkan
subgenre: serbian-brass
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 120-140
register: MIDI 52..79
guitar[triad] : | R+3+5 . R+3+5 . ' . . R+3+5 . |
guitarVel     : | 6 . 5 . ' . . 6 . |
```
Varies verseCell1 in 1 step: a chord on 1 doubles the tuba's downbeat.

```pattern
style: serbian-brass
card: Balkan/Guitar/serbian-brass
genre: Balkan
subgenre: serbian-brass
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 120-140
register: MIDI 52..79
guitar[triad] : | . . R+3+5 . ' R+3+5 . R+3+5 ~ |
guitarVel     : | . . 5 . ' 6 . 6 . |
```
Beat 1 keeps the offbeat; beat 2 adds a chord on 5 and holds 8, so the guitar stops with the horns at the tune change.

## 10. romanian-hora

```pattern
style: romanian-hora
card: Balkan/Guitar/romanian-hora
genre: Balkan
subgenre: romanian-hora
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-116
register: MIDI 48..74
guitar[triad] : | R+3+5 ~ . . ' R+3+5 ~ . . ' R+3+5 . R+3+5 . |
guitarVel     : | 6 . . . ' 5 . . . ' 5 . 6 . |
```
Romanian hora guitar: a chord on beat 1 held two steps, the same on beat 2, and a pair on the last two eighths of beat 3, so the bar rolls instead of waltzing.

```pattern
style: romanian-hora
card: Balkan/Guitar/romanian-hora
genre: Balkan
subgenre: romanian-hora
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-116
register: MIDI 48..74
guitar[triad] : | R+3+5 ~ . . ' R+3+5 ~ . . ' R+3+5 . R+5+8 . |
guitarVel     : | 6 . . . ' 5 . . . ' 5 . 6 . |
```
Varies verseCell1 in 1 step: the lift on 11 drops its third for a plain root, fifth and octave.

```pattern
style: romanian-hora
card: Balkan/Guitar/romanian-hora
genre: Balkan
subgenre: romanian-hora
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-116
register: MIDI 48..74
guitar[triad] : | R+3+5 ~ . . ' R+3+5 ~ . . ' R+3+5 . R+3+5 ~ |
guitarVel     : | 6 . . . ' 5 . . . ' 5 . 6 . |
```
Beats 1 and 2 keep their chords; the last beat holds the lift on 11 through the bar line instead of restating it on 12.

## 11. sirba

```pattern
style: sirba
card: Balkan/Guitar/sirba
genre: Balkan
subgenre: sirba
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-164
register: MIDI 50..77
guitar[triad] : | . . R+3+5 . ' . . R+3+5 R+3+5 |
guitarVel     : | . . 5 . ' . . 5 6 |
```
Sirba guitar: fast offbeat chops on 3, 7 and 8, with the first beat left to the bass so the running dance stays light.

```pattern
style: sirba
card: Balkan/Guitar/sirba
genre: Balkan
subgenre: sirba
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-164
register: MIDI 50..77
guitar[triad] : | R+3+5 . R+3+5 . ' . . R+3+5 R+3+5 |
guitarVel     : | 6 . 5 . ' . . 5 6 |
```
Varies verseCell1 in 1 step: a chord on 1 doubles the bass root at the start of the bar.

```pattern
style: sirba
card: Balkan/Guitar/sirba
genre: Balkan
subgenre: sirba
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-164
register: MIDI 50..77
guitar[triad] : | R+3+5 . R+3+5 . ' . . R+3+5 R+3+5 |
guitarVel     : | 6 . 5 . ' . . 6 6 |
```
Both beats take chords, with the pair on 7 and 8 pushing into the next bar; this is the only bar in the cell with a chord on 1.

## 12. kalamatianos

```pattern
style: kalamatianos
card: Balkan/Guitar/kalamatianos
genre: Balkan
subgenre: kalamatianos
part: verseCell1
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 108-132
register: MIDI 45..72
guitar[triad] : | R+3+5 . R+3+5 . . . ' R+3+5 . . . ' R+3+5 . R+3+5 . |
guitarVel     : | 6 . 5 . . . ' 5 . . . ' 6 . 5 . |
```
Kalamatianos guitar: chords on the three group heads (1, 7 and 11) and short answers on 3 and 13, so the long first group stays open for the clarinet.

```pattern
style: kalamatianos
card: Balkan/Guitar/kalamatianos
genre: Balkan
subgenre: kalamatianos
part: verseCell2
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 108-132
register: MIDI 45..72
guitar[triad] : | R+3+5 . R+3+5 . . . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . |
guitarVel     : | 6 . 5 . . . ' 5 . 5 . ' 6 . 5 . |
```
Varies verseCell1 in 1 step: a chord on 9 answers inside the second group.

```pattern
style: kalamatianos
card: Balkan/Guitar/kalamatianos
genre: Balkan
subgenre: kalamatianos
part: turnaround
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 108-132
register: MIDI 45..72
guitar[triad] : | R+3+5 . R+3+5 . . . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 ~ |
guitarVel     : | 6 . 5 . . . ' 5 . 6 . ' 6 . 5 . |
```
The long first group keeps its two chords; the second group adds a chord on 9 and the last chord on 13 is held through the bar line.
