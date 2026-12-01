# Funk / Keys: Pattern Figures

Structure-only idiomatic keyboard figures for all seven Funk styles. Timing and velocity feel come from recorded performances (see `_datasets/`).

## 1. 70s-funk (Kantus id: `funkClav`)

```pattern
style: funkClav
card: Funk/Keys/70s-funk
genre: Funk
subgenre: 70s-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 40..84
keysLH[open5] : | R+5 . . . ' . . . . ' R+5 . . . ' . . . . |
keysLHVel     : | 8 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[cluster]: | R+b7+9 . R+b7+9 . ' . . R+b7+9 . ' . . R+b7+9 . ' . R+b7+9 . . |
keysRHVel     : | 9 . 6 . ' . . 7 . ' . . 6 . ' . 6 . . |
```
Clavinet anchor: left hand root-fifth on the One and beat 3; right hand root-flat7-ninth stabs on the One, the 'and' of 1, the 'and' of 2, the 'and' of 3 and the 'e' of 4, all short and dry.

```pattern
style: funkClav
card: Funk/Keys/70s-funk
genre: Funk
subgenre: 70s-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 40..84
keysLH[open5] : | R+5 . . . ' . . . . ' R+5 . . . ' . . . . |
keysLHVel     : | 8 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[cluster]: | R+b7+9 . R+3+b7 . ' . . R+b7+9 . ' . . R+b7+9 . ' . R+b7+13 . . |
keysRHVel     : | 9 . 6 . ' . . 7 . ' . . 6 . ' . 6 . . |
```
Varies verseCell1 in 2 steps: the 'and' of 1 becomes a root-third-flat7 cluster and the 'e'-of-4 stab opens to a thirteenth.

```pattern
style: funkClav
card: Funk/Keys/70s-funk
genre: Funk
subgenre: 70s-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 40..84
keysLH[open5] : | R+5 . . . ' . . . . ' R+5 . . . ' . . . . |
keysLHVel     : | 8 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[cluster]: | R+b7+9 . R+b7+9 . ' . . R+b7+9 . ' R+b7+9 . R+b7+9 . ' R+b7+13 . R+3+b7 . |
keysRHVel     : | 9 . 6 . ' . . 7 . ' 7 . 6 . ' 7 . 8 . |
```
Keeps the comp in beats 1 and 2, then turns in the last 2 beats with a cluster, a thirteenth colour, a third-flat7 cluster and a chromatic lift into the next section.

```pattern
style: funkClav
card: Funk/Keys/70s-funk
genre: Funk
subgenre: 70s-funk
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | Em9 | Em9 | Em9 | Em9 | A13 | A13 | Em9 | B7#9 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
keysLH[open5] : | R+5 . . . ' . . . . ' R+5 . . . ' . . . . | R+5 . . . ' . . . . ' R+5 . . . ' . . . . | R+5 . . . ' . . . . ' R+5 . . . ' . . . . | R+5 . . . ' . . . . ' R+5 . . . ' . . . . | R+5 . . . ' . . . . ' R+5 . . . ' . . . . | R+5 . . . ' . . . . ' R+5 . . . ' . . . . | R+5 . . . ' . . . . ' R+5 . . . ' . . . . | R+5 . . . ' . . . . ' R+5 . . . ' . . . . |
keysLHVel     : | 8 . . . ' . . . . ' 6 . . . ' . . . . | 8 . . . ' . . . . ' 6 . . . ' . . . . | 8 . . . ' . . . . ' 6 . . . ' . . . . | 8 . . . ' . . . . ' 6 . . . ' . . . . | 8 . . . ' . . . . ' 6 . . . ' . . . . | 8 . . . ' . . . . ' 6 . . . ' . . . . | 8 . . . ' . . . . ' 6 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[cluster]: | R+b7+9 . R+b7+9 . ' . . R+b7+9 . ' . . R+b7+9 . ' . R+b7+9 . . | R+b7+9 . R+b7+9 . ' . . R+b7+9 . ' . . R+b7+9 . ' . R+b7+9 . . | R+b7+9 . R+b7+9 . ' . R+b7+9 R+b7+9 . ' . . R+b7+13 . ' . R+b7+9 . . | R+b7+9 . R+b7+9 . ' . . R+b7+9 . ' . . R+b7+9 . ' R+b7+9 R+3+b7 R+b7+9 R+b7+13 | R+b7+9 . R+b7+9 . ' . . R+b7+9 . ' . . R+b7+9 . ' . R+b7+9 . . | R+b7+9 . R+b7+9 . ' . . R+b7+9 . ' . . R+b7+9 . ' . R+b7+9 . . | R+b7+9 . R+b7+9 . ' R+b7+9 . R+b7+9 . ' . . R+b7+9 . ' . R+b7+9 . R+b7+9 | R+b7+9 . R+b7+9 . ' . . R+b7+9 . ' R+b7+9 R+3+b7 R+b7+9 R+b7+13 ' R+3+b7 R+b7+9 R+b7+9 R+b7+13 |
keysRHVel     : | 9 . 6 . ' . . 7 . ' . . 6 . ' . 6 . . | 9 . 6 . ' . . 7 . ' . . 6 . ' . 6 . . | 9 . 6 . ' . 6 7 . ' . . 6 . ' . 6 . . | 9 . 6 . ' . . 7 . ' . . 6 . ' 7 6 7 8 | 9 . 6 . ' . . 7 . ' . . 6 . ' . 6 . . | 9 . 6 . ' . . 7 . ' . . 6 . ' . 6 . . | 9 . 6 . ' 6 . 7 . ' . . 6 . ' . 6 . 6 | 9 . 6 . ' . . 7 . ' 8 6 6 7 ' 7 6 8 9 |```
Bars 1, 2, 5 and 6 are the identical anchor; bar 3 adds a stab on the 'e' of 2 and a thirteenth on the 'and' of 3 (2 steps); bar 4 fills its last beat with four clusters (4 steps); bar 7 adds a stab on beat 2 and a cluster on the 'a' of 4 (2 steps); bar 8 climbs from beat 3 through the 'a' of 4 with six clusters and a stronger left hand (6 steps) into the chorus.

