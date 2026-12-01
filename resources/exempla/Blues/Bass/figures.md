# Blues / Bass: Pattern Figures

Structure-only idiomatic bass figures for all six Blues styles. Real timing and velocity feel come from recorded performances (see `_datasets/`).

## 1. chicago-shuffle (no Kantus id)

```pattern
style: chicago-shuffle
card: Blues/Bass/chicago-shuffle
genre: Blues
subgenre: chicago-shuffle
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 90-130
register: MIDI 33..52
bass          : | R ~ . . 5 ~ ' R ~ . . 5 ~ ' R ~ . . 5 ~ ' R ~ . . 5 ~ |
bassVel       : | 8 . . . 6 . ' 7 . . . 5 . ' 8 . . . 6 . ' 7 . . . 5 . |
```
One-bar Chicago bass cell: root on every beat with the fifth on each swung eighth, so the line rolls with the ride and locks to the kick on 1 and 3.

```pattern
style: chicago-shuffle
card: Blues/Bass/chicago-shuffle
genre: Blues
subgenre: chicago-shuffle
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 90-130
register: MIDI 33..52
bass          : | R ~ . . 5 ~ ' R ~ . . b7 ~ ' R ~ . . 5 ~ ' R ~ . . 6 ~ |
bassVel       : | 8 . . . 6 . ' 7 . . . 6 . ' 8 . . . 6 . ' 7 . . . 5 . |
```
Varies verseCell1 in 2 steps: flat seventh on the swung eighth of beat 2 and a sixth on the last eighth of beat 4, both pushing toward the next chord.

```pattern
style: chicago-shuffle
card: Blues/Bass/chicago-shuffle
genre: Blues
subgenre: chicago-shuffle
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 90-130
register: MIDI 33..52
bass          : | R ~ . . . . ' 5 ~ . . . . ' R ~ . . 5 ~ ' b7 ~ . . A ~ |
bassVel       : | 8 . . . . . ' 7 . . . . . ' 7 . . . 6 . ' 6 . . . 8 . |
```
Holds the root-fifth groove in beats 1 and 2, then walks root, fifth, flat seventh and a chromatic approach in the last two beats.

```pattern
style: chicago-shuffle
card: Blues/Bass/chicago-shuffle
genre: Blues
subgenre: chicago-shuffle
part: verse8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 90-130
progression: | A7 | A7 | D7 | D7 | A7 | A7 | E7 | D7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 33..52
bass          : | R ~ . . 5 ~ ' R ~ . . 5 ~ ' R ~ . . 5 ~ ' R ~ . . 5 ~ | R ~ . . 5 ~ ' R ~ . . 5 ~ ' R ~ . . 5 ~ ' R ~ . . 5 ~ | R ~ . . 5 ~ ' R ~ . . b7 ~ ' R ~ . . 5 ~ ' R ~ . . 5 ~ | R ~ . . 5 ~ ' R ~ . . 5 ~ ' R ~ . . 5 ~ ' b7 ~ . . A ~ | R ~ . . 5 ~ ' R ~ . . 5 ~ ' R ~ . . 5 ~ ' R ~ . . 5 ~ | R ~ . . 5 ~ ' R ~ . . 5 ~ ' R ~ . . 5 ~ ' R ~ . . 5 ~ | R ~ . . 5 ~ ' R ~ . . 5 ~ ' R ~ . . 6 ~ ' R ~ . . 5 ~ | R ~ . . 5 ~ ' R ~ . . b7 ~ ' R ~ . 3 ~ . ' 6 ~ . . A ~ |
bassVel       : | 8 . . . 6 . ' 7 . . . 5 . ' 8 . . . 6 . ' 7 . . . 5 . | 8 . . . 6 . ' 7 . . . 5 . ' 8 . . . 6 . ' 7 . . . 5 . | 8 . . . 6 . ' 7 . . . 6 . ' 8 . . . 6 . ' 7 . . . 5 . | 8 . . . 6 . ' 7 . . . 5 . ' 8 . . . 6 . ' 6 . . . 8 . | 8 . . . 6 . ' 7 . . . 5 . ' 8 . . . 6 . ' 7 . . . 5 . | 8 . . . 6 . ' 7 . . . 5 . ' 8 . . . 6 . ' 7 . . . 5 . | 8 . . . 6 . ' 7 . . . 5 . ' 8 . . . 6 . ' 7 . . . 5 . | 8 . . . 6 . ' 7 . . . 6 . ' 8 . . 6 . . ' 7 . . . 9 . |```
Bars 1, 2, 5 and 6 anchor the root-fifth shuffle; bar 3 moves the fifth to the flat seventh on the swung eighth of beat 2 (1 step); bar 4 turns the last group into flat seventh, chromatic approach (2 steps); bar 7 lifts to the sixth on beat 3 (1 step); bar 8 walks up through the third and sixth to a chromatic approach into the turnaround.

