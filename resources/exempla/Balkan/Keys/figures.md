# Balkan / Keys: Pattern Figures

Structure-only idiomatic accordion figures for all twelve Balkan styles: left-hand bass buttons and right-hand triads, with the accordion as the lead voice where the style asks for it. Real timing and velocity feel come from recorded performances (see `_datasets/`).

## 1. kopanitsa

```pattern
style: kopanitsa
card: Balkan/Keys/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: verseCell1
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 132-150
register: MIDI 45..84
keysLH[mono] : | R ~ . . ' 5 ~ . . ' R ~ . . 5 ~ ' R ~ . . ' 5 ~ . . |
keysLHVel    : | 8 . . . ' 6 . . . ' 7 . . . 5 . ' 7 . . . ' 6 . . . |
keysRH[triad]: | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . . . ' . . R+3+5 . ' . . R+3+5 . |
keysRHVel    : | . . 6 . ' . . 5 . ' . . 6 . . . ' . . 5 . ' . . 6 . |
```
Main kopanitsa accordion anchor: left-hand bass button on the first, third and fifth group heads with the fifth on the second and fourth plus an extra fifth inside the 3-group; right-hand triads answer on the tek positions.

```pattern
style: kopanitsa
card: Balkan/Keys/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: verseCell2
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 132-150
register: MIDI 45..84
keysLH[mono] : | R ~ . . ' 5 ~ . . ' R ~ . . 5 ~ ' R ~ . . ' 5 ~ . 8 |
keysLHVel    : | 8 . . . ' 6 . . . ' 7 . . . 5 . ' 7 . . . ' 6 . . 4 |
keysRH[triad]: | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . . 5+R+3 ' . . R+3+5 . ' . . R+3+5 . |
keysRHVel    : | . . 6 . ' . . 5 . ' . . 6 . . 5 ' . . 5 . ' . . 6 . |
```
Varies verseCell1 in 2 steps: adds an octave bass button on 22 and an inverted triad stab on 14.

```pattern
style: kopanitsa
card: Balkan/Keys/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: turnaround
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 132-150
register: MIDI 45..84
keysLH[mono] : | R ~ . . ' 5 ~ . . ' R ~ . . . . ' R ~ 5 ~ ' b7 ~ A ~ |
keysLHVel    : | 8 . . . ' 6 . . . ' 7 . . . . . ' 8 . 6 . ' 5 . 6 . |
keysRH[triad]: | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . . . ' R+3+5 . 5+R+3 . ' R+3+5 . 5+R+3 . |
keysRHVel    : | . . 6 . ' . . 5 . ' . . 6 . . . ' 7 . 6 . ' 6 . 6 . |
```
Groove through the first two groups, then a left-hand turnaround R, 5, b7, A with right-hand triads on the group heads.