```pattern
style: funkClav
card: Funk/Keys/70s-funk
genre: Funk
subgenre: 70s-funk
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | Em9 | A13 | Em9 | A13 | Em9 | A13 | B7#9 | B7#9 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..84
keysLH[open5] : | R+5 . . . ' . . . . ' R+5 . . . ' . . . . | R+5 . . . ' . . . . ' R+5 . . . ' . . . . | R+5 . . . ' . . . . ' R+5 . . . ' . . . . | R+5 . . . ' . . . . ' R+5 . . . ' . . . . | R+5 . . . ' . . . . ' R+5 . . . ' . . . . | R+5 . . . ' . . . . ' R+5 . . . ' . . . . | R+5 . . . ' . . . . ' R+5 . . . ' . . . . | R+5 . . . ' . . . . ' R+5 . . . ' . . . . |
keysLHVel     : | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[cluster]: | R+b7+9 R+3+b7 . . ' R+b7+9 . R+b7+13 . ' R+b7+9 . R+3+b7 . ' . R+b7+9 . . | R+b7+9 R+3+b7 . . ' R+b7+9 . R+b7+13 . ' R+b7+9 . R+3+b7 . ' . R+b7+9 . . | R+b7+9 R+3+b7 . . ' R+b7+9 . R+b7+9 . ' R+b7+9 . R+3+b7 . ' . R+b7+13 . . | R+b7+9 R+3+b7 . . ' R+b7+9 . R+b7+13 . ' R+b7+9 . R+3+b7 . ' R+b7+9 R+3+b7 R+b7+13 R+b7+9 | R+b7+9 R+3+b7 . . ' R+b7+9 . R+b7+13 . ' R+b7+9 . R+3+b7 . ' . R+b7+9 . . | R+b7+9 R+3+b7 . . ' R+b7+9 . R+b7+13 . ' R+b7+9 . R+3+b7 . ' . R+b7+9 . . | R+b7+9 R+3+b7 . R+b7+9 ' R+b7+9 . R+b7+13 . ' R+b7+9 . R+3+b7 R+b7+13 ' . R+b7+9 . . | R+b7+9 R+3+b7 . . ' R+b7+9 . R+b7+13 . ' R+b7+9 R+3+b7 R+3+b7 R+b7+13 ' R+3+b7 R+b7+9 R+b7+9 R+b7+13 |
keysRHVel     : | 9 6 . . ' 7 . 6 . ' 8 . 7 . ' . 7 . . | 9 6 . . ' 7 . 6 . ' 8 . 7 . ' . 7 . . | 9 6 . . ' 7 . 7 . ' 8 . 7 . ' . 7 . . | 9 6 . . ' 7 . 6 . ' 8 . 7 . ' 8 7 8 9 | 9 6 . . ' 7 . 6 . ' 8 . 7 . ' . 7 . . | 9 6 . . ' 7 . 6 . ' 8 . 7 . ' . 7 . . | 9 6 . 6 ' 7 . 6 . ' 8 . 7 7 ' . 7 . . | 9 6 . . ' 7 . 6 . ' 8 7 7 7 ' 7 7 8 9 |```
Chorus lifts over verse8 with 16th-note comping, higher clusters and a left-hand push on beat 3; bar 3 moves the stab on the 'and' of 2 and the 'e' of 4 (2 steps); bar 4 fills its last beat (4 steps); bar 7 adds a cluster on the 'a' of 1 and a thirteenth on the 'a' of 3 (2 steps); bar 8 climbs through five clusters (5 steps) into the next section.


