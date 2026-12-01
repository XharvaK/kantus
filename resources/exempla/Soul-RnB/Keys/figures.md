# Soul-RnB / Keys: Pattern Figures

Structure-only idiomatic keyboard figures for all eight Soul-RnB styles. Real timing and velocity feel come from recorded performances (see `_datasets/`). Left-hand and right-hand lanes carry their voicing in the lane name; every attack in a lane matches that voicing size. The new-jack-swing card is written on a 16th-triplet grid (24 steps); every other card is 4/4 on 16ths.

## 1. motown

```pattern
style: motown
card: Soul-RnB/Keys/motown
genre: Soul-RnB
subgenre: motown
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . R+3+5 . ' . . R+3+5 . ' R+3+5 . R+3+5 . |
keysRHVel     : | 8 . . . ' . . 7 . ' . . 7 . ' 8 . 7 . |
```
Motown piano anchor: left-hand open fifth on 1 and 3, right-hand short triads on 1, the '&' of 2, 3 and the '&' of 4. Percussive, sparse and out of the vocal's way.

```pattern
style: motown
card: Soul-RnB/Keys/motown
genre: Soul-RnB
subgenre: motown
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . 3+5+8 . ' . . R+3+5 . ' R+3+5 R+3+5 R+3+5 . |
keysRHVel     : | 8 . . . ' . . 7 . ' . . 7 . ' 8 6 7 . |
```
Varies verseCell1 in 2 steps: the '&' of 2 moves to a first inversion and a stab is added on the 'e' of 4.

```pattern
style: motown
card: Soul-RnB/Keys/motown
genre: Soul-RnB
subgenre: motown
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . R+3+5 . ' R+3+5 . 3+5+8 . ' 3+5+8 . R+3+5 . |
keysRHVel     : | 8 . . . ' . . 7 . ' 8 . 7 . ' 8 . 7 . |
```
Holds the fifths in beats 1 and 2, then climbs through inversions and a fifth in the bass across beats 3 and 4.

```pattern
style: motown
card: Soul-RnB/Keys/motown
genre: Soul-RnB
subgenre: motown
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Cm7 | F7 | Bbmaj7 | Ebmaj7 | Cm7 | F7 | Gm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . R+3+5 . ' . . R+3+5 . ' R+3+5 . R+3+5 . | R+3+5 ~ . . ' . . R+3+5 . ' . . R+3+5 . ' R+3+5 . R+3+5 . | R+3+5 ~ . . ' . . 3+5+8 . ' . . R+3+5 . ' R+3+5 R+3+5 R+3+5 . | R+3+5 ~ . . ' . . R+3+5 . ' . . R+3+5 . ' 3+5+8 . R+3+5 . | R+3+5 ~ . . ' . . R+3+5 . ' . . R+3+5 . ' R+3+5 . R+3+5 . | R+3+5 ~ . . ' . . R+3+5 . ' . . R+3+5 . ' R+3+5 . R+3+5 . | R+3+5 ~ . . ' . . R+3+5 . ' . . 3+5+8 . ' R+3+5 . 3+5+8 . | R+3+5 ~ . . ' . . R+3+5 . ' R+3+5 . 3+5+8 . ' 3+5+8 . 3+5+9 . |
keysRHVel     : | 8 . . . ' . . 7 . ' . . 7 . ' 8 . 7 . | 8 . . . ' . . 7 . ' . . 7 . ' 8 . 7 . | 8 . . . ' . . 7 . ' . . 7 . ' 8 6 7 . | 8 . . . ' . . 7 . ' . . 7 . ' 8 . 7 . | 8 . . . ' . . 7 . ' . . 7 . ' 8 . 7 . | 8 . . . ' . . 7 . ' . . 7 . ' 8 . 7 . | 8 . . . ' . . 7 . ' . . 7 . ' 8 . 7 . | 8 . . . ' . . 7 . ' 8 . 7 . ' 8 . 7 . |```
Bars 1, 2, 5 and 6 hold the percussive anchor; bar 3 inverts the '&' of 2 and adds an 'e' of 4 stab; bar 4 turns beat 4 into an inversion lift; bar 7 adds a stab on the '&' of 3 and moves the beat-4 stab to a first inversion; bar 8 climbs through two inversions and an add9 in beats 3 and 4.

