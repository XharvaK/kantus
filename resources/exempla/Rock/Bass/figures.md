# Rock / Bass: Pattern Figures

Structure-only idiomatic bass figures for all ten Rock styles. Real timing and velocity feel come from recorded performances (see `_datasets/`).

## 1. classic-rock (Kantus id: `rockFinger`)

```pattern
style: rockFinger
card: Rock/Bass/classic-rock
genre: Rock
subgenre: classic-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
register: MIDI 28..52
bass    : | R . R . ' 5 . R . ' 8 . 5 . ' R . R . |
bassVel : | 8 . 6 . ' 6 . 7 . ' 8 . 6 . ' 7 . 6 . |
```
Root-fifth 8th cell locked to a 1-and-3 kick: root on 1, fifth on 2, octave on 3 and a root on 4, all below the twelfth fret.

```pattern
style: rockFinger
card: Rock/Bass/classic-rock
genre: Rock
subgenre: classic-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
register: MIDI 28..52
bass    : | R . R . ' 5 . R . ' 8 . 8 . ' R . A . |
bassVel : | 8 . 6 . ' 6 . 7 . ' 8 . 7 . ' 7 . 5 . |
```
Varies verseCell1 in 2 steps: repeats the octave on beat 4 and adds a chromatic approach on the last 8th.

```pattern
style: rockFinger
card: Rock/Bass/classic-rock
genre: Rock
subgenre: classic-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
register: MIDI 28..52
bass    : | R . R . ' 5 . R . ' 5 . 6 . ' b7 . A . |
bassVel : | 8 . 6 . ' 6 . 7 . ' 7 . 7 . ' 6 . 5 . |
```
Holds the root-fifth groove in beats 1-2, then walks 5, 6, b7, A through beats 3-4 into the next section root.

```pattern
style: rockFinger
card: Rock/Bass/classic-rock
genre: Rock
subgenre: classic-rock
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-124
progression: | Em | C | G | D | Em | C | Am | B7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..52
bass    : | R . R . ' 5 . R . ' 8 . 5 . ' R . R . | R . R . ' 5 . R . ' 8 . 5 . ' R . R . | R . R . ' 5 . R . ' 8 . 8 . ' R . A . | R . R . ' 5 . R . ' 8 . 5 . ' R . A . | R . R . ' 5 . R . ' 8 . 5 . ' R . R . | R . R . ' 5 . R . ' 8 . 5 . ' R . R . | R . R . ' 5 . R . ' 8 . 5 . ' 8 . R . | R . R . ' 5 . R . ' 5 . 6 . ' b7 . A . |
bassVel : | 8 . 6 . ' 6 . 7 . ' 8 . 6 . ' 7 . 6 . | 8 . 6 . ' 6 . 7 . ' 8 . 6 . ' 7 . 6 . | 8 . 6 . ' 6 . 7 . ' 8 . 7 . ' 7 . 5 . | 8 . 6 . ' 6 . 7 . ' 8 . 6 . ' 7 . 5 . | 8 . 6 . ' 6 . 7 . ' 8 . 6 . ' 7 . 6 . | 8 . 6 . ' 6 . 7 . ' 8 . 6 . ' 7 . 6 . | 8 . 6 . ' 6 . 7 . ' 8 . 6 . ' 7 . 6 . | 8 . 6 . ' 6 . 7 . ' 7 . 7 . ' 6 . 5 . |```
Bars 1, 2, 5, and 6 anchor the root-fifth-octave cell; bar 3 repeats the octave and adds a chromatic approach (2 steps); bar 4 replaces the last root with A in its final group; bar 7 moves the beat-4 root to the octave (1 step); bar 8 walks 5, 6, b7, A into the chorus.

