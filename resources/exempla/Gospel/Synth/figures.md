# Gospel / Synth: Pattern Figures

Structure-only idiomatic synth figures for all six Gospel styles. No open dataset covers gospel synth (see `sources.md`); timing and velocity feel must come from recordings.

## 1. traditional-gospel

```pattern
style: traditional-gospel
card: Gospel/Synth/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-84
register: MIDI 45..88
synth[triad] : | R+3+5 ~ . . ' . . . . ' . . . . ' . . . . |
synthVel     : | 4 . . . ' . . . . ' . . . . ' . . . . |
```
Warm string or poly pad under the organ: one triad on the downbeat, held for the whole bar, low in the mix.

```pattern
style: traditional-gospel
card: Gospel/Synth/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-84
register: MIDI 45..88
synth[triad] : | 3+5+9 ~ . . ' . . . . ' R+3+5 ~ . . ' . . . . |
synthVel     : | 4 . . . ' . . . . ' 3 . . . ' . . . . |
```
Varies verseCell1 in 2 steps: opens on a ninth-colour voicing and adds a quiet re-attack on beat 3 to follow the chord change.

```pattern
style: traditional-gospel
card: Gospel/Synth/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-84
register: MIDI 45..88
synth[triad] : | R+3+5 ~ . . ' . . . . ' R+3+5 ~ . . ' 4+6+9 ~ . . |
synthVel     : | 4 . . . ' . . . . ' 3 . . . ' 4 . . . |
```
Holds the pad on beats 1 and 2, then swells to a fourth chord in the last 2 beats to lead into the next section.

```pattern
style: traditional-gospel
card: Gospel/Synth/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
progression: | Eb | Cm7 | Fm7 | Bb7 | Eb | Ab | Eb | Bb7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..88
synth[triad] : | R+3+5 ~ . . ' . . . . ' . . . . ' . . . . | R+3+5 ~ . . ' . . . . ' . . . . ' . . . . | R+3+5 ~ . . ' . . . . ' 3+5+9 ~ . . ' . . . . | R+3+5 ~ . . ' . . . . ' . . . . ' 4+6+9 ~ . . | R+3+5 ~ . . ' . . . . ' . . . . ' . . . . | R+3+5 ~ . . ' . . . . ' . . . . ' . . . . | R+3+5 ~ . . ' . . . . ' 3+5+9 ~ . . ' . . . . | R+3+5 ~ . . ' . . . . ' 3+5+9 ~ . . ' 4+6+9 . 5+b7+9 . |
synthVel     : | 4 . . . ' . . . . ' . . . . ' . . . . | 4 . . . ' . . . . ' . . . . ' . . . . | 4 . . . ' . . . . ' 4 . . . ' . . . . | 4 . . . ' . . . . ' . . . . ' 4 . . . | 4 . . . ' . . . . ' . . . . ' . . . . | 4 . . . ' . . . . ' . . . . ' . . . . | 4 . . . ' . . . . ' 4 . . . ' . . . . | 4 . . . ' . . . . ' 5 . . . ' 5 . 6 . |```
Bars 1, 2, 5 and 6 hold one quiet pad note per bar; bar 3 re-attacks on beat 3 with a ninth colour (1 step); bar 4 swells to a fourth chord in its last beat; bar 7 repeats the bar-3 re-attack; bar 8 climbs through the ninth and a fourth chord to a V7 stack into the chorus.