```pattern
style: motown
card: Soul-RnB/Keys/motown
genre: Soul-RnB
subgenre: motown
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Bbmaj7 | Gm7 | Cm7 | F7 | Ebmaj7 | Bb/D | Cm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..79
keysLH[open5] : | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 8 . . . ' . . . . ' 8 . . . ' . . . . | 8 . . . ' . . . . ' 8 . . . ' . . . . | 8 . . . ' . . . . ' 8 . . . ' . . . . | 8 . . . ' . . . . ' 8 . . . ' . . . . | 8 . . . ' . . . . ' 8 . . . ' . . . . | 8 . . . ' . . . . ' 8 . . . ' . . . . | 8 . . . ' . . . . ' 8 . . . ' . . . . | 8 . . . ' . . . . ' 8 . . . ' . . . . |
keysRH[triad] : | 3+5+8 ~ 3+5+8 . ' . . 3+5+8 . ' 3+5+8 ~ . . ' . . 3+5+8 . | 3+5+8 ~ 3+5+8 . ' . . 3+5+8 . ' 3+5+8 ~ . . ' . . 3+5+8 . | 3+5+8 ~ 3+5+8 . ' . . 5+8+9 . ' 3+5+8 ~ . . ' . . 3+5+9 . | 3+5+8 ~ 3+5+8 . ' . . 3+5+8 . ' 3+5+8 ~ . . ' 5+8+9 . 3+5+9 . | 3+5+8 ~ 3+5+8 . ' . . 3+5+8 . ' 3+5+8 ~ . . ' . . 3+5+8 . | 3+5+8 ~ 3+5+8 . ' . . 3+5+8 . ' 3+5+8 ~ . . ' . . 3+5+8 . | 3+5+8 ~ 3+5+8 . ' . . 3+5+8 . ' 3+5+8 ~ 3+5+8 . ' . 5+8+9 3+5+8 . | 3+5+8 ~ 3+5+8 . ' . . 3+5+8 . ' 3+5+8 . 5+8+9 . ' 5+8+9 . 3+5+9 . |
keysRHVel     : | 9 . 8 . ' . . 8 . ' 9 . . . ' . . 8 . | 9 . 8 . ' . . 8 . ' 9 . . . ' . . 8 . | 9 . 8 . ' . . 8 . ' 9 . . . ' . . 8 . | 9 . 8 . ' . . 8 . ' 9 . . . ' 9 . 8 . | 9 . 8 . ' . . 8 . ' 9 . . . ' . . 8 . | 9 . 8 . ' . . 8 . ' 9 . . . ' . . 8 . | 9 . 8 . ' . . 8 . ' 9 . 8 . ' . 7 8 . | 9 . 8 . ' . . 8 . ' 9 . 8 . ' 9 . 8 . |```
Chorus lifts over verse with left-hand octaves, higher inversions and more stabs; bar 3 moves the '&' of 2 to a second inversion and the last chord to an add9, bar 4 pushes a second inversion and an add9 in the last beat, bar 7 adds a stab on the '&' of 3 and a sixth in beat 4, and bar 8 climbs through a first inversion, a second inversion and an add9.

## 2. stax-southern-soul

```pattern
style: stax-southern-soul
card: Soul-RnB/Keys/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 40..84
keysLH[shell] : | R+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . R+3+5 . ' R+3+5 ~ . . ' . . . . |
keysRHVel     : | 8 . . . ' . . 7 . ' 8 . . . ' . . . . |
```
Stax organ anchor: a two-note shell (root and flat seventh) held for the bar, with short right-hand triads on 1 and the '&' of 2 and a rest after each. Space is the point.