```pattern
style: rockFinger
card: Rock/Bass/classic-rock
genre: Rock
subgenre: classic-rock
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-124
progression: | G | D | Em | C | G | D | C | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..55
bass    : | R . 8 . ' R . 5 . ' R . 8 . ' 5 . R . | R . 8 . ' R . 5 . ' R . 8 . ' 5 . R . | R . 8 . ' R . 5 . ' R . 8 . ' 5 . 8 . | R . 8 . ' R . 5 . ' R . 8 . ' 6 . A . | R . 8 . ' R . 5 . ' R . 8 . ' 5 . R . | R . 8 . ' R . 5 . ' R . 8 . ' 5 . R . | R . 8 . ' R . 5 . ' R . b7 . ' 5 . R . | R . 8 . ' R . 5 . ' 5 . 6 . ' b7 . A . |
bassVel : | 9 . 7 . ' 8 . 6 . ' 9 . 8 . ' 7 . 6 . | 9 . 7 . ' 8 . 6 . ' 9 . 8 . ' 7 . 6 . | 9 . 7 . ' 8 . 6 . ' 9 . 8 . ' 7 . 8 . | 9 . 7 . ' 8 . 6 . ' 9 . 8 . ' 7 . 5 . | 9 . 7 . ' 8 . 6 . ' 9 . 8 . ' 7 . 6 . | 9 . 7 . ' 8 . 6 . ' 9 . 8 . ' 7 . 6 . | 9 . 7 . ' 8 . 6 . ' 9 . 8 . ' 7 . 6 . | 9 . 7 . ' 8 . 6 . ' 7 . 7 . ' 6 . 5 . |```
Chorus lifts over verse8 with octaves on every beat, higher velocity and a wider register; bar 3 lifts the last 8th to the octave, bar 4 adds a 6 to A turnaround in its last group, bar 7 drops the third beat to b7, and bar 8 walks 5, 6, b7, A into the next section.

## 2. hard-rock

```pattern
style: hard-rock
card: Rock/Bass/hard-rock
genre: Rock
subgenre: hard-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-140
register: MIDI 28..50
bass    : | R . R . ' R . b7 . ' 5 . R . ' 5 . b7 . |
bassVel : | 9 . 7 . ' 7 . 5 . ' 8 . 7 . ' 7 . 5 . |
```
Riff-locked hard rock cell: root 8ths, a b7 under the guitar's blue note and a fifth on beat 4, all matched to the kick accents.

```pattern
style: hard-rock
card: Rock/Bass/hard-rock
genre: Rock
subgenre: hard-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-140
register: MIDI 28..50
bass    : | R . R . ' R . b7 . ' 8 . R . ' 5 . A . |
bassVel : | 9 . 7 . ' 7 . 5 . ' 8 . 7 . ' 7 . 5 . |
```
Varies verseCell1 in 2 steps: jumps to the octave on beat 3 and replaces the last b7 with a chromatic approach.

```pattern
style: hard-rock
card: Rock/Bass/hard-rock
genre: Rock
subgenre: hard-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-140
register: MIDI 28..50
bass    : | R . R . ' R . b7 . ' 5 . 6 . ' b7 . A . |
bassVel : | 9 . 7 . ' 7 . 5 . ' 8 . 7 . ' 7 . 5 . |
```
Holds the riff roots through beats 1-2, then climbs 5, 6, b7, A across beats 3-4.

## 3. garage-rock

```pattern
style: garage-rock
card: Rock/Bass/garage-rock
genre: Rock
subgenre: garage-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-144
register: MIDI 28..48
bass    : | R . R . ' R . 5 . ' R . R . ' 5 . R . |
bassVel : | 8 . 6 . ' 6 . 5 . ' 7 . 6 . ' 6 . 6 . |
```
Plain garage cell: root 8ths with a fifth on beat 2 and the last beat, no fills and no notes above the first octave and a half.

```pattern
style: garage-rock
card: Rock/Bass/garage-rock
genre: Rock
subgenre: garage-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-144
register: MIDI 28..48
bass    : | R . R . ' R . 8 . ' R . R . ' 5 . x . |
bassVel : | 8 . 6 . ' 6 . 5 . ' 7 . 6 . ' 6 . 3 . |
```
Varies verseCell1 in 2 steps: pops the octave on beat 2 and replaces the last root with a dead note.

```pattern
style: garage-rock
card: Rock/Bass/garage-rock
genre: Rock
subgenre: garage-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-144
register: MIDI 28..48
bass    : | R . R . ' R . 5 . ' 5 . b7 . ' R . A . |
bassVel : | 8 . 6 . ' 6 . 5 . ' 6 . 6 . ' 7 . 5 . |
```
Root-fifth groove through beat 2, then a plain 5, b7, A turnaround in beats 3-4.

## 4. punk

```pattern
style: punk
card: Rock/Bass/punk
genre: Rock
subgenre: punk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-192
register: MIDI 28..48
bass    : | R . R . ' R . R . ' R . 5 . ' R . R . |
bassVel : | 8 . 7 . ' 8 . 7 . ' 8 . 7 . ' 8 . 7 . |
```
Unbroken 8th-note roots locked to a 1-and-3 kick, with a fifth only on beat 3.

