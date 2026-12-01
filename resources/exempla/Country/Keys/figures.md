# Country / Keys: Pattern Figures

Structure-only idiomatic keyboard figures for all ten Country styles. Real timing and velocity feel come from recorded performances (see `_datasets/`), never from these blocks.

## 1. country-two-beat

```pattern
style: country-two-beat
card: Country/Keys/country-two-beat
genre: Country
subgenre: country-two-beat
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-126
register: MIDI 36..79
keysLH[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]: | . . . . ' R+3+5 ~ ~ ~ ' . . . . ' R+3+5 ~ ~ ~ |
keysRHVel    : | . . . . ' 6 . . . ' . . . . ' 7 . . . |
```
The two-beat comp: left hand plays root on 1 and fifth on 3, right hand answers with a triad on 2 and 4, the classic boom-chuck.

```pattern
style: country-two-beat
card: Country/Keys/country-two-beat
genre: Country
subgenre: country-two-beat
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-126
register: MIDI 36..79
keysLH[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ A ~ |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . 6 . |
keysRH[triad]: | . . . . ' R+3+5 ~ ~ ~ ' . . . . ' 3+5+9 ~ ~ ~ |
keysRHVel    : | . . . . ' 6 . . . ' . . . . ' 6 . . . |
```
Varies verseCell1 in 2 steps: a right-hand add9 on beat 4 and a left-hand A pickup on the 'and' of 4.

```pattern
style: country-two-beat
card: Country/Keys/country-two-beat
genre: Country
subgenre: country-two-beat
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-126
register: MIDI 36..79
keysLH[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ 6 ' b7 ~ A ~ |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . 5 ' 6 . 7 . |
keysRH[triad]: | . . . . ' R+3+5 ~ ~ ~ ' . . . . ' R+3+5 ~ ~ ~ |
keysRHVel    : | . . . . ' 6 . . . ' . . . . ' 7 . . . |
```
Holds the boom-chuck through beat 2, then walks the left hand 5-6-b7-A in beats 3 and 4 while the right hand keeps the backbeat chords.

```pattern
style: country-two-beat
card: Country/Keys/country-two-beat
genre: Country
subgenre: country-two-beat
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-126
progression: | G | C | G | D | G | C | G | D7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..79
keysLH[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ A ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ 5 ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ 6 ~ ' b7 ~ A ~ |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . 6 . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . 5 . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . 5 . ' 6 . 7 . |
keysRH[triad]: | . . . . ' R+3+5 ~ ~ ~ ' . . . . ' R+3+5 ~ ~ ~ | . . . . ' R+3+5 ~ ~ ~ ' . . . . ' R+3+5 ~ ~ ~ | . . . . ' R+3+5 ~ ~ ~ ' 3+5+9 . . . ' R+3+5 ~ ~ ~ | . . . . ' R+3+5 ~ ~ ~ ' . . . . ' R+3+5 . R+3+5 . | . . . . ' R+3+5 ~ ~ ~ ' . . . . ' R+3+5 ~ ~ ~ | . . . . ' R+3+5 ~ ~ ~ ' . . . . ' R+3+5 ~ ~ ~ | . . . . ' R+3+5 ~ 3+5+9 ~ ' . . . . ' R+3+5 ~ ~ ~ | . . . . ' R+3+5 ~ ~ ~ ' . . . . ' R+3+5 . 3+5+9 . |
keysRHVel    : | . . . . ' 6 . . . ' . . . . ' 7 . . . | . . . . ' 6 . . . ' . . . . ' 7 . . . | . . . . ' 6 . . . ' 6 . . . ' 7 . . . | . . . . ' 6 . . . ' . . . . ' 6 . 6 . | . . . . ' 6 . . . ' . . . . ' 7 . . . | . . . . ' 6 . . . ' . . . . ' 7 . . . | . . . . ' 6 . 6 . ' . . . . ' 6 . . . | . . . . ' 6 . . . ' . . . . ' 7 . 7 . |```
Bars 1, 2, 5 and 6 are the bare boom-chuck; bar 3 adds an add9 right-hand answer on beat 3 (1 step); bar 4 doubles the right hand inside beat 4 and picks up with A; bar 7 adds a fifth in the left hand and a 9 on the 'and' of 2 (2 steps); bar 8 walks 5-6-b7-A with an add9 lift.