```pattern
style: stax-southern-soul
card: Soul-RnB/Keys/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 40..84
keysLH[shell] : | R+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . R+3+5 . ' R+3+5 ~ 3+5+8 . ' . . R+3+5 . |
keysRHVel     : | 8 . . . ' . . 7 . ' 8 . 7 . ' . . 7 . |
```
Varies verseCell1 in 2 steps: an inversion appears on the '&' of 3 and a third stab on the '&' of 4.

```pattern
style: stax-southern-soul
card: Soul-RnB/Keys/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 40..84
keysLH[shell] : | R+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . R+3+5 . ' R+3+5 . . . ' R+3+5 . 3+5+8 . |
keysRHVel     : | 8 . . . ' . . 7 . ' 8 . . . ' 8 . 7 . |
```
Holds the shell in beats 1 and 2, then answers with two short triads in beats 3 and 4.

## 3. philly-soul (Kantus id: `rhodesGroove`)

```pattern
style: rhodesGroove
card: Soul-RnB/Keys/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-118
register: MIDI 40..84
keysLH[open5]   : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[cluster] : | 3+5+9 ~ . . ' . . 3+5+9 . ' . . 3+5+9 . ' . . 3+5+9 . |
keysRHVel       : | 8 . . . ' . . 7 . ' . . 7 . ' . . 7 . |
```
Philly Rhodes anchor: left-hand fifths on 1 and 3, right-hand 9th chords on 1, the '&' of 2, the '&' of 3 and the '&' of 4. Wide, smooth and syncopated.

```pattern
style: rhodesGroove
card: Soul-RnB/Keys/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-118
register: MIDI 40..84
keysLH[open5]   : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[cluster] : | 3+5+9 ~ . . ' . . 3+5+9 . ' . . 5+8+9 . ' . . 3+5+8 . |
keysRHVel       : | 8 . . . ' . . 7 . ' . . 7 . ' . . 7 . |
```
Varies verseCell1 in 2 steps: the '&' of 3 moves to a second inversion and the last chord loses its 9th.

```pattern
style: rhodesGroove
card: Soul-RnB/Keys/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-118
register: MIDI 40..84
keysLH[open5]   : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[cluster] : | 3+5+9 ~ . . ' . . 3+5+9 . ' 3+5+9 . 5+8+9 . ' 3+5+9 . 5+8+9 . |
keysRHVel       : | 8 . . . ' . . 7 . ' 8 . 7 . ' 8 . 7 . |
```
Holds the fifths through beat 2, then pushes through a 9th, an inversion and another 9th across beats 3 and 4.

```pattern
style: rhodesGroove
card: Soul-RnB/Keys/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-118
progression: | Cm7 | F7 | Bbmaj7 | Ebmaj7 | Cm7 | F7 | Gm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
keysLH[open5]   : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[cluster] : | 3+5+9 ~ . . ' . . 3+5+9 . ' . . 3+5+9 . ' . . 3+5+9 . | 3+5+9 ~ . . ' . . 3+5+9 . ' . . 3+5+9 . ' . . 3+5+9 . | 3+5+9 ~ . . ' . . 3+5+9 . ' . . 5+8+9 . ' . . 3+5+8 . | 3+5+9 ~ . . ' . . 3+5+9 . ' . . 3+5+9 . ' 3+5+9 . 5+8+9 . | 3+5+9 ~ . . ' . . 3+5+9 . ' . . 3+5+9 . ' . . 3+5+9 . | 3+5+9 ~ . . ' . . 3+5+9 . ' . . 3+5+9 . ' . . 3+5+9 . | 3+5+9 ~ 3+5+9 . ' . . 3+5+9 . ' . . 3+5+9 5+8+9 ' . . 3+5+9 . | 3+5+9 ~ . . ' . . 3+5+9 . ' 3+5+9 . 5+8+9 . ' 5+8+9 . 3+5+9 . |
keysRHVel       : | 8 . . . ' . . 7 . ' . . 7 . ' . . 7 . | 8 . . . ' . . 7 . ' . . 7 . ' . . 7 . | 8 . . . ' . . 7 . ' . . 7 . ' . . 7 . | 8 . . . ' . . 7 . ' . . 7 . ' 8 . 7 . | 8 . . . ' . . 7 . ' . . 7 . ' . . 7 . | 8 . . . ' . . 7 . ' . . 7 . ' . . 7 . | 8 . 7 . ' . . 7 . ' . . 7 6 ' . . 7 . | 8 . . . ' . . 7 . ' 8 . 7 . ' 8 . 7 . |```
Bars 1, 2, 5 and 6 keep the wide 9th comp; bar 3 moves the '&' of 3 to a second inversion and the last chord to a triad; bar 4 pushes a 9th and an inversion in beat 4; bar 7 adds a chord on the '&' of 1 and a second inversion on the 'a' of 3; bar 8 climbs through two 9ths and an inversion in beats 3 and 4.

