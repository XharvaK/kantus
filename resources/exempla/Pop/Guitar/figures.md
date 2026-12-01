# Pop / Guitar: Pattern Figures

Structure-only idiomatic guitar figures for all ten Pop styles, in 4/4 with 16th-note steps and 4+4+4+4 grouping. Real timing and velocity curves are measured separately from real-player performances (see `_datasets/`); these blocks carry rhythm, density and register only.

Pitched lanes use one token per 16th step: `.` rest, `~` hold, a degree or `+` stack on an attack, `x` for a dead note. Each block has one guitar lane and one `guitarVel` lane, groups are separated by `'` and bars by `|`. Voicings: `[mono]` one note, `[open5]` R+5, `[cluster]` three to six notes, `[shell]` two or three.

## 1. modern-pop

```pattern
style: modern-pop
card: Pop/Guitar/modern-pop
genre: Pop
subgenre: modern-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 45..72
guitar[cluster] : | R+5+9 ~ ~ ~ ' . . . . ' R+5+9 ~ ~ ~ ' . . . . |
guitarVel       : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Anchor modern pop guitar: a three-note add9 stab on beat 1 and beat 3, each held for one beat, with the strings muted in between so the vocal keeps the space.

```pattern
style: modern-pop
card: Pop/Guitar/modern-pop
genre: Pop
subgenre: modern-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 45..72
guitar[cluster] : | R+5+9 ~ ~ ~ ' . . . . ' R+5+9 ~ ~ ~ ' R+5+8 . . . |
guitarVel       : | 5 . . . ' . . . . ' 4 . . . ' 4 . . . |
```
Varies verseCell1 in 1 step: the beat-4 stab drops its ninth and plays a plain octave shape.

```pattern
style: modern-pop
card: Pop/Guitar/modern-pop
genre: Pop
subgenre: modern-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 45..72
guitar[cluster] : | R+5+9 ~ ~ ~ ' . . . . ' R+5+9 ~ ~ ~ ' R+5+9 ~ ~ ~ |
guitarVel       : | 5 . . . ' . . . . ' 4 . . . ' 4 . . . |
```
Beats 1 to 3 keep the stabs; beat 4 adds a restated add9 and holds it through the join.

### modern-pop: 8-bar test charts

```pattern
style: modern-pop
card: Pop/Guitar/modern-pop
genre: Pop
subgenre: modern-pop
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | Am | F | C | G | Am | F | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..72
guitar[cluster] : | R+5+9 ~ ~ ~ ' . . . . ' R+5+9 ~ ~ ~ ' . . . . | R+5+9 ~ ~ ~ ' . . . . ' R+5+9 ~ ~ ~ ' . . . . | R+5+9 ~ ~ ~ ' . . . . ' R+3+5+9 ~ ~ ~ ' . . R+5+9 . | R+5+9 ~ ~ ~ ' . . . . ' R+5+9 ~ ~ ~ ' . . R+5+9 . | R+5+9 ~ ~ ~ ' . . . . ' R+5+9 ~ ~ ~ ' . . . . | R+5+9 ~ ~ ~ ' . . . . ' R+5+9 ~ ~ ~ ' . . . . | R+5+9 ~ ~ ~ ' . . . . ' R+b3+5+9 ~ ~ ~ ' R+5+9 . . . | R+5+9 ~ ~ ~ ' . . . . ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ |
guitarVel       : | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' . . 4 . | 5 . . . ' . . . . ' 4 . . . ' . . 4 . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' 4 . . . | 5 . . . ' . . . . ' 5 . . . ' 4 . . . |```
Verse8 over | Am | F | C | G | Am | F | Dm7 | G |. Bars 1, 2, 5 and 6 are identical. Bar 3 opens the beat-3 stab to R+3+5+9 and restates the add9 on the 'and' of 4 (2 steps). Bar 4 answers on the 'and' of 4 with a short add9 (1 step). Bar 7 drops to the minor-third stack R+b3+5+9 on beat 3 and answers on beat 4 (2 steps). Bar 8 restates the chord at beat 3 and beat 4 and holds it through the 'a' of 4 (5 steps).

```pattern
style: modern-pop
card: Pop/Guitar/modern-pop
genre: Pop
subgenre: modern-pop
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | C | G | Am | F | C | G | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..79
guitar[cluster] : | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 . R+5+8 . ' R+5+8 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 R+5+8 | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+9 R+5+8 ' R+5+9 R+5+8 R+5+9 R+5+8 |
guitarVel       : | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 8 . 5 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 6 | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 7 . 5 . | 7 . 5 . ' 6 . 5 . ' 7 . 7 6 ' 8 7 8 9 |```
Chorus8 over | C | G | Am | F | C | G | F | G |. The part becomes 8th-note strums of R+5+8 with accents on beats 1 and 3, so total velocity is well above the verse. Bars 1, 2, 5 and 6 are identical. Bar 3 lifts the beat-3 strum to R+5+9 (1 step). Bar 4 closes on a higher R+5+8 on the 'a' of 4 (1 step). Bar 7 moves the beat-4 strum to R+5+9 (1 step). Bar 8 climbs through R+5+9 and R+5+8 strums across beats 3 and 4 (6 steps).