```pattern
style: chicago-shuffle
card: Blues/Bass/chicago-shuffle
genre: Blues
subgenre: chicago-shuffle
part: chorus8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 90-130
progression: | D7 | D7 | A7 | A7 | E7 | D7 | A7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 33..52
bass          : | R ~ . . 5 ~ ' R ~ 8 . 5 ~ ' R ~ . . 5 ~ ' R ~ . . 5 ~ | R ~ . . 5 ~ ' R ~ 8 . 5 ~ ' R ~ . . 5 ~ ' R ~ . . 5 ~ | R ~ . . 5 ~ ' R ~ 8 . 5 ~ ' R ~ . . 5 ~ ' R ~ . . b7 ~ | R ~ . . 5 ~ ' R ~ 8 . 5 ~ ' R ~ . . 5 ~ ' b7 ~ . . A ~ | R ~ . . 5 ~ ' R ~ 8 . 5 ~ ' R ~ . . 5 ~ ' R ~ . . 5 ~ | R ~ . . 5 ~ ' R ~ 8 . 5 ~ ' R ~ . . 5 ~ ' R ~ . . 5 ~ | R ~ . . 5 ~ ' R ~ 8 . 5 ~ ' R ~ . . 5 ~ ' R ~ . . 8 ~ | R ~ . . 5 ~ ' R ~ 8 . 5 ~ ' R ~ . 3 ~ . ' 6 ~ . . A ~ |
bassVel       : | 9 . . . 7 . ' 8 . 6 . 6 . ' 9 . . . 7 . ' 8 . . . 6 . | 9 . . . 7 . ' 8 . 6 . 6 . ' 9 . . . 7 . ' 8 . . . 6 . | 9 . . . 7 . ' 8 . 6 . 6 . ' 9 . . . 7 . ' 8 . . . 6 . | 9 . . . 7 . ' 8 . 6 . 6 . ' 9 . . . 7 . ' 6 . . . 9 . | 9 . . . 7 . ' 8 . 6 . 6 . ' 9 . . . 7 . ' 8 . . . 6 . | 9 . . . 7 . ' 8 . 6 . 6 . ' 9 . . . 7 . ' 8 . . . 6 . | 9 . . . 7 . ' 8 . 6 . 6 . ' 9 . . . 7 . ' 8 . . . 8 . | 9 . . . 7 . ' 8 . 6 . 6 . ' 9 . . 6 . . ' 7 . . . 9 . |```
Chorus lifts over the verse with octave pops and higher velocity; bar 3 swaps the last fifth for the flat seventh (1 step); bar 4 walks flat seventh to chromatic approach (2 steps); bar 7 adds the octave on the last eighth (1 step); bar 8 climbs third, sixth and a chromatic approach into the next section.

## 2. texas-shuffle (no Kantus id)