```pattern
style: punk
card: Rock/Bass/punk
genre: Rock
subgenre: punk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-192
register: MIDI 28..48
bass    : | R . R . ' R . R . ' R . 8 . ' 5 . R . |
bassVel : | 8 . 7 . ' 8 . 7 . ' 8 . 7 . ' 7 . 7 . |
```
Varies verseCell1 in 2 steps: pops the octave on beat 3 and moves the beat-4 root to the fifth.

```pattern
style: punk
card: Rock/Bass/punk
genre: Rock
subgenre: punk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-192
register: MIDI 28..48
bass    : | R . R . ' R . 5 . ' 5 . 6 . ' b7 . A . |
bassVel : | 8 . 7 . ' 8 . 7 . ' 7 . 7 . ' 7 . 5 . |
```
Straight 8ths through beat 2, then 5, 6, b7, A across beats 3-4 into the chorus.

## 5. pop-punk

```pattern
style: pop-punk
card: Rock/Bass/pop-punk
genre: Rock
subgenre: pop-punk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 158-180
register: MIDI 28..50
bass    : | R . R . ' 8 . R . ' R . 5 . ' 8 . R . |
bassVel : | 8 . 7 . ' 7 . 6 . ' 8 . 7 . ' 8 . 6 . |
```
Pop-punk verse cell: picked 8th roots with octave pops on the 'and' of 2 and the last beat.

```pattern
style: pop-punk
card: Rock/Bass/pop-punk
genre: Rock
subgenre: pop-punk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 158-180
register: MIDI 28..50
bass    : | R . R . ' 8 . 5 . ' R . 5 . ' 8 . A . |
bassVel : | 8 . 7 . ' 7 . 6 . ' 8 . 7 . ' 8 . 5 . |
```
Varies verseCell1 in 2 steps: drops the second octave to the fifth and adds a chromatic approach on the last 8th.

```pattern
style: pop-punk
card: Rock/Bass/pop-punk
genre: Rock
subgenre: pop-punk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 158-180
register: MIDI 28..50
bass    : | R . R . ' 8 . R . ' 5 . 6 . ' b7 . A . |
bassVel : | 8 . 7 . ' 7 . 6 . ' 7 . 7 . ' 7 . 5 . |
```
Octave lift on beat 2, then 5, 6, b7, A through beats 3-4.

## 6. grunge

```pattern
style: grunge
card: Rock/Bass/grunge
genre: Rock
subgenre: grunge
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-124
register: MIDI 28..50
bass    : | R ~ . . ' R . b3 . ' R ~ . . ' 5 . R . |
bassVel : | 8 . . . ' 7 . 6 . ' 8 . . . ' 6 . 7 . |
```
Quiet grunge cell: long roots with b3 colour, a held beat 3 and a fifth into the next bar, all behind the beat.

```pattern
style: grunge
card: Rock/Bass/grunge
genre: Rock
subgenre: grunge
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-124
register: MIDI 28..50
bass    : | R ~ . . ' R . b3 . ' R ~ . 8 ' 5 . x . |
bassVel : | 8 . . . ' 7 . 6 . ' 8 . . 6 ' 6 . 3 . |
```
Varies verseCell1 in 2 steps: lifts the held beat-3 note to the octave and adds a dead note on the last 8th.

```pattern
style: grunge
card: Rock/Bass/grunge
genre: Rock
subgenre: grunge
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-124
register: MIDI 28..50
bass    : | R ~ . . ' R . b3 . ' 5 . b7 . ' A ~ . . |
bassVel : | 8 . . . ' 7 . 6 . ' 7 . 6 . ' 5 . . . |
```
Long roots through beat 2, then 5, b7 and a held chromatic approach across beats 3-4.

## 7. alt-indie-rock (Kantus id: `indiePick`)

```pattern
style: indiePick
card: Rock/Bass/alt-indie-rock
genre: Rock
subgenre: alt-indie-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-148
register: MIDI 28..52
bass    : | R . 5 . ' R . 8 . ' 5 . R . ' R . A . |
bassVel : | 8 . 6 . ' 7 . 6 . ' 6 . 7 . ' 7 . 5 . |
```
Picked alt-indie cell: root, fifth and octave in 8ths with a chromatic approach on the last 8th, moving around the kick rather than doubling it.