## 2. p-funk

```pattern
style: p-funk
card: Funk/Keys/p-funk
genre: Funk
subgenre: p-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-110
register: MIDI 40..84
keysLH[shell] : | R+b7 . . . ' . . . . ' R+b7 . . . ' . . . . |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[cluster]: | R+b7+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7+9 ~ ~ ~ ' ~ R+b7+13 . R+b7+9 |
keysRHVel     : | 7 . . . ' . . . . ' 6 . . . ' . 6 . 5 |
```
Organ or clavinet anchor: left-hand root-flat7 shell held for the bar; right-hand root-flat7-ninth cluster held for beats 1-2, with short answers on the 'e' and 'a' of 4.

```pattern
style: p-funk
card: Funk/Keys/p-funk
genre: Funk
subgenre: p-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-110
register: MIDI 40..84
keysLH[shell] : | R+b7 . . . ' . . . . ' R+b7 . . . ' . . . . |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[cluster]: | R+b7+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7+9 ~ ~ ~ ' ~ R+3+b7 . R+b7+13 |
keysRHVel     : | 7 . . . ' . . . . ' 6 . . . ' . 6 . 5 |
```
Varies verseCell1 in 2 steps: the answer on the 'e' of 4 becomes a root-third-flat7 cluster and the final stab on the 'a' of 4 opens to a thirteenth.

```pattern
style: p-funk
card: Funk/Keys/p-funk
genre: Funk
subgenre: p-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-110
register: MIDI 40..84
keysLH[shell] : | R+b7 . . . ' . . . . ' R+b7 . . . ' . . . . |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[cluster]: | R+b7+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7+9 . R+b7+9 . ' R+b7+13 . R+3+b7 . |
keysRHVel     : | 7 . . . ' . . . . ' 7 . 6 . ' 7 . 8 . |
```
Keeps the comp in beats 1 and 2, then turns in the last 2 beats with a cluster, a thirteenth colour, a third-flat7 cluster and a chromatic lift into the next section.


## 3. minneapolis-funk

```pattern
style: minneapolis-funk
card: Funk/Keys/minneapolis-funk
genre: Funk
subgenre: minneapolis-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 40..84
keysLH[unison+12]: | R+8 . . . ' . . . . ' R+8 . . . ' . . . . |
keysLHVel     : | 8 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | R+3+5 . R+3+5 . ' . . R+3+5 . ' . R+3+5 . . ' R+3+5 . . . |
keysRHVel     : | 9 . 6 . ' . . 7 . ' . 6 . . ' 8 . . . |
```
Clipped Minneapolis anchor: left-hand octave on the One and beat 3; right-hand triads on the One, the 'and' of 1, the 'and' of 2, the 'e' of 3 and beat 4.

```pattern
style: minneapolis-funk
card: Funk/Keys/minneapolis-funk
genre: Funk
subgenre: minneapolis-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 40..84
keysLH[unison+12]: | R+8 . . . ' . . . . ' R+8 . . . ' . . . . |
keysLHVel     : | 8 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | R+3+5 . 3+5+8 . ' . . R+3+5 . ' . R+3+5 . . ' R+3+5 . R+3+5 . |
keysRHVel     : | 9 . 6 . ' . . 7 . ' . 6 . . ' 8 . 7 . |
```
Varies verseCell1 in 2 steps: the 'and' of 1 flips to a first-inversion triad and a higher triad answers on the 'and' of 4.