```pattern
style: country-two-beat
card: Country/Keys/country-two-beat
genre: Country
subgenre: country-two-beat
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-126
progression: | C | G | D | G | C | G | D7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..79
keysLH[open5]: | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8 ~ ~ ~ ' ~ ~ 5+8 ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8 ~ 5+8 ~ ' 5+8 ~ 5+8 ~ |
keysLHVel    : | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . 7 . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . 6 . ' 6 . 7 . |
keysRH[triad]: | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ 3+5+9 ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 . R+3+5 . | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ 3+5+9 ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 . 3+5+9 . |
keysRHVel    : | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 8 . 7 . ' 7 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 8 . 7 . | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 8 . 7 . ' 7 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 8 . 8 . |```
Lifts to open-fifth left-hand chords on every beat and a full right-hand triad on each beat, an octave bigger than the verse; bar 3 adds a 9 on the 'and' of 3 (1 step); bar 4 doubles the right hand in beat 4; bar 7 adds a 9 on the 'and' of 3 (1 step); bar 8 pushes the left-hand fifths while the right hand climbs.

## 2. train-beat

```pattern
style: train-beat
card: Country/Keys/train-beat
genre: Country
subgenre: train-beat
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-148
register: MIDI 36..79
keysLH[mono] : | R . . . ' 5 . . . ' R . . . ' 5 . . . |
keysLHVel    : | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . . |
keysRH[triad]: | . . . . ' R+3+5 ~ ~ ~ ' . . . . ' R+3+5 ~ ~ ~ |
keysRHVel    : | . . . . ' 6 . . . ' . . . . ' 6 . . . |
```
A train-beat piano: left hand on every quarter, right hand chucking on 2 and 4 with short triads that stay out of the snare's way.

```pattern
style: train-beat
card: Country/Keys/train-beat
genre: Country
subgenre: train-beat
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-148
register: MIDI 36..79
keysLH[mono] : | R . . . ' 5 . . . ' R . . . ' 5 . A . |
keysLHVel    : | 7 . . . ' 6 . . . ' 7 . . . ' 6 . 6 . |
keysRH[triad]: | . . . . ' R+3+5 ~ ~ ~ ' . . . . ' 3+5+9 ~ ~ ~ |
keysRHVel    : | . . . . ' 6 . . . ' . . . . ' 7 . . . |
```
Varies verseCell1 in 2 steps: a right-hand add9 on the last chuck and a left-hand A pickup.

```pattern
style: train-beat
card: Country/Keys/train-beat
genre: Country
subgenre: train-beat
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-148
register: MIDI 36..79
keysLH[mono] : | R . . . ' 5 . . . ' 5 . 6 . ' b7 . A . |
keysLHVel    : | 7 . . . ' 6 . . . ' 6 . 6 . ' 6 . 7 . |
keysRH[triad]: | . . . . ' R+3+5 ~ ~ ~ ' . . . . ' R+3+5 . R+3+5 . |
keysRHVel    : | . . . . ' 6 . . . ' . . . . ' 7 . 6 . |
```
Keeps the quarter pulse through beat 2, then turns 5-6-b7-A in the left hand with an extra chuck in beat 4.

## 3. honky-tonk (Kantus id: `brokenChords`)

```pattern
style: brokenChords
card: Country/Keys/honky-tonk
genre: Country
subgenre: honky-tonk
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 104-132
register: MIDI 36..84
keysLH[open5]: | R+5 ~ ~ ~ ~ ~ ' . . . . . . ' 5+8 ~ ~ ~ ~ ~ ' . . . . . . |
keysLHVel    : | 7 . . . . . ' . . . . . . ' 6 . . . . . ' . . . . . . |
keysRH[mono] : | R . 3 . 5 . ' R . 3 . 5 . ' R . 3 . 5 . ' R . 3 . 5 . |
keysRHVel    : | 6 . 5 . 5 . ' 6 . 5 . 5 . ' 6 . 5 . 5 . ' 6 . 5 . 5 . |
```
The saloon piano: left hand bangs root and fifth on 1 and 3, right hand rolls a broken chord in triplet 8ths through the whole bar.

