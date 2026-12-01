# South-Asian / Bass: Pattern Figures

Structure-only idiomatic bass figures for all six South-Asian styles. The lines are root-fifth and drone-aware, not funk lines: the root is held or repeated, the fifth marks the middle of the bar, and the approach note leads into the next chord. Real timing and velocity feel come from recorded performances (see `_datasets/`).

## 1. bhangra

```pattern
style: bhangra
card: South-Asian/Bass/bhangra
genre: South-Asian
subgenre: bhangra
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-170
register: MIDI 28..50
bass    : | R ~ ~ ~ ' . . 5 ~ ' R ~ ~ ~ ' . . 5 . |
bassVel : | 8 . . . ' . . 6 . ' 7 . . . ' . . 6 . |
```
Root on beat 1 held across the first half, fifth on the 'and' of 2, root again on 3, fifth on the 'and' of 4. The long holds leave room for the dhol chaal.

```pattern
style: bhangra
card: South-Asian/Bass/bhangra
genre: South-Asian
subgenre: bhangra
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-170
register: MIDI 28..50
bass    : | R ~ ~ ~ ' . . 5 ~ ' R ~ ~ . ' . 8 . . |
bassVel : | 8 . . . ' . . 6 . ' 7 . . . ' . 7 . . |
```
Varies verseCell1 in 2 steps: the 'and' of 4 moves from the fifth to the octave, and the fifth is dropped, giving a lift into the next bar.

```pattern
style: bhangra
card: South-Asian/Bass/bhangra
genre: South-Asian
subgenre: bhangra
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-170
register: MIDI 28..50
bass    : | R ~ ~ ~ ' . . 5 ~ ' 4 ~ . . ' b7 ~ A ~ |
bassVel : | 8 . . . ' . . 6 . ' 6 . . . ' 6 . 7 . |
```
Holds the groove through beats 1 and 2, then turns in beats 3 and 4 with the fourth, the flat seventh and a chromatic approach to the next root.

```pattern
style: bhangra
card: South-Asian/Bass/bhangra
genre: South-Asian
subgenre: bhangra
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-162
progression: | Dm | Dm | Bb | C | Dm | Dm | Gm | A7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..50
bass    : | R ~ ~ ~ ' . . 5 ~ ' R ~ ~ ~ ' . . 5 . | R ~ ~ ~ ' . . 5 ~ ' R ~ ~ ~ ' . . 5 . | R ~ ~ ~ ' . . 5 ~ ' R ~ ~ . ' . 8 . . | R ~ ~ ~ ' . . 5 ~ ' R ~ ~ ~ ' . 5 6 8 | R ~ ~ ~ ' . . 5 ~ ' R ~ ~ ~ ' . . 5 . | R ~ ~ ~ ' . . 5 ~ ' R ~ ~ ~ ' . . 5 . | R ~ ~ ~ ' . . 5 ~ ' R ~ . 8 ' . x 5 . | R ~ ~ ~ ' . 5 R 8 ' . . 5 . ' 4 5 A ~ |
bassVel : | 8 . . . ' . . 6 . ' 7 . . . ' . . 6 . | 8 . . . ' . . 6 . ' 7 . . . ' . . 6 . | 8 . . . ' . . 6 . ' 7 . . . ' . 7 . . | 8 . . . ' . . 6 . ' 7 . . . ' . 5 6 7 | 8 . . . ' . . 6 . ' 7 . . . ' . . 6 . | 8 . . . ' . . 6 . ' 7 . . . ' . . 6 . | 8 . . . ' . . 6 . ' 7 . . 6 ' . 4 6 . | 9 . . . ' . 7 6 7 ' . . 6 . ' 6 7 8 . |```
Bars 1, 2, 5 and 6 anchor the root-fifth line; bar 3 lifts to the octave on the 'e' of 4 and rests on the fifth (2 steps); bar 4 walks 5-6-8 through the last group; bar 7 adds an octave on the 'a' of 3 and a dead-note ghost on the 'e' of 4 (2 steps); bar 8 climbs from the fifth through the fourth and a chromatic approach into the next section.

