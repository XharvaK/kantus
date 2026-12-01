# Pop / Strings: Pattern Figures

Structure-only idiomatic strings figures for all ten Pop styles, in 4/4 with 16th-note steps and 4+4+4+4 grouping. Real timing and velocity curves are measured separately from real-player performances (see `_datasets/`); these blocks carry rhythm, density and register only.

Pitched lanes use one token per 16th step: `.` rest, `~` hold, a degree or `+` stack on an attack. Each block has one strings lane and one `stringsVel` lane, groups are separated by `'` and bars by `|`. Voicings: `[mono]` one note, `[open5]` R+5, `[shell]` two or three, `[cluster]` three to six.

## 1. modern-pop

```pattern
style: modern-pop
card: Pop/Strings/modern-pop
genre: Pop
subgenre: modern-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 48..79
strings[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel       : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Anchor modern pop strings: a root-fifth-octave pad held for two beats, re-voiced to R+5+9 at beat 3 and held to the bar line, mixed under the vocal.

```pattern
style: modern-pop
card: Pop/Strings/modern-pop
genre: Pop
subgenre: modern-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 48..79
strings[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel       : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the beat-3 voicing drops its ninth back to a plain octave shape.

```pattern
style: modern-pop
card: Pop/Strings/modern-pop
genre: Pop
subgenre: modern-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 48..79
strings[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+9 ~ ~ ~ |
stringsVel       : | 5 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
Beats 1 and 2 keep the pad; beat 3 settles to R+5+8 and beat 4 re-voices to the ninth and holds through the join.

### modern-pop: 8-bar test charts

```pattern
style: modern-pop
card: Pop/Strings/modern-pop
genre: Pop
subgenre: modern-pop
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | Am | F | C | G | Am | F | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..79
strings[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' R+5+8 ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+b3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+9 ~ R+5+8 ~ ' R+5+8 ~ ~ ~ |
stringsVel       : | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' 5 . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' . . . . | 5 . . . ' 6 . . . ' 4 . 5 . ' 6 . . . |```
Verse8 over | Am | F | C | G | Am | F | Dm7 | G |. Bars 1, 2, 5 and 6 are identical. Bar 3 adds the major third to the beat-3 pad (1 step). Bar 4 re-voices the second half of the bar to a plain octave shape (1 step). Bar 7 adds the minor third to the same pad (1 step). Bar 8 takes a new attack on beat 2, again on the 'and' of 3 and again at beat 4, opening the pad into the chorus (3 steps).

```pattern
style: modern-pop
card: Pop/Strings/modern-pop
genre: Pop
subgenre: modern-pop
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | C | G | Am | F | C | G | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 50..83
strings[cluster] : | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 . R+5+8 . ' R+5+9 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 . R+5+8 R+5+8 | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+9 R+5+8 ' R+5+8 R+5+9 R+5+9 R+5+8 |
stringsVel       : | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 8 . 5 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 7 | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 7 . 5 . | 7 . 5 . ' 6 . 5 . ' 7 . 7 6 ' 8 7 8 9 |```
Chorus8 over | C | G | Am | F | C | G | F | G |. The pad becomes 8th-note pulses of R+5+8, accented on beats 1 and 3, well above the verse in total velocity. Bars 1, 2, 5 and 6 are identical. Bar 3 lifts the beat-3 pulse to R+5+9 (1 step). Bar 4 closes on a higher R+5+8 on the 'a' of 4 (1 step). Bar 7 moves the beat-4 pulse to a plain octave shape (1 step). Bar 8 builds through R+5+9 and R+5+8 pulses across beats 3 and 4 (6 steps).

## 2. 80s-pop

```pattern
style: 80s-pop
card: Pop/Strings/80s-pop
genre: Pop
subgenre: 80s-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
register: MIDI 50..84
strings[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel       : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
Anchor 80s pop strings: a lush root-fifth-octave pad held for two beats, re-voiced at beat 3, wide and slow with a long attack.

```pattern
style: 80s-pop
card: Pop/Strings/80s-pop
genre: Pop
subgenre: 80s-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
register: MIDI 50..84
strings[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+9 ~ ~ ~ |
stringsVel       : | 6 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
Varies verseCell1 in 1 step: the second half of the bar opens to a ninth for the chorus lift.

```pattern
style: 80s-pop
card: Pop/Strings/80s-pop
genre: Pop
subgenre: 80s-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
register: MIDI 50..84
strings[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' R+5+8 ~ ~ ~ |
stringsVel       : | 6 . . . ' . . . . ' 6 . . . ' 6 . . . |
```
Beats 1 and 2 keep the pad; beats 3 and 4 re-voice to a ninth and then back to the octave shape.

## 3. dance-pop

```pattern
style: dance-pop
card: Pop/Strings/dance-pop
genre: Pop
subgenre: dance-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
register: MIDI 48..79
strings[cluster] : | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . |
stringsVel       : | 7 . 6 . ' 6 . 5 . ' 7 . 6 . ' 6 . 5 . |
```
Anchor dance pop strings: 8th-note stabs of a root-fifth-octave voicing, accented on beats 1 and 3, short enough to sit between the offbeat hats.

```pattern
style: dance-pop
card: Pop/Strings/dance-pop
genre: Pop
subgenre: dance-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
register: MIDI 48..79
strings[cluster] : | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+9 . ' R+5+8 . R+5+8 . |
stringsVel       : | 7 . 6 . ' 6 . 5 . ' 7 . 6 . ' 6 . 5 . |
```
Varies verseCell1 in 1 step: the 'and' of 3 opens the stab to a ninth.

```pattern
style: dance-pop
card: Pop/Strings/dance-pop
genre: Pop
subgenre: dance-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
register: MIDI 48..79
strings[cluster] : | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 . R+5+8 . ' R+5+9 . R+5+8 . |
stringsVel       : | 7 . 6 . ' 6 . 5 . ' 7 . 6 . ' 7 . 6 . |
```
Beats 1 and 2 keep the 8th stabs; beats 3 and 4 alternate R+5+9 and R+5+8 answers.

## 4. synth-pop

```pattern
style: synth-pop
card: Pop/Strings/synth-pop
genre: Pop
subgenre: synth-pop
part: verseCell1
same_as: Pop/Strings/80s-pop
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 43..76
strings[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel       : | 5 . . . ' . . . . ' 4 . . . ' . . . . |```
Anchor synth pop strings: a string-machine pad on root, fifth and octave, held for two beats and re-voiced at beat 3, even and without vibrato. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: synth-pop
card: Pop/Strings/synth-pop
genre: Pop
subgenre: synth-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 43..76
strings[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+9 ~ ~ ~ |
stringsVel       : | 5 . . . ' . . . . ' 4 . . . ' 4 . . . |
```
Varies verseCell1 in 1 step: the second hold opens to a ninth.

```pattern
style: synth-pop
card: Pop/Strings/synth-pop
genre: Pop
subgenre: synth-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 43..76
strings[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' R+5+8 ~ ~ ~ |
stringsVel       : | 5 . . . ' . . . . ' 6 . . . ' 5 . . . |
```
Beats 1 and 2 keep the pad; beats 3 and 4 re-voice to the ninth and back.

## 5. indie-pop

```pattern
style: indie-pop
card: Pop/Strings/indie-pop
genre: Pop
subgenre: indie-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-136
register: MIDI 40..74
strings[mono] : | R ~ ~ ~ ' . . 5 . ' R ~ ~ ~ ' . . 2 . |
stringsVel    : | 5 . . . ' . . 4 . ' 5 . . . ' . . 4 . |
```
Anchor indie pop strings: a single cello line holding the root for two beats, then answering on the fifth at the 'and' of 3 and the second at the 'and' of 4.

```pattern
style: indie-pop
card: Pop/Strings/indie-pop
genre: Pop
subgenre: indie-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-136
register: MIDI 40..74
strings[mono] : | R ~ ~ ~ ' . . 5 . ' R ~ ~ ~ ' 5 . 2 . |
stringsVel    : | 5 . . . ' . . 4 . ' 5 . . . ' 5 . 4 . |
```
Varies verseCell1 in 1 step: the answer on beat 4 moves from the root to the fifth.

```pattern
style: indie-pop
card: Pop/Strings/indie-pop
genre: Pop
subgenre: indie-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-136
register: MIDI 40..74
strings[mono] : | R ~ ~ ~ ' . . 5 . ' 5 ~ 6 ~ ' 8 . 5 . |
stringsVel    : | 5 . . . ' . . 4 . ' 5 . 4 . ' 5 . 4 . |
```
Beats 1 and 2 keep the held root; beats 3 and 4 climb fifth, sixth, octave and fifth.

## 6. acoustic-pop

```pattern
style: acoustic-pop
card: Pop/Strings/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-112
register: MIDI 40..76
strings[mono] : | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' . . . . |
stringsVel    : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
Anchor acoustic pop strings: one cello holding the root for two beats, then the fifth for two, an octave below the vocal.

```pattern
style: acoustic-pop
card: Pop/Strings/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-112
register: MIDI 40..76
strings[mono] : | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' R . . . |
stringsVel    : | 5 . . . ' . . . . ' 5 . . . ' 4 . . . |
```
Varies verseCell1 in 1 step: the second hold returns to the root.

```pattern
style: acoustic-pop
card: Pop/Strings/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-112
register: MIDI 40..76
strings[mono] : | R ~ ~ ~ ' . . . . ' 5 ~ 6 ~ ' 8 . 5 . |
stringsVel    : | 5 . . . ' . . . . ' 5 . 4 . ' 5 . 4 . |
```
Beats 1 and 2 keep the holds; beats 3 and 4 walk fifth, sixth, octave and fifth.

## 7. power-ballad

```pattern
style: power-ballad
card: Pop/Strings/power-ballad
genre: Pop
subgenre: power-ballad
part: verseCell1
same_as: Pop/Strings/modern-pop
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-82
register: MIDI 40..84
strings[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel       : | 5 . . . ' . . . . ' 4 . . . ' . . . . |```
Anchor power ballad strings: a big section holding root, fifth and octave for two beats, re-voiced to R+5+9 at beat 3 with a slow swell. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: power-ballad
card: Pop/Strings/power-ballad
genre: Pop
subgenre: power-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-82
register: MIDI 40..84
strings[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel       : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the beat-3 voicing returns to a plain octave shape under the verse vocal.

```pattern
style: power-ballad
card: Pop/Strings/power-ballad
genre: Pop
subgenre: power-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-82
register: MIDI 40..84
strings[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' R+5+8 ~ ~ ~ |
stringsVel       : | 5 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
Beats 1 and 2 keep the swell; beats 3 and 4 re-voice to the ninth and then the octave, pulling back before the chorus.

## 8. k-pop

```pattern
style: k-pop
card: Pop/Strings/k-pop
genre: Pop
subgenre: k-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-124
register: MIDI 48..81
strings[cluster] : | R+5+8 . . . ' . . R+5+8 . ' R+5+8 . . . ' . . R+5+8 . |
stringsVel       : | 7 . . . ' . . 6 . ' 6 . . . ' . . 5 . |
```
Anchor K pop strings: orchestral stabs on beat 1, the 'and' of 2, beat 3 and the 'and' of 4, cut short with the band's stops.

```pattern
style: k-pop
card: Pop/Strings/k-pop
genre: Pop
subgenre: k-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-124
register: MIDI 48..81
strings[cluster] : | R+5+8 . . . ' . . R+5+8 . ' R+5+9 . . . ' . . R+5+8 . |
stringsVel       : | 7 . . . ' . . 6 . ' 7 . . . ' . . 5 . |
```
Varies verseCell1 in 1 step: the beat-3 stab opens to R+5+9.

```pattern
style: k-pop
card: Pop/Strings/k-pop
genre: Pop
subgenre: k-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-124
register: MIDI 48..81
strings[cluster] : | R+5+8 . . . ' . . R+5+8 . ' R+5+9 . R+5+8 . ' R+5+9 . R+5+8 . |
stringsVel       : | 7 . . . ' . . 6 . ' 7 . 6 . ' 7 . 6 . |
```
Beats 1 and 2 keep the stabs; beats 3 and 4 alternate ninth and octave answers into the chorus.

## 9. j-pop

```pattern
style: j-pop
card: Pop/Strings/j-pop
genre: Pop
subgenre: j-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-160
register: MIDI 52..86
strings[mono] : | R . 5 . ' 8 . 5 . ' R . 5 . ' 9 . 5 . |
stringsVel    : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 5 . 5 . |
```
Anchor J pop strings: an 8th-note line on root, fifth, octave and fifth, doubled by the piano's right hand.

```pattern
style: j-pop
card: Pop/Strings/j-pop
genre: Pop
subgenre: j-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-160
register: MIDI 52..86
strings[mono] : | R . 5 . ' 8 . 5 . ' R . 5 . ' 8 . 5 . |
stringsVel    : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 5 . |
```
Varies verseCell1 in 1 step: beat 4 rises to the octave instead of the root.

```pattern
style: j-pop
card: Pop/Strings/j-pop
genre: Pop
subgenre: j-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-160
register: MIDI 52..86
strings[mono] : | R . 5 . ' 8 . 5 . ' 8 . 9 . ' 8 . R . |
stringsVel    : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 5 . 5 . |
```
Beats 1 and 2 keep the line; beats 3 and 4 climb octave, ninth, octave and root.

## 10. city-pop

```pattern
style: city-pop
card: Pop/Strings/city-pop
genre: Pop
subgenre: city-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
register: MIDI 48..81
strings[cluster] : | R+5+8 ~ ~ ~ ' . . R+5+9 . ' R+5+8 ~ ~ ~ ' . . R+5+9 . |
stringsVel       : | 6 . . . ' . . 4 . ' 5 . . . ' . . 4 . |
```
Anchor city pop strings: a pad on root, fifth and octave held for two beats, with a ninth added on the 'and' of 3 and the 'and' of 4.

```pattern
style: city-pop
card: Pop/Strings/city-pop
genre: Pop
subgenre: city-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
register: MIDI 48..81
strings[cluster] : | R+5+8 ~ ~ ~ ' . . R+5+9 . ' R+5+8 ~ ~ ~ ' R+5+8 . R+5+9 . |
stringsVel       : | 6 . . . ' . . 4 . ' 5 . . . ' 5 . 4 . |
```
Varies verseCell1 in 1 step: a new pad attack lands on beat 4.

```pattern
style: city-pop
card: Pop/Strings/city-pop
genre: Pop
subgenre: city-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
register: MIDI 48..81
strings[cluster] : | R+5+8 ~ ~ ~ ' . . R+5+9 . ' R+5+9 ~ R+5+8 ~ ' R+5+8 . R+5+9 . |
stringsVel       : | 6 . . . ' . . 4 . ' 6 . 5 . ' 5 . 5 . |
```
Beats 1 and 2 keep the pad; beats 3 and 4 re-voice to the ninth, back to the octave, then to the ninth again.