```pattern
style: brokenChords
card: Country/Keys/honky-tonk
genre: Country
subgenre: honky-tonk
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 104-132
register: MIDI 36..84
keysLH[open5]: | R+5 ~ ~ ~ ~ ~ ' . . . . . . ' 5+8 ~ ~ ~ ~ ~ ' . . . . . . |
keysLHVel    : | 7 . . . . . ' . . . . . . ' 6 . . . . . ' . . . . . . |
keysRH[mono] : | R . 3 . 5 . ' R . 3 . 5 . ' R . 3 . 5 . ' 5 . 3 . 2 . |
keysRHVel    : | 6 . 5 . 5 . ' 6 . 5 . 5 . ' 6 . 5 . 5 . ' 5 . 5 . 4 . |
```
Varies verseCell1 in 2 steps: the last beat of the broken chord turns 5-3-2, a barroom turn into the next bar.

```pattern
style: brokenChords
card: Country/Keys/honky-tonk
genre: Country
subgenre: honky-tonk
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 104-132
register: MIDI 36..84
keysLH[open5]: | R+5 ~ ~ ~ ~ ~ ' . . . . . . ' 5+8 ~ ~ ~ ~ ~ ' 5+8 . . . . . |
keysLHVel    : | 7 . . . . . ' . . . . . . ' 6 . . . . . ' 6 . . . . . |
keysRH[mono] : | R . 3 . 5 . ' R . 3 . 5 . ' R . 3 . 5 . ' 5 . 6 . b7 . |
keysRHVel    : | 6 . 5 . 5 . ' 6 . 5 . 5 . ' 6 . 5 . 5 . ' 6 . 6 . 7 . |
```
Keeps the broken chord in beats 1 and 2, then the left hand marks a fifth in beat 3 while the right hand turns 5-6-b7 in the last beat.

