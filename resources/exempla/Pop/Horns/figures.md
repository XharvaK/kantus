# Pop / Horns: Pattern Figures

Structure-only idiomatic horns figures for all ten Pop styles, in 4/4 with 16th-note steps and 4+4+4+4 grouping. Real timing and velocity curves are measured separately from real-player performances (see `_datasets/`); these blocks carry rhythm, density and register only.

Pitched lanes use one token per 16th step: `.` rest, `~` hold, a degree or `+` stack on an attack. Each block has one horns lane and one `hornsVel` lane, groups are separated by `'` and bars by `|`. Voicings: `[mono]` one note, `[open5]` R+5, `[shell]` two or three, `[cluster]` three to six.

## 1. modern-pop

```pattern
style: modern-pop
card: Pop/Horns/modern-pop
genre: Pop
subgenre: modern-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 46..74
horns[cluster] : | . . . . ' . . R+5+8 . ' . . . . ' . . R+5+8 . |
hornsVel       : | . . . . ' . . 6 . ' . . . . ' . . 5 . |
```
Anchor modern pop horns: a three-note stab on the 'and' of 2 and a softer one on the 'and' of 4, with breath between so the vocal keeps the middle of the bar.

```pattern
style: modern-pop
card: Pop/Horns/modern-pop
genre: Pop
subgenre: modern-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 46..74
horns[cluster] : | R+5+8 . . . ' . . R+5+8 . ' . . . . ' . . R+5+8 . |
hornsVel       : | 5 . . . ' . . 6 . ' . . . . ' . . 5 . |
```
Varies verseCell1 in 1 step: a short pickup stab lands on beat 1 before the usual 'and'-of-2 answer.

```pattern
style: modern-pop
card: Pop/Horns/modern-pop
genre: Pop
subgenre: modern-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 46..74
horns[cluster] : | . . . . ' . . R+5+8 . ' R+5+8 . R+5+9 . ' R+5+8 . R+5+9 . |
hornsVel       : | . . . . ' . . 6 . ' 6 . 5 . ' 6 . 5 . |
```
The 'and' of 2 keeps its stab; beats 3 and 4 answer with rising voicings, the last one opening to a ninth above the octave.

### modern-pop: 8-bar test charts

```pattern
style: modern-pop
card: Pop/Horns/modern-pop
genre: Pop
subgenre: modern-pop
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | Am | F | C | G | Am | F | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 46..74
horns[cluster] : | . . . . ' . . R+5+8 . ' . . . . ' . . R+5+8 . | . . . . ' . . R+5+8 . ' . . . . ' . . R+5+8 . | . . . . ' . . R+3+5+8 . ' . . . . ' R+5+8 . R+5+8 . | . . . . ' . . R+5+8 . ' . . . . ' . . R+5+9 . | . . . . ' . . R+5+8 . ' . . . . ' . . R+5+8 . | . . . . ' . . R+5+8 . ' . . . . ' . . R+5+8 . | . . . . ' . . R+b3+5+8 . ' . . . . ' R+5+8 . R+5+8 . | . . . . ' . . R+5+8 . ' R+5+8 . R+5+9 . ' R+5+8 . R+5+9 R+5+8 |
hornsVel       : | . . . . ' . . 6 . ' . . . . ' . . 5 . | . . . . ' . . 6 . ' . . . . ' . . 5 . | . . . . ' . . 6 . ' . . . . ' 5 . 5 . | . . . . ' . . 6 . ' . . . . ' . . 5 . | . . . . ' . . 6 . ' . . . . ' . . 5 . | . . . . ' . . 6 . ' . . . . ' . . 5 . | . . . . ' . . 6 . ' . . . . ' 5 . 5 . | . . . . ' . . 6 . ' 7 . 6 . ' 7 . 6 8 |```
Verse8 over | Am | F | C | G | Am | F | Dm7 | G |. Bars 1, 2, 5 and 6 are identical. Bar 3 adds the major third to the 'and'-of-2 stab and puts a new stab on beat 4 (2 steps). Bar 4 warms the 'and'-of-4 stab to a ninth voicing (1 step). Bar 7 adds the minor third to the same stab and puts a new stab on beat 4 (2 steps). Bar 8 answers through beat 3, the 'and' of 3, beat 4 and the 'and' of 4 and closes with a full root-fifth-octave stab on the 'a' of 4 (5 steps).