```pattern
style: kopanitsa
card: Balkan/Keys/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: verse8
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 132-150
progression: | Dm | Dm | Gm | Dm | A7 | Dm | Gm | A7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..84
keysLH[mono] : | R ~ . . ' 5 ~ . . ' R ~ . . 5 ~ ' R ~ . . ' 5 ~ . . | R ~ . . ' 5 ~ . . ' R ~ . . 5 ~ ' R ~ . . ' 5 ~ . . | R ~ . 5 ' 5 ~ . . ' R ~ . . 5 ~ ' R ~ . . ' 5 ~ . . | R ~ . . ' 5 ~ . . ' R ~ . . 5 ~ ' R ~ . . ' R ~ . . | R ~ . . ' 5 ~ . . ' R ~ . . 5 ~ ' R ~ . . ' 5 ~ . . | R ~ . . ' 5 ~ . . ' R ~ . . 5 ~ ' R ~ . . ' 5 ~ . . | R ~ . . ' 5 ~ . . ' R ~ . . 8 ~ ' R ~ . . ' 5 ~ . . | R ~ . . ' 5 ~ . . ' R ~ . . 5 ~ ' R ~ 5 ~ ' R ~ 5 ~ |
keysLHVel    : | 8 . . . ' 6 . . . ' 7 . . . 5 . ' 7 . . . ' 6 . . . | 8 . . . ' 6 . . . ' 7 . . . 5 . ' 7 . . . ' 6 . . . | 8 . . 5 ' 6 . . . ' 7 . . . 5 . ' 7 . . . ' 6 . . . | 8 . . . ' 6 . . . ' 7 . . . 5 . ' 7 . . . ' 8 . . . | 8 . . . ' 6 . . . ' 7 . . . 5 . ' 7 . . . ' 6 . . . | 8 . . . ' 6 . . . ' 7 . . . 5 . ' 7 . . . ' 6 . . . | 8 . . . ' 6 . . . ' 7 . . . 6 . ' 7 . . . ' 6 . . . | 8 . . . ' 6 . . . ' 7 . . . 5 . ' 9 . 7 . ' 8 . 7 . |
keysRH[triad]: | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . . . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . . . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . . 5+R+3 ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . . . ' . . R+3+5 . ' R+3+5 5+R+3 . . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . . . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . . . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . . . ' . . R+3+5 . ' . . R+3+5 5+R+3 | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . . . ' R+3+5 5+R+3 R+3+5 5+R+3 ' R+3+5 5+R+3 R+3+5 5+R+3 |
keysRHVel    : | . . 6 . ' . . 5 . ' . . 6 . . . ' . . 5 . ' . . 6 . | . . 6 . ' . . 5 . ' . . 6 . . . ' . . 5 . ' . . 6 . | . . 6 . ' . . 5 . ' . . 6 . . 5 ' . . 5 . ' . . 6 . | . . 6 . ' . . 5 . ' . . 6 . . . ' . . 5 . ' 7 7 . . | . . 6 . ' . . 5 . ' . . 6 . . . ' . . 5 . ' . . 6 . | . . 6 . ' . . 5 . ' . . 6 . . . ' . . 5 . ' . . 6 . | . . 6 . ' . . 5 . ' . . 6 . . . ' . . 5 . ' . . 6 5 | . . 6 . ' . . 5 . ' . . 6 . . . ' 7 6 7 6 ' 8 8 8 8 |```
Bars 1, 2, 5 and 6 hold the accordion anchor; bar 3 adds a left-hand fifth on 4 and an inverted triad on 14; bar 4 moves the anchor triad to 19 and adds one on 20, all inside the last group; bar 7 takes the octave on 13 and adds a soft triad on 22; bar 8 climbs through triads on 15 to 22 into the chorus.

```pattern
style: kopanitsa
card: Balkan/Keys/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: chorus8
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 132-150
progression: | Dm | Bb | Gm | A7 | Dm | Bb | Gm | A7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..84
keysLH[mono] : | R ~ . . ' 5 ~ . . ' R ~ . . 5 ~ ' R ~ . . ' 5 ~ . . | R ~ . . ' 5 ~ . . ' R ~ . . 5 ~ ' R ~ . . ' 5 ~ . . | R ~ . 5 ' 5 ~ . . ' R ~ . . 5 ~ ' R ~ . . ' 5 ~ . . | R ~ . . ' 5 ~ . . ' R ~ . . 5 ~ ' R ~ . . ' R ~ . . | R ~ . . ' 5 ~ . . ' R ~ . . 5 ~ ' R ~ . . ' 5 ~ . . | R ~ . . ' 5 ~ . . ' R ~ . . 5 ~ ' R ~ . . ' 5 ~ . . | R ~ . . ' 5 ~ . . ' 8 ~ . . 5 ~ ' R ~ . . ' 5 ~ . . | R ~ . . ' 5 ~ . . ' R ~ . . 5 ~ ' R ~ 5 ~ ' R ~ 5 ~ |
keysLHVel    : | 9 . . . ' 7 . . . ' 8 . . . 7 . ' 8 . . . ' 8 . . . | 9 . . . ' 7 . . . ' 8 . . . 7 . ' 8 . . . ' 8 . . . | 9 . . 6 ' 7 . . . ' 8 . . . 7 . ' 8 . . . ' 8 . . . | 9 . . . ' 7 . . . ' 8 . . . 7 . ' 8 . . . ' 9 . . . | 9 . . . ' 7 . . . ' 8 . . . 7 . ' 8 . . . ' 8 . . . | 9 . . . ' 7 . . . ' 8 . . . 7 . ' 8 . . . ' 8 . . . | 9 . . . ' 7 . . . ' 8 . . . 7 . ' 8 . . . ' 8 . . . | 9 . . . ' 7 . . . ' 8 . . . 7 . ' 9 . 7 . ' 9 . 7 . |
keysRH[triad]: | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . R+3+5 . ' . . R+3+5 . ' . . R+3+5 5+R+3 | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . R+3+5 . ' . . R+3+5 . ' . . R+3+5 5+R+3 | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . R+3+5 . ' . R+3+5 R+3+5 . ' . . R+3+5 5+R+3 | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . R+3+5 . ' . . R+3+5 . ' . 5+R+3 R+3+5 5+R+3 | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . R+3+5 . ' . . R+3+5 . ' . . R+3+5 5+R+3 | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . R+3+5 . ' . . R+3+5 . ' . . R+3+5 5+R+3 | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . R+3+5 . ' . . R+3+5 . ' . 5+R+3 R+3+5 5+R+3 | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . R+3+5 . ' R+3+5 5+R+3 R+3+5 5+R+3 ' R+3+5 5+R+3 R+3+5 5+R+3 |
keysRHVel    : | . . 8 . ' . . 7 . ' . . 8 . 7 . ' . . 8 . ' . . 9 7 | . . 8 . ' . . 7 . ' . . 8 . 7 . ' . . 8 . ' . . 9 7 | . . 8 . ' . . 7 . ' . . 8 . 7 . ' . 7 8 . ' . . 9 7 | . . 8 . ' . . 7 . ' . . 8 . 7 . ' . . 8 . ' . 8 9 7 | . . 8 . ' . . 7 . ' . . 8 . 7 . ' . . 8 . ' . . 9 7 | . . 8 . ' . . 7 . ' . . 8 . 7 . ' . . 8 . ' . . 9 7 | . . 8 . ' . . 7 . ' . . 8 . 7 . ' . . 8 . ' . 8 9 7 | . . 8 . ' . . 7 . ' . . 8 . 7 . ' 8 7 8 7 ' 9 9 9 9 |```
Chorus lifts over the verse with louder left-hand bass, right-hand triads on every tek, and a stab on 22; bar 3 adds a left-hand fifth on 4 and a triad on 16; bar 4 turns the bass at 19 to the root and adds an inverted triad on 20, all inside the last group; bar 7 takes the octave on 9 and adds a triad on 20; bar 8 runs triads through the last two groups.

