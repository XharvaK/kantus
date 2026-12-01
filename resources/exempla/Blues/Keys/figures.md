# Blues / Keys: Pattern Figures

Structure-only idiomatic keyboard figures for all six Blues styles. Real timing and velocity curves come from recorded performances (see `_datasets/`).

## 1. chicago-shuffle (no Kantus id)

```pattern
style: chicago-shuffle
card: Blues/Keys/chicago-shuffle
genre: Blues
subgenre: chicago-shuffle
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 90-130
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ |
keysLHVel     : | 7 . . . . . ' 6 . . . . . ' 7 . . . . . ' 6 . . . . . |
keysRH[triad] : | R+3+5 ~ . . . . ' . . . . 3+5+b7 ~ ' R+3+5 ~ . . . . ' . . . . 3+5+b7 ~ |
keysRHVel     : | 6 . . . . . ' . . . . 5 . ' 6 . . . . . ' . . . . 5 . |
```
Chicago piano comp: left hand open fifths on every beat, right hand short triplet stabs on beat 1 and the swung eighth of beats 2 and 4, answering the vocal instead of filling the bar.

```pattern
style: chicago-shuffle
card: Blues/Keys/chicago-shuffle
genre: Blues
subgenre: chicago-shuffle
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 90-130
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ |
keysLHVel     : | 7 . . . . . ' 6 . . . . . ' 7 . . . . . ' 6 . . . . . |
keysRH[triad] : | R+3+5 ~ . . . . ' . . . . 3+5+b7 ~ ' R+3+5 ~ . . 3+5+9 . ' . . . . 3+5+b7 ~ |
keysRHVel     : | 6 . . . . . ' . . . . 5 . ' 6 . . . 6 . ' . . . . 5 . |
```
Varies verseCell1 in 1 step: a ninth stab on the third triplet of beat 3.

```pattern
style: chicago-shuffle
card: Blues/Keys/chicago-shuffle
genre: Blues
subgenre: chicago-shuffle
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 90-130
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ |
keysLHVel     : | 7 . . . . . ' 6 . . . . . ' 7 . . . . . ' 6 . . . . . |
keysRH[triad] : | R+3+5 ~ . . . . ' . . . . 3+5+b7 ~ ' R+3+5 ~ . 3+5+b7 ~ . ' 5+b7+9 ~ . b7+9+3 ~ . |
keysRHVel     : | 6 . . . . . ' . . . . 5 . ' 6 . . 6 . . ' 6 . . 7 . . |
```
Holds the comp for beats 1 and 2, then climbs through three right-hand inversions across beats 3 and 4, the classic Chicago piano turnaround.