```pattern
style: modern-pop
card: Pop/Horns/modern-pop
genre: Pop
subgenre: modern-pop
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | C | G | Am | F | C | G | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 50..77
horns[cluster] : | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+9 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+9 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 . R+5+8 . ' R+5+8 . R+5+9 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+9 R+5+8 | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+9 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+9 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 . R+5+9 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+9 R+5+8 ' R+5+9 R+5+8 R+5+8 R+5+8 |
hornsVel       : | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 8 . 5 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 8 | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 7 . 7 6 ' 8 7 8 9 |```
Chorus8 over | C | G | Am | F | C | G | F | G |. The section plays 8th-note stabs on beats and offbeats with accents on beats 1 and 3, well above the verse in total velocity. Bars 1, 2, 5 and 6 are identical. Bar 3 lifts the beat-3 stab to R+5+9 (1 step). Bar 4 closes on a full root-fifth-octave stab on the 'a' of 4 (1 step). Bar 7 moves the beat-4 stab to a ninth voicing (1 step). Bar 8 answers through the 'and' of 3, 'a' of 3, beat 4 and the rest of the beat with rising root-fifth-octave stabs (6 steps).

## 2. 80s-pop

```pattern
style: 80s-pop
card: Pop/Horns/80s-pop
genre: Pop
subgenre: 80s-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
register: MIDI 48..79
horns[cluster] : | . . R+5+8 . ' . . . . ' R+5+8 . . . ' . . R+5+8 . |
hornsVel       : | . . 6 . ' . . . . ' 7 . . . ' . . 5 . |
```
Anchor 80s pop horns: a four-piece section answering the vocal with a stab on the 'and' of 1, a harder one on beat 3 and a short tag on the 'and' of 4.

```pattern
style: 80s-pop
card: Pop/Horns/80s-pop
genre: Pop
subgenre: 80s-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
register: MIDI 48..79
horns[cluster] : | . . R+5+8 . ' . . . . ' R+5+8 . R+5+9 . ' . . R+5+8 . |
hornsVel       : | . . 6 . ' . . . . ' 7 . 5 . ' . . 5 . |
```
Varies verseCell1 in 1 step: the 'and' of 3 adds a stab with the ninth on top of the octave.

```pattern
style: 80s-pop
card: Pop/Horns/80s-pop
genre: Pop
subgenre: 80s-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
register: MIDI 48..79
horns[cluster] : | . . R+5+8 . ' . . . . ' R+5+9 . R+5+8 . ' R+5+9 . R+5+8 . |
hornsVel       : | . . 6 . ' . . . . ' 7 . 6 . ' 7 . 6 . |
```
The 'and' of 1 keeps its answer; beats 3 and 4 alternate R+5+9 and R+5+8 stabs, building into the chorus.

## 3. dance-pop

```pattern
style: dance-pop
card: Pop/Horns/dance-pop
genre: Pop
subgenre: dance-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
register: MIDI 45..76
horns[mono] : | R . . R ' . 5 . . ' R . . R ' . 5 . . |
hornsVel    : | 7 . . 5 ' . 5 . . ' 6 . . 5 ' . 5 . . |
```
Anchor dance pop horns: a unison riff on the root and fifth, on beat 1, the 'a' of 1, beat 3 and the 'a' of 3, with fifths on the 'e' of 2 and the 'e' of 4.

```pattern
style: dance-pop
card: Pop/Horns/dance-pop
genre: Pop
subgenre: dance-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
register: MIDI 45..76
horns[mono] : | R . . R ' . 5 . . ' R . 8 R ' . 5 . . |
hornsVel    : | 7 . . 5 ' . 5 . . ' 6 . 6 5 ' . 5 . . |
```
Varies verseCell1 in 1 step: the riff climbs to the octave on the 'and' of 3 instead of the fifth.

```pattern
style: dance-pop
card: Pop/Horns/dance-pop
genre: Pop
subgenre: dance-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
register: MIDI 45..76
horns[mono] : | R . . R ' . 5 . . ' 5 . 6 R ' 8 5 9 . |
hornsVel    : | 7 . . 5 ' . 5 . . ' 6 . 5 5 ' 6 5 5 . |
```
Beats 1 and 2 keep the riff; beats 3 and 4 climb root, fifth, octave and fifth into the next bar.

## 4. synth-pop

```pattern
style: synth-pop
card: Pop/Horns/synth-pop
genre: Pop
subgenre: synth-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 40..72
horns[mono] : | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' . . . . |
hornsVel    : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
Anchor synth pop horns: a long root held for a beat, then a fifth held for a beat, doubling the synth brass rather than playing a line.

```pattern
style: synth-pop
card: Pop/Horns/synth-pop
genre: Pop
subgenre: synth-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 40..72
horns[mono] : | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' R . . . |
hornsVel    : | 6 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
Varies verseCell1 in 1 step: the second hold drops to the root instead of the fifth.