## 2. ruchenitsa

```pattern
style: ruchenitsa
card: Balkan/Keys/ruchenitsa
genre: Balkan
subgenre: ruchenitsa
part: verseCell1
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 150-172
register: MIDI 45..84
keysLH[mono] : | R ~ . . ' 5 ~ . . ' R ~ 5 ~ 8 ~ |
keysLHVel    : | 8 . . . ' 6 . . . ' 7 . 5 . 5 . |
keysRH[triad]: | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . 5+R+3 . |
keysRHVel    : | . . 6 . ' . . 5 . ' . . 6 . 5 . |
```
Main ruchenitsa accordion anchor: left-hand bass on 1 and 9, fifth on 5 and 11, octave on 13; right-hand triads answer on 3, 7, 11 and 13.

```pattern
style: ruchenitsa
card: Balkan/Keys/ruchenitsa
genre: Balkan
subgenre: ruchenitsa
part: verseCell2
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 150-172
register: MIDI 45..84
keysLH[mono] : | R ~ . . ' 5 ~ . . ' R ~ 5 ~ 5 ~ |
keysLHVel    : | 8 . . . ' 6 . . . ' 7 . 5 . 5 . |
keysRH[triad]: | . . R+3+5 5+R+3 ' . . R+3+5 . ' . . R+3+5 . 5+R+3 . |
keysRHVel    : | . . 6 4 ' . . 5 . ' . . 6 . 5 . |
```
Varies verseCell1 in 2 steps: adds an offbeat triad on 4 and brings the octave down to the fifth on 13.

```pattern
style: ruchenitsa
card: Balkan/Keys/ruchenitsa
genre: Balkan
subgenre: ruchenitsa
part: turnaround
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 150-172
register: MIDI 45..84
keysLH[mono] : | R ~ . . ' 5 ~ . . ' R ~ b7 ~ A ~ |
keysLHVel    : | 8 . . . ' 6 . . . ' 7 . 6 . 5 . |
keysRH[triad]: | . . R+3+5 . ' . . R+3+5 . ' 5+R+3 . R+3+5 . 5+R+3 . |
keysRHVel    : | . . 6 . ' . . 5 . ' 6 . 5 . 6 . |
```
Groove through the first two groups, then a left-hand turnaround b7, A with right-hand triads on 9, 11 and 13.

## 3. lesnoto