```pattern
style: chicago-shuffle
card: Blues/Keys/chicago-shuffle
genre: Blues
subgenre: chicago-shuffle
part: verse8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 90-130
progression: | A7 | A7 | D7 | D7 | A7 | A7 | E7 | D7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ | R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ | R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ | R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ | R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ | R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ | R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ | R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ |
keysLHVel     : | 7 . . . . . ' 6 . . . . . ' 7 . . . . . ' 6 . . . . . | 7 . . . . . ' 6 . . . . . ' 7 . . . . . ' 6 . . . . . | 7 . . . . . ' 6 . . . . . ' 7 . . . . . ' 6 . . . . . | 7 . . . . . ' 6 . . . . . ' 7 . . . . . ' 6 . . . . . | 7 . . . . . ' 6 . . . . . ' 7 . . . . . ' 6 . . . . . | 7 . . . . . ' 6 . . . . . ' 7 . . . . . ' 6 . . . . . | 7 . . . . . ' 6 . . . . . ' 7 . . . . . ' 6 . . . . . | 7 . . . . . ' 6 . . . . . ' 7 . . . . . ' 6 . . . . . |
keysRH[triad] : | R+3+5 ~ . . . . ' . . . . 3+5+b7 ~ ' R+3+5 ~ . . . . ' . . . . 3+5+b7 ~ | R+3+5 ~ . . . . ' . . . . 3+5+b7 ~ ' R+3+5 ~ . . . . ' . . . . 3+5+b7 ~ | R+3+5 ~ . . . . ' . . . . 3+5+b7 ~ ' R+3+5 ~ . . . . ' 3+5+9 ~ . . 3+5+b7 ~ | R+3+5 ~ . . . . ' . . . . 3+5+b7 ~ ' R+3+5 ~ . . . . ' . 5+b7+9 ~ . 3+5+9 ~ | R+3+5 ~ . . . . ' . . . . 3+5+b7 ~ ' R+3+5 ~ . . . . ' . . . . 3+5+b7 ~ | R+3+5 ~ . . . . ' . . . . 3+5+b7 ~ ' R+3+5 ~ . . . . ' . . . . 3+5+b7 ~ | R+3+5 ~ . . . . ' . . . . 3+5+b7 ~ ' R+3+5 ~ . . 3+5+9 ~ ' . . . . 3+5+b7 ~ | R+3+5 ~ . . . . ' . . . . 3+5+b7 ~ ' R+3+5 ~ . 3+5+b7 ~ . ' 5+b7+9 ~ . b7+9+11 ~ . |
keysRHVel     : | 6 . . . . . ' . . . . 5 . ' 6 . . . . . ' . . . . 5 . | 6 . . . . . ' . . . . 5 . ' 6 . . . . . ' . . . . 5 . | 6 . . . . . ' . . . . 5 . ' 6 . . . . . ' 5 . . . 5 . | 6 . . . . . ' . . . . 5 . ' 6 . . . . . ' . 5 . . 6 . | 6 . . . . . ' . . . . 5 . ' 6 . . . . . ' . . . . 5 . | 6 . . . . . ' . . . . 5 . ' 6 . . . . . ' . . . . 5 . | 6 . . . . . ' . . . . 5 . ' 6 . . . 5 . ' . . . . 5 . | 6 . . . . . ' . . . . 6 . ' 6 . . 6 . . ' 7 . . 7 . . |```
Bars 1, 2, 5 and 6 anchor the sparse comp; bar 3 adds a ninth stab on beat 4 (2 steps); bar 4 turns the last group into two higher stabs (3 steps); bar 7 adds a passing stab on beat 3 (2 steps); bar 8 climbs through four inversions into the turnaround.

