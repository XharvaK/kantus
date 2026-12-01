# Ballad-Songwriter / Keys: Pattern Figures

Structure-only idiomatic keyboard figures for all six Ballad-Songwriter styles. The harmony lives here; real timing and velocity come from recordings.

## 1. piano-ballad (Kantus id: `balladPiano`)

```pattern
style: balladPiano
card: Ballad-Songwriter/Keys/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
register: MIDI 40..84
keysLH[unison+12] : | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel         : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]     : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ 3+5+8 ~ |
keysRHVel         : | 6 . . . ' . . . . ' 5 . . . ' . . 4 . |
```
Left-hand octaves on 1 and 3, right-hand triad on the same two beats with an add9 colour on the last 16th.

```pattern
style: balladPiano
card: Ballad-Songwriter/Keys/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
register: MIDI 40..84
keysLH[unison+12] : | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel         : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]     : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ 3+5+8 ~ ' ~ ~ 3+5+8 ~ |
keysRHVel         : | 6 . . . ' . . . . ' 5 . 4 . ' . . 4 . |
```
Varies verseCell1 in 1 step: an inner-voice add9 lift on the 'and' of 3, answered on the last 16th.

```pattern
style: balladPiano
card: Ballad-Songwriter/Keys/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
register: MIDI 40..84
keysLH[unison+12] : | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ R+8 ~ ' R+8 ~ ~ ~ |
keysLHVel         : | 7 . . . ' . . . . ' 7 . 6 . ' 6 . . . |
keysRH[triad]     : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ 3+5+8 ~ ' 3+5+9 ~ 3+5+8 ~ |
keysRHVel         : | 6 . . . ' . . . . ' 6 . 6 . ' 6 . 6 . |
```
Holds the two-beat comp, then climbs through add9 and 9th colours in beats 3 and 4, both hands moving by step.

```pattern
style: balladPiano
card: Ballad-Songwriter/Keys/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-72
progression: | Am | F | C | G | Am | F | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
keysLH[unison+12] : | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' R+8 ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ R+8 ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ R+8 ~ ' R+8 ~ ~ ~ |
keysLHVel         : | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' 5 . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . 5 . ' . . . . | 7 . . . ' . . . . ' 7 . 6 . ' 7 . . . |
keysRH[triad]     : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ 3+5+8 ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ 3+5+8 ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ 3+5+8 ~ ' ~ ~ 3+5+8 ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' 3+5+9 ~ 3+5+8 ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ 3+5+8 ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ 3+5+8 ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ 3+5+8 ~ ' ~ ~ 3+5+9 ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ 3+5+9 ~ ' 3+5+8 ~ ~ ~ |
keysRHVel         : | 6 . . . ' . . . . ' 5 . . . ' . . 4 . | 6 . . . ' . . . . ' 5 . . . ' . . 4 . | 6 . . . ' . . . . ' 5 . 4 . ' . . 4 . | 6 . . . ' . . . . ' 5 . . . ' 5 . 4 . | 6 . . . ' . . . . ' 5 . . . ' . . 4 . | 6 . . . ' . . . . ' 5 . . . ' . . 4 . | 6 . . . ' . . . . ' 5 . 4 . ' . . 4 . | 7 . . . ' . . . . ' 6 . 6 . ' 7 . . . |```
Bars 1, 2, 5 and 6 anchor the two-beat comp; bar 3 adds an add9 on the 'and' of 3 (1 step); bar 4 turns inside its last beat with a 9th to add9 cadence; bar 7 adds an add9 on the 'and' of 4 and a left-hand octave on the 'and' of 3 (2 steps); bar 8 opens into a rising two-beat cadence.