```pattern
style: lesnoto
card: Balkan/Keys/lesnoto
genre: Balkan
subgenre: lesnoto
part: verseCell1
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 96-118
register: MIDI 45..84
keysLH[mono] : | R ~ . . 5 ~ ' R ~ . . ' 5 ~ 8 ~ |
keysLHVel    : | 8 . . . 5 . ' 7 . . . ' 6 . 5 . |
keysRH[triad]: | . . . R+3+5 . . ' . . R+3+5 . ' . . 5+R+3 . |
keysRHVel    : | . . . 5 . . ' . . 5 . ' . . 5 . |
```
Main lesnoto accordion anchor: left-hand root on 1, fifth on 5 inside the long group, root on 7, fifth on 11, octave on 13; right-hand triads on 4, 9 and 13.

```pattern
style: lesnoto
card: Balkan/Keys/lesnoto
genre: Balkan
subgenre: lesnoto
part: verseCell2
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 96-118
register: MIDI 45..84
keysLH[mono] : | R ~ . . 5 ~ ' R ~ . . ' 5 ~ 5 ~ |
keysLHVel    : | 8 . . . 5 . ' 7 . . . ' 6 . 5 . |
keysRH[triad]: | . . . R+3+5 . . ' . . R+3+5 . ' . R+3+5 5+R+3 . |
keysRHVel    : | . . . 5 . . ' . . 5 . ' . 4 5 . |
```
Varies verseCell1 in 2 steps: adds a soft triad on 12 and brings the octave down to the fifth on 13.

```pattern
style: lesnoto
card: Balkan/Keys/lesnoto
genre: Balkan
subgenre: lesnoto
part: turnaround
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 96-118
register: MIDI 45..84
keysLH[mono] : | R ~ . . 5 ~ ' R ~ . . ' R ~ A ~ |
keysLHVel    : | 8 . . . 5 . ' 7 . . . ' 7 . 5 . |
keysRH[triad]: | . . . R+3+5 . . ' . . R+3+5 . ' 5+R+3 . R+3+5 . |
keysRHVel    : | . . . 5 . . ' . . 5 . ' 5 . 6 . |
```
Holds the long group and the second group, then a left-hand turnaround R, A with right-hand triads on 9, 11 and 13.

## 4. daichovo

```pattern
style: daichovo
card: Balkan/Keys/daichovo
genre: Balkan
subgenre: daichovo
part: verseCell1
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 128-148
register: MIDI 45..84
keysLH[mono] : | R ~ . . ' 5 ~ . . ' R ~ . . ' 5 ~ 8 ~ A ~ |
keysLHVel    : | 8 . . . ' 6 . . . ' 7 . . . ' 6 . 6 . 5 . |
keysRH[triad]: | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . 5+R+3 . |
keysRHVel    : | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . 6 . |
```
Main daichovo accordion anchor: left-hand bass on 1, 9 and 13, fifth on 5, octave on 15 and approach on 17; right-hand triads on 3, 7, 11, 15 and 17.

```pattern
style: daichovo
card: Balkan/Keys/daichovo
genre: Balkan
subgenre: daichovo
part: verseCell2
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 128-148
register: MIDI 45..84
keysLH[mono] : | R ~ . . ' 5 ~ . . ' R ~ . . ' 8 ~ 8 ~ A ~ |
keysLHVel    : | 8 . . . ' 6 . . . ' 7 . . . ' 6 . 6 . 5 . |
keysRH[triad]: | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . 5+R+3 R+3+5 |
keysRHVel    : | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . 6 4 |
```
Varies verseCell1 in 2 steps: takes the octave on 13 and adds a soft triad on 18.

```pattern
style: daichovo
card: Balkan/Keys/daichovo
genre: Balkan
subgenre: daichovo
part: turnaround
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 128-148
register: MIDI 45..84
keysLH[mono] : | R ~ . . ' 5 ~ . . ' R ~ . . ' R ~ 5 ~ A ~ |
keysLHVel    : | 8 . . . ' 6 . . . ' 7 . . . ' 7 . 6 . 6 . |
keysRH[triad]: | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' 5+R+3 . R+3+5 . 5+R+3 . |
keysRHVel    : | . . 6 . ' . . 5 . ' . . 6 . ' 5 . 5 . 6 . |
```
Groove through the first two groups, then a turnaround R, 5, A across the long group with triads on 13, 15 and 17.

## 5. elenino-horo