```pattern
style: chicago-shuffle
card: Blues/Keys/chicago-shuffle
genre: Blues
subgenre: chicago-shuffle
part: chorus8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 90-130
progression: | D7 | D7 | A7 | A7 | E7 | D7 | A7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
keysLH[unison+12] : | R+8 ~ ~ ~ ~ ~ ' R+8 ~ ~ ~ ~ ~ ' R+8 ~ ~ ~ ~ ~ ' R+8 ~ ~ ~ ~ ~ | R+8 ~ ~ ~ ~ ~ ' R+8 ~ ~ ~ ~ ~ ' R+8 ~ ~ ~ ~ ~ ' R+8 ~ ~ ~ ~ ~ | R+8 ~ ~ ~ ~ ~ ' R+8 ~ ~ ~ ~ ~ ' R+8 ~ ~ ~ ~ ~ ' R+8 ~ ~ ~ ~ ~ | R+8 ~ ~ ~ ~ ~ ' R+8 ~ ~ ~ ~ ~ ' R+8 ~ ~ ~ ~ ~ ' R+8 ~ ~ ~ ~ ~ | R+8 ~ ~ ~ ~ ~ ' R+8 ~ ~ ~ ~ ~ ' R+8 ~ ~ ~ ~ ~ ' R+8 ~ ~ ~ ~ ~ | R+8 ~ ~ ~ ~ ~ ' R+8 ~ ~ ~ ~ ~ ' R+8 ~ ~ ~ ~ ~ ' R+8 ~ ~ ~ ~ ~ | R+8 ~ ~ ~ ~ ~ ' R+8 ~ ~ ~ ~ ~ ' R+8 ~ ~ ~ ~ ~ ' R+8 ~ ~ ~ ~ ~ | R+8 ~ ~ ~ ~ ~ ' R+8 ~ ~ ~ ~ ~ ' R+8 ~ ~ ~ ~ ~ ' R+8 ~ ~ ~ ~ ~ |
keysLHVel     : | 8 . . . . . ' 7 . . . . . ' 8 . . . . . ' 7 . . . . . | 8 . . . . . ' 7 . . . . . ' 8 . . . . . ' 7 . . . . . | 8 . . . . . ' 7 . . . . . ' 8 . . . . . ' 7 . . . . . | 8 . . . . . ' 7 . . . . . ' 8 . . . . . ' 7 . . . . . | 8 . . . . . ' 7 . . . . . ' 8 . . . . . ' 7 . . . . . | 8 . . . . . ' 7 . . . . . ' 8 . . . . . ' 7 . . . . . | 8 . . . . . ' 7 . . . . . ' 8 . . . . . ' 7 . . . . . | 8 . . . . . ' 7 . . . . . ' 8 . . . . . ' 7 . . . . . |
keysRH[triad] : | 3+5+8 ~ . . . . ' R+3+5 ~ . . . . ' 3+5+8 ~ . . . . ' R+3+5 ~ . . . . | 3+5+8 ~ . . . . ' R+3+5 ~ . . . . ' 3+5+8 ~ . . . . ' R+3+5 ~ . . . . | 3+5+8 ~ . . . . ' R+3+5 ~ . . . . ' 3+5+8 ~ . . . . ' R+3+5 ~ . . 3+5+9 ~ | 3+5+8 ~ . . . . ' R+3+5 ~ . . . . ' 3+5+8 ~ . . . . ' 5+b7+9 ~ . 3+5+9 ~ . | 3+5+8 ~ . . . . ' R+3+5 ~ . . . . ' 3+5+8 ~ . . . . ' R+3+5 ~ . . . . | 3+5+8 ~ . . . . ' R+3+5 ~ . . . . ' 3+5+8 ~ . . . . ' R+3+5 ~ . . . . | 3+5+8 ~ . . . . ' R+3+5 ~ . . . . ' 5+b7+9 ~ . . . . ' R+3+5 ~ . . . . | 3+5+8 ~ . . . . ' R+3+5 ~ . . . . ' 5+b7+9 ~ . . . . ' 5+b7+9 ~ . 3+5+9 ~ . |
keysRHVel     : | 7 . . . . . ' 6 . . . . . ' 7 . . . . . ' 6 . . . . . | 7 . . . . . ' 6 . . . . . ' 7 . . . . . ' 6 . . . . . | 7 . . . . . ' 6 . . . . . ' 7 . . . . . ' 6 . . . 7 . | 7 . . . . . ' 6 . . . . . ' 7 . . . . . ' 7 . . 6 . . | 7 . . . . . ' 6 . . . . . ' 7 . . . . . ' 6 . . . . . | 7 . . . . . ' 6 . . . . . ' 7 . . . . . ' 6 . . . . . | 7 . . . . . ' 6 . . . . . ' 6 . . . . . ' 6 . . . . . | 7 . . . . . ' 6 . . . . . ' 7 . . . . . ' 7 . . 8 . . |```
Chorus lifts over the verse with left-hand octaves and brighter right-hand inversions at higher velocity; bar 3 adds a ninth on beat 4 (2 steps); bar 4 answers with a last-group turnaround (3 steps); bar 7 adds a higher stab on beat 3 (1 step); bar 8 climbs to the top voicing.

## 2. texas-shuffle (no Kantus id)