```pattern
style: brokenChords
card: Country/Keys/honky-tonk
genre: Country
subgenre: honky-tonk
part: verse8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 104-132
progression: | G | C | G | D | G | C | G | D7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..84
keysLH[open5]: | R+5 ~ ~ ~ ~ ~ ' . . . . . . ' 5+8 ~ ~ ~ ~ ~ ' . . . . . . | R+5 ~ ~ ~ ~ ~ ' . . . . . . ' 5+8 ~ ~ ~ ~ ~ ' . . . . . . | R+5 ~ ~ ~ ~ ~ ' . . . . . . ' 5+8 ~ ~ ~ ~ ~ ' . . . . . . | R+5 ~ ~ ~ ~ ~ ' . . . . . . ' 5+8 ~ ~ ~ ~ ~ ' . . . . . 5+8 | R+5 ~ ~ ~ ~ ~ ' . . . . . . ' 5+8 ~ ~ ~ ~ ~ ' . . . . . . | R+5 ~ ~ ~ ~ ~ ' . . . . . . ' 5+8 ~ ~ ~ ~ ~ ' . . . . . . | R+5 ~ ~ ~ ~ ~ ' b7+11 . . . . . ' 5+8 ~ ~ ~ ~ ~ ' . . . . . . | R+5 ~ ~ ~ ~ ~ ' R+5 . . . . . ' 5+8 ~ ~ ~ ~ ~ ' 5+8 . . . . . |
keysLHVel    : | 7 . . . . . ' . . . . . . ' 6 . . . . . ' . . . . . . | 7 . . . . . ' . . . . . . ' 6 . . . . . ' . . . . . . | 7 . . . . . ' . . . . . . ' 6 . . . . . ' . . . . . . | 7 . . . . . ' . . . . . . ' 6 . . . . . ' . . . . . 6 | 7 . . . . . ' . . . . . . ' 6 . . . . . ' . . . . . . | 7 . . . . . ' . . . . . . ' 6 . . . . . ' . . . . . . | 7 . . . . . ' 5 . . . . . ' 6 . . . . . ' . . . . . . | 7 . . . . . ' 6 . . . . . ' 6 . . . . . ' 6 . . . . . |
keysRH[mono] : | R . 3 . 5 . ' R . 3 . 5 . ' R . 3 . 5 . ' R . 3 . 5 . | R . 3 . 5 . ' R . 3 . 5 . ' R . 3 . 5 . ' R . 3 . 5 . | R . 3 . 5 . ' R . 3 . 5 . ' R . 4 . 5 . ' R . 3 . 5 . | R . 3 . 5 . ' R . 3 . 5 . ' R . 3 . 5 . ' 5 . 3 . 2 . | R . 3 . 5 . ' R . 3 . 5 . ' R . 3 . 5 . ' R . 3 . 5 . | R . 3 . 5 . ' R . 3 . 5 . ' R . 3 . 5 . ' R . 3 . 5 . | R . 3 . 5 . ' R 4 3 . 5 . ' R . 3 . 5 . ' R . 3 . 5 . | R . 3 . 5 . ' R . 3 . 5 . ' R . 4 . 5 . ' 5 . 6 . b7 . |
keysRHVel    : | 6 . 5 . 5 . ' 6 . 5 . 5 . ' 6 . 5 . 5 . ' 6 . 5 . 5 . | 6 . 5 . 5 . ' 6 . 5 . 5 . ' 6 . 5 . 5 . ' 6 . 5 . 5 . | 6 . 5 . 5 . ' 6 . 5 . 5 . ' 5 . 5 . 5 . ' 6 . 5 . 5 . | 6 . 5 . 5 . ' 6 . 5 . 5 . ' 6 . 5 . 5 . ' 5 . 5 . 4 . | 6 . 5 . 5 . ' 6 . 5 . 5 . ' 6 . 5 . 5 . ' 6 . 5 . 5 . | 6 . 5 . 5 . ' 6 . 5 . 5 . ' 6 . 5 . 5 . ' 6 . 5 . 5 . | 6 . 5 . 5 . ' 6 4 5 . 5 . ' 6 . 5 . 5 . ' 6 . 5 . 5 . | 6 . 5 . 5 . ' 6 . 5 . 5 . ' 5 . 5 . 5 . ' 6 . 6 . 6 . |```
Bars 1, 2, 5 and 6 roll the plain broken chord; bar 3 turns the third beat to R-4-5 (1 step); bar 4 ends the run 5-3-2 over a left-hand fifth; bar 7 adds a b7 in the left hand and a fourth in the right (2 steps); bar 8 breaks the pattern into a 5-6-b7 run in the right hand over left-hand fifths.