## 2. 80s-pop

```pattern
style: 80s-pop
card: Pop/Guitar/80s-pop
genre: Pop
subgenre: 80s-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
register: MIDI 52..83
guitar[mono] : | R . 5 . ' 8 . 5 . ' R . 5 . ' 8 . 5 . |
guitarVel    : | 5 . 4 . ' 5 . 4 . ' 5 . 4 . ' 5 . 4 . |```
Anchor 80s pop guitar: an 8th-note arpeggio on root, fifth, octave and fifth in a bright register, the top note left to feed the dotted-8th delay. The arpeggio is its own figure, not a Latin guajeo; the delay and the chord changes carry the section.

```pattern
style: 80s-pop
card: Pop/Guitar/80s-pop
genre: Pop
subgenre: 80s-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
register: MIDI 52..83
guitar[mono] : | R . 5 . ' 8 . 5 . ' R . 5 . ' 9 . 5 . |
guitarVel    : | 5 . 4 . ' 5 . 4 . ' 5 . 4 . ' 6 . 4 . |
```
Varies verseCell1 in 1 step: the arpeggio jumps to the ninth on beat 4 instead of the octave.

```pattern
style: 80s-pop
card: Pop/Guitar/80s-pop
genre: Pop
subgenre: 80s-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
register: MIDI 52..83
guitar[mono] : | R . 5 . ' 8 . 5 . ' 9 . 8 . ' 9 . R . |
guitarVel    : | 5 . 4 . ' 5 . 4 . ' 6 . 5 . ' 5 . 5 . |
```
Beats 1 and 2 keep the arpeggio; beats 3 and 4 climb ninth, octave, ninth and root into the next bar.

## 3. dance-pop

```pattern
style: dance-pop
card: Pop/Guitar/dance-pop
genre: Pop
subgenre: dance-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
register: MIDI 45..76
guitar[mono] : | R x x 5 ' x x R x ' R x x 5 ' x x R x |
guitarVel    : | 7 3 3 4 ' 3 3 5 3 ' 6 3 3 4 ' 3 3 5 3 |
```
Anchor dance pop guitar: a 16th-note muted scratch with chord roots on the offbeat 16ths and dead notes everywhere else, the fretting hand lifting for every mute.

```pattern
style: dance-pop
card: Pop/Guitar/dance-pop
genre: Pop
subgenre: dance-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
register: MIDI 45..76
guitar[mono] : | R x x 5 ' x x R 5 ' R x x 5 ' x x 2 x |
guitarVel    : | 7 3 3 4 ' 3 3 5 4 ' 6 3 3 4 ' 3 3 4 3 |
```
Varies verseCell1 in 2 steps: the 'a' of 2 opens from a dead note to a fifth and the 'and' of 4 becomes a second instead of a root.

```pattern
style: dance-pop
card: Pop/Guitar/dance-pop
genre: Pop
subgenre: dance-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
register: MIDI 45..76
guitar[mono] : | R x x 5 ' x x R x ' 5 x 5 5 ' 2 x 6 x |
guitarVel    : | 7 3 3 4 ' 3 3 5 3 ' 6 3 5 4 ' 5 3 4 3 |
```
Beats 1 and 2 keep the scratch; beats 3 and 4 restate fifth, fifth, second and sixth as real notes instead of mutes.

## 4. synth-pop