```pattern
style: texas-shuffle
card: Blues/Bass/texas-shuffle
genre: Blues
subgenre: texas-shuffle
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-140
register: MIDI 33..52
bass          : | R ~ ~ . . . ' 3 ~ ~ . . . ' 5 ~ ~ . . . ' 6 ~ ~ . . . |
bassVel       : | 8 . . . . . ' 6 . . . . . ' 7 . . . . . ' 6 . . . . . |
```
Texas walking cell: quarter notes on root, third, fifth and sixth, each held for an eighth, leaving the line audible under the single-string guitar.

```pattern
style: texas-shuffle
card: Blues/Bass/texas-shuffle
genre: Blues
subgenre: texas-shuffle
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-140
register: MIDI 33..52
bass          : | R ~ ~ . . . ' 3 ~ ~ . . . ' 5 ~ ~ . . . ' b7 ~ ~ . . . |
bassVel       : | 8 . . . . . ' 6 . . . . . ' 7 . . . . . ' 6 . . . . . |
```
Varies verseCell1 in 1 step: the fourth beat walks to the flat seventh instead of the sixth, the common Texas move into the IV chord.

```pattern
style: texas-shuffle
card: Blues/Bass/texas-shuffle
genre: Blues
subgenre: texas-shuffle
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-140
register: MIDI 33..52
bass          : | R ~ ~ . . . ' 3 ~ ~ . . . ' 5 ~ ~ . . . ' 6 . b7 . A ~ |
bassVel       : | 8 . . . . . ' 6 . . . . . ' 7 . . . . . ' 6 . 6 . 8 . |
```
Walks root, third and fifth in beats 1 to 3, then plays sixth, flat seventh and a chromatic approach in the last beat.

## 3. slow-blues (no Kantus id)

```pattern
style: slow-blues
card: Blues/Bass/slow-blues
genre: Blues
subgenre: slow-blues
part: verseCell1
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 50-70
register: MIDI 33..52
bass          : | R ~ . ' 3 ~ . ' 5 ~ . ' b7 ~ . |
bassVel       : | 8 . . ' 6 . . ' 7 . . ' 6 . . |
```
Slow 12/8 cell: one sustained note per beat, root, third, fifth and flat seventh, with the triplet feel carried by the ride.

```pattern
style: slow-blues
card: Blues/Bass/slow-blues
genre: Blues
subgenre: slow-blues
part: verseCell2
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 50-70
register: MIDI 33..52
bass          : | R ~ . ' 3 ~ . ' 5 ~ 6 ' b7 ~ . |
bassVel       : | 8 . . ' 6 . . ' 7 . 5 ' 6 . . |
```
Varies verseCell1 in 1 step: a passing sixth on the third eighth of beat 3 leads into the flat seventh.

```pattern
style: slow-blues
card: Blues/Bass/slow-blues
genre: Blues
subgenre: slow-blues
part: turnaround
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 50-70
register: MIDI 33..52
bass          : | R ~ . ' 3 ~ . ' 5 ~ . ' b7 ~ A |
bassVel       : | 8 . . ' 6 . . ' 7 . . ' 6 . 7 |
```
Holds root and third through beats 1 and 2, then walks fifth, flat seventh and a chromatic approach in the last two beats.