```pattern
style: brokenChords
card: Country/Keys/honky-tonk
genre: Country
subgenre: honky-tonk
part: chorus8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 104-132
progression: | C | G | D | G | C | G | D7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..84
keysLH[open5]: | R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' 5+8 ~ ~ ~ ~ ~ ' 5+8 ~ ~ ~ ~ ~ | R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' 5+8 ~ ~ ~ ~ ~ ' 5+8 ~ ~ ~ ~ ~ | R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' 5+8 ~ ~ ~ ~ ~ ' 5+8 ~ ~ ~ ~ ~ | R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' 5+8 ~ ~ ~ ~ ~ ' 5+8 ~ ~ ~ ~ 5+8 | R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' 5+8 ~ ~ ~ ~ ~ ' 5+8 ~ ~ ~ ~ ~ | R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' 5+8 ~ ~ ~ ~ ~ ' 5+8 ~ ~ ~ ~ ~ | R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ 5+8 ~ ~ ' 5+8 ~ ~ ~ ~ ~ ' 5+8 ~ ~ ~ ~ ~ | R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' 5+8 ~ ~ ~ ~ ~ ' 5+8 ~ ~ ~ ~ 5+8 |
keysLHVel    : | 8 . . . . . ' 7 . . . . . ' 7 . . . . . ' 7 . . . . . | 8 . . . . . ' 7 . . . . . ' 7 . . . . . ' 7 . . . . . | 8 . . . . . ' 7 . . . . . ' 7 . . . . . ' 7 . . . . . | 8 . . . . . ' 7 . . . . . ' 7 . . . . . ' 7 . . . . 7 | 8 . . . . . ' 7 . . . . . ' 7 . . . . . ' 7 . . . . . | 8 . . . . . ' 7 . . . . . ' 7 . . . . . ' 7 . . . . . | 8 . . . . . ' 7 . . 7 . . ' 7 . . . . . ' 7 . . . . . | 8 . . . . . ' 7 . . . . . ' 7 . . . . . ' 7 . . . . 7 |
keysRH[mono] : | R . 3 . 5 . ' R . 3 . 5 . ' R . 3 . 5 . ' R . 3 . 5 . | R . 3 . 5 . ' R . 3 . 5 . ' R . 3 . 5 . ' R . 3 . 5 . | R . 3 . 5 . ' R . 3 . 5 . ' R . 4 . 5 . ' R . 3 . 5 . | R . 3 . 5 . ' R . 3 . 5 . ' R . 3 . 5 . ' 5 . 6 . 8 . | R . 3 . 5 . ' R . 3 . 5 . ' R . 3 . 5 . ' R . 3 . 5 . | R . 3 . 5 . ' R . 3 . 5 . ' R . 3 . 5 . ' R . 3 . 5 . | R . 3 . 5 . ' R . 3 . 8 . ' R . 3 . 5 . ' R . 3 . 5 . | R . 3 . 5 . ' R . 3 . 5 . ' R . 4 . 5 . ' 5 . 6 . b7 . |
keysRHVel    : | 8 . 6 . 6 . ' 8 . 6 . 6 . ' 8 . 6 . 6 . ' 8 . 6 . 6 . | 8 . 6 . 6 . ' 8 . 6 . 6 . ' 8 . 6 . 6 . ' 8 . 6 . 6 . | 8 . 6 . 6 . ' 8 . 6 . 6 . ' 7 . 6 . 6 . ' 8 . 6 . 6 . | 8 . 6 . 6 . ' 8 . 6 . 6 . ' 8 . 6 . 6 . ' 7 . 6 . 6 . | 8 . 6 . 6 . ' 8 . 6 . 6 . ' 8 . 6 . 6 . ' 8 . 6 . 6 . | 8 . 6 . 6 . ' 8 . 6 . 6 . ' 8 . 6 . 6 . ' 8 . 6 . 6 . | 8 . 6 . 6 . ' 8 . 6 . 6 . ' 8 . 6 . 6 . ' 8 . 6 . 6 . | 8 . 6 . 6 . ' 8 . 6 . 6 . ' 7 . 6 . 6 . ' 7 . 6 . 7 . |```
Lifts to left-hand fifths on every beat and a louder, faster broken chord with a 16th-note flick; bar 3 turns the third beat to R-4-5 (1 step); bar 4 turns 5-6-8 in the last beat; bar 7 adds a fifth in the left hand and a fourth and octave in the right (3 steps); bar 8 runs a 5-6-b7 turnaround in the right hand over left-hand fifths.

## 4. western-swing

```pattern
style: western-swing
card: Country/Keys/western-swing
genre: Country
subgenre: western-swing
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 128-168
register: MIDI 36..84
keysLH[shell]: | R+3+b7 ~ ~ ~ ~ ~ ' . . . . . . ' 5+7+3 ~ ~ ~ ~ ~ ' . . . . . . |
keysLHVel    : | 7 . . . . . ' . . . . . . ' 6 . . . . . ' . . . . . . |
keysRH[triad]: | . . . . R+3+5 . ' . . . . R+3+5 . ' . . . . R+3+5 . ' . . . . R+3+5 . |
keysRHVel    : | . . . . 6 . ' . . . . 5 . ' . . . . 6 . ' . . . . 5 . |
```
The western-swing comp: left hand plays three-note shells on 1 and 3, right hand answers on the offbeat triplets like a horn section.