```pattern
style: synth-pop
card: Pop/Guitar/synth-pop
genre: Pop
subgenre: synth-pop
part: verseCell1
same_as: Latin/Guitar/latin-pop
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 40..72
guitar[mono] : | R . 5 . ' 8 . 5 . ' R . 5 . ' 9 . 5 . |
guitarVel    : | 5 . 4 . ' 5 . 4 . ' 5 . 4 . ' 4 . 4 . |```
Anchor synth pop guitar: a sparse 8th-note arpeggio on root, fifth and octave, doubling the synth sequence an octave down. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: synth-pop
card: Pop/Guitar/synth-pop
genre: Pop
subgenre: synth-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 40..72
guitar[mono] : | R . 5 . ' 8 . 5 . ' R . 5 . ' 5 . 5 . |
guitarVel    : | 5 . 4 . ' 5 . 4 . ' 5 . 4 . ' 5 . 4 . |
```
Varies verseCell1 in 1 step: the arpeggio climbs to the fifth on beat 4 instead of the root.

```pattern
style: synth-pop
card: Pop/Guitar/synth-pop
genre: Pop
subgenre: synth-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 40..72
guitar[mono] : | R . 5 . ' 8 . 5 . ' 8 . 9 . ' 8 . R . |
guitarVel    : | 5 . 4 . ' 5 . 4 . ' 6 . 5 . ' 5 . 5 . |
```
Beats 1 and 2 keep the arpeggio; beats 3 and 4 climb octave, ninth, octave and root and let the last note ring.

## 5. indie-pop

```pattern
style: indie-pop
card: Pop/Guitar/indie-pop
genre: Pop
subgenre: indie-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-136
register: MIDI 55..86
guitar[cluster] : | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 . R+5+8 . |
guitarVel       : | 6 . 4 . ' 5 . 4 . ' 6 . 4 . ' 5 . 4 . |
```
Anchor indie pop guitar: 8th-note down-up strums of an add9 shape in a high register, accented on beats 1 and 3, with the hand kept moving through the rests.

```pattern
style: indie-pop
card: Pop/Guitar/indie-pop
genre: Pop
subgenre: indie-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-136
register: MIDI 55..86
guitar[cluster] : | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 . R+5+8 . ' R+5+9 . R+5+8 . |
guitarVel       : | 6 . 4 . ' 5 . 4 . ' 6 . 4 . ' 5 . 4 . |
```
Varies verseCell1 in 1 step: the strum on beat 3 moves up to the ninth.

```pattern
style: indie-pop
card: Pop/Guitar/indie-pop
genre: Pop
subgenre: indie-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-136
register: MIDI 55..86
guitar[cluster] : | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 . R+5+9 . ' R+5+9 . R+5+9 . |
guitarVel       : | 6 . 4 . ' 5 . 4 . ' 6 . 4 . ' 6 . 4 . |
```
Beats 1 and 2 keep the strum; beats 3 and 4 move every strum to the ninth, opening the join.

## 6. acoustic-pop

```pattern
style: acoustic-pop
card: Pop/Guitar/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-112
register: MIDI 43..79
guitar[mono] : | R . 5 . ' 8 . 9 . ' R . 5 . ' 8 . 9 . |
guitarVel    : | 6 . 3 . ' 4 . 3 . ' 5 . 3 . ' 4 . 3 . |
```
Anchor acoustic pop guitar: fingerpicked 8ths with the thumb on the root at beats 1 and 3 and the fingers on fifth, octave and ninth between.

```pattern
style: acoustic-pop
card: Pop/Guitar/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-112
register: MIDI 43..79
guitar[mono] : | R . 5 . ' 8 . 9 . ' R . 9 . ' 8 . 5 . |
guitarVel    : | 6 . 3 . ' 4 . 3 . ' 5 . 3 . ' 4 . 3 . |
```
Varies verseCell1 in 2 steps: the fingers add a ninth on the 'and' of 3 and re-strike the fifth on the 'and' of 4.

```pattern
style: acoustic-pop
card: Pop/Guitar/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-112
register: MIDI 43..79
guitar[mono] : | R . 5 . ' 8 . 9 . ' 5 . 8 . ' 9 . R . |
guitarVel    : | 6 . 3 . ' 4 . 3 . ' 5 . 4 . ' 4 . 5 . |
```
Beats 1 and 2 keep the pattern; beats 3 and 4 move the thumb to the fifth and let the fingers climb octave and ninth before the root.

## 7. power-ballad

```pattern
style: power-ballad
card: Pop/Guitar/power-ballad
genre: Pop
subgenre: power-ballad
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-82
register: MIDI 40..78
guitar[mono] : | R ~ ~ ~ ' 5 ~ ~ ~ ' 8 ~ ~ ~ ' 5 ~ ~ ~ |
guitarVel    : | 6 . . . ' 5 . . . ' 5 . . . ' 4 . . . |
```
Anchor power ballad guitar: a quarter-note arpeggio on root, fifth, octave and fifth, each note left to ring for a full beat.

```pattern
style: power-ballad
card: Pop/Guitar/power-ballad
genre: Pop
subgenre: power-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-82
register: MIDI 40..78
guitar[mono] : | R ~ ~ ~ ' 5 ~ ~ ~ ' 8 ~ ~ ~ ' 9 ~ 5 ~ |
guitarVel    : | 6 . . . ' 5 . . . ' 5 . . . ' 4 . 5 . |
```
Varies verseCell1 in 2 steps: beat 4 rises to the ninth and the 'and' of 4 re-strikes the fifth.

```pattern
style: power-ballad
card: Pop/Guitar/power-ballad
genre: Pop
subgenre: power-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-82
register: MIDI 40..78
guitar[mono] : | R ~ ~ ~ ' 5 ~ ~ ~ ' 8 ~ 9 ~ ' R ~ 5 ~ |
guitarVel    : | 6 . . . ' 5 . . . ' 5 . 4 . ' 5 . 4 . |
```
Beats 1 and 2 keep the ringing arpeggio; the 'and' of 3, beat 4 and the 'and' of 4 fall to the ninth, root and fifth, pulling back before the chorus.

## 8. k-pop

```pattern
style: k-pop
card: Pop/Guitar/k-pop
genre: Pop
subgenre: k-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-124
register: MIDI 45..76
guitar[mono] : | R x x 5 ' x . R x ' R x x 5 ' x . 2 x |
guitarVel    : | 6 3 3 5 ' 3 . 5 3 ' 6 3 3 5 ' 3 . 4 3 |
```
Anchor K pop guitar: 16th-note muted scratch with chord roots on the offbeats and one real fifth on the 'a' of 1 and the 'a' of 3, everything else dead.

```pattern
style: k-pop
card: Pop/Guitar/k-pop
genre: Pop
subgenre: k-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-124
register: MIDI 45..76
guitar[mono] : | R x x 5 ' x . R R ' R x x 5 ' x . 2 x |
guitarVel    : | 6 3 3 5 ' 3 . 5 5 ' 6 3 3 5 ' 3 . 4 3 |
```
Varies verseCell1 in 1 step: the 'a' of 2 opens from a dead note to a root.

```pattern
style: k-pop
card: Pop/Guitar/k-pop
genre: Pop
subgenre: k-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-124
register: MIDI 45..76
guitar[mono] : | R x x 5 ' x . R x ' 5 x 9 5 ' R . 4 x |
guitarVel    : | 6 3 3 5 ' 3 . 5 3 ' 5 3 5 5 ' 6 . 4 3 |
```
Beats 1 and 2 keep the scratch; beats 3 and 4 turn into a fifth, ninth, root and fourth pickup.

## 9. j-pop

```pattern
style: j-pop
card: Pop/Guitar/j-pop
genre: Pop
subgenre: j-pop
part: verseCell1
same_as: Pop/Guitar/indie-pop
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-160
register: MIDI 48..84
guitar[cluster] : | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 . R+5+8 . |
guitarVel       : | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . |```
Anchor J pop guitar: bright 8th down-up strums of an add9 shape in a high register, accented on beats 1 and 3, with the last strum of the bar on a plain octave shape. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: j-pop
card: Pop/Guitar/j-pop
genre: Pop
subgenre: j-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-160
register: MIDI 48..84
guitar[cluster] : | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 . R+5+8 . ' R+5+9 . R+5+8 . |
guitarVel       : | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . |
```
Varies verseCell1 in 1 step: the strum on beat 3 moves up to the ninth.