```pattern
style: rhodesGroove
card: Soul-RnB/Keys/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-118
progression: | Bbmaj7 | Gm7 | Cm7 | F7 | Ebmaj7 | Bb/D | Cm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
keysLH[open5]   : | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 8 . . . ' . . . . ' 8 . . . ' . . . . | 8 . . . ' . . . . ' 8 . . . ' . . . . | 8 . . . ' . . . . ' 8 . . . ' . . . . | 8 . . . ' . . . . ' 8 . . . ' . . . . | 8 . . . ' . . . . ' 8 . . . ' . . . . | 8 . . . ' . . . . ' 8 . . . ' . . . . | 8 . . . ' . . . . ' 8 . . . ' . . . . | 8 . . . ' . . . . ' 8 . . . ' . . . . |
keysRH[cluster] : | 3+5+9 ~ . . ' . 5+8+9 . 3+5+9 ' 3+5+9 ~ . . ' . 5+8+9 . 3+5+9 | 3+5+9 ~ . . ' . 5+8+9 . 3+5+9 ' 3+5+9 ~ . . ' . 5+8+9 . 3+5+9 | 3+5+9 ~ . . ' . 5+8+9 . 3+5+9 ' 3+5+9 ~ 5+8+9 . ' . 5+8+9 5+8+9 3+5+9 | 3+5+9 ~ . . ' . 5+8+9 . 3+5+9 ' 3+5+9 ~ . . ' . 5+8+9 . 5+8+9 | 3+5+9 ~ . . ' . 5+8+9 . 3+5+9 ' 3+5+9 ~ . . ' . 5+8+9 . 3+5+9 | 3+5+9 ~ . . ' . 5+8+9 . 3+5+9 ' 3+5+9 ~ . . ' . 5+8+9 . 3+5+9 | 3+5+9 ~ 3+5+9 . ' . 5+8+9 . 3+5+9 ' 3+5+9 ~ . 5+8+9 ' . 5+8+9 . 3+5+9 | 3+5+9 ~ . . ' . 5+8+9 . 3+5+9 ' 3+5+9 . 5+8+9 . ' 5+8+9 . 3+5+9 . |
keysRHVel       : | 9 . . . ' . 7 . 7 ' 9 . . . ' . 7 . 7 | 9 . . . ' . 7 . 7 ' 9 . . . ' . 7 . 7 | 9 . . . ' . 7 . 7 ' 9 . 8 . ' . 7 8 7 | 9 . . . ' . 7 . 7 ' 9 . . . ' . 7 . 7 | 9 . . . ' . 7 . 7 ' 9 . . . ' . 7 . 7 | 9 . . . ' . 7 . 7 ' 9 . . . ' . 7 . 7 | 9 . 8 . ' . 7 . 7 ' 9 . . 7 ' . 7 . 7 | 9 . . . ' . 7 . 7 ' 9 . 8 . ' 9 . 8 . |```
Chorus lifts over verse with left-hand octaves, more attacks, higher inversions and a wider top voice; bar 3 moves the '&' of 3 to a second inversion, bar 4 pushes a 9th on the last 'a', bar 7 adds a chord on the '&' of 1 and a second inversion in beat 3, and bar 8 climbs through three wide voicings.