```pattern
style: elenino-horo
card: Balkan/Keys/elenino-horo
genre: Balkan
subgenre: elenino-horo
part: verseCell1
meter: 13/8
grouping: 4+4+4+4+4+6
grid: 16th
tempo: 138-160
register: MIDI 45..84
keysLH[mono] : | R ~ . . ' 5 ~ . . ' R ~ . . ' 5 ~ . . ' R ~ . . ' 5 ~ 8 ~ A ~ |
keysLHVel    : | 8 . . . ' 6 . . . ' 7 . . . ' 6 . . . ' 7 . . . ' 5 . 5 . 4 . |
keysRH[triad]: | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . 5+R+3 . |
keysRHVel    : | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . 6 . |
```
Main elenino accordion anchor: left-hand bass on the first, third and fifth group heads, fifth on the others; right-hand triads on the second eighth of each group.

```pattern
style: elenino-horo
card: Balkan/Keys/elenino-horo
genre: Balkan
subgenre: elenino-horo
part: verseCell2
meter: 13/8
grouping: 4+4+4+4+4+6
grid: 16th
tempo: 138-160
register: MIDI 45..84
keysLH[mono] : | R ~ . . ' 5 ~ . . ' R ~ . . ' 8 ~ . . ' R ~ . . ' 5 ~ 8 ~ A ~ |
keysLHVel    : | 8 . . . ' 6 . . . ' 7 . . . ' 6 . . . ' 7 . . . ' 5 . 5 . 4 . |
keysRH[triad]: | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . 5+R+3 R+3+5 |
keysRHVel    : | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . 6 4 |
```
Varies verseCell1 in 2 steps: takes the octave on 13 and adds a soft triad on 26.

```pattern
style: elenino-horo
card: Balkan/Keys/elenino-horo
genre: Balkan
subgenre: elenino-horo
part: turnaround
meter: 13/8
grouping: 4+4+4+4+4+6
grid: 16th
tempo: 138-160
register: MIDI 45..84
keysLH[mono] : | R ~ . . ' 5 ~ . . ' R ~ . . ' 5 ~ . . ' R ~ . . ' R ~ 5 ~ A ~ |
keysLHVel    : | 8 . . . ' 6 . . . ' 7 . . . ' 6 . . . ' 7 . . . ' 8 . 6 . 6 . |
keysRH[triad]: | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' 5+R+3 . R+3+5 . 5+R+3 . |
keysRHVel    : | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . ' . . 6 . ' 6 . 6 . 6 . |
```
Groove through the first four groups, then a left-hand turnaround R, 5, A across the long group with triads on 21, 23 and 25.

## 6. paidushko

```pattern
style: paidushko
card: Balkan/Keys/paidushko
genre: Balkan
subgenre: paidushko
part: verseCell1
meter: 5/8
grouping: 4+6
grid: 16th
tempo: 150-172
register: MIDI 45..84
keysLH[mono] : | R ~ . . ' R ~ 5 ~ 8 ~ |
keysLHVel    : | 8 . . . ' 7 . 5 . 5 . |
keysRH[triad]: | . . R+3+5 . ' 5+R+3 . R+3+5 . 5+R+3 . |
keysRHVel    : | . . 5 . ' 5 . 5 . 5 . |
```
Main paidushko accordion anchor: left-hand root on 1 and 5, octave on 9, fifth on 7; right-hand triads on 3, 5, 7 and 9.

```pattern
style: paidushko
card: Balkan/Keys/paidushko
genre: Balkan
subgenre: paidushko
part: verseCell2
meter: 5/8
grouping: 4+6
grid: 16th
tempo: 150-172
register: MIDI 45..84
keysLH[mono] : | R ~ . . ' R ~ 5 ~ 5 ~ |
keysLHVel    : | 8 . . . ' 7 . 5 . 5 . |
keysRH[triad]: | . . R+3+5 . ' 5+R+3 . R+3+5 . 5+R+3 R+3+5 |
keysRHVel    : | . . 5 . ' 5 . 5 . 5 4 |
```
Varies verseCell1 in 2 steps: brings the octave on 9 down to the fifth and adds a soft triad on 10.

```pattern
style: paidushko
card: Balkan/Keys/paidushko
genre: Balkan
subgenre: paidushko
part: turnaround
meter: 5/8
grouping: 4+6
grid: 16th
tempo: 150-172
register: MIDI 45..84
keysLH[mono] : | R ~ . . ' R ~ b7 ~ A ~ |
keysLHVel    : | 8 . . . ' 7 . 6 . 6 . |
keysRH[triad]: | . . R+3+5 . ' 5+R+3 . R+3+5 . 5+R+3 . |
keysRHVel    : | . . 5 . ' 5 . 5 . 6 . |
```
Groove through the short group, then a turnaround b7, A across the long group with triads on 5, 7 and 9.