```pattern
style: indiePick
card: Rock/Bass/alt-indie-rock
genre: Rock
subgenre: alt-indie-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-148
register: MIDI 28..52
bass    : | R . 5 . ' R . 5 . ' 5 . 8 . ' R . A . |
bassVel : | 8 . 6 . ' 7 . 5 . ' 6 . 7 . ' 7 . 5 . |
```
Varies verseCell1 in 2 steps: drops the beat-2 octave to the fifth and moves the tenth 8th from the root to the octave.

```pattern
style: indiePick
card: Rock/Bass/alt-indie-rock
genre: Rock
subgenre: alt-indie-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-148
register: MIDI 28..52
bass    : | R . 5 . ' R . 8 . ' 5 . 6 . ' b7 . A . |
bassVel : | 8 . 6 . ' 7 . 6 . ' 6 . 6 . ' 7 . 5 . |
```
Picked root-fifth-octave groove in beats 1-2, then 5, 6, b7, A through beats 3-4.

```pattern
style: indiePick
card: Rock/Bass/alt-indie-rock
genre: Rock
subgenre: alt-indie-rock
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-142
progression: | Em | C | G | D | Em | C | Am | B7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..52
bass    : | R . 5 . ' R . 8 . ' 5 . R . ' R . A . | R . 5 . ' R . 8 . ' 5 . R . ' R . A . | R . 5 . ' R . 8 . ' 5 . R . ' R . R . | R . 5 . ' R . 8 . ' 5 . R . ' 5 . A . | R . 5 . ' R . 8 . ' 5 . R . ' R . A . | R . 5 . ' R . 8 . ' 5 . R . ' R . A . | R . 5 . ' R . 5 . ' 5 . R . ' R . A . | R . 5 . ' R . 8 . ' 5 . 6 . ' b7 . A . |
bassVel : | 8 . 6 . ' 7 . 6 . ' 6 . 7 . ' 7 . 5 . | 8 . 6 . ' 7 . 6 . ' 6 . 7 . ' 7 . 5 . | 8 . 6 . ' 7 . 6 . ' 6 . 7 . ' 7 . 5 . | 8 . 6 . ' 7 . 6 . ' 6 . 7 . ' 6 . 5 . | 8 . 6 . ' 7 . 6 . ' 6 . 7 . ' 7 . 5 . | 8 . 6 . ' 7 . 6 . ' 6 . 7 . ' 7 . 5 . | 8 . 6 . ' 7 . 5 . ' 6 . 7 . ' 7 . 5 . | 8 . 6 . ' 7 . 6 . ' 6 . 6 . ' 7 . 5 . |```
Bars 1, 2, 5, and 6 anchor the picked root-fifth-octave cell; bar 3 replaces the last chromatic approach with the root (1 step); bar 4 moves the last group to 5 and A; bar 7 drops the beat-2 octave to the fifth (1 step); bar 8 walks 5, 6, b7, A into the chorus.

```pattern
style: indiePick
card: Rock/Bass/alt-indie-rock
genre: Rock
subgenre: alt-indie-rock
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-142
progression: | G | D | Em | C | G | D | C | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..55
bass    : | R . 8 . ' 5 . R . ' 8 . 5 . ' R . 8 . | R . 8 . ' 5 . R . ' 8 . 5 . ' R . 8 . | R . 8 . ' 5 . R . ' 8 . 5 . ' R . R . | R . 8 . ' 5 . R . ' 8 . 5 . ' 5 . A . | R . 8 . ' 5 . R . ' 8 . 5 . ' R . 8 . | R . 8 . ' 5 . R . ' 8 . 5 . ' R . 8 . | R . 8 . ' 5 . R . ' 8 . b7 . ' R . 8 . | R . 8 . ' 5 . R . ' 5 . 6 . ' b7 . A . |
bassVel : | 9 . 7 . ' 7 . 8 . ' 8 . 7 . ' 8 . 7 . | 9 . 7 . ' 7 . 8 . ' 8 . 7 . ' 8 . 7 . | 9 . 7 . ' 7 . 8 . ' 8 . 7 . ' 8 . 6 . | 9 . 7 . ' 7 . 8 . ' 8 . 7 . ' 6 . 5 . | 9 . 7 . ' 7 . 8 . ' 8 . 7 . ' 8 . 7 . | 9 . 7 . ' 7 . 8 . ' 8 . 7 . ' 8 . 7 . | 9 . 7 . ' 7 . 8 . ' 8 . 7 . ' 8 . 7 . | 9 . 7 . ' 7 . 8 . ' 7 . 7 . ' 6 . 5 . |```
Chorus lifts over verse8 with octave motion on beat 1 and 3, a wider register and higher velocity; bar 3 settles the approach to the root, bar 4 adds a 5 to A turnaround in its last group, bar 7 drops the third beat to b7, and bar 8 climbs 5, 6, b7, A into the next section.