## 4. soul-ballad

```pattern
style: soul-ballad
card: Soul-RnB/Keys/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-74
register: MIDI 36..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[mono]  : | R ~ ~ ~ ' 5 ~ ~ ~ ' 8 ~ ~ ~ ' 3 ~ ~ ~ |
keysRHVel     : | 8 . . . ' 8 . . . ' 8 . . . ' 8 . . . |
```
Ballad piano anchor: a held open fifth in the left hand and a broken chord in the right, one note at a time, root-fifth-octave-third. The piano keeps the time soft and the vocal owns the phrase.

```pattern
style: soul-ballad
card: Soul-RnB/Keys/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-74
register: MIDI 36..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[mono]  : | R ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ ~ ~ |
keysRHVel     : | 8 . . . ' 8 . . . ' 8 . . . ' 8 . . . |
```
Varies verseCell1 in 2 steps: the octave drops to the fifth and the third becomes a fifth.

```pattern
style: soul-ballad
card: Soul-RnB/Keys/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-74
register: MIDI 36..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[mono]  : | R ~ ~ ~ ' 5 ~ ~ ~ ' 8 ~ 5 ~ ' 3 ~ A ~ |
keysRHVel     : | 8 . . . ' 8 . . . ' 8 . 7 . ' 8 . 7 . |
```
Holds the fifth through beat 2, then turns the broken chord into an octave, fifth, third and chromatic approach in the last two beats.

## 5. new-jack-swing

```pattern
style: new-jack-swing
card: Soul-RnB/Keys/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
register: MIDI 40..88
keysLH[shell] : | R+b7 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+b7 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
keysLHVel     : | 7 . . . . . ' . . . . . . ' 7 . . . . . ' . . . . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ ~ ~ ' ~ ~ R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ~ ~ ' ~ ~ R+3+5 ~ ~ ~ |
keysRHVel     : | 8 . . . . . ' . . 7 . . . ' 8 . . . . . ' . . 7 . . . |
```
New jack swing keys anchor: a two-note shell on 1 and 3, and short triads on 1, the 'and' of 2, beat 3 and the 'and' of 4, all landing on the swung grid.

```pattern
style: new-jack-swing
card: Soul-RnB/Keys/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
register: MIDI 40..88
keysLH[shell] : | R+b7 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+b7 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
keysLHVel     : | 7 . . . . . ' . . . . . . ' 7 . . . . . ' . . . . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ ~ ~ ' ~ ~ R+3+5 ~ ~ ~ ' R+3+5 ~ ~ 3+5+8 ~ ~ ' ~ ~ R+3+5 3+5+8 ~ ~ |
keysRHVel     : | 8 . . . . . ' . . 7 . . . ' 8 . . 6 . . ' . . 7 6 . . |
```
Varies verseCell1 in 2 steps: the '&' of 3 and the '&' of 4 move to first inversions.

```pattern
style: new-jack-swing
card: Soul-RnB/Keys/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
register: MIDI 40..88
keysLH[shell] : | R+b7 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' 5+b7 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
keysLHVel     : | 7 . . . . . ' . . . . . . ' 7 . . . . . ' . . . . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ ~ ~ ' ~ ~ R+3+5 ~ ~ ~ ' 5+8+9 ~ ~ ~ ~ ~ ' ~ ~ 3+5+8 ~ ~ ~ |
keysRHVel     : | 8 . . . . . ' . . 7 . . . ' 8 . . . . . ' . . 7 . . . |
```
Holds the shell through beat 2, then answers with a fifth, a fourth and two inversions across beats 3 and 4.

## 6. 90s-rnb