```pattern
style: minneapolis-funk
card: Funk/Keys/minneapolis-funk
genre: Funk
subgenre: minneapolis-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 40..84
keysLH[unison+12]: | R+8 . . . ' . . . . ' R+8 . . . ' . . . . |
keysLHVel     : | 8 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad] : | R+3+5 . R+3+5 . ' . . R+3+5 . ' R+3+5 . 3+5+8 . ' R+3+5 . 3+5+8 . |
keysRHVel     : | 9 . 6 . ' . . 7 . ' 7 . 6 . ' 7 . 8 . |
```
Keeps the comp in beats 1 and 2, then turns in the last 2 beats with two triad stabs and a first-inversion lift into the next section.


## 4. funk-rock

```pattern
style: funk-rock
card: Funk/Keys/funk-rock
genre: Funk
subgenre: funk-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-126
register: MIDI 40..84
keysLH[open5] : | R+5 . . . ' . . . . ' R+5 . . . ' . . . . |
keysLHVel     : | 8 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad] : | R+3+5 . . . ' R+3+5 . R+3+5 . ' R+3+5 . . . ' R+3+5 . . . |
keysRHVel     : | 9 . . . ' 8 . 6 . ' 8 . . . ' 8 . . . |
```
Funk-rock anchor: left-hand root-fifth on the One and beat 3; right-hand triads on the One, beat 2, the 'and' of 2, beat 3 and beat 4.

```pattern
style: funk-rock
card: Funk/Keys/funk-rock
genre: Funk
subgenre: funk-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-126
register: MIDI 40..84
keysLH[open5] : | R+5 . . . ' . . . . ' R+5 . . . ' . . . . |
keysLHVel     : | 8 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad] : | R+3+5 . . . ' R+3+5 . 3+5+8 . ' R+3+5 . . . ' R+3+5 . R+3+5 . |
keysRHVel     : | 9 . . . ' 8 . 6 . ' 8 . . . ' 8 . 8 . |
```
Varies verseCell1 in 2 steps: the 'and' of 2 flips to a first-inversion triad and a new stab lands on the 'and' of 4.

```pattern
style: funk-rock
card: Funk/Keys/funk-rock
genre: Funk
subgenre: funk-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-126
register: MIDI 40..84
keysLH[open5] : | R+5 . . . ' . . . . ' R+5 . . . ' . . . . |
keysLHVel     : | 8 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad] : | R+3+5 . . . ' R+3+5 . R+3+5 . ' R+3+5 . 3+5+8 . ' R+3+5 . 3+5+8 . |
keysRHVel     : | 9 . . . ' 8 . 6 . ' 7 . 6 . ' 7 . 8 . |
```
Keeps the comp in beats 1 and 2, then turns in the last 2 beats with two triad stabs and a first-inversion lift into the next section.


## 5. go-go

```pattern
style: go-go
card: Funk/Keys/go-go
genre: Funk
subgenre: go-go
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 94-106
register: MIDI 40..84
keysLH[shell] : | R+b7 . . . . . ' . . . . . . ' R+b7 . . . . . ' . . . . . . |
keysLHVel     : | 7 . . . . . ' . . . . . . ' 6 . . . . . ' . . . . . . |
keysRH[cluster]: | . . R+b7+9 . . . ' . . . R+b7+9 . . ' . . R+b7+9 . . . ' . . . R+b7+9 . . |
keysRHVel     : | . . 8 . . . ' . . . 6 . . ' . . 7 . . . ' . . . 6 . . |
```
Swung go-go anchor: left-hand root-flat7 shell on the One and beat 3; right-hand root-flat7-ninth clusters on the swung offbeats of beats 1, 2, 3 and 4.

```pattern
style: go-go
card: Funk/Keys/go-go
genre: Funk
subgenre: go-go
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 94-106
register: MIDI 40..84
keysLH[shell] : | R+b7 . . . . . ' . . . . . . ' R+b7 . . . . . ' . . . . . . |
keysLHVel     : | 7 . . . . . ' . . . . . . ' 6 . . . . . ' . . . . . . |
keysRH[cluster]: | . . R+3+b7 . . . ' . . . R+b7+9 . . ' . . R+b7+9 . . . ' . . . R+b7+9 . R+b7+13 |
keysRHVel     : | . . 8 . . . ' . . . 6 . . ' . . 7 . . . ' . . . 6 . 7 |
```
Varies verseCell1 in 2 steps: the first stab becomes a root-third-flat7 cluster and a thirteenth answers on the final swung 16th.