```pattern
style: j-pop
card: Pop/Guitar/j-pop
genre: Pop
subgenre: j-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-160
register: MIDI 48..84
guitar[cluster] : | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 . R+5+9 . ' R+5+9 . R+5+9 . |
guitarVel       : | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 7 . 5 . |
```
Beats 1 and 2 keep the strum; beats 3 and 4 lift every strum to the ninth, opening the join.

## 10. city-pop

```pattern
style: city-pop
card: Pop/Guitar/city-pop
genre: Pop
subgenre: city-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
register: MIDI 45..81
guitar[mono] : | R x 5 x ' R x 5 9 ' R x 5 x ' R 9 5 x |
guitarVel    : | 6 3 4 3 ' 5 3 4 4 ' 6 3 4 3 ' 5 4 4 3 |
```
Anchor city pop guitar: 16th-note comping with the root on beat 1, a ghosted 16th, fifths and ninths on the offbeats, and a seventh colour implied by the top note.

```pattern
style: city-pop
card: Pop/Guitar/city-pop
genre: Pop
subgenre: city-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
register: MIDI 45..81
guitar[mono] : | R x 5 x ' R x 5 9 ' R x 5 x ' R 9 5 5 |
guitarVel    : | 6 3 4 3 ' 5 3 4 4 ' 6 3 4 3 ' 5 4 4 4 |
```
Varies verseCell1 in 1 step: the last 16th becomes a fifth instead of a mute.

```pattern
style: city-pop
card: Pop/Guitar/city-pop
genre: Pop
subgenre: city-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
register: MIDI 45..81
guitar[mono] : | R x 5 x ' R x 5 9 ' 5 x 9 x ' 4 9 2 x |
guitarVel    : | 6 3 4 3 ' 5 3 4 4 ' 5 3 5 3 ' 5 4 5 3 |
```
Beats 1 and 2 keep the comping; beats 3 and 4 walk fifth, ninth, eleventh and second.