```pattern
style: 90s-rnb
card: Soul-RnB/Keys/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
register: MIDI 40..84
keysLH[shell]   : | R+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[cluster] : | 3+b7+9 ~ . . ' . . 3+b7+9 . ' . . 3+b7+9 . ' . . 3+b7+9 . |
keysRHVel       : | 8 . . . ' . . 7 . ' . . 7 . ' . . 7 . |
```
Programmed 90s anchor: left-hand root and flat seventh held, right-hand 7th and 9th clusters on 1, the '&' of 2, the '&' of 3 and the '&' of 4. Smooth and slightly late.

```pattern
style: 90s-rnb
card: Soul-RnB/Keys/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
register: MIDI 40..84
keysLH[shell]   : | R+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[cluster] : | 3+b7+9 ~ . . ' . . 3+5+9 . ' . . 3+b7+9 3+b7+9 ' . . 3+b7+9 . |
keysRHVel       : | 8 . . . ' . . 7 . ' . . 7 6 ' . . 7 . |
```
Varies verseCell1 in 2 steps: the '&' of 2 moves to a plain triad and a cluster is added on the 'a' of 3.

```pattern
style: 90s-rnb
card: Soul-RnB/Keys/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
register: MIDI 40..84
keysLH[shell]   : | R+b7 ~ ~ ~ ' ~ ~ ~ ~ ' 5+b7 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[cluster] : | 3+b7+9 ~ . . ' . . 3+b7+9 . ' 3+b7+9 . 5+8+9 . ' 3+5+9 . 3+b7+9 . |
keysRHVel       : | 8 . . . ' . . 7 . ' 8 . 7 . ' 8 . 7 . |
```
Holds the shell through beat 2, then pushes through a 9th, a sixth and two 7th clusters in the last two beats.

## 7. neo-soul (Kantus id: `neoSoulExtended`)

```pattern
style: neoSoulExtended
card: Soul-RnB/Keys/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
register: MIDI 36..84
keysLH[shell]   : | R+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[cluster] : | 3+b7+9 ~ . . ' . . 3+b7+9 . ' . . b3+5+b7+9 . ' . 3+b7+9 . . |
keysRHVel       : | 8 . . . ' . . 7 . ' . . 7 . ' . 6 . . |
```
Neo-soul Rhodes anchor: left-hand root and flat seventh, right-hand dirty clusters on 1, the '&' of 2, beat 3 and the 'e' of 4, with a flat third stacked on the 7 and 9 for the dirty colour.

```pattern
style: neoSoulExtended
card: Soul-RnB/Keys/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
register: MIDI 36..84
keysLH[shell]   : | R+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[cluster] : | 3+b7+9 ~ . . ' . . 3+5+9 . ' . . b3+5+b7+9 . ' . b3+5+b7+9 . . |
keysRHVel       : | 8 . . . ' . . 7 . ' . . 7 . ' . 6 . . |
```
Varies verseCell1 in 2 steps: the '&' of 2 becomes a plain 9th triad and the 'e' of 4 becomes a four-note cluster.

```pattern
style: neoSoulExtended
card: Soul-RnB/Keys/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
register: MIDI 36..84
keysLH[shell]   : | R+b7 ~ ~ ~ ' ~ ~ ~ ~ ' 5+b7 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[cluster] : | 3+b7+9 ~ . . ' . . 3+b7+9 . ' b3+5+b7+9 . 3+b7+9 . ' 3+5+9 . 3+b7+9 . |
keysRHVel       : | 8 . . . ' . . 7 . ' 8 . 7 . ' 8 . 7 . |
```
Holds the shell through beat 2, then slides through a four-note cluster, a 9th triad and a 7th cluster in the last two beats.

