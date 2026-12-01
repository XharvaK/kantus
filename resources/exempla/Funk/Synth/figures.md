# Funk / Synth: Pattern Figures

Structure-only idiomatic synth figures for all seven Funk styles. Timing and velocity feel come from recorded performances where available (see `_datasets/`); no open real-player funk synth dataset exists, so these blocks carry structure only.

## 1. 70s-funk

```pattern
style: 70s-funk
card: Funk/Synth/70s-funk
genre: Funk
subgenre: 70s-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 45..88
synth[mono]   : | R . 5 . ' b7 . 8 . ' R . 9 . ' 5 . b7 A |
synthVel      : | 8 . 6 . ' 6 . 6 . ' 8 . 6 . ' 6 . 5 6 |
```
Monophonic Minimoog-style anchor: root on the One, fifth on the 'and' of 1, flat seventh on beat 2, octave on the 'and' of 2, root on beat 3, ninth on the 'and' of 3, fifth on beat 4, flat seventh on the 'and' of 4 and a chromatic approach on the 'a' of 4.

```pattern
style: 70s-funk
card: Funk/Synth/70s-funk
genre: Funk
subgenre: 70s-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 45..88
synth[mono]   : | R . 5 . ' 6 . 8 . ' R . 9 . ' b7 . b7 A |
synthVel      : | 8 . 6 . ' 6 . 6 . ' 8 . 6 . ' 6 . 5 6 |
```
Varies verseCell1 in 2 steps: the flat seventh on beat 2 becomes a sixth and the fifth on beat 4 becomes a flat seventh.

```pattern
style: 70s-funk
card: Funk/Synth/70s-funk
genre: Funk
subgenre: 70s-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 45..88
synth[mono]   : | R . 5 . ' b7 . 8 . ' R . 5 . ' b7 . A . |
synthVel      : | 8 . 6 . ' 6 . 6 . ' 8 . 7 . ' 6 . 7 . |
```
Keeps the phrase in beats 1 and 2, then turns in the last 2 beats with a rise to the next section, ending on the approach note or the upper voicing.

```pattern
style: 70s-funk
card: Funk/Synth/70s-funk
genre: Funk
subgenre: 70s-funk
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | Em9 | Em9 | Em9 | Em9 | A13 | A13 | Em9 | B7#9 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..84
synth[mono]   : | R . 5 . ' b7 . 8 . ' R . 9 . ' 5 . b7 A | R . 5 . ' b7 . 8 . ' R . 9 . ' 5 . b7 A | R . b7 . ' b7 . 8 . ' R . b7 . ' 5 . b7 A | R . 5 . ' b7 . 8 . ' R . 9 . ' 8 6 5 A | R . 5 . ' b7 . 8 . ' R . 9 . ' 5 . b7 A | R . 5 . ' b7 . 8 . ' R . 9 . ' 5 . b7 A | R . 5 . ' b7 . b7 . ' R . 9 . ' 5 . 5 A | R . 5 . ' b7 . 8 . ' R 5 8 9 ' 5 6 b7 A |
synthVel      : | 8 . 6 . ' 6 . 6 . ' 8 . 6 . ' 6 . 5 6 | 8 . 6 . ' 6 . 6 . ' 8 . 6 . ' 6 . 5 6 | 8 . 6 . ' 6 . 6 . ' 8 . 7 . ' 6 . 5 6 | 8 . 6 . ' 6 . 6 . ' 8 . 6 . ' 7 6 6 8 | 8 . 6 . ' 6 . 6 . ' 8 . 6 . ' 6 . 5 6 | 8 . 6 . ' 6 . 6 . ' 8 . 6 . ' 6 . 5 6 | 8 . 6 . ' 6 . 6 . ' 8 . 6 . ' 6 . 6 6 | 8 . 6 . ' 6 . 6 . ' 8 6 7 7 ' 6 6 7 8 |```
Bars 1, 2, 5 and 6 are the identical anchor; bar 3 moves the fifth to a flat seventh and the ninth to a flat seventh (2 steps); bar 4 fills its last beat with 8-6-5-A (3 steps); bar 7 moves the octave to a flat seventh and the flat seventh to a fifth (2 steps); bar 8 climbs 5-8-9-5-6-b7-A (4 steps) into the chorus.

