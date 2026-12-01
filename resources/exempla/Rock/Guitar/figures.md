# Rock / Guitar: Pattern Figures

Structure-only idiomatic guitar figures for all ten Rock styles. Real timing and velocity curves come from real-player performances (see `_datasets/`); these blocks carry structure, not feel.

```pattern
style: classic-rock
card: Rock/Guitar/classic-rock
genre: Rock
subgenre: classic-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
register: MIDI 45..79
guitar[open5]       : | R+5 ~ ~ ~ ' . . R+5 . ' R+5 ~ ~ ~ ' . . . . |
guitarVel           : | 7 . . . ' . . 6 . ' 6 . . . ' . . . . |
```
Classic rock open-fifth anchor: a quarter on beat 1, a push on the 'and' of 2, a quarter on beat 3 and a push on the 'and' of 4, each chord held through the gap that follows.

```pattern
style: classic-rock
card: Rock/Guitar/classic-rock
genre: Rock
subgenre: classic-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
register: MIDI 45..79
guitar[open5]       : | R+5 ~ ~ ~ ' . . R+5 . ' R+5 ~ ~ ~ ' . . R+5 . |
guitarVel           : | 7 . . . ' . . 6 . ' 6 . . . ' . . 6 . |
```
Varies verseCell1 in 1 step: adds a fifth on the 'and' of 4 so the bar pushes into the next.

```pattern
style: classic-rock
card: Rock/Guitar/classic-rock
genre: Rock
subgenre: classic-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
register: MIDI 45..79
guitar[open5]       : | R+5 ~ ~ ~ ' . . R+5 . ' R+5 ~ R+5 ~ ' R+5 ~ x . |
guitarVel           : | 7 . . . ' . . 6 . ' 6 . 6 . ' 7 . 3 . |
```
Keeps beats 1-2, then plays a short fifth on 3, re-attacks on the 'and' of 3 and chokes on the 'and' of 4 to set up the next section.

```pattern
style: classic-rock
card: Rock/Guitar/classic-rock
genre: Rock
subgenre: classic-rock
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-124
progression: | Em | C | G | D | Em | C | Am | B7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..79
guitar[open5]       : | R+5 ~ ~ ~ ' . . R+5 . ' R+5 ~ ~ ~ ' . . R+5 . | R+5 ~ ~ ~ ' . . R+5 . ' R+5 ~ ~ ~ ' . . R+5 . | R+5 ~ ~ ~ ' . . R+5 R+5 ' R+5 ~ ~ ~ ' . . . . | R+5 ~ ~ ~ ' . . R+5 . ' R+5 ~ ~ ~ ' R+5 ~ x x | R+5 ~ ~ ~ ' . . R+5 . ' R+5 ~ ~ ~ ' . . R+5 . | R+5 ~ ~ ~ ' . . R+5 . ' R+5 ~ ~ ~ ' . . R+5 . | R+5 ~ ~ ~ ' . . R+5 . ' R+5 ~ R+5 ~ ' . . . . | R+5 ~ ~ ~ ' . . R+5 . ' R+5 R+5 R+5 R+5 ' R+5 R+5 x x |
guitarVel           : | 7 . . . ' . . 6 . ' 6 . . . ' . . 7 . | 7 . . . ' . . 6 . ' 6 . . . ' . . 7 . | 7 . . . ' . . 6 6 ' 6 . . . ' . . . . | 7 . . . ' . . 6 . ' 6 . . . ' 8 . 3 3 | 7 . . . ' . . 6 . ' 6 . . . ' . . 7 . | 7 . . . ' . . 6 . ' 6 . . . ' . . 7 . | 7 . . . ' . . 6 . ' 6 . 6 . ' . . . . | 7 . . . ' . . 6 . ' 8 6 8 6 ' 9 8 4 3 |```
Bars 1, 2, 5 and 6 hold the open-fifth anchor. Bar 3 adds a hit on the 'a' of 2 and leaves the 'and' of 4 open (2 steps). Bar 4 adds a beat-4 hit, a ring on the 'e' of 4 and two chokes, all inside the last group (4 steps). Bar 7 adds a push on the 'and' of 3 and drops the 'and' of 4 (2 steps). Bar 8 turns beats 3-4 into a run of 16th-note fifths and ends on two dead notes, a bigger fill than bar 4.