```pattern
style: neoSoulExtended
card: Soul-RnB/Keys/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
progression: | Cm7 | F7 | Bbmaj7 | Ebmaj7 | Cm7 | F7 | Gm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..84
keysLH[shell]: R+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7 ~ ~ ~ ' ~ ~ ~ ~ | R+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7 ~ ~ ~ ' ~ ~ ~ ~ | . ~ ~ ~ ' ~ ~ ~ ~ ' R+b7 ~ ~ ~ ' ~ ~ ~ ~ | R+7 ~ ~ ~ ' ~ ~ ~ ~ ' R+7 ~ ~ ~ ' ~ ~ ~ ~ | R+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7 ~ ~ ~ ' ~ ~ ~ ~ | R+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7 ~ ~ ~ ' ~ ~ ~ ~ | R+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7 ~ ~ ~ ' ~ ~ ~ ~ | R+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel: 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | . . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[cluster]: 3+b7+9 ~ . . ' . . 3+b7+9 . ' . . 3+5+b7+9 . ' . 3+b7+9 . . | 3+b7+9 ~ . . ' . . 3+b7+9 . ' . . 3+5+b7+9 . ' . 3+b7+9 . . | 3+b7+9 ~ . . ' . . 3+b7+9 . ' . . 3+5+b7+9 . ' . 3+b7+9 . . | 3+7+9 ~ . . ' . . 3+7+9 . ' . . 3+5+7+9 . ' 5+8+9 . 3+7+9 . | 3+b7+9 ~ . . ' . . 3+b7+9 . ' . . 3+5+b7+9 . ' . 3+b7+9 . . | 3+b7+9 ~ . . ' . . 3+b7+9 . ' . . 3+5+b7+9 . ' . 3+b7+9 . . | 3+b7+9 ~ . . ' . . 3+b7+9 . ' 3+b7+9 . b3+5+b7+9 . ' . b3+5+b7+9 . . | 3+b7+9 ~ . . ' . . 3+b7+9 . ' 3+5+b7+9 . 3+b7+9 . ' 5+8+9 . 3+b7+9 . |
keysRHVel: 8 . . . ' . . 7 . ' . . 7 . ' . 6 . . | 8 . . . ' . . 7 . ' . . 7 . ' . 6 . . | 8 . . . ' . . 7 . ' . . 7 . ' . 6 . . | 8 . . . ' . . 7 . ' . . 7 . ' 8 . 7 . | 8 . . . ' . . 7 . ' . . 7 . ' . 6 . . | 8 . . . ' . . 7 . ' . . 7 . ' . 6 . . | 8 . . . ' . . 7 . ' 8 . 7 . ' . 6 . . | 8 . . . ' . . 7 . ' 8 . 7 . ' 8 . 7 . |```
Bars 1, 2, 5 and 6 keep the dirty, late anchor; bar 3 moves the '&' of 2 to a 9th triad and the 'e' of 4 to a four-note cluster; bar 4 pushes a 9th and a 7th cluster in beat 4; bar 7 adds a cluster on beat 3 and another on the 'e' of 4; bar 8 slides through a four-note cluster, a 7th cluster and a 9th in beats 3 and 4. The b3 is a deliberate blue note against the major or dominant chord.