```pattern
style: bhangra
card: South-Asian/Bass/bhangra
genre: South-Asian
subgenre: bhangra
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-162
progression: | Bb | C | Dm | Dm | Bb | C | A7 | Dm |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..50
bass    : | R ~ R . ' . 5 R . ' R ~ R . ' . 5 8 . | R ~ R . ' . 5 R . ' R ~ R . ' . 5 8 . | R ~ R . ' . 5 R . ' R ~ R . ' x 5 5 . | R ~ R . ' . 5 R . ' R ~ R . ' . 5 6 8 | R ~ R . ' . 5 R . ' R ~ R . ' . 5 8 . | R ~ R . ' . 5 R . ' R ~ R . ' . 5 8 . | R ~ R . ' . 5 R x ' R ~ R 8 ' . 5 8 . | R ~ R . ' . 5 R . ' R ~ R . ' 4 5 A ~ |
bassVel : | 9 . 7 . ' . 7 6 . ' 8 . 7 . ' . 7 8 . | 9 . 7 . ' . 7 6 . ' 8 . 7 . ' . 7 8 . | 9 . 7 . ' . 7 6 . ' 8 . 7 . ' 4 7 8 . | 9 . 7 . ' . 7 6 . ' 8 . 7 . ' . 7 8 9 | 9 . 7 . ' . 7 6 . ' 8 . 7 . ' . 7 8 . | 9 . 7 . ' . 7 6 . ' 8 . 7 . ' . 7 8 . | 9 . 7 . ' . 7 6 4 ' 8 . 7 6 ' . 7 8 . | 9 . 7 . ' . 7 6 . ' 8 . 7 . ' 6 7 8 . |```
Chorus8 lifts over verse8 with a busier root pulse, a fifth on the 'and' of 2, an octave on the 'and' of 4, and higher velocities; bar 3 adds a dead note and drops the octave to the fifth (2 steps); bar 4 climbs 5-6-8 in the last group; bar 7 adds a ghost on the 'a' of 2 and an octave on the 'a' of 3 (2 steps); bar 8 turns down through 4-5-A into the next section.

## 2. bollywood-pop

```pattern
style: bollywood-pop
card: South-Asian/Bass/bollywood-pop
genre: South-Asian
subgenre: bollywood-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-122
register: MIDI 28..50
bass    : | R ~ . . ' . . 5 . ' R ~ . . ' . A . . |
bassVel : | 8 . . . ' . . 6 . ' 7 . . . ' . 5 . . |
```
Root on 1, fifth on the 'and' of 2, root on 3, chromatic approach on the 'and' of 4. The line locks to the dha (kick) and leaves the backbeat clear.

```pattern
style: bollywood-pop
card: South-Asian/Bass/bollywood-pop
genre: South-Asian
subgenre: bollywood-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-122
register: MIDI 28..50
bass    : | R ~ . . ' . x 5 . ' R ~ . . ' . A 8 . |
bassVel : | 8 . . . ' . 4 6 . ' 7 . . . ' . 5 6 . |
```
Varies verseCell1 in 2 steps: adds a dead-note ghost on the 'e' of 2 and an octave lift on the 'and' of 4.

```pattern
style: bollywood-pop
card: South-Asian/Bass/bollywood-pop
genre: South-Asian
subgenre: bollywood-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-122
register: MIDI 28..50
bass    : | R ~ . . ' . . 5 . ' 4 ~ . . ' b7 ~ A ~ |
bassVel : | 8 . . . ' . . 6 . ' 6 . . . ' 6 . 7 . |
```
Holds the verse cell through beats 1 and 2, then turns with the fourth, flat seventh and a chromatic approach in beats 3 and 4.

## 3. filmi-classic

```pattern
style: filmi-classic
card: South-Asian/Bass/filmi-classic
genre: South-Asian
subgenre: filmi-classic
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-104
register: MIDI 28..48
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' . . A . |
bassVel : | 7 . . . ' . . . . ' 6 . . . ' . . 5 . |
```
Two-feel: root held through beats 1 and 2, fifth on beat 3, chromatic approach on the 'a' of 4. The long notes leave the harmonium and strings their space.

```pattern
style: filmi-classic
card: South-Asian/Bass/filmi-classic
genre: South-Asian
subgenre: filmi-classic
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-104
register: MIDI 28..48
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' . b7 A . |
bassVel : | 7 . . . ' . . . . ' 6 . . . ' . 5 5 . |
```
Varies verseCell1 in 1 step: adds a flat seventh before the approach, a common chromatic turn into the next bar.

```pattern
style: filmi-classic
card: South-Asian/Bass/filmi-classic
genre: South-Asian
subgenre: filmi-classic
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-104
register: MIDI 28..48
bass    : | R ~ ~ ~ ' ~ ~ 5 ~ ' 4 ~ ~ ~ ' . A ~ ~ |
bassVel : | 7 . . . ' . . 5 . ' 6 . . . ' . 5 . . |
```
Holds the two-feel through beats 1 and 2, then turns with the fourth and a chromatic approach across beats 3 and 4.