```pattern
style: 70s-funk
card: Funk/Synth/70s-funk
genre: Funk
subgenre: 70s-funk
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | Em9 | A13 | Em9 | A13 | Em9 | A13 | B7#9 | B7#9 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..88
synth[mono]   : | R b7 5 R ' . 8 . 5 ' R b7 5 8 ' . 9 b7 A | R b7 5 R ' . 8 . 5 ' R b7 5 8 ' . 9 b7 A | R b7 b7 R ' . 8 . 5 ' R b7 5 5 ' . 9 b7 A | R b7 5 R ' . 8 . 5 ' R b7 5 8 ' R b7 A R | R b7 5 R ' . 8 . 5 ' R b7 5 8 ' . 9 b7 A | R b7 5 R ' . 8 . 5 ' R b7 5 8 ' . 9 b7 A | R b7 5 R ' . b7 . 5 ' R 5 5 8 ' . 9 b7 A | R b7 5 R ' . 8 . 5 ' R 5 b7 8 ' R 5 9 A |
synthVel      : | 9 6 6 7 ' . 6 . 5 ' 9 6 6 7 ' . 6 6 7 | 9 6 6 7 ' . 6 . 5 ' 9 6 6 7 ' . 6 6 7 | 9 6 6 7 ' . 6 . 5 ' 9 6 6 7 ' . 6 6 7 | 9 6 6 7 ' . 6 . 5 ' 9 6 6 7 ' 7 6 7 8 | 9 6 6 7 ' . 6 . 5 ' 9 6 6 7 ' . 6 6 7 | 9 6 6 7 ' . 6 . 5 ' 9 6 6 7 ' . 6 6 7 | 9 6 6 7 ' . 6 . 5 ' 9 7 6 7 ' . 6 6 7 | 9 6 6 7 ' . 6 . 5 ' 9 6 7 7 ' 7 6 7 8 |```
Chorus lifts over verse8 with 16th-note motion, higher velocity and an octave jump in beat 2; bar 3 moves the fifth to a flat seventh and the octave to a fifth (2 steps); bar 4 fills its last beat with R-b7-A-R (4 steps); bar 7 adds a flat seventh on the 'e' of 2 and a fifth on the 'e' of 3 (2 steps); bar 8 runs 5-b7-8-R-5-9-A (5 steps) into the next section.


## 2. p-funk

```pattern
style: p-funk
card: Funk/Synth/p-funk
genre: Funk
subgenre: p-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-110
register: MIDI 45..88
synth[mono]   : | R ~ ~ ~ ' ~ ~ b7 ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ |
synthVel      : | 8 . . . ' . . 7 . ' . . . . ' 6 . . . |
```
Monophonic worm anchor: root held through beat 1 into the 'and' of 2, flat seventh held through beat 3, fifth held through beat 4, with one long slide between the three notes.

```pattern
style: p-funk
card: Funk/Synth/p-funk
genre: Funk
subgenre: p-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-110
register: MIDI 45..88
synth[mono]   : | R ~ ~ ~ ' ~ ~ 6 ~ ' ~ ~ ~ ~ ' b7 ~ ~ ~ |
synthVel      : | 8 . . . ' . . 7 . ' . . . . ' 6 . . . |
```
Varies verseCell1 in 2 steps: the held flat seventh becomes a sixth and the closing fifth becomes a flat seventh.

```pattern
style: p-funk
card: Funk/Synth/p-funk
genre: Funk
subgenre: p-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-110
register: MIDI 45..88
synth[mono]   : | R ~ ~ ~ ' ~ ~ b7 ~ ' R . . . ' R . . . |
synthVel      : | 8 . . . ' . . 7 . ' 6 . . . ' 6 . . . |
```
Keeps the phrase in beats 1 and 2, then turns in the last 2 beats with a rise to the next section, ending on the approach note or the upper voicing.


## 3. minneapolis-funk