```pattern
style: balladPiano
card: Ballad-Songwriter/Keys/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-72
progression: | C | G | Am | F | C | G | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..88
keysLH[unison+12] : | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' R+8 ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ R+8 ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ R+8 ~ ' R+8 ~ ~ ~ |
keysLHVel         : | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' 5 . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . 6 . ' . . . . | 8 . . . ' . . . . ' 7 . 7 . ' 7 . . . |
keysRH[cluster]   : | R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ 3+5+8+9 ~ | R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ 5+8+9 ~ | R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' 5+8+9 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ 5+8+9+13 ~ ' 3+5+8+9 ~ 5+8+9 ~ |
keysRHVel         : | 8 . . . ' 6 . . . ' 8 . . . ' 6 . . . | 8 . . . ' 6 . . . ' 8 . . . ' 6 . . . | 8 . . . ' 6 . . . ' 8 . . . ' 6 . 5 . | 8 . . . ' 6 . . . ' 8 . . . ' 6 . 6 . | 8 . . . ' 6 . . . ' 8 . . . ' 6 . . . | 8 . . . ' 6 . . . ' 8 . . . ' 6 . . . | 8 . . . ' 6 . . . ' 8 . . . ' 6 . . . | 8 . . . ' . . . . ' 8 . 7 . ' 8 . 7 . |```
Chorus lifts over verse8 with left-hand octaves through the bar, quarter-note chord pulses and four-note colour voicings; bar 3 adds a last-step add9 (1 step); bar 4 turns around in its last beat; bar 7 opens the beat-2 chord and adds a left-hand octave on the 'and' of 3 (2 steps); bar 8 rises through a high 13th voicing.

## 2. acoustic-ballad (Kantus id: `balladArpeggios`)

```pattern
style: balladArpeggios
card: Ballad-Songwriter/Keys/acoustic-ballad
genre: Ballad-Songwriter
subgenre: acoustic-ballad
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-84
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel    : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[mono] : | R ~ 3 ~ ' 5 ~ 8 ~ ' 5 ~ 3 ~ ' 5 ~ 8 ~ |
keysRHVel    : | 4 . 4 . ' 5 . 5 . ' 4 . 4 . ' 5 . 6 . |
```
Flowing broken chord in 8ths: root, 3rd, 5th, octave up and back down, over sustained left-hand roots.

```pattern
style: balladArpeggios
card: Ballad-Songwriter/Keys/acoustic-ballad
genre: Ballad-Songwriter
subgenre: acoustic-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-84
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel    : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[mono] : | R ~ 3 ~ ' 5 ~ 8 ~ ' 5 ~ 3 ~ ' 9 ~ 8 ~ |
keysRHVel    : | 4 . 4 . ' 5 . 5 . ' 4 . 4 . ' 6 . 6 . |
```
Varies verseCell1 in 1 step: the top of the rolling figure touches the 9th on the 'and' of 3.

```pattern
style: balladArpeggios
card: Ballad-Songwriter/Keys/acoustic-ballad
genre: Ballad-Songwriter
subgenre: acoustic-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-84
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel    : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[mono] : | R ~ 3 ~ ' 5 ~ 8 ~ ' 3 ~ 5 ~ ' 8 ~ 9 ~ |
keysRHVel    : | 5 . 4 . ' 6 . 6 . ' 5 . 5 . ' 6 . 6 . |
```
Holds the rolling 8ths in beats 1 and 2, then climbs 3-5-8-9 across beats 3 and 4 into the new section.