```pattern
style: classic-rock
card: Rock/Guitar/classic-rock
genre: Rock
subgenre: classic-rock
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-124
progression: | G | D | Em | C | G | D | C | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..79
guitar[open5]       : | R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ | R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ | R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ ' R+5 ~ R+5 R+5 | R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ ' R+5 R+5 x x | R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ | R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ | R+5 ~ R+5 ~ ' R+5 ~ . R+5 ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ | R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ ' R+5 R+5 R+5 R+5 ' R+5 R+5 x x |
guitarVel           : | 8 . 7 . ' 8 . 7 . ' 8 . 7 . ' 8 . 9 . | 8 . 7 . ' 8 . 7 . ' 8 . 7 . ' 8 . 9 . | 8 . 7 . ' 8 . 7 . ' 8 . 7 . ' 8 . 9 9 | 8 . 7 . ' 8 . 7 . ' 8 . 7 . ' 9 8 4 3 | 8 . 7 . ' 8 . 7 . ' 8 . 7 . ' 8 . 9 . | 8 . 7 . ' 8 . 7 . ' 8 . 7 . ' 8 . 9 . | 8 . 7 . ' 8 . . 8 ' 8 . 7 . ' 8 . 9 . | 8 . 7 . ' 8 . 7 . ' 9 8 9 8 ' 9 8 4 3 |```
Chorus lifts with continuous 8th-note downstrokes at higher velocity. Bar 3 adds a hit on the 'a' of 4 (1 step). Bar 4 fills the last group with a 16th and two chokes (3 steps). Bar 7 drops the 'and' of 2 hit and re-attacks on the 'a' of 2 (2 steps). Bar 8 turns beats 3-4 into 16th-note fifths and ends on chokes, bigger than bar 4.

```pattern
style: hard-rock
card: Rock/Guitar/hard-rock
genre: Rock
subgenre: hard-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-144
register: MIDI 45..79
guitar[open5]       : | R+5 ~ R+5 ~ ' R+5 ~ . . ' R+5 ~ R+5 ~ ' . . R+5 ~ |
guitarVel           : | 8 . 7 . ' 8 . . . ' 8 . 7 . ' . . 9 . |
```
Palm-muted open-fifth riff: accents on 1, the 'and' of 1, beat 2, beat 3 and the 'and' of 3, with syncopated space before the 'and' of 4.

```pattern
style: hard-rock
card: Rock/Guitar/hard-rock
genre: Rock
subgenre: hard-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-144
register: MIDI 45..79
guitar[open5]       : | R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ ' . . R+5 x |
guitarVel           : | 8 . 7 . ' 8 . 7 . ' 8 . 7 . ' . . 9 4 |
```
Varies verseCell1 in 2 steps: adds a chug on the 'and' of 2 and chokes the final 'a' of 4.

```pattern
style: hard-rock
card: Rock/Guitar/hard-rock
genre: Rock
subgenre: hard-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-144
register: MIDI 45..79
guitar[open5]       : | R+5 ~ R+5 ~ ' R+5 ~ . . ' R+5 ~ R+5 ~ ' R+5 ~ x x |
guitarVel           : | 8 . 7 . ' 8 . . . ' 8 . 7 . ' 9 . 4 3 |
```
Beats 1-2 keep the palm-muted riff, then beats 3-4 climb through two held fifths and end on a two-step choke.