## 7. pravo-horo

```pattern
style: pravo-horo
card: Balkan/Keys/pravo-horo
genre: Balkan
subgenre: pravo-horo
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
register: MIDI 45..84
keysLH[mono] : | R ~ 5 ~ ' R ~ 8 ~ |
keysLHVel    : | 8 . 6 . ' 7 . 5 . |
keysRH[triad]: | . R+3+5 . 5+R+3 ' . R+3+5 . 5+R+3 |
keysRHVel    : | . 5 . 5 ' . 5 . 5 |
```
Main pravo accordion anchor: left-hand root on 1, fifth on the second eighth of beat 1, root on beat 2, octave on the second eighth; right-hand offbeat triads.

```pattern
style: pravo-horo
card: Balkan/Keys/pravo-horo
genre: Balkan
subgenre: pravo-horo
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
register: MIDI 45..84
keysLH[mono] : | R ~ 5 ~ ' R ~ 5 ~ |
keysLHVel    : | 8 . 6 . ' 7 . 5 . |
keysRH[triad]: | . R+3+5 . 5+R+3 ' . 5+R+3 . 5+R+3 |
keysRHVel    : | . 5 . 5 ' . 5 . 5 |
```
Varies verseCell1 in 2 steps: brings the octave down to the fifth on 7 and inverts the beat-2 second-eighth triad on 6.

```pattern
style: pravo-horo
card: Balkan/Keys/pravo-horo
genre: Balkan
subgenre: pravo-horo
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
register: MIDI 45..84
keysLH[mono] : | R ~ 5 ~ ' 5 ~ A ~ |
keysLHVel    : | 8 . 6 . ' 6 . 5 . |
keysRH[triad]: | . R+3+5 . 5+R+3 ' . R+3+5 . 5+R+3 |
keysRHVel    : | . 5 . 5 ' . 5 . 6 |
```
Two-beat groove, then a whole-bar turnaround (the 2/4 bar is the turnaround): R, 5, 5, A with offbeat triads.

## 8. cocek

```pattern
style: cocek
card: Balkan/Keys/cocek
genre: Balkan
subgenre: cocek
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 45..84
keysLH[mono] : | R ~ . . ' 5 ~ 8 ~ ' R ~ . . ' 5 ~ b7 ~ |
keysLHVel    : | 8 . . . ' 6 . 6 . ' 7 . . . ' 6 . 6 . |
keysRH[triad]: | . . R+3+5 . ' 5+R+3 . . . ' . . R+3+5 . ' 5+R+3 . R+3+5 . |
keysRHVel    : | . . 6 . ' 5 . . . ' . . 6 . ' 5 . 6 . |
```
Main cocek accordion anchor: left-hand root on 1 and 9, fifth on 5, octave on the and of 2, fifth on 13, b7 on 15; right-hand triads on the displaced accents.

```pattern
style: cocek
card: Balkan/Keys/cocek
genre: Balkan
subgenre: cocek
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 45..84
keysLH[mono] : | R ~ . . ' 5 ~ 5 ~ ' R ~ . . ' 5 ~ b7 ~ |
keysLHVel    : | 8 . . . ' 6 . 6 . ' 7 . . . ' 6 . 6 . |
keysRH[triad]: | . . R+3+5 . ' 5+R+3 . . . ' . . R+3+5 . ' 5+R+3 . R+3+5 5+R+3 |
keysRHVel    : | . . 6 . ' 5 . . . ' . . 6 . ' 5 . 6 4 |
```
Varies verseCell1 in 2 steps: brings the octave down to the fifth on 7 and adds a soft inverted triad on 16.

```pattern
style: cocek
card: Balkan/Keys/cocek
genre: Balkan
subgenre: cocek
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 45..84
keysLH[mono] : | R ~ . . ' 5 ~ 8 ~ ' R ~ b7 ~ ' 5 ~ A ~ |
keysLHVel    : | 8 . . . ' 6 . 6 . ' 7 . 6 . ' 6 . 6 . |
keysRH[triad]: | . . R+3+5 . ' 5+R+3 . . . ' . . R+3+5 . ' 5+R+3 . R+3+5 . |
keysRHVel    : | . . 6 . ' 5 . . . ' . . 6 . ' 5 . 6 . |
```
Groove through the first half, then a left-hand turnaround 5, b7, 5, A across beats 3 and 4 with triads on 11, 13 and 15.