```pattern
style: balladArpeggios
card: Ballad-Songwriter/Keys/acoustic-ballad
genre: Ballad-Songwriter
subgenre: acoustic-ballad
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 70-80
progression: | Am | F | C | G | Am | F | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' R ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ R ~ ' R ~ ~ ~ |
keysLHVel    : | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' 5 . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 7 . . . ' . . . . ' 6 . 6 . ' 6 . . . |
keysRH[mono] : | R ~ 3 ~ ' 5 ~ 8 ~ ' 5 ~ 3 ~ ' 5 ~ 8 ~ | R ~ 3 ~ ' 5 ~ 8 ~ ' 5 ~ 3 ~ ' 5 ~ 8 ~ | R ~ 3 ~ ' 5 ~ 8 ~ ' 5 ~ 3 ~ ' 9 ~ 8 ~ | R ~ 3 ~ ' 5 ~ 8 ~ ' 5 ~ 3 ~ ' 9 ~ 8 ~ | R ~ 3 ~ ' 5 ~ 8 ~ ' 5 ~ 3 ~ ' 5 ~ 8 ~ | R ~ 3 ~ ' 5 ~ 8 ~ ' 5 ~ 3 ~ ' 5 ~ 8 ~ | R ~ 3 ~ ' 5 ~ 8 ~ ' 5 ~ 9 ~ ' 5 ~ 9 ~ | R ~ 3 ~ ' 5 ~ 8 ~ ' 9 ~ 8 ~ ' 9 ~ 8 ~ |
keysRHVel    : | 4 . 4 . ' 5 . 5 . ' 4 . 4 . ' 5 . 6 . | 4 . 4 . ' 5 . 5 . ' 4 . 4 . ' 5 . 6 . | 4 . 4 . ' 5 . 5 . ' 4 . 4 . ' 6 . 6 . | 4 . 4 . ' 5 . 5 . ' 4 . 4 . ' 6 . 7 . | 4 . 4 . ' 5 . 5 . ' 4 . 4 . ' 5 . 6 . | 4 . 4 . ' 5 . 5 . ' 4 . 4 . ' 5 . 6 . | 4 . 4 . ' 5 . 5 . ' 4 . 5 . ' 5 . 6 . | 5 . 5 . ' 6 . 7 . ' 6 . 7 . ' 6 . 7 . |```
Bars 1, 2, 5 and 6 roll the anchor arpeggio; bar 3 touches the 9th on the 'and' of 3 (1 step); bar 4 finishes the figure with a 9-8 cadence inside its last beat; bar 7 puts the 9th on the 'and' of 2 and again on the last 16th (2 steps); bar 8 opens the figure upward with left-hand root pulses on beat 3 and a full 8th-note climb.

```pattern
style: balladArpeggios
card: Ballad-Songwriter/Keys/acoustic-ballad
genre: Ballad-Songwriter
subgenre: acoustic-ballad
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 70-80
progression: | C | G | Am | F | C | G | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..88
keysLH[unison+12] : | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' R+8 ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ R+8 ~ ' R+8 ~ R+8 ~ |
keysLHVel         : | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' 7 . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 8 . 7 . ' 8 . 7 . |
keysRH[mono]      : | R ~ 3 ~ ' 5 ~ 8 ~ ' 9 ~ 8 ~ ' 5 ~ 8 ~ | R ~ 3 ~ ' 5 ~ 8 ~ ' 9 ~ 8 ~ ' 5 ~ 8 ~ | R ~ 3 ~ ' 5 ~ 8 ~ ' 9 ~ 9 ~ ' 5 ~ 8 ~ | R ~ 3 ~ ' 5 ~ 8 ~ ' 9 ~ 8 ~ ' 9 ~ 8 ~ | R ~ 3 ~ ' 5 ~ 8 ~ ' 9 ~ 8 ~ ' 5 ~ 8 ~ | R ~ 3 ~ ' 5 ~ 8 ~ ' 9 ~ 8 ~ ' 5 ~ 8 ~ | R ~ 3 ~ ' 9 ~ 8 ~ ' 9 ~ 8 ~ ' 5 ~ 9 ~ | R ~ 3 ~ ' 5 ~ 8 ~ ' 9 ~ 9 ~ ' 8 ~ 9 ~ |
keysRHVel         : | 6 . 5 . ' 7 . 7 . ' 7 . 7 . ' 6 . 8 . | 6 . 5 . ' 7 . 7 . ' 7 . 7 . ' 6 . 8 . | 6 . 5 . ' 7 . 7 . ' 7 . 7 . ' 6 . 8 . | 6 . 5 . ' 7 . 7 . ' 7 . 7 . ' 8 . 8 . | 6 . 5 . ' 7 . 7 . ' 7 . 7 . ' 6 . 8 . | 6 . 5 . ' 7 . 7 . ' 7 . 7 . ' 6 . 8 . | 6 . 5 . ' 7 . 7 . ' 7 . 7 . ' 6 . 8 . | 7 . 6 . ' 7 . 8 . ' 8 . 8 . ' 8 . 9 . |```
Chorus lifts over verse8 with left-hand octaves and a wider right-hand figure that keeps the 9th in the loop; bar 3 lifts the 'and' of 3 to the 9th (1 step); bar 4 answers with a 9th on beat 4; bar 7 lifts the 3rd to the 9th and the last 16th to the 9th (2 steps); bar 8 keeps the top on the 9th through the second half with a left-hand octave under every lift.