```pattern
style: synth-pop
card: Pop/Horns/synth-pop
genre: Pop
subgenre: synth-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 40..72
horns[mono] : | R ~ ~ ~ ' . . . . ' 5 ~ 6 ~ ' R . 2 . |
hornsVel    : | 6 . . . ' . . . . ' 6 . 5 . ' 6 . 5 . |
```
Beats 1 and 2 keep the holds; beats 3 and 4 move fifth, sixth, root and second under the synth pad.

## 5. indie-pop

```pattern
style: indie-pop
card: Pop/Horns/indie-pop
genre: Pop
subgenre: indie-pop
part: verseCell1
same_as: Pop/Horns/modern-pop
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-136
register: MIDI 50..77
horns[cluster] : | . . . . ' . . R+5+8 . ' . . . . ' . . R+5+8 . |
hornsVel       : | . . . . ' . . 5 . ' . . . . ' . . 4 . |```
Anchor indie pop horns: a three-piece section with short stabs on the 'and' of 2 and the 'and' of 4, leaving the downbeats to the guitar. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: indie-pop
card: Pop/Horns/indie-pop
genre: Pop
subgenre: indie-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-136
register: MIDI 50..77
horns[cluster] : | R+5+8 . . . ' . . R+5+8 . ' . . . . ' . . R+5+8 . |
hornsVel       : | 5 . . . ' . . 5 . ' . . . . ' . . 4 . |
```
Varies verseCell1 in 1 step: a stab lands on beat 1 before the usual answer.

```pattern
style: indie-pop
card: Pop/Horns/indie-pop
genre: Pop
subgenre: indie-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-136
register: MIDI 50..77
horns[cluster] : | . . . . ' . . R+5+8 . ' R+5+8 . R+5+9 . ' R+5+8 . R+5+9 . |
hornsVel       : | . . . . ' . . 5 . ' 6 . 5 . ' 6 . 5 . |
```
The 'and' of 2 keeps its stab; beats 3 and 4 answer with alternating fifth and ninth voicings.

## 6. acoustic-pop

```pattern
style: acoustic-pop
card: Pop/Horns/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: verseCell1
same_as: Pop/Horns/synth-pop
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-112
register: MIDI 55..79
horns[mono] : | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' . . . . |
hornsVel    : | 5 . . . ' . . . . ' 5 . . . ' . . . . |```
Anchor acoustic pop horns: a single trumpet holding the root for a beat, then the fifth for a beat, an octave below the vocal. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: acoustic-pop
card: Pop/Horns/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-112
register: MIDI 55..79
horns[mono] : | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' R . . . |
hornsVel    : | 5 . . . ' . . . . ' 5 . . . ' 4 . . . |
```
Varies verseCell1 in 1 step: the second hold returns to the root instead of the fifth.

```pattern
style: acoustic-pop
card: Pop/Horns/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-112
register: MIDI 55..79
horns[mono] : | R ~ ~ ~ ' . . . . ' 5 ~ 6 ~ ' 8 . 5 . |
hornsVel    : | 5 . . . ' . . . . ' 5 . 4 . ' 5 . 4 . |
```
Beats 1 and 2 keep the holds; beats 3 and 4 walk fifth, sixth, octave and fifth.

## 7. power-ballad

```pattern
style: power-ballad
card: Pop/Horns/power-ballad
genre: Pop
subgenre: power-ballad
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-82
register: MIDI 40..78
horns[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
hornsVel       : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Anchor power ballad horns: a six-piece section holding a root, fifth and octave for the whole bar, changing only with the chord.

```pattern
style: power-ballad
card: Pop/Horns/power-ballad
genre: Pop
subgenre: power-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-82
register: MIDI 40..78
horns[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
hornsVel       : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the second half of the bar opens to R+5+9 for a warmer pad.

```pattern
style: power-ballad
card: Pop/Horns/power-ballad
genre: Pop
subgenre: power-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-82
register: MIDI 40..78
horns[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ |
hornsVel       : | 5 . . . ' . . . . ' 4 . . . ' 5 . . . |
```
Beats 1 and 2 keep the long pad; beat 3 settles to R+5+8 and beat 4 restates it through the join.

## 8. k-pop

```pattern
style: k-pop
card: Pop/Horns/k-pop
genre: Pop
subgenre: k-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-124
register: MIDI 48..79
horns[cluster] : | R+5+8 . . . ' . . R+5+8 . ' R+5+8 . . . ' . . R+5+8 . |
hornsVel       : | 7 . . . ' . . 6 . ' 6 . . . ' . . 5 . |
```
Anchor K pop horns: bright stabs on beat 1, the 'and' of 2, beat 3 and the 'and' of 4, tight enough to sit with the claps.

```pattern
style: k-pop
card: Pop/Horns/k-pop
genre: Pop
subgenre: k-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-124
register: MIDI 48..79
horns[cluster] : | R+5+8 . . . ' . . R+5+8 . ' R+5+9 . . . ' . . R+5+8 . |
hornsVel       : | 7 . . . ' . . 6 . ' 7 . . . ' . . 5 . |
```
Varies verseCell1 in 1 step: the beat-3 stab opens to R+5+9.

```pattern
style: k-pop
card: Pop/Horns/k-pop
genre: Pop
subgenre: k-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-124
register: MIDI 48..79
horns[cluster] : | R+5+8 . . . ' . . R+5+8 . ' R+5+9 . R+5+8 . ' R+5+9 . R+5+8 . |
hornsVel       : | 7 . . . ' . . 6 . ' 7 . 6 . ' 7 . 6 . |
```
Beats 1 and 2 keep the stabs; beats 3 and 4 alternate R+5+9 and R+5+8 answers into the chorus.

## 9. j-pop

```pattern
style: j-pop
card: Pop/Horns/j-pop
genre: Pop
subgenre: j-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-160
register: MIDI 52..81
horns[mono] : | R . 5 6 ' 8 . 5 . ' R . 5 6 ' 8 . 5 . |
hornsVel    : | 7 . 5 5 ' 6 . 5 . ' 7 . 5 5 ' 6 . 5 . |
```
Anchor J pop horns: a four-piece line on root, fifth, sixth and octave, phrased as two 16ths at the top of each beat across the bar.

```pattern
style: j-pop
card: Pop/Horns/j-pop
genre: Pop
subgenre: j-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-160
register: MIDI 52..81
horns[mono] : | R . 5 6 ' 8 . 5 . ' R . 9 6 ' 8 . 5 . |
hornsVel    : | 7 . 5 5 ' 6 . 5 . ' 7 . 5 5 ' 6 . 5 . |
```
Varies verseCell1 in 1 step: the 'and' of 3 rises to the ninth.

```pattern
style: j-pop
card: Pop/Horns/j-pop
genre: Pop
subgenre: j-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-160
register: MIDI 52..81
horns[mono] : | R . 5 6 ' 8 . 5 . ' 5 . 6 6 ' 8 . 9 . |
hornsVel    : | 7 . 5 5 ' 6 . 5 . ' 6 . 5 5 ' 6 . 5 . |
```
Beats 1 and 2 keep the line; beats 3 and 4 climb fifth, sixth, octave and ninth.

## 10. city-pop

```pattern
style: city-pop
card: Pop/Horns/city-pop
genre: Pop
subgenre: city-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
register: MIDI 46..77
horns[shell] : | . . . . ' . . R+b7+3 . ' . . . . ' . . R+b7+3 . |
hornsVel     : | . . . . ' . . 5 . ' . . . . ' . . 4 . |
```
Anchor city pop horns: a section stab on the 'and' of 2 and the 'and' of 4 built as a dominant-7 shell (root, flat 7, third), the signature brass colour of the style.

```pattern
style: city-pop
card: Pop/Horns/city-pop
genre: Pop
subgenre: city-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
register: MIDI 46..77
horns[shell] : | R+b7+3 . . . ' . . R+b7+3 . ' . . . . ' . . R+b7+3 . |
hornsVel     : | 5 . . . ' . . 5 . ' . . . . ' . . 4 . |
```
Varies verseCell1 in 1 step: a shell stab lands on beat 1 before the usual answer.

```pattern
style: city-pop
card: Pop/Horns/city-pop
genre: Pop
subgenre: city-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
register: MIDI 46..77
horns[shell] : | . . . . ' . . R+b7+3 . ' R+5+8 . R+b7+3 . ' R+b7+3 . R+5 . |
hornsVel     : | . . . . ' . . 5 . ' 6 . 5 . ' 6 . 5 . |
```
The 'and' of 2 keeps its shell; beats 3 and 4 answer with a fifth-octave stack, two shell stabs and a bare fifth.