```pattern
style: western-swing
card: Country/Keys/western-swing
genre: Country
subgenre: western-swing
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 128-168
register: MIDI 36..84
keysLH[shell]: | R+3+b7 ~ ~ ~ ~ ~ ' . . . . . . ' 5+7+3 ~ ~ ~ ~ ~ ' . . . . . . |
keysLHVel    : | 7 . . . . . ' . . . . . . ' 6 . . . . . ' . . . . . . |
keysRH[triad]: | . . . . R+3+5 . ' . . . . 3+5+9 . ' . . . . R+3+5 . ' . . . . 3+5+9 . |
keysRHVel    : | . . . . 6 . ' . . . . 5 . ' . . . . 6 . ' . . . . 5 . |
```
Varies verseCell1 in 2 steps: the right-hand offbeats on beats 2 and 4 gain a 9, the colour the horns leave open.

```pattern
style: western-swing
card: Country/Keys/western-swing
genre: Country
subgenre: western-swing
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 128-168
register: MIDI 36..84
keysLH[shell]: | R+3+b7 ~ ~ ~ ~ ~ ' . . . . . . ' 5+7+3 ~ ~ ~ ~ ~ ' 5+7+3 . b7+9+5 . ~ ~ |
keysLHVel    : | 7 . . . . . ' . . . . . . ' 6 . . . . . ' 6 . 5 . . . |
keysRH[triad]: | . . . . R+3+5 . ' . . . . R+3+5 . ' . . . . R+3+5 . ' R+3+5 . 3+5+9 . 5+7+3 . |
keysRHVel    : | . . . . 6 . ' . . . . 5 . ' . . . . 6 . ' 6 . 6 . 5 . |
```
Keeps the shells in beats 1 and 2, then turns the last two beats with a fifth shell and a flat-seven push under a descending right-hand line.

## 5. bluegrass