```pattern
style: neoSoulExtended
card: Soul-RnB/Keys/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
progression: | Bbmaj7 | Gm7 | Cm7 | F7 | Ebmaj7 | Bb/D | Cm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..84
keysLH[shell]: R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | . ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | . ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel: 8 . . . ' . . . . ' 8 . . . ' . . . . | 8 . . . ' . . . . ' 8 . . . ' . . . . | . . . . ' . . . . ' 8 . . . ' . . . . | 8 . . . ' . . . . ' 8 . . . ' . . . . | 8 . . . ' . . . . ' 8 . . . ' . . . . | 8 . . . ' . . . . ' 8 . . . ' . . . . | . . . . ' . . . . ' 8 . . . ' . . . . | 8 . . . ' . . . . ' 8 . . . ' . . . . |
keysRH[cluster]: 3+7+9 ~ . . ' . 3+7+9 . 3+7+9 ' 3+5+7+9 ~ . . ' . 3+7+9 3+7+9 . | 3+b7+9 ~ . . ' . 3+b7+9 . 3+b7+9 ' 3+5+b7+9 ~ . . ' . 3+b7+9 3+b7+9 . | 3+b7+9 ~ . . ' . 3+b7+9 . 3+b7+9 ' 3+5+b7+9 ~ . . ' . 3+b7+9 3+b7+9 . | 3+b7+9 ~ . . ' . 3+b7+9 . 3+b7+9 ' 3+5+b7+9 ~ . . ' 5+8+9 . 3+b7+9 . | 3+7+9 ~ . . ' . 3+7+9 . 3+7+9 ' 3+5+7+9 ~ . . ' . 3+7+9 3+7+9 . | 3+7+9 ~ . . ' . 3+7+9 . 3+7+9 ' 3+5+7+9 ~ . . ' . 3+7+9 3+7+9 . | 3+b7+9 ~ . . ' . 3+b7+9 . 3+b7+9 ' 3+5+b7+9 ~ . . ' . 3+b7+9 3+b7+9 . | 3+b7+9 ~ . . ' . 3+b7+9 . 3+b7+9 ' 3+5+b7+9 . 3+b7+9 . ' 5+8+9 . 3+b7+9 . |
keysRHVel: 9 . . . ' . 7 . 7 ' 9 . . . ' . 7 8 . | 9 . . . ' . 7 . 7 ' 9 . . . ' . 7 8 . | 9 . . . ' . 7 . 7 ' 9 . . . ' . 7 8 . | 9 . . . ' . 7 . 7 ' 9 . . . ' 9 . 8 . | 9 . . . ' . 7 . 7 ' 9 . . . ' . 7 8 . | 9 . . . ' . 7 . 7 ' 9 . . . ' . 7 8 . | 9 . . . ' . 7 . 7 ' 9 . . . ' . 7 8 . | 9 . . . ' . 7 . 7 ' 9 . 8 . ' 9 . 8 . |```
Chorus lifts over verse with left-hand octaves, more clusters and a higher top voice; bar 3 moves the 'e' of 2 to a 9th and adds a cluster on the '&' of 3, bar 4 pushes a 9th and a 7th cluster in the last beat, bar 7 moves the '&' of 2 to a 9th and adds a cluster on the 'a' of 3, and bar 8 slides through a four-note cluster and two more. The b3 is a deliberate blue note against the major or dominant chord.

## 8. contemporary-rnb

```pattern
style: contemporary-rnb
card: Soul-RnB/Keys/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-88
register: MIDI 36..84
keysLH[open5]   : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 7 . . . ' . . . . ' . . . . ' . . . . |
keysRH[cluster] : | 3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ 3+5+9 ~ ' ~ ~ ~ ~ |
keysRHVel       : | 8 . . . ' . . . . ' . . 7 . ' . . . . |
```
Contemporary anchor: a held open fifth in the left hand and one add9 cluster on 1 and the '&' of 3, both left to ring. Two attacks per bar and a lot of air.

```pattern
style: contemporary-rnb
card: Soul-RnB/Keys/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-88
register: MIDI 36..84
keysLH[open5]   : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 7 . . . ' . . . . ' . . . . ' . . . . |
keysRH[cluster] : | 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ 5+8+9 ~ ' ~ ~ ~ ~ |
keysRHVel       : | 8 . . . ' . . . . ' . . 7 . ' . . . . |
```
Varies verseCell1 in 2 steps: the first cluster moves to a sus voicing and the second to a second inversion.

```pattern
style: contemporary-rnb
card: Soul-RnB/Keys/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-88
register: MIDI 36..84
keysLH[open5]   : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[cluster] : | 3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+9 ~ ~ ~ ' 5+8+9 ~ ~ ~ |
keysRHVel       : | 8 . . . ' . . . . ' 8 . . . ' 8 . . . |
```
Holds the fifth through beat 2, then swells through two open clusters in beats 3 and 4.