## 3. ballad-6-8

```pattern
style: ballad-6-8
card: Ballad-Songwriter/Keys/ballad-6-8
genre: Ballad-Songwriter
subgenre: ballad-6-8
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 60-80
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ~ ~ ' R ~ ~ ~ ~ ~ |
keysLHVel    : | 6 . . . . . ' 6 . . . . . |
keysRH[mono] : | R ~ 3 ~ 5 ~ ' 8 ~ 5 ~ 3 ~ |
keysRHVel    : | 4 . 4 . 5 . ' 5 . 4 . 4 . |
```
6/8 broken chord in six: the right hand rolls root-3-5-8-5-3 while the left hand holds the root in each half.

```pattern
style: ballad-6-8
card: Ballad-Songwriter/Keys/ballad-6-8
genre: Ballad-Songwriter
subgenre: ballad-6-8
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 60-80
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ~ ~ ' R ~ ~ ~ ~ ~ |
keysLHVel    : | 6 . . . . . ' 6 . . . . . |
keysRH[mono] : | R ~ 3 ~ 5 ~ ' 8 ~ 9 ~ 3 ~ |
keysRHVel    : | 4 . 4 . 5 . ' 5 . 5 . 4 . |
```
Varies verseCell1 in 1 step: the 5th eighth becomes a 9th, so the figure arches over the bar.

```pattern
style: ballad-6-8
card: Ballad-Songwriter/Keys/ballad-6-8
genre: Ballad-Songwriter
subgenre: ballad-6-8
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 60-80
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ~ ~ ' 2 ~ ~ ~ ~ ~ |
keysLHVel    : | 6 . . . . . ' 5 . . . . . |
keysRH[mono] : | R ~ 3 ~ 5 ~ ' 3 ~ 5 ~ 8 ~ |
keysRHVel    : | 4 . 4 . 5 . ' 5 . 5 . 6 . |
```
Holds the rolling figure through the first group, then turns 3-5-8 in the second group with the left hand stepping to the 2nd.

## 4. waltz-3-4

```pattern
style: waltz-3-4
card: Ballad-Songwriter/Keys/waltz-3-4
genre: Ballad-Songwriter
subgenre: waltz-3-4
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 72-90
register: MIDI 40..84
keysLH[mono]  : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' . . . . |
keysRH[triad] : | . . . . ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ |
keysRHVel     : | . . . . ' 6 . . . ' 5 . . . |
```
Waltz left hand on beat 1 only, right-hand triad on beats 2 and 3, so the bar reads oom-pah-pah with space after the oom.

```pattern
style: waltz-3-4
card: Ballad-Songwriter/Keys/waltz-3-4
genre: Ballad-Songwriter
subgenre: waltz-3-4
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 72-90
register: MIDI 40..84
keysLH[mono]  : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' . . . . |
keysRH[triad] : | . . . . ' R+3+5 ~ ~ ~ ' 3+5+R ~ ~ ~ |
keysRHVel     : | . . . . ' 6 . . . ' 5 . . . |
```
Varies verseCell1 in 1 step: the beat-3 chord inverts to put the 3rd in the bass of the right hand, smoothing the move to the next bar.

```pattern
style: waltz-3-4
card: Ballad-Songwriter/Keys/waltz-3-4
genre: Ballad-Songwriter
subgenre: waltz-3-4
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 72-90
register: MIDI 40..84
keysLH[mono]  : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . |
keysRH[triad] : | . . . . ' R+3+5 ~ ~ ~ ' 3+5+R ~ 3+5+8 ~ |
keysRHVel     : | . . . . ' 6 . . . ' 5 . 6 . |
```
Keeps the oom-pah in beats 1 and 2, then lifts the beat-3 chord to an add9 on the last 16th of the bar.