```pattern
style: go-go
card: Funk/Keys/go-go
genre: Funk
subgenre: go-go
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 94-106
register: MIDI 40..84
keysLH[shell] : | R+b7 . . . . . ' . . . . . . ' R+b7 . . . . . ' . . . . . . |
keysLHVel     : | 7 . . . . . ' . . . . . . ' 6 . . . . . ' . . . . . . |
keysRH[cluster]: | . . R+b7+9 . . . ' . . . R+b7+9 . . ' R+b7+9 . . R+3+b7 . . ' R+b7+9 . . R+b7+13 . R+b7+9 |
keysRHVel     : | . . 8 . . . ' . . . 6 . . ' 7 . . 6 . . ' 7 . . 6 . 8 |
```
Keeps the comp in beats 1 and 2, then turns in the last 2 beats with a cluster, a thirteenth colour, a third-flat7 cluster and a chromatic lift into the next section.


## 6. jazz-funk (Kantus id: `rhodesGroove`)

```pattern
style: rhodesGroove
card: Funk/Keys/jazz-funk
genre: Funk
subgenre: jazz-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-116
register: MIDI 40..84
keysLH[shell] : | R+b7 . . . ' . . . . ' R+b7 . . . ' . . . . |
keysLHVel     : | 7 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[cluster]: | R+b7+9+3 . R+b7+9+3 . ' . . R+5+9+b7 . ' . . R+b7+9+3 . ' . R+5+9+b7 . . |
keysRHVel     : | 7 . 5 . ' . . 6 . ' . . 6 . ' . 6 . . |
```
Rhodes anchor: left-hand root-flat7 shell on the One and beat 3; right-hand four-note root-flat7-ninth-third voicings on the One, the 'and' of 1, the 'and' of 2, the 'and' of 3 and the 'e' of 4.

```pattern
style: rhodesGroove
card: Funk/Keys/jazz-funk
genre: Funk
subgenre: jazz-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-116
register: MIDI 40..84
keysLH[shell] : | R+b7 . . . ' . . . . ' R+b7 . . . ' . . . . |
keysLHVel     : | 7 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[cluster]: | R+b7+9+3 . R+b7+9+3 . ' . . R+b7+13+3 . ' . . R+b7+9+3 . ' . R+5+9+b7 . R+5+9+b7 |
keysRHVel     : | 7 . 5 . ' . . 6 . ' . . 6 . ' . 6 . 6 |
```
Varies verseCell1 in 2 steps: the voicing on the 'and' of 2 adds a thirteenth and a new four-note cluster lands on the 'a' of 4.

```pattern
style: rhodesGroove
card: Funk/Keys/jazz-funk
genre: Funk
subgenre: jazz-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-116
register: MIDI 40..84
keysLH[shell] : | R+b7 . . . ' . . . . ' R+b7 . . . ' . . . . |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[cluster]: | R+b7+9+3 . R+b7+9+3 . ' . . R+5+9+b7 . ' R+b7+9 . R+b7+9 . ' R+b7+13 . R+3+b7 . |
keysRHVel     : | 7 . 5 . ' . . 6 . ' 7 . 6 . ' 7 . 8 . |
```
Keeps the comp in beats 1 and 2, then turns in the last 2 beats with a cluster, a thirteenth colour, a third-flat7 cluster and a chromatic lift into the next section.