```pattern
style: minneapolis-funk
card: Funk/Synth/minneapolis-funk
genre: Funk
subgenre: minneapolis-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 45..88
synth[triad]  : | R+3+5 . 3+5+8 . ' . . R+3+5 . ' . 3+5+8 . . ' R+3+5 . . . |
synthVel      : | 9 . 7 . ' . . 8 . ' . 6 . . ' 8 . . . |
```
Clipped poly-brass anchor: root-third-fifth triads on the One, the 'and' of 1, the 'and' of 2, the 'e' of 3 and beat 4.

```pattern
style: minneapolis-funk
card: Funk/Synth/minneapolis-funk
genre: Funk
subgenre: minneapolis-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 45..88
synth[triad]  : | R+3+5 . R+3+5 . ' . . R+3+5 . ' . R+3+5 . . ' R+3+5 . . . |
synthVel      : | 9 . 7 . ' . . 8 . ' . 6 . . ' 8 . . . |
```
Varies verseCell1 in 2 steps: the first inversion on the 'and' of 1 returns to root position and the 'e' of 3 does the same.

```pattern
style: minneapolis-funk
card: Funk/Synth/minneapolis-funk
genre: Funk
subgenre: minneapolis-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 45..88
synth[triad]  : | R+3+5 . 3+5+8 . ' . . R+3+5 . ' R+3+5 . 3+5+8 . ' R+3+5 . 3+5+8 . |
synthVel      : | 9 . 7 . ' . . 8 . ' 8 . 7 . ' 7 . 8 . |
```
Keeps the phrase in beats 1 and 2, then turns in the last 2 beats with a rise to the next section, ending on the approach note or the upper voicing.


## 4. funk-rock

```pattern
style: funk-rock
card: Funk/Synth/funk-rock
genre: Funk
subgenre: funk-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-126
register: MIDI 45..88
synth[mono]   : | R ~ R . ' b7 . 5 . ' R ~ b7 . ' 5 . 4 A |
synthVel      : | 9 . 6 . ' 6 . 6 . ' 9 . 7 . ' 6 . 6 7 |
```
Distorted mono riff anchor: root on the One and the 'and' of 1, flat seventh on beat 2, fifth on the 'and' of 2, root on beat 3, flat seventh on the 'and' of 3, fifth on beat 4, fourth on the 'and' of 4 and a chromatic approach on the 'a' of 4.

```pattern
style: funk-rock
card: Funk/Synth/funk-rock
genre: Funk
subgenre: funk-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-126
register: MIDI 45..88
synth[mono]   : | R ~ R . ' R . 5 . ' R ~ b7 . ' b7 . 4 A |
synthVel      : | 9 . 6 . ' 6 . 6 . ' 9 . 7 . ' 6 . 6 7 |
```
Varies verseCell1 in 2 steps: the flat seventh on beat 2 becomes a root and the fifth on beat 4 becomes a flat seventh.

```pattern
style: funk-rock
card: Funk/Synth/funk-rock
genre: Funk
subgenre: funk-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-126
register: MIDI 45..88
synth[mono]   : | R ~ R . ' b7 . 5 . ' R . 5 . ' b7 . A . |
synthVel      : | 9 . 6 . ' 6 . 6 . ' 8 . 7 . ' 6 . 7 . |
```
Keeps the phrase in beats 1 and 2, then turns in the last 2 beats with a rise to the next section, ending on the approach note or the upper voicing.


## 5. go-go

```pattern
style: go-go
card: Funk/Synth/go-go
genre: Funk
subgenre: go-go
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 94-106
register: MIDI 45..88
synth[triad]  : | . . R+3+5 . . . ' 3+5+8 . . R+3+5 . . ' . . 3+5+8 . . . ' R+3+5 . . 3+5+8 . . |
synthVel      : | . . 8 . . . ' 6 . . 7 . . ' . . 6 . . . ' 8 . . 7 . . |
```
Swung synth-brass anchor: root-third-fifth triads on the swung 'a' of 1, the 'and' of 2, the 'a' of 3 and the 'and' of 4.