## 5. folk-singer-songwriter

```pattern
style: folk-singer-songwriter
card: Ballad-Songwriter/Keys/folk-singer-songwriter
genre: Ballad-Songwriter
subgenre: folk-singer-songwriter
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-90
register: MIDI 40..84
keysLH[mono]  : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' ~ ~ R+3+5 ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ |
keysRHVel     : | 6 . . . ' . . 5 . ' . . . . ' 5 . . . |
```
Plain folk comp: half-note left-hand roots and three right-hand triad pushes per bar, no fills and no colour tones.

```pattern
style: folk-singer-songwriter
card: Ballad-Songwriter/Keys/folk-singer-songwriter
genre: Ballad-Songwriter
subgenre: folk-singer-songwriter
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-90
register: MIDI 40..84
keysLH[mono]  : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' ~ ~ R+3+5 ~ ' ~ ~ ~ ~ ' R+3+5 ~ 3+5+8 ~ |
keysRHVel     : | 6 . . . ' . . 5 . ' . . . . ' 5 . 5 . |
```
Varies verseCell1 in 1 step: an add9 answer on the last 16th, the only colour in the verse.

```pattern
style: folk-singer-songwriter
card: Ballad-Songwriter/Keys/folk-singer-songwriter
genre: Ballad-Songwriter
subgenre: folk-singer-songwriter
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-90
register: MIDI 40..84
keysLH[mono]  : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ 2 ~ |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . 5 . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' ~ ~ R+3+5 ~ ' ~ ~ ~ ~ ' 3+5+8 ~ 5+8+9 ~ |
keysRHVel     : | 6 . . . ' . . 5 . ' . . . . ' 6 . 5 . |
```
Holds the plain comp in beats 1 and 2, then answers upward 3-5 in the last two beats with the left hand stepping to the 2nd.

## 6. chamber-pop

```pattern
style: chamber-pop
card: Ballad-Songwriter/Keys/chamber-pop
genre: Ballad-Songwriter
subgenre: chamber-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 65-88
register: MIDI 40..84
keysLH[shell]   : | R+7 ~ ~ ~ ' ~ ~ ~ ~ ' R+7 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[cluster] : | 3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+9 ~ ~ ~ ' ~ ~ 5+8+9 ~ |
keysRHVel       : | 6 . . . ' . . . . ' 5 . . . ' . . 4 . |
```
Chamber-pop colour: a shell (root and 7th) in the left hand and a three-note add9 voicing in the right, spaced above the vocal.

```pattern
style: chamber-pop
card: Ballad-Songwriter/Keys/chamber-pop
genre: Ballad-Songwriter
subgenre: chamber-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 65-88
register: MIDI 40..84
keysLH[shell]   : | R+7 ~ ~ ~ ' ~ ~ ~ ~ ' R+7 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[cluster] : | 3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+9 ~ 3+5+8+9 ~ ' ~ ~ 5+8+9 ~ |
keysRHVel       : | 6 . . . ' . . . . ' 5 . 5 . ' . . 4 . |
```
Varies verseCell1 in 1 step: a four-note add9 stack on the 'and' of 3, the first real harmonic swell of the verse.

```pattern
style: chamber-pop
card: Ballad-Songwriter/Keys/chamber-pop
genre: Ballad-Songwriter
subgenre: chamber-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 65-88
register: MIDI 40..84
keysLH[shell]   : | R+7 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7 ~ ~ ~ ' R+b7 ~ ~ ~ |
keysLHVel       : | 7 . . . ' . . . . ' 6 . . . ' 6 . . . |
keysRH[cluster] : | 3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8+9 ~ 5+8+13 ~ ' 5+8+9 ~ 3+5+9 ~ |
keysRHVel       : | 6 . . . ' . . . . ' 6 . 6 . ' 6 . 6 . |
```
Holds the shell in beats 1 and 2, then moves the shell to a flat 7th and answers with a 9-13-9 right-hand figure across beats 3 and 4.