```pattern
style: texas-shuffle
card: Blues/Keys/texas-shuffle
genre: Blues
subgenre: texas-shuffle
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-140
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ |
keysLHVel     : | 7 . . . . . ' 6 . . . . . ' 7 . . . . . ' 6 . . . . . |
keysRH[triad] : | R+3+5 ~ . . 3+5+b7 ~ ' R+3+5 ~ . . 3+5+b7 ~ ' R+3+5 ~ . . 3+5+b7 ~ ' R+3+5 ~ . . 3+5+b7 ~ |
keysRHVel     : | 6 . . . 4 . ' 5 . . . 4 . ' 6 . . . 4 . ' 5 . . . 4 . |
```
Texas boogie piano option: left-hand fifths on every beat, right hand rolling triplet stabs on the downbeat and swung eighth of each beat. Piano is optional in this style; the figure shows the small-group boogie color.

```pattern
style: texas-shuffle
card: Blues/Keys/texas-shuffle
genre: Blues
subgenre: texas-shuffle
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-140
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ |
keysLHVel     : | 7 . . . . . ' 6 . . . . . ' 7 . . . . . ' 6 . . . . . |
keysRH[triad] : | R+3+5 ~ . . 3+5+b7 ~ ' R+3+5 ~ . . 5+b7+9 ~ ' R+3+5 ~ . . 3+5+b7 ~ ' R+3+5 ~ . . R+3+5 ~ |
keysRHVel     : | 6 . . . 4 . ' 5 . . . 5 . ' 6 . . . 4 . ' 5 . . . 5 . |
```
Varies verseCell1 in 2 steps: a ninth voicing on the swung eighth of beat 2 and the same stab on the last eighth of beat 4.

```pattern
style: texas-shuffle
card: Blues/Keys/texas-shuffle
genre: Blues
subgenre: texas-shuffle
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-140
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ |
keysLHVel     : | 7 . . . . . ' 6 . . . . . ' 7 . . . . . ' 6 . . . . . |
keysRH[triad] : | R+3+5 ~ . . 3+5+b7 ~ ' . . . . 5+b7+9 ~ ' R+3+5 ~ . 3+5+b7 ~ . ' 5+b7+9 ~ . b7+9+3 ~ . |
keysRHVel     : | 6 . . . 4 . ' . . . . 5 . ' 6 . . 6 . . ' 7 . . 7 . . |
```
Holds the boogie stabs in beats 1 and 2, then climbs through three right-hand inversions in the last two beats.

## 3. slow-blues (no Kantus id)

```pattern
style: slow-blues
card: Blues/Keys/slow-blues
genre: Blues
subgenre: slow-blues
part: verseCell1
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 50-70
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ' R+5 ~ ~ ' R+5 ~ ~ ' R+5 ~ ~ |
keysLHVel     : | 7 . . ' 6 . . ' 7 . . ' 6 . . |
keysRH[triad] : | R+3+5 ~ ~ ' 3+5+b7 ~ ~ ' R+3+5 ~ ~ ' 3+5+b7 ~ ~ |
keysRHVel     : | 6 . . ' 5 . . ' 6 . . ' 5 . . |
```
Slow 12/8 churchy comp: left-hand fifths on each beat, right-hand triplet chords alternating the tonic triad and the flat seventh color, each chord held for a full beat.

```pattern
style: slow-blues
card: Blues/Keys/slow-blues
genre: Blues
subgenre: slow-blues
part: verseCell2
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 50-70
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ' R+5 ~ ~ ' R+5 ~ ~ ' R+5 ~ ~ |
keysLHVel     : | 7 . . ' 6 . . ' 7 . . ' 6 . . |
keysRH[triad] : | R+3+5 ~ ~ ' 3+5+b7 ~ ~ ' R+3+5 ~ ~ ' 5+b7+9 ~ ~ |
keysRHVel     : | 6 . . ' 5 . . ' 6 . . ' 6 . . |
```
Varies verseCell1 in 1 step: the last beat opens to a ninth voicing, the gospel color a slow blues piano adds under a vocal.