```pattern
style: traditional-gospel
card: Gospel/Synth/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
progression: | Ab | Bb | Eb | Cm7 | Fm7 | Bb7 | Eb | Bb7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..88
synth[cluster] : | R+3+b7+9 ~ . . ' . . . . ' 3+5+b7+9 ~ . . ' . . . . | R+3+b7+9 ~ . . ' . . . . ' 3+5+b7+9 ~ . . ' . . . . | R+3+b7+9 ~ . . ' . . . . ' 5+9+13 ~ . . ' . . . . | R+3+b7+9 ~ . . ' . . . . ' 3+5+b7+9 ~ . . ' 4+6+9 ~ . . | R+3+b7+9 ~ . . ' . . . . ' 3+5+b7+9 ~ . . ' . . . . | R+3+b7+9 ~ . . ' . . . . ' 3+5+b7+9 ~ . . ' . . . . | R+3+b7+9 ~ . . ' . . . . ' 3+5+b7+9 ~ . . ' 4+6+9 ~ . . | R+3+b7+9 ~ . . ' . . . . ' 3+5+b7+9 ~ . . ' 4+6+9 ~ 5+b7+9 ~ |
synthVel       : | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' 6 . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' 6 . . . | 6 . . . ' . . . . ' 6 . . . ' 7 . 8 . |```
Chorus lifts with a wider four-note pad on 1 and 3, doubled by the choir and the organ, and a small swell in the last bar; bar 3 opens the beat-3 chord to a 13th (1 step); bar 4 swells to a fourth chord in its last beat; bar 7 repeats that swell (1 step); bar 8 climbs to a V7 stack and fades into the next section.

## 2. quartet

```pattern
style: quartet
card: Gospel/Synth/quartet
genre: Gospel
subgenre: quartet
part: verseCell1
same_as: Gospel/Synth/traditional-gospel
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-112
register: MIDI 48..84
synth[triad] : | R+3+5 ~ . . ' . . . . ' . . . . ' . . . . |
synthVel     : | 3 . . . ' . . . . ' . . . . ' . . . . |```
Sparse string pad, often absent in quartet: one quiet triad per bar under the voices. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: quartet
card: Gospel/Synth/quartet
genre: Gospel
subgenre: quartet
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-112
register: MIDI 48..84
synth[triad] : | 3+5+9 ~ . . ' . . . . ' R+3+5 ~ . . ' . . . . |
synthVel     : | 3 . . . ' . . . . ' 3 . . . ' . . . . |
```
Varies verseCell1 in 2 steps: opens on a ninth colour and re-attacks on beat 3 with the plain triad.

```pattern
style: quartet
card: Gospel/Synth/quartet
genre: Gospel
subgenre: quartet
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-112
register: MIDI 48..84
synth[triad] : | R+3+5 ~ . . ' . . . . ' R+3+5 ~ . . ' 4+6+9 ~ . . |
synthVel     : | 3 . . . ' . . . . ' 3 . . . ' 4 . . . |
```
Holds the pad through beats 1 and 2, then moves to a fourth chord in the last 2 beats into the next verse.

## 3. contemporary-gospel

```pattern
style: contemporary-gospel
card: Gospel/Synth/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 45..88
synth[cluster] : | R+3+5 ~ . . ' . . . . ' 3+5+9 ~ . . ' . . . . |
synthVel       : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Warm pad under the Rhodes: a triad on 1 and a ninth colour on 3, both held, filling the space the organ leaves.