```pattern
style: bluegrass
card: Country/Keys/bluegrass
genre: Country
subgenre: bluegrass
part: verseCell1
same_as: Country/Keys/train-beat
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 36..79
keysLH[mono] : | R . . . ' 5 . . . ' R . . . ' 5 . . . |
keysLHVel    : | 8 . . . ' 6 . . . ' 7 . . . ' 6 . . . |
keysRH[triad]: | . . . . ' R+3+5 ~ ~ ~ ' . . . . ' R+3+5 ~ ~ ~ |
keysRHVel    : | . . . . ' 5 . . . ' . . . . ' 5 . . . |```
For a bluegrass band with a piano: left hand quarters root-fifth, right hand chucks on 2 and 4 under the mandolin, nothing on the downbeat. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: bluegrass
card: Country/Keys/bluegrass
genre: Country
subgenre: bluegrass
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 36..79
keysLH[mono] : | R . . . ' 5 . . . ' R . . . ' 5 . A . |
keysLHVel    : | 8 . . . ' 6 . . . ' 7 . . . ' 6 . 6 . |
keysRH[triad]: | . . . . ' R+3+5 ~ ~ ~ ' . . . . ' R+3+5 ~ ~ ~ |
keysRHVel    : | . . . . ' 5 . . . ' . . . . ' 5 . . . |
```
Varies verseCell1 in 1 step: an A pickup in the left hand on the 'and' of 4.

```pattern
style: bluegrass
card: Country/Keys/bluegrass
genre: Country
subgenre: bluegrass
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 36..79
keysLH[mono] : | R . . . ' 5 . . . ' 5 . 6 . ' b7 . A . |
keysLHVel    : | 8 . . . ' 6 . . . ' 6 . 6 . ' 6 . 7 . |
keysRH[triad]: | . . . . ' R+3+5 ~ ~ ~ ' . . . . ' R+3+5 . R+3+5 . |
keysRHVel    : | . . . . ' 5 . . . ' . . . . ' 6 . 5 . |
```
Keeps the quarters through beat 2, then turns 5-6-b7-A while the right hand adds one extra chuck in beat 4.

## 6. outlaw-country

```pattern
style: outlaw-country
card: Country/Keys/outlaw-country
genre: Country
subgenre: outlaw-country
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-122
register: MIDI 40..79
keysLH[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel    : | 7 . . . ' . . . . ' . . . . ' . . . . |
keysRH[open5]: | . . . . ' . . . . ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel    : | . . . . ' . . . . ' 6 . . . ' . . . . |
```
A barroom piano with the lid down: one long left-hand root, one open fifth in beat 3, and nothing else in the bar.

```pattern
style: outlaw-country
card: Country/Keys/outlaw-country
genre: Country
subgenre: outlaw-country
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-122
register: MIDI 40..79
keysLH[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel    : | 7 . . . ' . . . . ' . . . . ' . . . . |
keysRH[open5]: | . . . . ' . . . . ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
keysRHVel    : | . . . . ' . . . . ' 6 . . . ' 5 . . . |
```
Varies verseCell1 in 1 step: the open fifth returns in beat 4 as a dry answer.

```pattern
style: outlaw-country
card: Country/Keys/outlaw-country
genre: Country
subgenre: outlaw-country
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-122
register: MIDI 40..79
keysLH[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' b7 ~ A ~ |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' 6 . 6 . |
keysRH[open5]: | . . . . ' . . . . ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
keysRHVel    : | . . . . ' . . . . ' 6 . . . ' 5 . . . |
```
Holds the root through beats 1 and 2, then walks 5-b7-A in the left hand with one fifth above it.

## 7. modern-country

```pattern
style: modern-country
card: Country/Keys/modern-country
genre: Country
subgenre: modern-country
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-126
register: MIDI 36..84
keysLH[open5]  : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel      : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[cluster]: | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel      : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
The modern-country pad: a sustained open fifth in the left hand and a single add9 cluster in the right, changing only when the chord changes.

```pattern
style: modern-country
card: Country/Keys/modern-country
genre: Country
subgenre: modern-country
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-126
register: MIDI 36..84
keysLH[open5]  : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel      : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[cluster]: | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ |
keysRHVel      : | 6 . . . ' . . . . ' 6 . . . ' 5 . . . |
```
Varies verseCell1 in 1 step: the right hand swells a higher add9 cluster in the last beat.

```pattern
style: modern-country
card: Country/Keys/modern-country
genre: Country
subgenre: modern-country
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-126
register: MIDI 36..84
keysLH[open5]  : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel      : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[cluster]: | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' 3+5+9+11 ~ 3+5+8+9 ~ |
keysRHVel      : | 6 . . . ' . . . . ' 6 . . . ' 5 . 5 . |
```
Keeps the pad through beats 1 and 2, then opens the right hand to a suspended cluster over the left hand's fifth in the last two beats.

## 8. americana

```pattern
style: americana
card: Country/Keys/americana
genre: Country
subgenre: americana
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-112
register: MIDI 36..79
keysLH[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel    : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[triad]: | . . . . ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel    : | . . . . ' 5 . . . ' 5 . . . ' . . . . |
```
An upright-piano americana part: root on 1, a short triad on 2 and a held triad on 3, with the fourth beat left open.

```pattern
style: americana
card: Country/Keys/americana
genre: Country
subgenre: americana
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-112
register: MIDI 36..79
keysLH[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel    : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[triad]: | . . . . ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ |
keysRHVel    : | . . . . ' 5 . . . ' 5 . . . ' 4 . . . |
```
Varies verseCell1 in 1 step: a soft triad returns on the last beat.

```pattern
style: americana
card: Country/Keys/americana
genre: Country
subgenre: americana
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-112
register: MIDI 36..79
keysLH[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ 6 ' b7 ~ A ~ |
keysLHVel    : | 6 . . . ' . . . . ' 5 . . 5 ' 5 . 6 . |
keysRH[triad]: | . . . . ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel    : | . . . . ' 5 . . . ' 5 . . . ' . . . . |
```
Holds the root, then turns 5-6-b7-A in the left hand while the right hand stays on the two chucks.

## 9. folk-rock

```pattern
style: folk-rock
card: Country/Keys/folk-rock
genre: Country
subgenre: folk-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-128
register: MIDI 36..79
keysLH[mono] : | R . . . ' 5 . . . ' R . . . ' 5 . . . |
keysLHVel    : | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . . |
keysRH[triad]: | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ |
keysRHVel    : | 6 . . . ' 5 . . . ' 6 . . . ' 5 . . . |
```
A folk-rock piano or organ part: left-hand quarters on the roots, right-hand quarter triads straight through, no syncopation.

```pattern
style: folk-rock
card: Country/Keys/folk-rock
genre: Country
subgenre: folk-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-128
register: MIDI 36..79
keysLH[mono] : | R . . . ' 5 . . . ' R . . . ' 5 . 6 . |
keysLHVel    : | 7 . . . ' 6 . . . ' 7 . . . ' 6 . 5 . |
keysRH[triad]: | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' 3+5+9 ~ ~ ~ ' R+3+5 ~ ~ ~ |
keysRHVel    : | 6 . . . ' 5 . . . ' 6 . . . ' 5 . . . |
```
Varies verseCell1 in 2 steps: an add9 on beat 3 and a left-hand sixth pickup on the 'and' of 4.

```pattern
style: folk-rock
card: Country/Keys/folk-rock
genre: Country
subgenre: folk-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-128
register: MIDI 36..79
keysLH[mono] : | R . . . ' 5 . . . ' 5 . 6 . ' b7 . A . |
keysLHVel    : | 7 . . . ' 6 . . . ' 6 . 6 . ' 6 . 7 . |
keysRH[triad]: | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ |
keysRHVel    : | 6 . . . ' 5 . . . ' 6 . . . ' 6 . . . |
```
Keeps the quarters through beat 2, then turns 5-6-b7-A in the left hand under the same right-hand chords.

## 10. country-ballad

```pattern
style: country-ballad
card: Country/Keys/country-ballad
genre: Country
subgenre: country-ballad
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 62-78
register: MIDI 36..79
keysLH[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . |
keysRH[triad]: | . . . . ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ |
keysRHVel    : | . . . . ' 5 . . . ' 5 . . . |
```
The 3/4 ballad comp: a long root on 1, a triad on 2 and a held triad on 3, the waltz pulse under the vocal.

```pattern
style: country-ballad
card: Country/Keys/country-ballad
genre: Country
subgenre: country-ballad
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 62-78
register: MIDI 36..79
keysLH[mono] : | R ~ ~ ~ ' 3 ~ ~ ~ ' 5 ~ ~ ~ |
keysLHVel    : | 7 . . . ' 5 . . . ' 6 . . . |
keysRH[triad]: | . . . . ' 3+5+9 ~ ~ ~ ' R+3+5 ~ ~ ~ |
keysRHVel    : | . . . . ' 5 . . . ' 5 . . . |
```
Varies verseCell1 in 2 steps: a third in the left hand and an add9 on beat 2.

```pattern
style: country-ballad
card: Country/Keys/country-ballad
genre: Country
subgenre: country-ballad
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 62-78
register: MIDI 36..79
keysLH[mono] : | R ~ ~ ~ ' 5 ~ ~ ~ ' 6 ~ A ~ |
keysLHVel    : | 7 . . . ' 6 . . . ' 6 . 6 . |
keysRH[triad]: | . . . . ' R+3+5 ~ ~ ~ ' 3+5+9 ~ ~ ~ |
keysRHVel    : | . . . . ' 5 . . . ' 5 . . . |
```
Keeps the root on beat 1, then turns beats 2 and 3 with 5-6-A under an add9 triad.