```pattern
style: slow-blues
card: Blues/Keys/slow-blues
genre: Blues
subgenre: slow-blues
part: turnaround
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 50-70
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ' R+5 ~ ~ ' R+5 ~ ~ ' R+5 ~ ~ |
keysLHVel     : | 7 . . ' 6 . . ' 7 . . ' 6 . . |
keysRH[triad] : | R+3+5 ~ ~ ' 3+5+b7 ~ ~ ' 5+b7+9 ~ ~ ' b7+9+3 ~ 5+b7+9 |
keysRHVel     : | 6 . . ' 5 . . ' 6 . . ' 7 . 7 |
```
Keeps the triplet comp for two beats, then climbs from the ninth to the top of the chord across beats 3 and 4.

```pattern
style: slow-blues
card: Blues/Keys/slow-blues
genre: Blues
subgenre: slow-blues
part: verse8
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 50-70
progression: | A7 | A7 | D7 | D7 | A7 | A7 | E7 | D7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ' R+5 ~ ~ ' R+5 ~ ~ ' R+5 ~ ~ | R+5 ~ ~ ' R+5 ~ ~ ' R+5 ~ ~ ' R+5 ~ ~ | R+5 ~ ~ ' R+5 ~ ~ ' R+5 ~ ~ ' R+5 ~ ~ | R+5 ~ ~ ' R+5 ~ ~ ' R+5 ~ ~ ' R+5 ~ ~ | R+5 ~ ~ ' R+5 ~ ~ ' R+5 ~ ~ ' R+5 ~ ~ | R+5 ~ ~ ' R+5 ~ ~ ' R+5 ~ ~ ' R+5 ~ ~ | R+5 ~ ~ ' R+5 ~ ~ ' R+5 ~ ~ ' R+5 ~ ~ | R+5 ~ ~ ' R+5 ~ ~ ' R+5 ~ ~ ' R+5 ~ ~ |
keysLHVel     : | 7 . . ' 6 . . ' 7 . . ' 6 . . | 7 . . ' 6 . . ' 7 . . ' 6 . . | 7 . . ' 6 . . ' 7 . . ' 6 . . | 7 . . ' 6 . . ' 7 . . ' 6 . . | 7 . . ' 6 . . ' 7 . . ' 6 . . | 7 . . ' 6 . . ' 7 . . ' 6 . . | 7 . . ' 6 . . ' 7 . . ' 6 . . | 7 . . ' 6 . . ' 7 . . ' 6 . . |
keysRH[triad] : | R+3+5 ~ ~ ' 3+5+b7 ~ ~ ' R+3+5 ~ ~ ' 3+5+b7 ~ ~ | R+3+5 ~ ~ ' 3+5+b7 ~ ~ ' R+3+5 ~ ~ ' 3+5+b7 ~ ~ | R+3+5 ~ ~ ' 3+5+b7 ~ ~ ' R+3+5 ~ ~ ' 3+5+b7 ~ 5+b7+9 | R+3+5 ~ ~ ' 3+5+b7 ~ ~ ' R+3+5 ~ ~ ' 5+b7+9 ~ b7+9+3 | R+3+5 ~ ~ ' 3+5+b7 ~ ~ ' R+3+5 ~ ~ ' 3+5+b7 ~ ~ | R+3+5 ~ ~ ' 3+5+b7 ~ ~ ' R+3+5 ~ ~ ' 3+5+b7 ~ ~ | R+3+5 ~ ~ ' 3+5+b7 ~ ~ ' R+3+5 ~ ~ ' 3+5+b7 ~ 5+b7+9 | R+3+5 ~ ~ ' 3+5+b7 ~ ~ ' 5+b7+9 ~ ~ ' b7+9+3 ~ 5+b7+9 |
keysRHVel     : | 6 . . ' 5 . . ' 6 . . ' 5 . . | 6 . . ' 5 . . ' 6 . . ' 5 . . | 6 . . ' 5 . . ' 6 . . ' 5 . 5 | 6 . . ' 5 . . ' 6 . . ' 6 . 6 | 6 . . ' 5 . . ' 6 . . ' 5 . . | 6 . . ' 5 . . ' 6 . . ' 5 . . | 6 . . ' 5 . . ' 6 . . ' 5 . 5 | 6 . . ' 5 . . ' 6 . . ' 7 . 7 |```
Bars 1, 2, 5 and 6 anchor the triplet comp; bar 3 adds a ninth stab on the last eighth (1 step); bar 4 turns the last beat into a ninth to top-of-chord pair (2 steps); bar 7 adds the ninth stab on the same spot (1 step); bar 8 climbs through the ninth and the top of the chord into the turnaround.