```pattern
style: contemporary-gospel
card: Gospel/Synth/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 45..88
synth[cluster] : | R+3+b7+9 ~ . . ' . . . . ' 5+9+13 ~ . . ' . . . . |
synthVel       : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
Varies verseCell1 in 2 steps: the beat-1 pad opens to a four-note dominant cluster and the beat-3 colour moves to a 13th voicing.

```pattern
style: contemporary-gospel
card: Gospel/Synth/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 45..88
synth[cluster] : | R+3+b7+9 ~ . . ' . . . . ' . . . . ' 4+6+9 . 5+b7+9 . |
synthVel       : | 5 . . . ' . . . . ' . . . . ' 6 . 6 . |
```
Holds the pad on beats 1 and 2, then moves to a fourth chord and a V7 stack across the last 2 beats.

## 4. praise-break

```pattern
style: praise-break
card: Gospel/Synth/praise-break
genre: Gospel
subgenre: praise-break
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-158
register: MIDI 45..88
synth[cluster] : | R+3+5 ~ . 3+5+9 ' . . R+3+5 . ' 3+5+9 ~ . R+3+5 ' . . 3+5+9 . |
synthVel       : | 8 . . 7 ' . . 8 . ' 9 . . 7 ' . . 8 . |
```
Brass-synth stabs doubling the organ shout: a triad on 1, the ninth on the 'a' of 1, and the same pair on 3 and the 'a' of 3, then a pickup on the last 'and'.

```pattern
style: praise-break
card: Gospel/Synth/praise-break
genre: Gospel
subgenre: praise-break
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-158
register: MIDI 45..88
synth[cluster] : | R+3+5 ~ . 3+5+9 ' . . 4+6+9 . ' 3+5+9 ~ . R+3+5 ' . . 5+b7+9 . |
synthVel       : | 8 . . 7 ' . . 7 . ' 9 . . 7 ' . . 8 . |
```
Varies verseCell1 in 2 steps: the second stab becomes a fourth chord and the last pickup becomes a V7 stack, pushing the shout into the next bar.

```pattern
style: praise-break
card: Gospel/Synth/praise-break
genre: Gospel
subgenre: praise-break
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-158
register: MIDI 45..88
synth[cluster] : | R+3+5 ~ . 3+5+9 ' . . R+3+5 . ' 3+5+9 . 4+6+9 . ' 5+b7+9 . 3+5+9 . |
synthVel       : | 8 . . 7 ' . . 8 . ' 8 . 7 . ' 8 . 8 . |
```
Keeps the stabs on beats 1 and 2, then climbs through a fourth chord and a V7 stack across the last 2 beats into the stop.

## 5. gospel-shuffle

```pattern
style: gospel-shuffle
card: Gospel/Synth/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: verseCell1
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 84-112
register: MIDI 45..88
synth[cluster] : | R+3+5 ~ . ' . . . ' 3+5+9 ~ . ' . . . |
synthVel       : | 4 . . ' . . . ' 4 . . ' . . . |
```
12/8 pad: a triad on beat 1 and a ninth colour on beat 3, both held across their triplets.

```pattern
style: gospel-shuffle
card: Gospel/Synth/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: verseCell2
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 84-112
register: MIDI 45..88
synth[cluster] : | R+3+b7+9 ~ . ' . . . ' 5+9+13 ~ . ' . . . |
synthVel       : | 4 . . ' . . . ' 4 . . ' . . . |
```
Varies verseCell1 in 2 steps: both pad notes open to four-note clusters, one dominant and one 13th, for the chorus lift.

```pattern
style: gospel-shuffle
card: Gospel/Synth/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: turnaround
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 84-112
register: MIDI 45..88
synth[cluster] : | R+3+5 ~ . ' . . . ' R+3+5 ~ . ' 4+6+9 . 5+b7+9 |
synthVel       : | 4 . . ' . . . ' 4 . . ' 5 . 5 |
```
Holds the pad on beats 1 and 2, then moves to a fourth chord and a V7 stack across the last 2 beats.

## 6. worship

```pattern
style: worship
card: Gospel/Synth/worship
genre: Gospel
subgenre: worship
part: verseCell1
same_as: Gospel/Synth/traditional-gospel
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-74
register: MIDI 45..88
synth[triad] : | R+3+5 ~ . . ' . . . . ' . . . . ' . . . . |
synthVel     : | 3 . . . ' . . . . ' . . . . ' . . . . |```
Ambient worship pad: one wide triad on the downbeat, held for the whole bar, long release and no movement. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: worship
card: Gospel/Synth/worship
genre: Gospel
subgenre: worship
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-74
register: MIDI 45..88
synth[triad] : | R+3+5 ~ . . ' . . . . ' 3+5+9 ~ . . ' . . . . |
synthVel     : | 3 . . . ' . . . . ' 3 . . . ' . . . . |
```
Varies verseCell1 in 1 step: adds a quiet ninth colour on beat 3 as the pad opens into the chorus.

```pattern
style: worship
card: Gospel/Synth/worship
genre: Gospel
subgenre: worship
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-74
register: MIDI 45..88
synth[cluster] : | R+3+5 ~ . . ' . . . . ' . . . . ' 4+6+9 ~ . . |
synthVel       : | 3 . . . ' . . . . ' . . . . ' 4 . . . |
```
Holds the pad through beats 1 to 3, then swells to a fourth chord in the last beat into the bridge.
