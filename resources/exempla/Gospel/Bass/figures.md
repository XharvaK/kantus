# Gospel / Bass: Pattern Figures

Structure-only idiomatic bass figures for all six Gospel styles. No open dataset covers gospel bass (see `sources.md`); timing and velocity feel must come from recordings.

## 1. traditional-gospel (Kantus id: `gospel`)

```pattern
style: gospel
card: Gospel/Bass/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-84
register: MIDI 28..55
bass    : | R ~ . . ' 5 ~ . . ' R ~ . . ' A ~ . . |
bassVel : | 8 . . . ' 7 . . . ' 7 . . . ' 6 . . . |
```
Walking cell in quarter notes: root on 1, fifth on 2, root on 3, chromatic approach to the next chord on 4; the same cell is read against each bar's chord.

```pattern
style: gospel
card: Gospel/Bass/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-84
register: MIDI 28..55
bass    : | R ~ . . ' 3 ~ . . ' 8 ~ . . ' A ~ . . |
bassVel : | 8 . . . ' 6 . . . ' 7 . . . ' 6 . . . |
```
Varies verseCell1 in 2 steps: the second beat becomes the third of the chord and the third beat jumps to the octave.

```pattern
style: gospel
card: Gospel/Bass/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-84
register: MIDI 28..55
bass    : | R ~ . . ' 5 ~ . . ' 5 . b7 . ' A ~ . . |
bassVel : | 8 . . . ' 7 . . . ' 7 . 6 . ' 6 . . . |
```
Groove on beats 1 and 2 (root, fifth), then a 2-beat turnaround: fifth, flat seventh and a chromatic approach into the next section.

```pattern
style: gospel
card: Gospel/Bass/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
progression: | Eb | Cm7 | Fm7 | Bb7 | Eb | Ab | Eb | Bb7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..55
bass    : | R ~ . . ' 5 ~ . . ' R ~ . . ' A ~ . . | R ~ . . ' 5 ~ . . ' R ~ . . ' A ~ . . | R ~ . . ' 3 ~ . . ' 8 ~ . . ' A ~ . . | R ~ . . ' 5 ~ . . ' R ~ . . ' 5 . A . | R ~ . . ' 5 ~ . . ' R ~ . . ' A ~ . . | R ~ . . ' 5 ~ . . ' R ~ . . ' A ~ . . | R ~ . . ' 3 ~ . . ' R ~ . . ' A ~ . . | R ~ . . ' 5 ~ . . ' 5 ~ . . ' . 6 b7 A |
bassVel : | 8 . . . ' 7 . . . ' 7 . . . ' 6 . . . | 8 . . . ' 7 . . . ' 7 . . . ' 6 . . . | 8 . . . ' 6 . . . ' 8 . . . ' 6 . . . | 8 . . . ' 7 . . . ' 7 . . . ' 6 . 6 . | 8 . . . ' 7 . . . ' 7 . . . ' 6 . . . | 8 . . . ' 7 . . . ' 7 . . . ' 6 . . . | 8 . . . ' 6 . . . ' 7 . . . ' 6 . . . | 8 . . . ' 7 . . . ' 7 . . . ' . 5 6 7 |```
Bars 1, 2, 5 and 6 walk the anchor shape against each chord; bar 3 takes the third on beat 2 and the octave on beat 3 (2 steps); bar 4 adds a fifth-to-approach turnaround in its last beat; bar 7 takes the third on beat 2 (1 step); bar 8 walks 5-6-b7-A across the last 2 beats into the chorus.