```pattern
style: slow-blues
card: Blues/Bass/slow-blues
genre: Blues
subgenre: slow-blues
part: verse8
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 50-70
progression: | A7 | A7 | D7 | D7 | A7 | A7 | E7 | D7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 33..52
bass          : | R ~ . ' 3 ~ . ' 5 ~ . ' b7 ~ . | R ~ . ' 3 ~ . ' 5 ~ . ' b7 ~ . | R ~ . ' 3 ~ . ' 5 ~ . ' b7 ~ 6 | R ~ . ' 3 ~ . ' 5 ~ . ' b7 ~ A | R ~ . ' 3 ~ . ' 5 ~ . ' b7 ~ . | R ~ . ' 3 ~ . ' 5 ~ . ' b7 ~ . | R ~ . ' 3 ~ . ' 5 ~ 6 ' b7 ~ . | R ~ . ' 3 ~ . ' 6 ~ . ' b7 ~ A |
bassVel       : | 8 . . ' 6 . . ' 7 . . ' 6 . . | 8 . . ' 6 . . ' 7 . . ' 6 . . | 8 . . ' 6 . . ' 7 . . ' 6 . 5 | 8 . . ' 6 . . ' 7 . . ' 6 . 7 | 8 . . ' 6 . . ' 7 . . ' 6 . . | 8 . . ' 6 . . ' 7 . . ' 6 . . | 8 . . ' 6 . . ' 7 . 5 ' 6 . . | 8 . . ' 6 . . ' 7 . . ' 6 . 8 |```
Bars 1, 2, 5 and 6 anchor the slow walk; bar 3 passes through the sixth on the third eighth of beat 3 (1 step); bar 4 turns the last beat into flat seventh to chromatic approach (1 step); bar 7 adds the sixth on beat 3 (1 step); bar 8 climbs to the sixth then the flat seventh and chromatic approach.

```pattern
style: slow-blues
card: Blues/Bass/slow-blues
genre: Blues
subgenre: slow-blues
part: chorus8
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 50-70
progression: | D7 | D7 | A7 | A7 | E7 | D7 | A7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 33..52
bass          : | R ~ . ' 3 ~ . ' 8 ~ . ' b7 ~ . | R ~ . ' 3 ~ . ' 8 ~ . ' b7 ~ . | R ~ . ' 3 ~ . ' 8 ~ . ' b7 ~ 6 | R ~ . ' 3 ~ . ' 8 ~ . ' b7 ~ A | R ~ . ' 3 ~ . ' 8 ~ . ' b7 ~ . | R ~ . ' 3 ~ . ' 8 ~ . ' b7 ~ . | R ~ . ' 3 ~ . ' 8 ~ 6 ' b7 ~ . | R ~ . ' 3 ~ . ' 6 ~ . ' b7 ~ A |
bassVel       : | 9 . . ' 7 . . ' 8 . . ' 7 . . | 9 . . ' 7 . . ' 8 . . ' 7 . . | 9 . . ' 7 . . ' 8 . . ' 7 . 6 | 9 . . ' 7 . . ' 8 . . ' 7 . 8 | 9 . . ' 7 . . ' 8 . . ' 7 . . | 9 . . ' 7 . . ' 8 . . ' 7 . . | 9 . . ' 7 . . ' 8 . 6 ' 7 . . | 9 . . ' 7 . . ' 7 . . ' 6 . 9 |```
Chorus lifts over the verse with the octave on beat 3 and higher velocity; bar 3 passes through the sixth (1 step); bar 4 lands flat seventh to chromatic approach (1 step); bar 7 adds the sixth (1 step); bar 8 walks to the flat seventh and a strong approach into the next chorus.

## 4. jump-blues (no Kantus id)

```pattern
style: jump-blues
card: Blues/Bass/jump-blues
genre: Blues
subgenre: jump-blues
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-180
register: MIDI 33..52
bass          : | R ~ . . 3 . ' 5 ~ . . 6 . ' R ~ . . 3 . ' 5 ~ . . 6 . |
bassVel       : | 8 . . . 6 . ' 7 . . . 6 . ' 8 . . . 6 . ' 7 . . . 6 . |
```
Jump blues boogie bass: eighth notes climbing root, third, fifth and sixth in each half bar, locked to the piano left hand and the feathered kick.

```pattern
style: jump-blues
card: Blues/Bass/jump-blues
genre: Blues
subgenre: jump-blues
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-180
register: MIDI 33..52
bass          : | R ~ . . 3 . ' 5 ~ . . b7 . ' R ~ . . 3 . ' 5 ~ . . b7 . |
bassVel       : | 8 . . . 6 . ' 7 . . . 6 . ' 8 . . . 6 . ' 7 . . . 6 . |
```
Varies verseCell1 in 2 steps: the sixth on the fourth eighth of each half bar becomes a flat seventh, the harder jump sound.