## 9. serbian-brass

```pattern
style: serbian-brass
card: Balkan/Keys/serbian-brass
genre: Balkan
subgenre: serbian-brass
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 120-140
register: MIDI 45..84
keysLH[mono] : | R ~ 5 ~ ' 8 ~ 5 ~ |
keysLHVel    : | 8 . 6 . ' 7 . 6 . |
keysRH[triad]: | . R+3+5 . 5+R+3 ' . R+3+5 . 5+R+3 |
keysRHVel    : | . 5 . 5 ' . 5 . 5 |
```
Main Serbian brass accordion anchor: left-hand root on 1, fifth on the second eighth, octave on beat 2, fifth on the second eighth; right-hand offbeat triads.

```pattern
style: serbian-brass
card: Balkan/Keys/serbian-brass
genre: Balkan
subgenre: serbian-brass
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 120-140
register: MIDI 45..84
keysLH[mono] : | R ~ 5 ~ ' 8 ~ b7 ~ |
keysLHVel    : | 8 . 6 . ' 7 . 5 . |
keysRH[triad]: | . R+3+5 . 5+R+3 ' . 5+R+3 . 5+R+3 |
keysRHVel    : | . 5 . 5 ' . 5 . 5 |
```
Varies verseCell1 in 2 steps: turns the beat-4 fifth into a b7 and inverts the beat-2 second-eighth triad.

```pattern
style: serbian-brass
card: Balkan/Keys/serbian-brass
genre: Balkan
subgenre: serbian-brass
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 120-140
register: MIDI 45..84
keysLH[mono] : | R ~ 5 ~ ' 5 ~ A ~ |
keysLHVel    : | 8 . 6 . ' 6 . 6 . |
keysRH[triad]: | . R+3+5 . 5+R+3 ' . R+3+5 . 5+R+3 |
keysRHVel    : | . 5 . 5 ' . 5 . 6 |
```
Two-beat march, then a whole-bar turnaround (the 2/4 bar is the turnaround): R, 5, 5, A with offbeat triads.

## 10. romanian-hora

```pattern
style: romanian-hora
card: Balkan/Keys/romanian-hora
genre: Balkan
subgenre: romanian-hora
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-116
register: MIDI 45..84
keysLH[mono] : | R ~ . . ' 5 ~ . . ' 5 ~ 8 ~ |
keysLHVel    : | 8 . . . ' 6 . . . ' 5 . 5 . |
keysRH[triad]: | . . R+3+5 . ' . . R+3+5 . ' . . 5+R+3 . |
keysRHVel    : | . . 5 . ' . . 5 . ' . . 5 . |
```
Main Romanian hora accordion anchor: left-hand root on 1, fifth on 5 and 9, octave on 11; right-hand triads on the and of each beat (3, 7, 11).

```pattern
style: romanian-hora
card: Balkan/Keys/romanian-hora
genre: Balkan
subgenre: romanian-hora
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-116
register: MIDI 45..84
keysLH[mono] : | R ~ . . ' 5 ~ . . ' R ~ 8 ~ |
keysLHVel    : | 8 . . . ' 6 . . . ' 5 . 5 . |
keysRH[triad]: | . . R+3+5 . ' . . R+3+5 . ' . . 5+R+3 R+3+5 |
keysRHVel    : | . . 5 . ' . . 5 . ' . . 5 4 |
```
Varies verseCell1 in 2 steps: brings the beat-3 fifth down to the root and adds a soft triad on 12.

```pattern
style: romanian-hora
card: Balkan/Keys/romanian-hora
genre: Balkan
subgenre: romanian-hora
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-116
register: MIDI 45..84
keysLH[mono] : | R ~ . . ' 5 ~ . . ' R ~ A ~ |
keysLHVel    : | 8 . . . ' 6 . . . ' 7 . 5 . |
keysRH[triad]: | . . R+3+5 . ' . . R+3+5 . ' 5+R+3 . R+3+5 . |
keysRHVel    : | . . 5 . ' . . 5 . ' 5 . 6 . |
```
Holds the first two beats, then a left-hand turnaround R, A across the last beat with triads on 9 and 11.