```pattern
style: gospel
card: Gospel/Bass/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
progression: | Ab | Bb | Eb | Cm7 | Fm7 | Bb7 | Eb | Bb7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..55
bass    : | R . 8 . ' . . R . ' 5 . 8 . ' . x A . | R . 8 . ' . . R . ' 5 . 8 . ' . x A . | R . 8 . ' . . R . ' 5 . 8 5 ' . x A . | R . 8 . ' . . R . ' 5 . 8 . ' 5 . A . | R . 8 . ' . . R . ' 5 . 8 . ' . x A . | R . 8 . ' . . R . ' 5 . 8 . ' . x A . | R . 8 . ' . . 5 . ' 5 . 8 . ' . x A . | R . 8 . ' . . R . ' 5 ~ . . ' 6 b7 A . |
bassVel : | 9 . 7 . ' . . 6 . ' 8 . 7 . ' . 4 8 . | 9 . 7 . ' . . 6 . ' 8 . 7 . ' . 4 8 . | 9 . 7 . ' . . 6 . ' 8 . 7 6 ' . 4 8 . | 9 . 7 . ' . . 6 . ' 8 . 7 . ' 7 . 8 . | 9 . 7 . ' . . 6 . ' 8 . 7 . ' . 4 8 . | 9 . 7 . ' . . 6 . ' 8 . 7 . ' . 4 8 . | 9 . 7 . ' . . 6 . ' 8 . 7 . ' . 4 8 . | 9 . 7 . ' . . 6 . ' 8 . . . ' 6 7 9 . |```
Chorus lifts with 8th-note motion, an octave pop on the 'and' of 1 and a ghost note on the 'e' of 4; bar 3 adds a fifth on the 'a' of 3 (1 step); bar 4 adds a fifth on beat 4 and drops the ghost (2 steps); bar 7 moves the 'and' of 2 root to the fifth (1 step); bar 8 climbs 5-6-b7-A into the next section.

## 2. quartet

```pattern
style: quartet
card: Gospel/Bass/quartet
genre: Gospel
subgenre: quartet
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-112
register: MIDI 28..55
bass    : | R ~ . . ' . . . . ' 5 ~ . . ' . . 5 . |
bassVel : | 8 . . . ' . . . . ' 7 . . . ' . . 6 . |
```
Two-beat quartet bass: root on 1, fifth on 3, a soft fifth pickup on the last 'and' of the bar.

```pattern
style: quartet
card: Gospel/Bass/quartet
genre: Gospel
subgenre: quartet
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-112
register: MIDI 28..55
bass    : | R ~ . . ' 5 ~ . . ' 5 ~ . . ' . . A . |
bassVel : | 8 . . . ' 6 . . . ' 7 . . . ' . . 6 . |
```
Varies verseCell1 in 2 steps: adds a fifth on beat 2 and turns the last pickup into a chromatic approach.

```pattern
style: quartet
card: Gospel/Bass/quartet
genre: Gospel
subgenre: quartet
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-112
register: MIDI 28..55
bass    : | R ~ . . ' . . . . ' 5 . 6 . ' b7 . A . |
bassVel : | 8 . . . ' . . . . ' 7 . 6 . ' 6 . 7 . |
```
Groove on beats 1 and 2, then a 2-beat walk up 5-6-b7-A into the next section.

## 3. contemporary-gospel

```pattern
style: contemporary-gospel
card: Gospel/Bass/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 28..55
bass    : | R ~ . 8 ' . . x R ' 5 ~ . . ' . 8 . x |
bassVel : | 9 . . 7 ' . . 3 6 ' 8 . . . ' . 6 . 3 |
```
Contemporary gospel cell: root on 1, an octave on the 'a' of 1, a ghost on the 'a' of 2, a root push on the 'and' of 2, the fifth on 3 and an octave on the 'e' of 4, with a ghost before the bar line.

```pattern
style: contemporary-gospel
card: Gospel/Bass/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 28..55
bass    : | R ~ . 8 ' . . 5 R ' 5 ~ . . ' . b7 . x |
bassVel : | 9 . . 7 ' . . 4 6 ' 8 . . . ' . 6 . 3 |
```
Varies verseCell1 in 2 steps: fills the ghost on the 'a' of 2 with a fifth and drops the 'e' of 4 to the flat seventh.

```pattern
style: contemporary-gospel
card: Gospel/Bass/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 28..55
bass    : | R ~ . 8 ' . . x R ' 5 . 6 . ' b7 . A . |
bassVel : | 9 . . 7 ' . . 3 6 ' 8 . 6 . ' 7 . 8 . |
```
Keeps the syncopated cell on beats 1 and 2, then walks 5-6-b7-A across the last 2 beats.

