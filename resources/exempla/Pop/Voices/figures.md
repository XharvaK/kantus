# Pop / Voices: Pattern Figures

Structure-only idiomatic voices figures for all ten Pop styles, in 4/4 with 16th-note steps and 4+4+4+4 grouping. Real timing and velocity curves are measured separately from real-player performances (see `_datasets/`); these blocks carry rhythm, density and register only.

Pitched lanes use one token per 16th step: `.` rest, `~` hold, a degree or `+` stack on an attack. Each block has one voices lane and one `voicesVel` lane, groups are separated by `'` and bars by `|`. Voicings: `[mono]` one note, `[cluster]` three to six, `[unison+12]` one or two.

## 1. modern-pop

```pattern
style: modern-pop
card: Pop/Voices/modern-pop
genre: Pop
subgenre: modern-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 52..79
voices[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel       : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Anchor modern pop backing vocals: a root-fifth-octave "ooh" stack held for two beats, re-voiced at beat 3 and held to the bar line, mixed low behind the lead.

```pattern
style: modern-pop
card: Pop/Voices/modern-pop
genre: Pop
subgenre: modern-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 52..79
voices[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel       : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the second stack opens to a ninth before returning to the plain octave shape.

```pattern
style: modern-pop
card: Pop/Voices/modern-pop
genre: Pop
subgenre: modern-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 52..79
voices[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' R+5+8 ~ ~ ~ |
voicesVel       : | 5 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
Beats 1 and 2 keep the stack; beats 3 and 4 re-voice to the ninth and back to the octave, holding through the join.

### modern-pop: 8-bar test charts

```pattern
style: modern-pop
card: Pop/Voices/modern-pop
genre: Pop
subgenre: modern-pop
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | Am | F | C | G | Am | F | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..79
voices[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+b3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ R+5+8 ~ ' R+5+9 ~ ~ ~ |
voicesVel       : | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' 5 . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' . . . . | 5 . . . ' 6 . . . ' 4 . 5 . ' 6 . . . |```
Verse8 over | Am | F | C | G | Am | F | Dm7 | G |. Bars 1, 2, 5 and 6 are identical. Bar 3 adds the major third to the beat-3 stack (1 step). Bar 4 re-attacks the second stack at beat 4 (1 step). Bar 7 adds the minor third to the same stack (1 step). Bar 8 takes new attacks on beat 2, the 'and' of 3 and beat 4, opening the stack into the chorus (3 steps).

```pattern
style: modern-pop
card: Pop/Voices/modern-pop
genre: Pop
subgenre: modern-pop
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | C | G | Am | F | C | G | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..81
voices[cluster] : | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 . R+5+8 . ' R+5+9 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 . R+5+8 R+5+8 | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+9 R+5+8 ' R+5+8 R+5+9 R+5+9 R+5+8 |
voicesVel       : | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 8 . 5 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 7 | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 7 . 5 . | 7 . 5 . ' 6 . 5 . ' 7 . 7 6 ' 8 7 8 9 |```
Chorus8 over | C | G | Am | F | C | G | F | G |. The backing moves to 8th-note "ah" pulses of R+5+8, accented on beats 1 and 3, well above the verse in total velocity. Bars 1, 2, 5 and 6 are identical. Bar 3 lifts the beat-3 pulse to R+5+9 (1 step). Bar 4 closes on a higher root-fifth-octave on the 'a' of 4 (1 step). Bar 7 moves the beat-4 pulse to a plain octave shape (1 step). Bar 8 builds through ninth and octave pulses across beats 3 and 4 (6 steps).

## 2. 80s-pop

```pattern
style: 80s-pop
card: Pop/Voices/80s-pop
genre: Pop
subgenre: 80s-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
register: MIDI 52..81
voices[cluster] : | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . |
voicesVel       : | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . |
```
Anchor 80s pop backing vocals: a big stacked "ah" on 8th notes, accented on beats 1 and 3, sung straight with no vibrato so the stack reads as one voice.

```pattern
style: 80s-pop
card: Pop/Voices/80s-pop
genre: Pop
subgenre: 80s-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
register: MIDI 52..81
voices[cluster] : | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+9 . ' R+5+8 . R+5+8 . |
voicesVel       : | 7 . 5 . ' 6 . 5 . ' 7 . 6 . ' 6 . 5 . |
```
Varies verseCell1 in 1 step: the 'and' of 3 opens the stack to a ninth.

```pattern
style: 80s-pop
card: Pop/Voices/80s-pop
genre: Pop
subgenre: 80s-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
register: MIDI 52..81
voices[cluster] : | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 . R+5+8 . ' R+5+9 . R+5+8 . |
voicesVel       : | 7 . 5 . ' 6 . 5 . ' 7 . 6 . ' 7 . 6 . |
```
Beats 1 and 2 keep the 8th stack; beats 3 and 4 alternate ninth and octave answers into the chorus.

## 3. dance-pop

```pattern
style: dance-pop
card: Pop/Voices/dance-pop
genre: Pop
subgenre: dance-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
register: MIDI 52..79
voices[cluster] : | . . . . ' . . R+5+8 . ' . . . . ' . . R+5+8 . |
voicesVel       : | . . . . ' . . 7 . ' . . . . ' . . 6 . |
```
Anchor dance pop backing vocals: short "hey" stabs on the 'and' of 2 and the 'and' of 4, one syllable each, cut with the snare.

```pattern
style: dance-pop
card: Pop/Voices/dance-pop
genre: Pop
subgenre: dance-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
register: MIDI 52..79
voices[cluster] : | R+5+8 . . . ' . . R+5+8 . ' . . . . ' . . R+5+8 . |
voicesVel       : | 6 . . . ' . . 7 . ' . . . . ' . . 6 . |
```
Varies verseCell1 in 1 step: a new stab lands on beat 1 before the usual answers.

```pattern
style: dance-pop
card: Pop/Voices/dance-pop
genre: Pop
subgenre: dance-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
register: MIDI 52..79
voices[cluster] : | . . . . ' . . R+5+8 . ' R+5+8 . R+5+9 . ' R+5+8 . R+5+9 . |
voicesVel       : | . . . . ' . . 7 . ' 7 . 6 . ' 7 . 6 . |
```
The 'and' of 2 keeps its stab; beats 3 and 4 alternate ninth and octave answers.

## 4. synth-pop

```pattern
style: synth-pop
card: Pop/Voices/synth-pop
genre: Pop
subgenre: synth-pop
part: verseCell1
same_as: Pop/Voices/modern-pop
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 48..76
voices[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel       : | 5 . . . ' . . . . ' 4 . . . ' . . . . |```
Anchor synth pop backing vocals: a root-fifth-octave "ahh" pad held for two beats and re-voiced at beat 3, even and breathy behind the lead. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: synth-pop
card: Pop/Voices/synth-pop
genre: Pop
subgenre: synth-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 48..76
voices[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel       : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the second hold opens to a ninth.

```pattern
style: synth-pop
card: Pop/Voices/synth-pop
genre: Pop
subgenre: synth-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 48..76
voices[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' R+5+8 ~ ~ ~ |
voicesVel       : | 5 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
Beats 1 and 2 keep the pad; beats 3 and 4 re-voice to the ninth and back.

## 5. indie-pop

```pattern
style: indie-pop
card: Pop/Voices/indie-pop
genre: Pop
subgenre: indie-pop
part: verseCell1
same_as: Funk/Voices/funk-rock
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-136
register: MIDI 50..79
voices[unison+12] : | R+8 . . . ' . . . . ' R+8 . . . ' . . . . |
voicesVel         : | 6 . . . ' . . . . ' 5 . . . ' . . . . |```
Anchor indie pop backing vocals: a unison plus octave gang line on beat 1 and beat 3, one vowel, sung by the whole band and left dry. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: indie-pop
card: Pop/Voices/indie-pop
genre: Pop
subgenre: indie-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-136
register: MIDI 50..79
voices[unison+12] : | R+8 . . . ' . . . . ' R . . . ' . . . . |
voicesVel         : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the second shout drops the octave and lands on the root.

```pattern
style: indie-pop
card: Pop/Voices/indie-pop
genre: Pop
subgenre: indie-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-136
register: MIDI 50..79
voices[unison+12] : | R+8 . . . ' . . . . ' R . R . ' R . R . |
voicesVel         : | 6 . . . ' . . . . ' 7 . 6 . ' 5 . 4 . |
```
Beats 1 and 2 keep the shout; beats 3 and 4 repeat it on root, root, root and root at falling levels.

## 6. acoustic-pop

```pattern
style: acoustic-pop
card: Pop/Voices/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-112
register: MIDI 50..76
voices[mono] : | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' . . . . |
voicesVel    : | 4 . . . ' . . . . ' 3 . . . ' . . . . |
```
Anchor acoustic pop backing vocals: one harmony voice holding the root for two beats, then the fifth for two, an octave below the lead.

```pattern
style: acoustic-pop
card: Pop/Voices/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-112
register: MIDI 50..76
voices[mono] : | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' R . . . |
voicesVel    : | 4 . . . ' . . . . ' 3 . . . ' 3 . . . |
```
Varies verseCell1 in 1 step: the second hold returns to the root.

```pattern
style: acoustic-pop
card: Pop/Voices/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-112
register: MIDI 50..76
voices[mono] : | R ~ ~ ~ ' . . . . ' 5 ~ 6 ~ ' 8 . 5 . |
voicesVel    : | 4 . . . ' . . . . ' 4 . 3 . ' 4 . 3 . |
```
Beats 1 and 2 keep the holds; beats 3 and 4 walk fifth, sixth, octave and fifth.

## 7. power-ballad

```pattern
style: power-ballad
card: Pop/Voices/power-ballad
genre: Pop
subgenre: power-ballad
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-82
register: MIDI 48..81
voices[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel       : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Anchor power ballad backing vocals: a large choir stack holding root, fifth and octave for two beats, re-voiced to R+5+9 at beat 3 with a slow swell.

```pattern
style: power-ballad
card: Pop/Voices/power-ballad
genre: Pop
subgenre: power-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-82
register: MIDI 48..81
voices[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel       : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the beat-3 stack drops back to a plain octave shape under the verse.

```pattern
style: power-ballad
card: Pop/Voices/power-ballad
genre: Pop
subgenre: power-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-82
register: MIDI 48..81
voices[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' R+5+8 ~ ~ ~ |
voicesVel       : | 5 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
Beats 1 and 2 keep the swell; beats 3 and 4 re-voice to the ninth and then the octave, pulling back before the chorus.

## 8. k-pop

```pattern
style: k-pop
card: Pop/Voices/k-pop
genre: Pop
subgenre: k-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-124
register: MIDI 52..81
voices[unison+12] : | R+8 . . . ' . . R+8 . ' R+8 . . . ' . . R+8 . |
voicesVel         : | 7 . . . ' . . 6 . ' 6 . . . ' . . 5 . |
```
Anchor K pop backing vocals: a unison plus octave group chant on beat 1, the 'and' of 2, beat 3 and the 'and' of 4, cut hard with the band.

```pattern
style: k-pop
card: Pop/Voices/k-pop
genre: Pop
subgenre: k-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-124
register: MIDI 52..81
voices[unison+12] : | R+8 . . . ' . . R+8 . ' R . . . ' . . R+8 . |
voicesVel         : | 7 . . . ' . . 6 . ' 7 . . . ' . . 5 . |
```
Varies verseCell1 in 1 step: the beat-3 chant drops the octave and lands on the root.

```pattern
style: k-pop
card: Pop/Voices/k-pop
genre: Pop
subgenre: k-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-124
register: MIDI 52..81
voices[unison+12] : | R+8 . . . ' . . R+8 . ' R . R+8 . ' R . R+8 . |
voicesVel         : | 7 . . . ' . . 6 . ' 7 . 6 . ' 5 . 5 . |
```
Beats 1 and 2 keep the chant; beats 3 and 4 answer on root, octave, root and octave into the chorus.

## 9. j-pop

```pattern
style: j-pop
card: Pop/Voices/j-pop
genre: Pop
subgenre: j-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-160
register: MIDI 52..84
voices[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ R+5+9 ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel       : | 6 . . . ' . . 4 . ' 5 . . . ' . . . . |
```
Anchor J pop backing vocals: a choir stack on root, fifth and octave held for two beats, with a ninth added on the 'and' of 2 and the 'and' of 3.

```pattern
style: j-pop
card: Pop/Voices/j-pop
genre: Pop
subgenre: j-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-160
register: MIDI 52..84
voices[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ R+5+9 ~ ' R+5+8 ~ ~ ~ ' R+5+9 ~ ~ ~ |
voicesVel       : | 6 . . . ' . . 4 . ' 5 . . . ' 4 . . . |
```
Varies verseCell1 in 1 step: a new stack attack lands on beat 4.

```pattern
style: j-pop
card: Pop/Voices/j-pop
genre: Pop
subgenre: j-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-160
register: MIDI 52..84
voices[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ R+5+9 ~ ' R+5+9 ~ ~ ~ ' R+5+8 ~ ~ ~ |
voicesVel       : | 6 . . . ' . . 4 . ' 6 . . . ' 5 . . . |
```
Beats 1 and 2 keep the stack; beats 3 and 4 re-voice to the ninth and back to the octave.

## 10. city-pop

```pattern
style: city-pop
card: Pop/Voices/city-pop
genre: Pop
subgenre: city-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
register: MIDI 50..79
voices[cluster] : | R+5+8 ~ ~ ~ ' . . R+5+9 . ' R+5+8 ~ ~ ~ ' . . R+5+9 . |
voicesVel       : | 6 . . . ' . . 4 . ' 5 . . . ' . . 4 . |
```
Anchor city pop backing vocals: a stacked "ooh" on root, fifth and octave held for two beats, with a ninth answer on the 'and' of 3 and the 'and' of 4.

```pattern
style: city-pop
card: Pop/Voices/city-pop
genre: Pop
subgenre: city-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
register: MIDI 50..79
voices[cluster] : | R+5+8 ~ ~ ~ ' . . R+5+9 . ' R+5+8 ~ ~ ~ ' R+5+8 . R+5+9 . |
voicesVel       : | 6 . . . ' . . 4 . ' 5 . . . ' 5 . 4 . |
```
Varies verseCell1 in 1 step: a new stack attack lands on beat 4.

```pattern
style: city-pop
card: Pop/Voices/city-pop
genre: Pop
subgenre: city-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
register: MIDI 50..79
voices[cluster] : | R+5+8 ~ ~ ~ ' . . R+5+9 . ' R+5+9 ~ R+5+8 ~ ' R+5+8 . R+5+9 . |
voicesVel       : | 6 . . . ' . . 4 . ' 6 . 5 . ' 5 . 5 . |
```
Beats 1 and 2 keep the stack; beats 3 and 4 re-voice to the ninth, back to the octave, then to the ninth again.