## 11. sirba

```pattern
style: sirba
card: Balkan/Keys/sirba
genre: Balkan
subgenre: sirba
part: verseCell1
same_as: Balkan/Keys/pravo-horo
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-164
register: MIDI 45..84
keysLH[mono] : | R ~ 5 ~ ' R ~ 8 ~ |
keysLHVel    : | 8 . 6 . ' 7 . 5 . |
keysRH[triad]: | . R+3+5 . 5+R+3 ' . R+3+5 . 5+R+3 |
keysRHVel    : | . 5 . 5 ' . 5 . 5 |```
Main sirba accordion anchor: left-hand root on 1 and 5, fifth on 3, octave on 7; right-hand offbeat triads at running dance tempo. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: sirba
card: Balkan/Keys/sirba
genre: Balkan
subgenre: sirba
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-164
register: MIDI 45..84
keysLH[mono] : | R ~ 5 ~ ' R ~ 5 ~ |
keysLHVel    : | 8 . 6 . ' 7 . 5 . |
keysRH[triad]: | . R+3+5 . 5+R+3 ' . 5+R+3 . 5+R+3 |
keysRHVel    : | . 5 . 5 ' . 5 . 5 |
```
Varies verseCell1 in 2 steps: brings the octave down to the fifth on 7 and inverts the beat-2 second-eighth triad.

```pattern
style: sirba
card: Balkan/Keys/sirba
genre: Balkan
subgenre: sirba
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-164
register: MIDI 45..84
keysLH[mono] : | R ~ 5 ~ ' 5 ~ A ~ |
keysLHVel    : | 8 . 6 . ' 6 . 5 . |
keysRH[triad]: | . R+3+5 . 5+R+3 ' . R+3+5 . 5+R+3 |
keysRHVel    : | . 5 . 5 ' . 5 . 6 |
```
Two-beat running groove, then a whole-bar turnaround (the 2/4 bar is the turnaround): R, 5, 5, A with offbeat triads.

## 12. kalamatianos

```pattern
style: kalamatianos
card: Balkan/Keys/kalamatianos
genre: Balkan
subgenre: kalamatianos
part: verseCell1
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 108-126
register: MIDI 45..84
keysLH[mono] : | R ~ 5 ~ 5 ~ ' R ~ 5 ~ ' R ~ 5 ~ |
keysLHVel    : | 8 . 5 . 5 . ' 6 . 5 . ' 6 . 5 . |
keysRH[triad]: | . . . R+3+5 . . ' . 5+R+3 . R+3+5 ' . 5+R+3 . R+3+5 |
keysRHVel    : | . . . 5 . . ' . 5 . 5 ' . 5 . 5 |
```
Main kalamatianos accordion anchor: left-hand root on 1, 7 and 11 with fifth on 3, 5, 9 and 13; right-hand triads on 4, 8, 10, 12 and 14.

```pattern
style: kalamatianos
card: Balkan/Keys/kalamatianos
genre: Balkan
subgenre: kalamatianos
part: verseCell2
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 108-126
register: MIDI 45..84
keysLH[mono] : | R ~ 5 ~ 8 ~ ' R ~ 5 ~ ' R ~ 5 ~ |
keysLHVel    : | 8 . 5 . 5 . ' 6 . 5 . ' 6 . 5 . |
keysRH[triad]: | . . . R+3+5 . R+3+5 ' . 5+R+3 . R+3+5 ' . 5+R+3 . R+3+5 |
keysRHVel    : | . . . 5 . 4 ' . 5 . 5 ' . 5 . 5 |
```
Varies verseCell1 in 2 steps: takes the octave on 5 and adds a soft triad on 6.

```pattern
style: kalamatianos
card: Balkan/Keys/kalamatianos
genre: Balkan
subgenre: kalamatianos
part: turnaround
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 108-126
register: MIDI 45..84
keysLH[mono] : | R ~ 5 ~ 5 ~ ' R ~ 5 ~ ' R ~ A ~ |
keysLHVel    : | 8 . 5 . 5 . ' 6 . 5 . ' 7 . 6 . |
keysRH[triad]: | . . . R+3+5 . . ' . 5+R+3 . R+3+5 ' . 5+R+3 . R+3+5 |
keysRHVel    : | . . . 5 . . ' . 5 . 5 ' . 5 . 6 |
```
Groove through the long group and the second group, then a left-hand R, A turnaround across the last group with triads on 10, 12 and 14.