```pattern
style: slow-blues
card: Blues/Keys/slow-blues
genre: Blues
subgenre: slow-blues
part: chorus8
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 50-70
progression: | D7 | D7 | A7 | A7 | E7 | D7 | A7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
keysLH[unison+12] : | R+8 ~ ~ ' R+8 ~ ~ ' R+8 ~ ~ ' R+8 ~ ~ | R+8 ~ ~ ' R+8 ~ ~ ' R+8 ~ ~ ' R+8 ~ ~ | R+8 ~ ~ ' R+8 ~ ~ ' R+8 ~ ~ ' R+8 ~ ~ | R+8 ~ ~ ' R+8 ~ ~ ' R+8 ~ ~ ' R+8 ~ ~ | R+8 ~ ~ ' R+8 ~ ~ ' R+8 ~ ~ ' R+8 ~ ~ | R+8 ~ ~ ' R+8 ~ ~ ' R+8 ~ ~ ' R+8 ~ ~ | R+8 ~ ~ ' R+8 ~ ~ ' R+8 ~ ~ ' R+8 ~ ~ | R+8 ~ ~ ' R+8 ~ ~ ' R+8 ~ ~ ' R+8 ~ ~ |
keysLHVel     : | 8 . . ' 7 . . ' 8 . . ' 7 . . | 8 . . ' 7 . . ' 8 . . ' 7 . . | 8 . . ' 7 . . ' 8 . . ' 7 . . | 8 . . ' 7 . . ' 8 . . ' 7 . . | 8 . . ' 7 . . ' 8 . . ' 7 . . | 8 . . ' 7 . . ' 8 . . ' 7 . . | 8 . . ' 7 . . ' 8 . . ' 7 . . | 8 . . ' 7 . . ' 8 . . ' 7 . . |
keysRH[triad] : | R+3+5 ~ ~ ' 3+5+b7 ~ ~ ' 3+5+8 ~ ~ ' 5+b7+9 ~ ~ | R+3+5 ~ ~ ' 3+5+b7 ~ ~ ' 3+5+8 ~ ~ ' 5+b7+9 ~ ~ | R+3+5 ~ ~ ' 3+5+b7 ~ ~ ' 3+5+8 ~ ~ ' 5+b7+9 ~ 3+5+9 | R+3+5 ~ ~ ' 3+5+b7 ~ ~ ' 3+5+8 ~ ~ ' b7+9+3 ~ 5+b7+9 | R+3+5 ~ ~ ' 3+5+b7 ~ ~ ' 3+5+8 ~ ~ ' 5+b7+9 ~ ~ | R+3+5 ~ ~ ' 3+5+b7 ~ ~ ' 3+5+8 ~ ~ ' 5+b7+9 ~ ~ | R+3+5 ~ ~ ' 3+5+b7 ~ ~ ' 3+5+8 ~ ~ ' 5+b7+9 ~ 3+5+9 | R+3+5 ~ ~ ' 3+5+b7 ~ ~ ' 3+5+8 ~ 5+b7+9 ' b7+9+3 ~ 5+b7+9 |
keysRHVel     : | 7 . . ' 6 . . ' 7 . . ' 6 . . | 7 . . ' 6 . . ' 7 . . ' 6 . . | 7 . . ' 6 . . ' 7 . . ' 6 . 6 | 7 . . ' 6 . . ' 7 . . ' 6 . 6 | 7 . . ' 6 . . ' 7 . . ' 6 . . | 7 . . ' 6 . . ' 7 . . ' 6 . . | 7 . . ' 6 . . ' 7 . . ' 6 . 6 | 7 . . ' 6 . . ' 7 . 7 ' 6 . 6 |```
Chorus lifts over the verse with left-hand octaves, the added ninth and higher velocity; bar 3 adds a second ninth stab on the last eighth (1 step); bar 4 climbs to the top of the chord (1 step); bar 7 adds the same stab (1 step); bar 8 resolves through the top of the chord into the next chorus.