## 8. halftime-rock

```pattern
style: halftime-rock
card: Rock/Bass/halftime-rock
genre: Rock
subgenre: halftime-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-88
register: MIDI 28..50
bass    : | R ~ ~ ~ ' ~ ~ . . ' R ~ ~ ~ ' 5 ~ . . |
bassVel : | 9 . . . ' . . . . ' 7 . . . ' 7 . . . |
```
Half-time cell: a long root on 1, held through the 'and' of 2, a second root on beat 3 and a fifth at the end of the bar, leaving beat 4 open.

```pattern
style: halftime-rock
card: Rock/Bass/halftime-rock
genre: Rock
subgenre: halftime-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-88
register: MIDI 28..50
bass    : | R ~ ~ ~ ' ~ ~ . x ' R ~ ~ ~ ' 5 ~ 8 ~ |
bassVel : | 9 . . . ' . . . 3 ' 7 . . . ' 7 . 6 . |
```
Varies verseCell1 in 2 steps: adds a dead note before beat 3 and lifts the last note to the octave.

```pattern
style: halftime-rock
card: Rock/Bass/halftime-rock
genre: Rock
subgenre: halftime-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-88
register: MIDI 28..50
bass    : | R ~ ~ ~ ' ~ ~ . . ' 5 . 6 . ' b7 . A . |
bassVel : | 9 . . . ' . . . . ' 7 . 7 . ' 6 . 5 . |
```
Holds the root through beat 2, then walks 5, 6, b7, A in the last two beats.

## 9. southern-rock

```pattern
style: southern-rock
card: Rock/Bass/southern-rock
genre: Rock
subgenre: southern-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-112
register: MIDI 28..48
bass    : | R . 5 . ' 6 . b7 . ' R . 5 . ' 6 . b7 . |
bassVel : | 8 . 6 . ' 7 . 7 . ' 8 . 6 . ' 7 . 7 . |
```
Southern boogie walk: root, fifth, sixth and b7 in 8ths, returning to the root on every beat 1.

```pattern
style: southern-rock
card: Rock/Bass/southern-rock
genre: Rock
subgenre: southern-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-112
register: MIDI 28..48
bass    : | R . 5 . ' 6 . R . ' R . 5 . ' 6 . A . |
bassVel : | 8 . 6 . ' 7 . 6 . ' 8 . 6 . ' 7 . 5 . |
```
Varies verseCell1 in 2 steps: returns to the root on the 'and' of 2 and approaches the next chord from below on the last 8th.

```pattern
style: southern-rock
card: Rock/Bass/southern-rock
genre: Rock
subgenre: southern-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-112
register: MIDI 28..48
bass    : | R . 5 . ' 6 . b7 . ' 5 . 6 . ' b7 . A . |
bassVel : | 8 . 6 . ' 7 . 7 . ' 7 . 7 . ' 6 . 5 . |
```
Boogie walk through beats 1-2, then 5, 6, b7, A through beats 3-4 into the chorus.

## 10. post-rock

```pattern
style: post-rock
card: Rock/Bass/post-rock
genre: Rock
subgenre: post-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-116
register: MIDI 28..50
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ . |
bassVel : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
Post-rock quiet layer: one held root, then a held fifth, with the rest of the bar empty.

```pattern
style: post-rock
card: Rock/Bass/post-rock
genre: Rock
subgenre: post-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-116
register: MIDI 28..50
bass    : | R ~ ~ ~ ' ~ ~ . x ' 5 ~ ~ 8 ' ~ ~ ~ . |
bassVel : | 6 . . . ' . . . 3 ' 5 . . 6 ' . . . . |
```
Varies verseCell1 in 2 steps: adds a dead note before the fifth and lifts the held fifth to the octave.

```pattern
style: post-rock
card: Rock/Bass/post-rock
genre: Rock
subgenre: post-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-116
register: MIDI 28..50
bass    : | R ~ ~ ~ ' ~ ~ . x ' 5 ~ 6 ~ ' b7 ~ A ~ |
bassVel : | 6 . . . ' . . . 3 ' 5 . 5 . ' 4 . 4 . |
```
Holds the root through beat 2, then a slow 5, 6, b7, A climb in half notes across beats 3-4.