```pattern
style: rhodesGroove
card: Funk/Keys/jazz-funk
genre: Funk
subgenre: jazz-funk
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-116
progression: | Em9 | Em9 | Em9 | Em9 | A13 | A13 | Em9 | B7#9 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..88
keysLH[shell] : | R+b7 . . . ' . . . . ' R+b7 . . . ' . . . . | R+b7 . . . ' . . . . ' R+b7 . . . ' . . . . | R+b7 . . . ' . . . . ' R+b7 . . . ' . . . . | R+b7 . . . ' . . . . ' R+b7 . . . ' . . . . | R+b7 . . . ' . . . . ' R+b7 . . . ' . . . . | R+b7 . . . ' . . . . ' R+b7 . . . ' . . . . | R+b7 . . . ' . . . . ' R+b7 . . . ' . . . . | R+b7 . . . ' . . . . ' R+b7 . . . ' . . . . |
keysLHVel     : | 7 . . . ' . . . . ' 5 . . . ' . . . . | 7 . . . ' . . . . ' 5 . . . ' . . . . | 7 . . . ' . . . . ' 5 . . . ' . . . . | 7 . . . ' . . . . ' 5 . . . ' . . . . | 7 . . . ' . . . . ' 5 . . . ' . . . . | 7 . . . ' . . . . ' 5 . . . ' . . . . | 7 . . . ' . . . . ' 5 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[cluster]: | R+b7+9+3 . R+b7+9+3 . ' . . R+5+9+b7 . ' . . R+b7+9+3 . ' . R+5+9+b7 . . | R+b7+9+3 . R+b7+9+3 . ' . . R+5+9+b7 . ' . . R+b7+9+3 . ' . R+5+9+b7 . . | R+b7+9+3 . R+b7+9+3 . ' . R+b7+9+3 R+5+9+b7 . ' . . R+b7+9+3 R+b7+13+3 ' . R+5+9+b7 . . | R+b7+9+3 . R+b7+9+3 . ' . . R+5+9+b7 . ' . . R+b7+9+3 . ' R+b7+9+3 R+5+9+b7 R+b7+13+3 R+b7+9+3 | R+b7+9+3 . R+b7+9+3 . ' . . R+5+9+b7 . ' . . R+b7+9+3 . ' . R+5+9+b7 . . | R+b7+9+3 . R+b7+9+3 . ' . . R+5+9+b7 . ' . . R+b7+9+3 . ' . R+5+9+b7 . . | R+b7+9+3 . R+b7+9+3 . ' . . R+5+9+b7 R+b7+9+3 ' . . R+b7+9+3 . ' . R+5+9+b7 . R+5+9+b7 | R+b7+9+3 . R+b7+9+3 . ' . . R+5+9+b7 . ' R+b7+9+3 R+b7+13+3 R+b7+9+3 R+b7+9+3 ' R+5+9+b7 R+5+9+b7 R+b7+13+3 R+b7+9+3 |
keysRHVel     : | 7 . 5 . ' . . 6 . ' . . 6 . ' . 6 . . | 7 . 5 . ' . . 6 . ' . . 6 . ' . 6 . . | 7 . 5 . ' . 5 6 . ' . . 6 6 ' . 6 . . | 7 . 5 . ' . . 6 . ' . . 6 . ' 7 6 7 8 | 7 . 5 . ' . . 6 . ' . . 6 . ' . 6 . . | 7 . 5 . ' . . 6 . ' . . 6 . ' . 6 . . | 7 . 5 . ' . . 6 6 ' . . 6 . ' . 6 . 6 | 7 . 5 . ' . . 6 . ' 7 6 6 7 ' 7 6 8 9 |```
Bars 1, 2, 5 and 6 are the identical anchor; bar 3 adds a cluster on the 'e' of 2 and a thirteenth on the 'a' of 3 (2 steps); bar 4 adds three voicings in its last beat (3 steps); bar 7 adds a cluster on the 'a' of 2 and a thirteenth on the 'a' of 4 (2 steps); bar 8 climbs from beat 3 through the 'a' of 4 with six voicings and a stronger left hand (6 steps) into the chorus.