## 4. jump-blues (no Kantus id)

```pattern
style: jump-blues
card: Blues/Keys/jump-blues
genre: Blues
subgenre: jump-blues
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-180
register: MIDI 40..79
keysLH[mono]  : | R ~ . . 3 . ' 5 ~ . . 6 . ' b7 ~ . . 6 . ' 5 ~ . . 3 . |
keysLHVel     : | 8 . . . 6 . ' 7 . . . 5 . ' 8 . . . 6 . ' 7 . . . 5 . |
keysRH[triad] : | R+3+5 ~ . . . . ' R+3+5 ~ . . . . ' 3+5+b7 ~ . . . . ' 3+5+b7 ~ . . . . |
keysRHVel     : | 7 . . . . . ' 7 . . . . . ' 6 . . . . . ' 6 . . . . . |
```
Jump blues boogie piano: left hand runs the classic root, third, fifth, sixth, flat seventh, sixth, fifth, third pattern in eighths; right hand answers with short triad stabs on the downbeats.

```pattern
style: jump-blues
card: Blues/Keys/jump-blues
genre: Blues
subgenre: jump-blues
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-180
register: MIDI 40..79
keysLH[mono]  : | R ~ . . 3 . ' 5 ~ . . b7 . ' b7 ~ . . 6 . ' 5 ~ . . 3 . |
keysLHVel     : | 8 . . . 6 . ' 7 . . . 6 . ' 8 . . . 6 . ' 7 . . . 5 . |
keysRH[triad] : | R+3+5 ~ . . . . ' R+3+5 ~ . . 5+b7+9 . ' 3+5+b7 ~ . . . . ' 3+5+b7 ~ . . R+3+5 . |
keysRHVel     : | 7 . . . . . ' 7 . . . 6 . ' 6 . . . . . ' 6 . . . 6 . |
```
Varies verseCell1 in 3 steps: the left hand takes the flat seventh on the last eighth of beat 2, the right hand adds a ninth stab there, and the last stab turns into the tonic triad.

```pattern
style: jump-blues
card: Blues/Keys/jump-blues
genre: Blues
subgenre: jump-blues
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-180
register: MIDI 40..79
keysLH[mono]  : | R ~ . . 3 . ' 5 ~ . . 6 . ' b7 ~ . . 6 . ' 5 ~ . . A ~ |
keysLHVel     : | 8 . . . 6 . ' 7 . . . 5 . ' 8 . . . 6 . ' 7 . . . 7 . |
keysRH[triad] : | R+3+5 ~ . . . . ' R+3+5 ~ . . . . ' 3+5+b7 ~ . . . . ' 5+b7+9 ~ . b7+9+3 ~ . |
keysRHVel     : | 7 . . . . . ' 7 . . . . . ' 6 . . . . . ' 7 . . 7 . . |
```
Keeps the boogie in the left hand through beat 2, then walks flat seventh, sixth, fifth and a chromatic approach while the right hand climbs to the top inversion.

## 5. blues-rock (no Kantus id)