```pattern
style: garage-rock
card: Rock/Guitar/garage-rock
genre: Rock
subgenre: garage-rock
part: verseCell1
same_as: Rock/Guitar/classic-rock
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-144
register: MIDI 45..79
guitar[open5]       : | R+5 ~ ~ ~ ' . . R+5 . ' R+5 ~ ~ ~ ' . . . . |
guitarVel           : | 7 . . . ' . . 6 . ' 6 . . . ' . . . . |```
Loose garage comp: a quarter-note fifth on 1, a short push on the 'and' of 2, a quarter on 3 and open space in beat 4. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: garage-rock
card: Rock/Guitar/garage-rock
genre: Rock
subgenre: garage-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-144
register: MIDI 45..79
guitar[open5]       : | R+5 ~ ~ ~ ' . . R+5 . ' R+5 ~ ~ ~ ' . . R+5 . |
guitarVel           : | 7 . . . ' . . 6 . ' 6 . . . ' . . 6 . |
```
Varies verseCell1 in 1 step: adds a fifth on the 'and' of 4 so the bar runs straight into the next.

```pattern
style: garage-rock
card: Rock/Guitar/garage-rock
genre: Rock
subgenre: garage-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-144
register: MIDI 45..79
guitar[open5]       : | R+5 ~ ~ ~ ' . . R+5 . ' R+5 ~ . . ' R+5 ~ x . |
guitarVel           : | 7 . . . ' . . 6 . ' 6 . . . ' 7 . 3 . |
```
Holds the first two beats, then a quarter on 3 and a choked push on the 'and' of 4.

```pattern
style: punk
card: Rock/Guitar/punk
genre: Rock
subgenre: punk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-192
register: MIDI 45..79
guitar[open5]       : | R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ |
guitarVel           : | 8 . 8 . ' 8 . 7 . ' 8 . 8 . ' 8 . 9 . |
```
Straight 8th-note downstrokes on an open fifth, every 8th attacked and held; the right hand never alternate-picks.

```pattern
style: punk
card: Rock/Guitar/punk
genre: Rock
subgenre: punk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-192
register: MIDI 45..79
guitar[open5]       : | R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ ' R+5 ~ x x |
guitarVel           : | 8 . 8 . ' 8 . 7 . ' 8 . 8 . ' 8 . 4 3 |
```
Varies verseCell1 in 2 steps: the final 8th and the 16th after it become dead-note chokes, the standard punk phrase ending.

```pattern
style: punk
card: Rock/Guitar/punk
genre: Rock
subgenre: punk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-192
register: MIDI 45..79
guitar[open5]       : | R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ ' R+5 ~ . . ' R+5 ~ x x |
guitarVel           : | 8 . 8 . ' 8 . 7 . ' 9 . . . ' 8 . 4 3 |
```
Beats 1-2 keep the 8ths, beat 3 stops after one hit, and the 'and' of 4 answers with a choke.

```pattern
style: pop-punk
card: Rock/Guitar/pop-punk
genre: Rock
subgenre: pop-punk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 156-184
register: MIDI 45..79
guitar[open5]       : | R+5 ~ R+5 ~ ' R+5 ~ R+5 . ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ |
guitarVel           : | 8 . 7 . ' 8 . 7 . ' 8 . 7 . ' 8 . 9 . |
```
Palm-muted open-fifth 8ths with light accents on 1, 3 and the 'and' of 4; short holds keep every chug tight.

```pattern
style: pop-punk
card: Rock/Guitar/pop-punk
genre: Rock
subgenre: pop-punk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 156-184
register: MIDI 45..79
guitar[open5]       : | R+5 ~ R+5 ~ ' R+5 ~ R+5 R+5 ' R+5 ~ R+5 ~ ' R+5 ~ R+5 x |
guitarVel           : | 8 . 7 . ' 8 . 7 6 ' 8 . 7 . ' 8 . 9 4 |
```
Varies verseCell1 in 2 steps: adds a 16th chug on the 'a' of 2 and chokes the final 16th.

```pattern
style: pop-punk
card: Rock/Guitar/pop-punk
genre: Rock
subgenre: pop-punk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 156-184
register: MIDI 45..79
guitar[open5]       : | R+5 ~ R+5 ~ ' R+5 ~ R+5 . ' R+5 ~ . . ' R+5 ~ x x |
guitarVel           : | 8 . 7 . ' 8 . 7 . ' 9 . . . ' 9 . 4 3 |
```
Beats 1-2 keep the muted 8ths, beat 3 opens into a held fifth and the last 8th is choked.

```pattern
style: grunge
card: Rock/Guitar/grunge
genre: Rock
subgenre: grunge
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-132
register: MIDI 45..79
guitar[open5]       : | R+5 ~ . . ' R+5 ~ . . ' . . R+5 ~ ' . . R+5 ~ |
guitarVel           : | 7 . . . ' 6 . . . ' . . 7 . ' . . 6 . |
```
Slack open-fifth figure: a hit on 1 that rings, a second on the 'and' of 2, then a late hit on beat 3 and the 'and' of 4, with the rests left noisy.

```pattern
style: grunge
card: Rock/Guitar/grunge
genre: Rock
subgenre: grunge
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-132
register: MIDI 45..79
guitar[open5]       : | R+5 ~ . . ' R+5 ~ . . ' . . R+5 ~ ' . R+5 R+5 ~ |
guitarVel           : | 7 . . . ' 6 . . . ' . . 7 . ' . 6 5 . |
```
Varies verseCell1 in 1 step: adds an extra ring on the 'e' of 4 before the final hit.

```pattern
style: grunge
card: Rock/Guitar/grunge
genre: Rock
subgenre: grunge
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-132
register: MIDI 45..79
guitar[open5]       : | R+5 ~ . . ' R+5 ~ . . ' R+5 ~ . . ' . R+5 x x |
guitarVel           : | 7 . . . ' 6 . . . ' 7 . . . ' . 6 3 3 |
```
Keeps the first half, then hits beat 3 and leaves two dead-note scrapes across the last 8th.

```pattern
style: alt-indie-rock
card: Rock/Guitar/alt-indie-rock
genre: Rock
subgenre: alt-indie-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 116-152
register: MIDI 45..79
guitar[shell]       : | R+5 ~ ~ ~ ' . . R+5 . ' R+5 ~ ~ ~ ' . . . . |
guitarVel           : | 6 . . . ' . . 5 . ' 5 . . . ' . . . . |
```
Clean shell comp: a two-note fifth on 1, a push on the 'and' of 2, a quarter on 3 and space in beat 4.

```pattern
style: alt-indie-rock
card: Rock/Guitar/alt-indie-rock
genre: Rock
subgenre: alt-indie-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 116-152
register: MIDI 45..79
guitar[shell]       : | R+5 ~ ~ ~ ' . . R+5 . ' R+5 ~ ~ ~ ' . . 5+8 ~ |
guitarVel           : | 6 . . . ' . . 5 . ' 5 . . . ' . . 5 . |
```
Varies verseCell1 in 2 steps: turns the last hit into a fifth-plus-octave shell and lets it ring into the next bar.

```pattern
style: alt-indie-rock
card: Rock/Guitar/alt-indie-rock
genre: Rock
subgenre: alt-indie-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 116-152
register: MIDI 45..79
guitar[shell]       : | R+5 ~ . . ' . . R+5 . ' 5+8 ~ . . ' R+5 ~ . . |
guitarVel           : | 6 . . . ' . . 5 . ' 5 . . . ' 6 . . . |
```
Beats 1-2 keep the shell, then the fifth-plus-octave shell rings on beat 3 and the fifth returns on beat 4.

```pattern
style: halftime-rock
card: Rock/Guitar/halftime-rock
genre: Rock
subgenre: halftime-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-88
register: MIDI 45..79
guitar[open5]       : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
guitarVel           : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
```
Half-time open fifth: one held chord on 1 and one on 3, each left to ring for two full beats.

```pattern
style: halftime-rock
card: Rock/Guitar/halftime-rock
genre: Rock
subgenre: halftime-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-88
register: MIDI 45..79
guitar[open5]       : | R+5 ~ ~ ~ ' ~ ~ ~ x ' R+5 ~ ~ ~ ' ~ ~ ~ x |
guitarVel           : | 7 . . . ' . . . 3 ' 6 . . . ' . . . 3 |
```
Varies verseCell1 in 2 steps: chokes the ring on the 'a' of 2 and again on the 'a' of 4.

```pattern
style: halftime-rock
card: Rock/Guitar/halftime-rock
genre: Rock
subgenre: halftime-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-88
register: MIDI 45..79
guitar[open5]       : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ . . ' R+5 ~ x x |
guitarVel           : | 7 . . . ' . . . . ' 6 . . . ' 8 . 3 3 |
```
Holds the first two beats, then a short fifth on 3 and a choked fifth on the 'and' of 4.

```pattern
style: southern-rock
card: Rock/Guitar/southern-rock
genre: Rock
subgenre: southern-rock
part: verseCell1
same_as: Rock/Guitar/alt-indie-rock
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
register: MIDI 45..79
guitar[shell]       : | R+5 ~ ~ ~ ' . . R+5 . ' R+5 ~ ~ ~ ' . . . . |
guitarVel           : | 7 . . . ' . . 6 . ' 6 . . . ' . . . . |```
Double-stop shell comp: a root-fifth on 1, a push on the 'and' of 2, a quarter on 3 and open space. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: southern-rock
card: Rock/Guitar/southern-rock
genre: Rock
subgenre: southern-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
register: MIDI 45..79
guitar[shell]       : | R+5 ~ ~ ~ ' . . R+5 . ' R+5 ~ ~ ~ ' . . 5+8 ~ |
guitarVel           : | 7 . . . ' . . 6 . ' 6 . . . ' . . 6 . |
```
Varies verseCell1 in 2 steps: the last hit becomes a fifth-plus-octave shell and rings through the 'a' of 4.

```pattern
style: southern-rock
card: Rock/Guitar/southern-rock
genre: Rock
subgenre: southern-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
register: MIDI 45..79
guitar[shell]       : | R+5 ~ . . ' . . R+5 . ' R+5 ~ 5+8 ~ ' R+5 ~ x . |
guitarVel           : | 7 . . . ' . . 6 . ' 6 . 6 . ' 7 . 3 . |
```
Beats 1-2 keep the double stop, then a fifth-plus-octave shell on 3 and a choked fifth on the 'and' of 4.

```pattern
style: post-rock
card: Rock/Guitar/post-rock
genre: Rock
subgenre: post-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-124
register: MIDI 45..79
guitar[mono]        : | R ~ 5 ~ ' 8 ~ 5 ~ ' R ~ 5 ~ ' 8 ~ 5 ~ |
guitarVel           : | 5 . 4 . ' 5 . 4 . ' 5 . 4 . ' 5 . 6 . |
```
Clean mono arpeggio: root, fifth and octave in 8ths, each note left ringing into the next.

```pattern
style: post-rock
card: Rock/Guitar/post-rock
genre: Rock
subgenre: post-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-124
register: MIDI 45..79
guitar[mono]        : | R ~ 5 ~ ' 8 ~ 9 ~ ' R ~ 5 ~ ' 8 ~ 5 x |
guitarVel           : | 5 . 4 . ' 5 . 4 . ' 5 . 4 . ' 5 . 4 3 |
```
Varies verseCell1 in 2 steps: the second 8th of beat 2 becomes a ninth and the final 16th is a dead note.

```pattern
style: post-rock
card: Rock/Guitar/post-rock
genre: Rock
subgenre: post-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-124
register: MIDI 45..79
guitar[mono]        : | R ~ 5 ~ ' 8 ~ 5 ~ ' R ~ 5 ~ ' 8 ~ x . |
guitarVel           : | 5 . 4 . ' 5 . 4 . ' 5 . 4 . ' 6 . 3 . |
```
The arpeggio runs through beats 1-2, then a fifth and octave ring on 3 and a dead note closes beat 4.