```pattern
style: jump-blues
card: Blues/Bass/jump-blues
genre: Blues
subgenre: jump-blues
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-180
register: MIDI 33..52
bass          : | R ~ . . 3 . ' 5 ~ . . 6 . ' 5 ~ . . 6 . ' b7 ~ . . A ~ |
bassVel       : | 8 . . . 6 . ' 7 . . . 6 . ' 7 . . . 6 . ' 6 . . . 8 . |
```
Keeps the boogie climb through beat 2, repeats the fifth to sixth push, then drops to flat seventh and a chromatic approach in the last two beats.

## 5. blues-rock (no Kantus id)

```pattern
style: blues-rock
card: Blues/Bass/blues-rock
genre: Blues
subgenre: blues-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-140
register: MIDI 33..52
bass          : | R ~ R ~ ' R ~ 5 ~ ' R ~ R ~ ' 5 ~ 6 ~ |
bassVel       : | 8 . 6 . ' 7 . 6 . ' 8 . 6 . ' 7 . 6 . |
```
Straight blues-rock cell: driving eighth notes on the root with a fifth on the and of 2, a fifth on beat 3 and a sixth on the and of 4, locked to the kick and the riff.

```pattern
style: blues-rock
card: Blues/Bass/blues-rock
genre: Blues
subgenre: blues-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-140
register: MIDI 33..52
bass          : | R ~ R ~ ' R ~ 5 ~ ' R ~ 3 ~ ' 5 ~ b7 ~ |
bassVel       : | 8 . 6 . ' 7 . 6 . ' 8 . 6 . ' 7 . 6 . |
```
Varies verseCell1 in 2 steps: a third on the second eighth of the last beat and a flat seventh on the last eighth, pushing into the next bar.

```pattern
style: blues-rock
card: Blues/Bass/blues-rock
genre: Blues
subgenre: blues-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-140
register: MIDI 33..52
bass          : | R ~ 3 ~ ' 5 ~ 6 ~ ' b7 ~ 5 ~ ' 6 ~ A ~ |
bassVel       : | 8 . 6 . ' 7 . 6 . ' 7 . 6 . ' 6 . 8 . |
```
Walks up third, fifth, sixth and flat seventh in the first three beats, then turns back through the fifth to a chromatic approach in beat 4.

## 6. soul-blues (no Kantus id)

```pattern
style: soul-blues
card: Blues/Bass/soul-blues
genre: Blues
subgenre: soul-blues
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 33..52
bass          : | R ~ . . ' 5 ~ . . ' R ~ . . ' 5 ~ 6 ~ |
bassVel       : | 8 . . . ' 6 . . . ' 7 . . . ' 6 . 5 . |
```
Soul-blues cell: root and fifth in long two-beat notes with a sixth pickup at the end of the bar, leaving the midrange to the horns.

```pattern
style: soul-blues
card: Blues/Bass/soul-blues
genre: Blues
subgenre: soul-blues
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 33..52
bass          : | R ~ . . ' 5 ~ . . ' R ~ . . ' b7 ~ A ~ |
bassVel       : | 8 . . . ' 6 . . . ' 7 . . . ' 6 . 5 . |
```
Varies verseCell1 in 2 steps: the sixth pickup becomes a flat seventh and the last note a chromatic approach.

```pattern
style: soul-blues
card: Blues/Bass/soul-blues
genre: Blues
subgenre: soul-blues
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 33..52
bass          : | R ~ . . ' 5 ~ . . ' b7 ~ . . ' 6 ~ A ~ |
bassVel       : | 8 . . . ' 6 . . . ' 7 . . . ' 6 . 7 . |
```
Holds root and fifth through beat 2, then walks flat seventh, sixth and a chromatic approach across beats 3 and 4.