## 4. qawwali

```pattern
style: qawwali
card: South-Asian/Bass/qawwali
genre: South-Asian
subgenre: qawwali
part: verseCell1
same_as: Cinematic/Bass/emotional-piano
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-120
register: MIDI 28..43
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ |
bassVel : | 7 . . . ' . . . . ' 5 . . . ' . . . . |```
The bass is optional in qawwali and this line is a modern production choice: a long root under the harmonium drone with a fifth swell at beat 3. It never becomes a groove. Both styles share the same root-and-fifth scaffold; tempo, note length and the surrounding fills carry the style difference.

```pattern
style: qawwali
card: South-Asian/Bass/qawwali
genre: South-Asian
subgenre: qawwali
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-120
register: MIDI 28..43
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ 5 ~ ' ~ ~ ~ ~ |
bassVel : | 7 . . . ' . . . . ' . . 5 . ' . . . . |
```
Varies verseCell1 in 1 step: moves the fifth swell to the 'and' of 3, so the bass breathes with the clap cycle rather than against it.

```pattern
style: qawwali
card: South-Asian/Bass/qawwali
genre: South-Asian
subgenre: qawwali
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-120
register: MIDI 28..43
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' . A ~ ~ |
bassVel : | 7 . . . ' . . . . ' 5 . . . ' . 4 . . |
```
Holds the drone through beats 1 and 2, then swells the fifth and takes a soft chromatic approach in beats 3 and 4.

## 5. indian-fusion

```pattern
style: indian-fusion
card: South-Asian/Bass/indian-fusion
genre: South-Asian
subgenre: indian-fusion
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-112
register: MIDI 28..52
bass    : | R ~ . . ' . 5 ~ . ' R ~ . . ' . 4 A . |
bassVel : | 8 . . . ' . 6 . . ' 7 . . . ' . 5 6 . |
```
Root on 1, fifth on the 'e' of 2, root on 3, fourth and chromatic approach on the 'and' and 'a' of 4. The line holds the drone but moves enough to mark the vamp.

```pattern
style: indian-fusion
card: South-Asian/Bass/indian-fusion
genre: South-Asian
subgenre: indian-fusion
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-112
register: MIDI 28..52
bass    : | R ~ . . ' . 5 ~ . ' R ~ . 8 ' x 4 A . |
bassVel : | 8 . . . ' . 6 . . ' 7 . . 6 ' 4 5 6 . |
```
Varies verseCell1 in 2 steps: jumps to the octave on the 'a' of 3 and adds a dead-note ghost before the fourth.

```pattern
style: indian-fusion
card: South-Asian/Bass/indian-fusion
genre: South-Asian
subgenre: indian-fusion
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-112
register: MIDI 28..52
bass    : | R ~ . . ' . 5 ~ . ' 4 ~ . . ' b7 ~ A ~ |
bassVel : | 8 . . . ' . 6 . . ' 6 . . . ' 6 . 7 . |
```
Holds the vamp through beats 1 and 2, then turns through the fourth and flat seventh into a chromatic approach across beats 3 and 4.

## 6. desi-hip-hop

```pattern
style: desi-hip-hop
card: South-Asian/Bass/desi-hip-hop
genre: South-Asian
subgenre: desi-hip-hop
part: verseCell1
same_as: Cinematic/Bass/emotional-piano
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-94
register: MIDI 28..40
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ |
bassVel : | 9 . . . ' . . . . ' 7 . . . ' . . . . |```
808-style sub: root held under the kick, fifth at beat 3 for the only movement. Long notes, no 16th-note activity. Both styles share the same root-and-fifth scaffold; tempo, note length and the surrounding fills carry the style difference.

```pattern
style: desi-hip-hop
card: South-Asian/Bass/desi-hip-hop
genre: South-Asian
subgenre: desi-hip-hop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-94
register: MIDI 28..40
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' -8 ~ x . |
bassVel : | 9 . . . ' . . . . ' 7 . . . ' 6 . 4 . |
```
Varies verseCell1 in 3 steps: drops an octave below the root on beat 4, then closes with a dead note, the 808 drop that sets up the next bar.

```pattern
style: desi-hip-hop
card: South-Asian/Bass/desi-hip-hop
genre: South-Asian
subgenre: desi-hip-hop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-94
register: MIDI 28..40
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' . A ~ ~ |
bassVel : | 9 . . . ' . . . . ' 7 . . . ' . 4 . . |
```
Holds the sub through beats 1 and 2, then marks the fifth and a chromatic approach in beats 3 and 4, the usual pre-hook move.