```pattern
style: blues-rock
card: Blues/Keys/blues-rock
genre: Blues
subgenre: blues-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-140
register: MIDI 40..79
keysLH[shell] : | R+b7 ~ ~ ~ ' . . . . ' R+b7 ~ ~ ~ ' . . . . |
keysLHVel     : | 8 . . . ' . . . . ' 8 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ . . ' 3+5+b7 ~ . . ' R+3+5 ~ . . ' 3+5+b7 ~ . . |
keysRHVel     : | 8 . . . ' 6 . . . ' 8 . . . ' 6 . . . |
```
Blues-rock organ or piano pad: left-hand root and flat seventh shells anchor beats 1 and 3, right-hand triads punch the downbeats while the guitar riff carries the midrange.

```pattern
style: blues-rock
card: Blues/Keys/blues-rock
genre: Blues
subgenre: blues-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-140
register: MIDI 40..79
keysLH[shell] : | R+b7 ~ ~ ~ ' . . . . ' R+3 ~ ~ ~ ' . . . . |
keysLHVel     : | 8 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ . . ' 3+5+b7 ~ . . ' R+3+5 ~ . . ' 3+5+b7 ~ . . |
keysRHVel     : | 8 . . . ' 6 . . . ' 8 . . . ' 6 . . . |
```
Varies verseCell1 in 2 steps: the left hand opens to a third on beat 3.

```pattern
style: blues-rock
card: Blues/Keys/blues-rock
genre: Blues
subgenre: blues-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-140
register: MIDI 40..79
keysLH[shell] : | R+b7 ~ ~ ~ ' . . . . ' R+3 ~ ~ ~ ' . . . . |
keysLHVel     : | 8 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ . . ' 3+5+b7 ~ . . ' 5+b7+9 ~ . . ' 5+b7+9 ~ 3+5+9 ~ |
keysRHVel     : | 8 . . . ' 6 . . . ' 7 . . . ' 7 . 7 . |
```
Holds the shells through beat 2, then moves the left hand to a third under a two-chord right-hand climb in beats 3 and 4.

## 6. soul-blues (no Kantus id)

```pattern
style: soul-blues
card: Blues/Keys/soul-blues
genre: Blues
subgenre: soul-blues
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 40..79
keysLH[shell] : | R+b7 ~ ~ ~ ' . . . . ' R+b7 ~ ~ ~ ' . . . . |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad] : | . . . . ' . . 3+5+9 ~ ' . . . . ' . . 3+5+b7 ~ |
keysRHVel     : | . . . . ' . . 6 . ' . . . . ' . . 6 . |
```
Soul-blues organ or piano: left-hand root and flat seventh shells every two beats, right-hand ninth and flat seventh stabs on the and of 2 and 4, leaving the horn chart the space above.

```pattern
style: soul-blues
card: Blues/Keys/soul-blues
genre: Blues
subgenre: soul-blues
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 40..79
keysLH[shell] : | R+b7 ~ ~ ~ ' . . . . ' R+b7 ~ ~ ~ ' . . . . |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad] : | . . . . ' . . 3+5+9 ~ ' . . . . ' . . 5+b7+9 ~ |
keysRHVel     : | . . . . ' . . 6 . ' . . . . ' . . 6 . |
```
Varies verseCell1 in 1 step: the and-of-4 right-hand stab opens to a ninth.

```pattern
style: soul-blues
card: Blues/Keys/soul-blues
genre: Blues
subgenre: soul-blues
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 40..79
keysLH[shell] : | R+b7 ~ ~ ~ ' . . . . ' R+3 ~ ~ ~ ' . . . . |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | . . . . ' . . 3+5+9 ~ ' 5+b7+9 ~ . . ' b7+9+3 ~ R+3+5 . |
keysRHVel     : | . . . . ' . . 6 . ' 6 . . . ' 7 . 6 . |
```
Holds the chart stabs through beat 2, then climbs from the ninth to the top of the chord over beats 3 and 4, setting up the next section.