```pattern
style: go-go
card: Funk/Synth/go-go
genre: Funk
subgenre: go-go
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 94-106
register: MIDI 45..88
synth[triad]  : | . . R+3+5 . . . ' R+3+5 . . R+3+5 . . ' . . 3+5+8 . . . ' R+3+5 . . R+3+5 . . |
synthVel      : | . . 8 . . . ' 6 . . 7 . . ' . . 6 . . . ' 8 . . 7 . . |
```
Varies verseCell1 in 2 steps: the first inversion in beat 2 returns to root position and the last stab does the same.

```pattern
style: go-go
card: Funk/Synth/go-go
genre: Funk
subgenre: go-go
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 94-106
register: MIDI 45..88
synth[triad]  : | . . R+3+5 . . . ' 3+5+8 . . R+3+5 . . ' R+3+5 . . 3+5+8 . . ' R+3+5 . . 3+5+8 . R+3+5 |
synthVel      : | . . 8 . . . ' 6 . . 7 . . ' 7 . . 6 . . ' 7 . . 6 . 8 |
```
Keeps the phrase in beats 1 and 2, then turns in the last 2 beats with a rise to the next section, ending on the approach note or the upper voicing.


## 6. jazz-funk

```pattern
style: jazz-funk
card: Funk/Synth/jazz-funk
genre: Funk
subgenre: jazz-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-116
register: MIDI 45..88
synth[cluster]: | R+b7+9+3 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7+9+3 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel      : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
Warm poly pad anchor: four-note root-flat7-ninth-third voicings held for beats 1-2 and 3-4, with a slow filter and no sharp attack.

```pattern
style: jazz-funk
card: Funk/Synth/jazz-funk
genre: Funk
subgenre: jazz-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-116
register: MIDI 45..88
synth[cluster]: | R+b7+9+3 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9+b7 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel      : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
Varies verseCell1 in 2 steps: the second half-bar moves to a root-fifth-ninth-flat7 voicing.

```pattern
style: jazz-funk
card: Funk/Synth/jazz-funk
genre: Funk
subgenre: jazz-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-116
register: MIDI 45..88
synth[cluster]: | R+b7+9+3 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7+9+3 . . . ' R+b7+9+3 . . . |
synthVel      : | 6 . . . ' . . . . ' 6 . . . ' 6 . . . |
```
Keeps the phrase in beats 1 and 2, then turns in the last 2 beats with a rise to the next section, ending on the approach note or the upper voicing.


## 7. boogie

```pattern
style: boogie
card: Funk/Synth/boogie
genre: Funk
subgenre: boogie
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-118
register: MIDI 45..88
synth[triad]  : | R+3+5 . R+3+5 . ' R+3+5 . 3+5+8 . ' R+3+5 . R+3+5 . ' R+3+5 . 3+5+8 . |
synthVel      : | 9 . 7 . ' 7 . 6 . ' 8 . 7 . ' 7 . 6 . |
```
Bright poly-synth anchor: root-third-fifth triads on every 8th, clipped and even.

```pattern
style: boogie
card: Funk/Synth/boogie
genre: Funk
subgenre: boogie
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-118
register: MIDI 45..88
synth[triad]  : | R+3+5 . R+3+5 . ' 3+5+8 . 3+5+8 . ' R+3+5 . R+3+5 . ' 3+5+8 . 3+5+8 . |
synthVel      : | 9 . 7 . ' 7 . 6 . ' 8 . 7 . ' 7 . 6 . |
```
Varies verseCell1 in 2 steps: the stabs on beat 2 and beat 4 flip to a first-inversion triad.

```pattern
style: boogie
card: Funk/Synth/boogie
genre: Funk
subgenre: boogie
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-118
register: MIDI 45..88
synth[triad]  : | R+3+5 . R+3+5 . ' R+3+5 . 3+5+8 . ' R+3+5 . 3+5+8 . ' R+3+5 . 3+5+8 . |
synthVel      : | 9 . 7 . ' 7 . 6 . ' 8 . 7 . ' 7 . 8 . |
```
Keeps the phrase in beats 1 and 2, then turns in the last 2 beats with a rise to the next section, ending on the approach note or the upper voicing.