```pattern
style: rhodesGroove
card: Funk/Keys/jazz-funk
genre: Funk
subgenre: jazz-funk
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-116
progression: | Em9 | A13 | Em9 | A13 | Em9 | A13 | B7#9 | B7#9 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..88
keysLH[shell] : | R+b7 . . . ' . . . . ' R+b7 . . . ' . . . . | R+b7 . . . ' . . . . ' R+b7 . . . ' . . . . | R+b7 . . . ' . . . . ' R+b7 . . . ' . . . . | R+b7 . . . ' . . . . ' R+b7 . . . ' . . . . | R+b7 . . . ' . . . . ' R+b7 . . . ' . . . . | R+b7 . . . ' . . . . ' R+b7 . . . ' . . . . | R+b7 . . . ' . . . . ' R+b7 . . . ' . . . . | R+b7 . . . ' . . . . ' R+b7 . . . ' . . . . |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[cluster]: | R+b7+9+3 . R+b7+9+3 . ' . R+5+9+b7 . R+b7+9+3 ' . R+5+9+b7 . R+b7+9+3 ' . R+5+9+b7 . . | R+b7+9+3 . R+b7+9+3 . ' . R+5+9+b7 . R+b7+9+3 ' . R+5+9+b7 . R+b7+9+3 ' . R+5+9+b7 . . | R+b7+9+3 . R+b7+9+3 . ' . R+b7+13+3 . R+b7+9+3 ' . R+5+9+b7 . R+b7+13+3 ' . R+5+9+b7 . . | R+b7+9+3 . R+b7+9+3 . ' . R+5+9+b7 . R+b7+9+3 ' . R+5+9+b7 . R+b7+9+3 ' R+b7+9+3 R+b7+13+3 R+5+9+b7 R+b7+9+3 | R+b7+9+3 . R+b7+9+3 . ' . R+5+9+b7 . R+b7+9+3 ' . R+5+9+b7 . R+b7+9+3 ' . R+5+9+b7 . . | R+b7+9+3 . R+b7+9+3 . ' . R+5+9+b7 . R+b7+9+3 ' . R+5+9+b7 . R+b7+9+3 ' . R+5+9+b7 . . | R+b7+9+3 . R+b7+9+3 . ' . R+5+9+b7 . R+b7+13+3 ' . R+5+9+b7 . R+b7+9+3 ' . R+5+9+b7 . R+5+9+b7 | R+b7+9+3 . R+b7+9+3 . ' . R+5+9+b7 . R+b7+9+3 ' R+b7+9+3 R+b7+13+3 . R+b7+9+3 ' R+5+9+b7 R+5+9+b7 R+b7+13+3 R+b7+9+3 |
keysRHVel     : | 8 . 6 . ' . 6 . 6 ' . 6 . 6 ' . 7 . . | 8 . 6 . ' . 6 . 6 ' . 6 . 6 ' . 7 . . | 8 . 6 . ' . 6 . 6 ' . 6 . 6 ' . 7 . . | 8 . 6 . ' . 6 . 6 ' . 6 . 6 ' 8 7 8 9 | 8 . 6 . ' . 6 . 6 ' . 6 . 6 ' . 7 . . | 8 . 6 . ' . 6 . 6 ' . 6 . 6 ' . 7 . . | 8 . 6 . ' . 6 . 6 ' . 6 . 6 ' . 7 . 7 | 8 . 6 . ' . 6 . 6 ' 8 7 . 8 ' 8 7 8 9 |```
Chorus lifts over verse8 with denser 16th comping, higher voicings and a stronger left hand; bar 3 adds a thirteenth on the 'e' of 2 and a cluster on the 'a' of 3 (2 steps); bar 4 fills its last beat (4 steps); bar 7 adds a cluster on the 'a' of 2 and a thirteenth on the 'a' of 4 (2 steps); bar 8 climbs through five voicings (5 steps) into the next section.


## 7. boogie

```pattern
style: boogie
card: Funk/Keys/boogie
genre: Funk
subgenre: boogie
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-118
register: MIDI 40..84
keysLH[unison+12]: | R+8 . . . ' . . . . ' R+8 . . . ' . . . . |
keysLHVel     : | 8 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad] : | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . |
keysRHVel     : | 9 . 7 . ' 7 . 6 . ' 8 . 7 . ' 7 . 6 . |
```
Boogie anchor: left-hand octave on the One and beat 3; right-hand triads on every 8th, short and bright.

```pattern
style: boogie
card: Funk/Keys/boogie
genre: Funk
subgenre: boogie
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-118
register: MIDI 40..84
keysLH[unison+12]: | R+8 . . . ' . . . . ' R+8 . . . ' . . . . |
keysLHVel     : | 8 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad] : | R+3+5 . R+3+5 . ' 3+5+8 . R+3+5 . ' R+3+5 . R+3+5 . ' 3+5+8 . R+3+5 . |
keysRHVel     : | 9 . 7 . ' 7 . 6 . ' 8 . 7 . ' 7 . 6 . |
```
Varies verseCell1 in 2 steps: the beat-2 and beat-4 stabs flip to a first-inversion triad.

```pattern
style: boogie
card: Funk/Keys/boogie
genre: Funk
subgenre: boogie
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-118
register: MIDI 40..84
keysLH[unison+12]: | R+8 . . . ' . . . . ' R+8 . . . ' . . . . |
keysLHVel     : | 8 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad] : | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . 3+5+8 . ' R+3+5 . 3+5+8 . |
keysRHVel     : | 9 . 7 . ' 7 . 6 . ' 7 . 6 . ' 7 . 8 . |
```
Keeps the comp in beats 1 and 2, then turns in the last 2 beats with two triad stabs and a first-inversion lift into the next section.