## 4. praise-break

```pattern
style: praise-break
card: Gospel/Bass/praise-break
genre: Gospel
subgenre: praise-break
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-158
register: MIDI 28..55
bass    : | R . R . ' 5 . R . ' 8 . R . ' 5 . A . |
bassVel : | 9 . 7 . ' 8 . 7 . ' 9 . 7 . ' 8 . 7 . |
```
Driving shout bass in 8ths: root, root, fifth, root, octave, root, fifth, chromatic approach; the octave on beat 3 is the lift.

```pattern
style: praise-break
card: Gospel/Bass/praise-break
genre: Gospel
subgenre: praise-break
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-158
register: MIDI 28..55
bass    : | R . R . ' 3 . R . ' 8 . R . ' 5 . b7 . |
bassVel : | 9 . 7 . ' 7 . 7 . ' 9 . 7 . ' 8 . 7 . |
```
Varies verseCell1 in 2 steps: the fifth on beat 2 becomes the third, and the last approach becomes the flat seventh.

```pattern
style: praise-break
card: Gospel/Bass/praise-break
genre: Gospel
subgenre: praise-break
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-158
register: MIDI 28..55
bass    : | R . R . ' 5 . R . ' 8 . 5 . ' 6 . b7 . |
bassVel : | 9 . 7 . ' 8 . 7 . ' 9 . 7 . ' 8 . 8 . |
```
Drives through beats 1 and 2, then climbs 8-5-6-b7 across the last 2 beats into the stop.

## 5. gospel-shuffle

```pattern
style: gospel-shuffle
card: Gospel/Bass/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: verseCell1
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 84-112
register: MIDI 28..55
bass    : | R ~ . ' 5 ~ . ' R ~ . ' A ~ . |
bassVel : | 8 . . ' 7 . . ' 7 . . ' 6 . . |
```
12/8 walking cell: root on beat 1, fifth on beat 2, root on beat 3, chromatic approach on beat 4, each held across its triplet.

```pattern
style: gospel-shuffle
card: Gospel/Bass/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: verseCell2
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 84-112
register: MIDI 28..55
bass    : | R ~ . ' 5 ~ . ' 8 ~ . ' 6 ~ . |
bassVel : | 8 . . ' 7 . . ' 8 . . ' 6 . . |
```
Varies verseCell1 in 2 steps: beat 3 jumps to the octave and beat 4 becomes the sixth instead of the approach.

```pattern
style: gospel-shuffle
card: Gospel/Bass/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: turnaround
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 84-112
register: MIDI 28..55
bass    : | R ~ . ' 5 ~ . ' 8 ~ . ' 6 . A |
bassVel : | 8 . . ' 7 . . ' 8 . . ' 6 . 7 |
```
Groove on beats 1 and 2, then a triplet walk 8-6-A across the last 2 beats into the next section.

## 6. worship

```pattern
style: worship
card: Gospel/Bass/worship
genre: Gospel
subgenre: worship
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-74
register: MIDI 28..55
bass    : | R ~ . . ' . . . . ' 5 ~ . . ' . . . . |
bassVel : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
Whole-note worship bass: root on 1 and fifth on 3, held, no movement between.

```pattern
style: worship
card: Gospel/Bass/worship
genre: Gospel
subgenre: worship
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-74
register: MIDI 28..55
bass    : | R ~ . . ' . . . . ' R ~ . . ' 5 ~ . . |
bassVel : | 6 . . . ' . . . . ' 5 . . . ' 4 . . . |
```
Varies verseCell1 in 2 steps: the fifth on beat 3 becomes the root, and a soft fifth appears on beat 4.

```pattern
style: worship
card: Gospel/Bass/worship
genre: Gospel
subgenre: worship
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-74
register: MIDI 28..55
bass    : | R ~ . . ' . . . . ' 5 ~ . . ' 5 . A . |
bassVel : | 6 . . . ' . . . . ' 5 . . . ' 4 . 5 . |
```
Root on 1, fifth on 3, then a quiet fifth and chromatic approach in the last 2 beats into the bridge.
