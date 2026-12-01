# Jazz / Guitar: Pattern Figures

Structure-only idiomatic guitar figures for all fourteen Jazz styles. Swing, bebop, two-feel, ballad, waltz, hard-bop, modal, gypsy-jazz and big-band blocks use the sixteenth-triplet grid (24 steps in 4/4, 18 in 3/4, grouping 6+6+6+6 and 6+6+6); straight-eighth, second-line and 4/4 fusion blocks use the straight 16th grid with 4+4+4+4; the 7/4 and 11/4 fusion blocks use 28 and 44 straight steps with 16+12 and 12+12+8. Pitched lanes use one token per step: `.` rest, `~` hold, a degree or `+` stack on an attack, `x` for a muted scratch. Every lane has a matching `guitarVel` lane, groups are separated by `'` and bars by `|`. Real timing and velocity curves are measured separately from recorded players (see `_datasets/`); these blocks carry rhythm, voicing and register only.

Comping voicings are chord-relative. The figures use two-note root-seventh shells for the low Freddie Green register, three- and four-note stacks where the arrangement needs weight, and quartal shells for modal comping. Short chops are written as an attack followed by rests, never as `~`, so Kantus plays them short; held comping is written with `~` on every held step.


## 1. swing

```pattern
style: swing
card: Jazz/Guitar/swing
genre: Jazz
subgenre: swing
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
register: MIDI 45..72
guitar[shell] : | R+b7 ~ . . . . ' R+b7 ~ . . . . ' R+b7 ~ . . . . ' R+b7 ~ . . . . |
guitarVel     : | 4 . . . . . ' 5 . . . . . ' 4 . . . . . ' 5 . . . . . |
```
Two-note root-seventh shells on every beat, each chopped short after two triplet steps so the strings stop before the next beat; the fret hand holds the shape and the right hand does the damping.

```pattern
style: swing
card: Jazz/Guitar/swing
genre: Jazz
subgenre: swing
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
register: MIDI 45..72
guitar[shell] : | R+b7 ~ . . . . ' R+b7 ~ . . . . ' R+b7 ~ . . . . ' R+b7+9 ~ . . . . |
guitarVel     : | 4 . . . . . ' 5 . . . . . ' 4 . . . . . ' 5 . . . . . |
```
Varies verseCell1 in 1 step: the beat-4 shell opens to root, seventh and ninth while the other three chops stay identical.

```pattern
style: swing
card: Jazz/Guitar/swing
genre: Jazz
subgenre: swing
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
register: MIDI 45..72
guitar[shell] : | R+b7 ~ . . . . ' R+b7 ~ . . . . ' R+b7 ~ . . . . ' b3+b7 ~ . . R+b7+9 ~ |
guitarVel     : | 4 . . . . . ' 5 . . . . . ' 4 . . . . . ' 5 . . . 6 . |
```
Beats 1 and 2 keep the two chops; the last two beats turn around with a flat-third shell on beat 4 and a ninth shell on the swung 'and' of 4 that rings into the next section.


## 2. bebop

```pattern
style: bebop
card: Jazz/Guitar/bebop
genre: Jazz
subgenre: bebop
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 200-300
register: MIDI 48..76
guitar[shell] : | R+b7 ~ . . . . ' . . . . b3+b7 ~ ' . . . . . . ' . . . . b3+b7 ~ |
guitarVel     : | 5 . . . . . ' . . . . 6 . ' . . . . . . ' . . . . 6 . |
```
Three clipped shell chords: root and seventh on beat 1, then a flat-third-and-seventh shell on the swung 'and' of 2 and again on the swung 'and' of 4, each released immediately.

```pattern
style: bebop
card: Jazz/Guitar/bebop
genre: Jazz
subgenre: bebop
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 200-300
register: MIDI 48..76
guitar[shell] : | R+b7 ~ . . . . ' . . . . b3+b7 ~ ' . . . . . . ' . . . . b3+b7+9 ~ |
guitarVel     : | 5 . . . . . ' . . . . 6 . ' . . . . . . ' . . . . 6 . |
```
Varies verseCell1 in 1 step: the last stab opens to root, flat third, seventh and ninth and is released a triplet later.

```pattern
style: bebop
card: Jazz/Guitar/bebop
genre: Jazz
subgenre: bebop
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 200-300
register: MIDI 48..76
guitar[shell] : | R+b7 ~ . . . . ' b3+b7 ~ . . . . ' b3+b7 ~ . . . . ' b3+b5+b7 ~ . . b3+b7 ~ |
guitarVel     : | 5 . . . . . ' 5 . . . . . ' 6 . . . . . ' 6 . . . 7 . |
```
Beats 1 and 2 hold the clipped comping; the last two beats answer with a flat-third shell, a flat-fifth passing shell and a final clipped stab.


## 3. two-feel

```pattern
style: two-feel
card: Jazz/Guitar/two-feel
genre: Jazz
subgenre: two-feel
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
register: MIDI 45..72
guitar[shell] : | . . . . . . ' b3+b7 ~ ~ ~ ~ ~ ' . . . . . . ' b3+b7 ~ ~ ~ ~ ~ |
guitarVel     : | . . . . . . ' 5 . . . . . ' . . . . . . ' 5 . . . . . |
```
Root-seventh shells on beats 2 and 4, each held for the whole beat so the chord rings under the piano, with beats 1 and 3 left empty for the bass half notes.

```pattern
style: two-feel
card: Jazz/Guitar/two-feel
genre: Jazz
subgenre: two-feel
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
register: MIDI 45..72
guitar[shell] : | . . . . . . ' b3+b7 ~ ~ ~ ~ ~ ' . . . . . . ' b3+b7+9 ~ ~ ~ ~ ~ |
guitarVel     : | . . . . . . ' 5 . . . . . ' . . . . . . ' 5 . . . . . |
```
Varies verseCell1 in 1 step: the beat-4 shell opens to a ninth so the chord rings a little wider into the next bar.

```pattern
style: two-feel
card: Jazz/Guitar/two-feel
genre: Jazz
subgenre: two-feel
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
register: MIDI 45..72
guitar[shell] : | R+b7 ~ . . . . ' b3+b7 ~ ~ ~ . . ' b3+b7 ~ ~ ~ ~ ~ ' b3+b7+9 ~ ~ ~ ~ ~ |
guitarVel     : | 4 . . . . . ' 5 . . . . . ' 5 . . . . . ' 6 . . . . . |
```
Beats 1 and 2 keep the 2 and 4 feel; the last two beats move to a held flat-third shell on 3 and a ninth shell on 4 that rings through the join.


## 4. ballad-brushes

```pattern
style: ballad-brushes
card: Jazz/Guitar/ballad-brushes
genre: Jazz
subgenre: ballad-brushes
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 50-80
register: MIDI 52..79
guitar[cluster] : | b3+5+b7+9 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' b3+5+b7+9 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
guitarVel     : | 3 . . . . . ' . . . . . . ' 3 . . . . . ' . . . . . . |
```
Two four-note rootless clusters, one on beat 1 and one on beat 3, each held for six triplet steps so the chord rings through the half bar; nothing is chopped.

```pattern
style: ballad-brushes
card: Jazz/Guitar/ballad-brushes
genre: Jazz
subgenre: ballad-brushes
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 50-80
register: MIDI 52..79
guitar[cluster] : | b3+5+b7+9 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' b3+5+b7 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
guitarVel     : | 3 . . . . . ' . . . . . . ' 3 . . . . . ' . . . . . . |
```
Varies verseCell1 in 1 step: the second cluster drops the ninth, so the second half of the bar is a plain minor triad.

```pattern
style: ballad-brushes
card: Jazz/Guitar/ballad-brushes
genre: Jazz
subgenre: ballad-brushes
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 50-80
register: MIDI 52..79
guitar[cluster] : | b3+5+b7+9 ~ ~ ~ ~ ~ ' b3+5+b7+9 ~ ~ ~ ~ ~ ' b3+5+b7+9 ~ ~ ~ ~ ~ ' 4+b7+9 ~ ~ ~ ~ ~ |
guitarVel     : | 3 . . . . . ' 3 . . . . . ' 3 . . . . . ' 4 . . . . . |
```
Beats 1 and 2 hold two clusters; the last two beats change to a suspended fourth cluster that rings into the next bar.


## 5. jazz-waltz

```pattern
style: jazz-waltz
card: Jazz/Guitar/jazz-waltz
genre: Jazz
subgenre: jazz-waltz
part: verseCell1
meter: 3/4
grouping: 6+6+6
grid: 16th-triplet
tempo: 120-200
register: MIDI 48..76
guitar[shell] : | R+b7 ~ . . . . ' b3+b7 ~ ~ ~ . . ' b3+b7 ~ ~ ~ ~ ~ |
guitarVel     : | 4 . . . . . ' 5 . . . . . ' 4 . . . . . |
```
A short root-seventh shell on beat 1, a held flat-third-and-seventh shell through beat 2, and the same shell held across beat 3, so the 3/4 bar breathes between the bass and the piano.

```pattern
style: jazz-waltz
card: Jazz/Guitar/jazz-waltz
genre: Jazz
subgenre: jazz-waltz
part: verseCell2
meter: 3/4
grouping: 6+6+6
grid: 16th-triplet
tempo: 120-200
register: MIDI 48..76
guitar[shell] : | R+b7 ~ . . . . ' b3+b7 ~ ~ ~ b3+b7+9 ~ ' b3+b7 ~ ~ ~ ~ ~ |
guitarVel     : | 4 . . . . . ' 5 . . . 5 . ' 4 . . . . . |
```
Varies verseCell1 in 1 step: adds a short ninth shell on the swung 'and' of 2 between the two held chords.

```pattern
style: jazz-waltz
card: Jazz/Guitar/jazz-waltz
genre: Jazz
subgenre: jazz-waltz
part: turnaround
meter: 3/4
grouping: 6+6+6
grid: 16th-triplet
tempo: 120-200
register: MIDI 48..76
guitar[shell] : | R+b7 ~ . . . . ' b3+b7 ~ ~ ~ . . ' b3+b7 ~ ~ ~ b3+b7+9 ~ |
guitarVel     : | 4 . . . . . ' 5 . . . . . ' 5 . . . 6 . |
```
Beats 1 and 2 keep the waltz comp; beat 3 turns with a held flat-third shell and a short ninth shell on the last triplet.


## 6. hard-bop

```pattern
style: hard-bop
card: Jazz/Guitar/hard-bop
genre: Jazz
subgenre: hard-bop
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-260
register: MIDI 45..74
guitar[shell] : | R+b7 ~ . . . . ' b3+b7 ~ ~ . . . ' . . . . . . ' b3+b7 ~ ~ . . . |
guitarVel     : | 4 . . . . . ' 6 . . . . . ' . . . . . . ' 6 . . . . . |
```
A short root-seventh shell on beat 1 and a three-note flat-third stack on beats 2 and 4, each released after three triplet steps so the backbeat stays dry.

```pattern
style: hard-bop
card: Jazz/Guitar/hard-bop
genre: Jazz
subgenre: hard-bop
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-260
register: MIDI 45..74
guitar[shell] : | R+b7 ~ . . . . ' b3+b7 ~ ~ . . . ' . . . . . . ' b3+5+b7 ~ ~ . . . |
guitarVel     : | 4 . . . . . ' 6 . . . . . ' . . . . . . ' 6 . . . . . |
```
Varies verseCell1 in 1 step: the beat-4 shell gains the fifth, turning the two-note shell into a three-note stack.

```pattern
style: hard-bop
card: Jazz/Guitar/hard-bop
genre: Jazz
subgenre: hard-bop
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-260
register: MIDI 45..74
guitar[shell] : | R+b7 ~ . . . . ' b3+b7 ~ ~ . . . ' b3+b7 ~ ~ . . . ' b3+5+b7 ~ ~ . b3+b7 ~ |
guitarVel     : | 4 . . . . . ' 6 . . . . . ' 6 . . . . . ' 7 . . . 6 . |
```
Beats 1 and 2 keep the backbeat shells; the last two beats push a three-note flat-third stack on 3, a wider stack on 4 and a short chop on the last triplet.


## 7. modal

```pattern
style: modal
card: Jazz/Guitar/modal
genre: Jazz
subgenre: modal
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-200
register: MIDI 48..79
guitar[cluster] : | 4+b7+R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' 5+R+4 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
guitarVel     : | 4 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . |
```
Two quartal shells, fourth to flat-seventh to root, each held for half a bar; the voicings move in parallel and leave the third out entirely.

```pattern
style: modal
card: Jazz/Guitar/modal
genre: Jazz
subgenre: modal
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-200
register: MIDI 48..79
guitar[cluster] : | 4+b7+R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' 4+b7+R+9 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
guitarVel     : | 4 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . |
```
Varies verseCell1 in 1 step: the second quartal shell adds the ninth at the top, keeping the fourths underneath.

```pattern
style: modal
card: Jazz/Guitar/modal
genre: Jazz
subgenre: modal
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-200
register: MIDI 48..79
guitar[cluster] : | 4+b7+R ~ ~ ~ ~ ~ ' 4+b7+R ~ ~ ~ ~ ~ ' 5+R+4 ~ ~ ~ ~ ~ ' 5+R+4 ~ ~ ~ ~ ~ |
guitarVel     : | 4 . . . . . ' 4 . . . . . ' 4 . . . . . ' 5 . . . . . |
```
Beats 1 and 2 keep the quartal vamp; the last two beats repeat the same shell a step higher and hold it.


## 8. straight-eighth

```pattern
style: straight-eighth
card: Jazz/Guitar/straight-eighth
genre: Jazz
subgenre: straight-eighth
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-220
register: MIDI 52..79
guitar[cluster] : | R+5+b7+9 ~ ~ ~ ' R+5+b7+9 ~ ~ ~ ' b3+5+b7+9 ~ ~ ~ ' b3+5+b7 ~ ~ ~ |
guitarVel     : | 4 . . . ' 4 . . . ' 5 . . . ' 4 . . . |
```
Four-note clusters on each quarter, each held for the full beat, so the comping reads as a straight quarter-note pulse under the written head.

```pattern
style: straight-eighth
card: Jazz/Guitar/straight-eighth
genre: Jazz
subgenre: straight-eighth
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-220
register: MIDI 52..79
guitar[cluster] : | R+5+b7+9 ~ ~ ~ ' R+5+b7+9 ~ ~ ~ ' b3+5+b7+9 ~ ~ ~ ' b3+5+b7+9 ~ ~ ~ |
guitarVel     : | 4 . . . ' 4 . . . ' 5 . . . ' 4 . . . |
```
Varies verseCell1 in 1 step: the beat-4 chord gains the ninth and rings with the same four-note weight as the first two chords.

```pattern
style: straight-eighth
card: Jazz/Guitar/straight-eighth
genre: Jazz
subgenre: straight-eighth
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-220
register: MIDI 52..79
guitar[cluster] : | R+5+b7+9 ~ ~ ~ ' R+5+b7+9 ~ ~ ~ ' b3+5+b7+9 ~ ~ ~ ' b3+5+b7 ~ b3+5+b7+9 ~ |
guitarVel     : | 4 . . . ' 4 . . . ' 5 . . . ' 5 . 6 . |
```
Beats 1 and 2 keep the quarter-note clusters; the last two beats split beat 4 and add a ninth cluster on the 'and' of 4.


## 9. new-orleans-second-line

```pattern
style: new-orleans-second-line
card: Jazz/Guitar/new-orleans-second-line
genre: Jazz
subgenre: new-orleans-second-line
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-140
register: MIDI 45..74
guitar[shell] : | . . . . ' b3+b7 ~ . b3+b7 ' ~ . . . ' b3+b7 ~ . . |
guitarVel     : | . . . . ' 6 . . 5 ' . . . . ' 6 . . . |
```
Offbeat chops only: a short flat-third-and-seventh shell on beat 2, on the 'a' of 2 and on beat 4, with the downbeat left to the bass and the congas.

```pattern
style: new-orleans-second-line
card: Jazz/Guitar/new-orleans-second-line
genre: Jazz
subgenre: new-orleans-second-line
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-140
register: MIDI 45..74
guitar[shell] : | . . . . ' b3+b7 ~ . b3+b7 ' ~ . . . ' b3+b7+9 ~ . . |
guitarVel     : | . . . . ' 6 . . 5 ' . . . . ' 6 . . . |
```
Varies verseCell1 in 1 step: the last chop opens to a ninth, so the offbeat answer is wider than the call.

```pattern
style: new-orleans-second-line
card: Jazz/Guitar/new-orleans-second-line
genre: Jazz
subgenre: new-orleans-second-line
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-140
register: MIDI 45..74
guitar[shell] : | R+b7 ~ . . ' b3+b7 ~ . . ' b3+b7 ~ . . ' b3+b7 ~ b3+b7+9 ~ |
guitarVel     : | 5 . . . ' 6 . . . ' 6 . . . ' 6 . 7 . |
```
Beats 1 and 2 keep the offbeat chops; the last two beats add a chop on beat 3, a chop on beat 4 and a ninth shell on the 'and' of 4.


## 10. gypsy-jazz

```pattern
style: gypsy-jazz
card: Jazz/Guitar/gypsy-jazz
genre: Jazz
subgenre: gypsy-jazz
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 140-280
register: MIDI 52..81
guitar[cluster] : | R+b3+b7 ~ . . . . ' R+b3+b7 ~ . . . . ' R+b3+b7 ~ . . . . ' R+b3+b7 ~ . . . . |
guitarVel     : | 4 . . . . . ' 7 . . . . . ' 4 . . . . . ' 7 . . . . . |
```
La pompe: a three-note root, flat-third and flat-seventh chord on every beat, chopped after two triplet steps, with the 2 and 4 strokes accented.

```pattern
style: gypsy-jazz
card: Jazz/Guitar/gypsy-jazz
genre: Jazz
subgenre: gypsy-jazz
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 140-280
register: MIDI 52..81
guitar[cluster] : | R+b3+b7 ~ . . . . ' R+b3+b7 ~ . . . . ' R+b3+b7 ~ . . . . ' R+b3+b7+9 ~ . . . . |
guitarVel     : | 4 . . . . . ' 7 . . . . . ' 4 . . . . . ' 7 . . . . . |
```
Varies verseCell1 in 1 step: the beat-4 pompe chord opens to a ninth while the accent stays on 2 and 4.

```pattern
style: gypsy-jazz
card: Jazz/Guitar/gypsy-jazz
genre: Jazz
subgenre: gypsy-jazz
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 140-280
register: MIDI 52..81
guitar[cluster] : | R+b3+b7 ~ . . . . ' R+b3+b7 ~ . . . . ' R+b3+b7 ~ . . R+b3+b7 ~ ' R+b3+b7 ~ . . R+b3+b7 ~ |
guitarVel     : | 4 . . . . . ' 7 . . . . . ' 5 . . . 6 . ' 7 . . . 6 . |
```
Beats 1 and 2 keep la pompe; the last two beats add a passing chord on the last triplet of beat 3 and an accented chord on the swung 'and' of 4.


## 11. big-band

```pattern
style: big-band
card: Jazz/Guitar/big-band
genre: Jazz
subgenre: big-band
part: verseCell1
same_as: Jazz/Guitar/swing
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-260
register: MIDI 45..72
guitar[shell] : | R+b7 ~ . . . . ' R+b7 ~ . . . . ' R+b7 ~ . . . . ' R+b7 ~ . . . . |
guitarVel     : | 4 . . . . . ' 6 . . . . . ' 4 . . . . . ' 6 . . . . . |```
Four-to-the-bar root-seventh shells at a light velocity, each chopped after two triplet steps; the part is felt by the band more than heard. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: big-band
card: Jazz/Guitar/big-band
genre: Jazz
subgenre: big-band
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-260
register: MIDI 45..72
guitar[shell] : | R+b7 ~ . . . . ' R+b7 ~ . . . . ' R+b7 ~ . . . . ' R+b7+9 ~ . . . . |
guitarVel     : | 4 . . . . . ' 6 . . . . . ' 4 . . . . . ' 6 . . . . . |
```
Varies verseCell1 in 1 step: the beat-4 shell gains the ninth for the last chop of the phrase.

```pattern
style: big-band
card: Jazz/Guitar/big-band
genre: Jazz
subgenre: big-band
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-260
register: MIDI 45..72
guitar[shell] : | R+b7 ~ . . . . ' R+b7 ~ . . . . ' R+b7 ~ . b3+b7 ~ . ' . . . . b3+b7+9 ~ |
guitarVel     : | 4 . . . . . ' 6 . . . . . ' 5 . . 6 . . ' . . . . 7 . |
```
Beats 1 and 2 keep the four-to-the-bar chops; the last two beats mark the written push on 3, a flat-third shell on the second triplet of beat 3 and a ninth shell on the swung 'and' of 4.


## 12. jazz-fusion-4-4

```pattern
style: jazz-fusion-4-4
card: Jazz/Guitar/jazz-fusion-4-4
genre: Jazz
subgenre: jazz-fusion-4-4
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 52..81
guitar[cluster] : | R+b7+9 ~ . x ' . x . . ' R+b7+9 ~ x . ' R+b7+9 ~ x . |
guitarVel     : | 5 . . 3 ' . 3 . . ' 5 . 3 . ' 5 . 4 . |
```
Sixteenth-note funk comping: a short root-seventh-ninth chord on 1, 3 and 4, muted scratches on the 'a' of 1, the 'e' of 2, the 'and' of 3 and the 'and' of 4, all with a tight right-hand gate.

```pattern
style: jazz-fusion-4-4
card: Jazz/Guitar/jazz-fusion-4-4
genre: Jazz
subgenre: jazz-fusion-4-4
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 52..81
guitar[cluster] : | R+b7+9 ~ . x ' . x . . ' R+b7+9 ~ x . ' R+b7+9 ~ R+b7+9 . |
guitarVel     : | 5 . . 3 ' . 3 . . ' 5 . 3 . ' 5 . 4 . |
```
Varies verseCell1 in 1 step: the last muted scratch becomes a short chord, so the bar ends on a chord instead of a tick.

```pattern
style: jazz-fusion-4-4
card: Jazz/Guitar/jazz-fusion-4-4
genre: Jazz
subgenre: jazz-fusion-4-4
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 52..81
guitar[cluster] : | R+b7+9 ~ . x ' . x . . ' R+b7+9 ~ . x ' . R+b7+9 ~ . |
guitarVel     : | 5 . . 3 ' . 3 . . ' 5 . . 3 ' . 6 . . |
```
Beats 1 and 2 keep the funk gate; the last two beats move to a chord on 2, a muted tick on the 'a' of 3 and a held chord on the 'e' of 4.


## 13. jazz-fusion-7-4

```pattern
style: jazz-fusion-7-4
card: Jazz/Guitar/jazz-fusion-7-4
genre: Jazz
subgenre: jazz-fusion-7-4
part: verseCell1
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 80-150
register: MIDI 50..79
guitar[cluster] : | R+b7+9 ~ ~ ~ x . . . R+b7+9 ~ ~ ~ . . . . ' R+b7+9 ~ ~ ~ x . . . R+b7+9 ~ ~ ~ |
guitarVel     : | 6 . . . 3 . . . 5 . . . . . . . ' 6 . . . 3 . . . 5 . . . |
```
A held root-seventh-ninth chord at the top of each group, a muted scratch inside the first group, and a second held chord at the 4+3 boundary; the last three beats ring.

```pattern
style: jazz-fusion-7-4
card: Jazz/Guitar/jazz-fusion-7-4
genre: Jazz
subgenre: jazz-fusion-7-4
part: verseCell2
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 80-150
register: MIDI 50..79
guitar[cluster] : | R+b7+9 ~ ~ ~ x . . . R+b7+9+11 ~ ~ ~ . . . . ' R+b7+9 ~ ~ ~ x . . . R+b7+9 ~ ~ ~ |
guitarVel     : | 6 . . . 3 . . . 5 . . . . . . . ' 6 . . . 3 . . . 5 . . . |
```
Varies verseCell1 in 1 step: the second group chord adds the eleventh on top of the ninth, a four-note cluster.

```pattern
style: jazz-fusion-7-4
card: Jazz/Guitar/jazz-fusion-7-4
genre: Jazz
subgenre: jazz-fusion-7-4
part: turnaround
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 80-150
register: MIDI 50..79
guitar[cluster] : | R+b7+9 ~ ~ ~ x . . . R+b7+9 ~ ~ ~ x . . . ' R+b7+9 ~ ~ ~ x . . . R+b7+9 ~ ~ ~ |
guitarVel     : | 6 . . . 3 . . . 5 . . . 3 . . . ' 6 . . . 3 . . . 6 . . . |
```
The first four beats keep the group chords; the last three beats take the turnaround with a held chord on the boundary, a scratch inside it and a longer chord at the end.


## 14. jazz-fusion-11-4

```pattern
style: jazz-fusion-11-4
card: Jazz/Guitar/jazz-fusion-11-4
genre: Jazz
subgenre: jazz-fusion-11-4
part: verseCell1
meter: 11/4
grouping: 12+12+12+8
grid: 16th
tempo: 70-140
register: MIDI 50..79
guitar[cluster] : | R+b7+9 ~ ~ . . . x . . . . . ' R+b7+9 ~ ~ . . . x . . . . . ' R+b7+9 ~ ~ . . . . . . . . . ' R+b7+9 ~ ~ ~ . . . . |
guitarVel     : | 6 . . . . . 3 . . . . . ' 5 . . . . . 3 . . . . . ' 6 . . . . . . . . . . . ' 7 . . . . . . . |
```
Short root-seventh-ninth chords on the three 3-beat group starts and a longer held chord through the final 2-beat tag, with muted scratches inside the groups.

```pattern
style: jazz-fusion-11-4
card: Jazz/Guitar/jazz-fusion-11-4
genre: Jazz
subgenre: jazz-fusion-11-4
part: verseCell2
meter: 11/4
grouping: 12+12+12+8
grid: 16th
tempo: 70-140
register: MIDI 50..79
guitar[cluster] : | R+b7+9 ~ ~ . . . x . . . . . ' R+b7+9 ~ ~ . . . x . . . . . ' R+b7+9+11 ~ ~ . . . . . . . . . ' R+b7+9 ~ ~ ~ . . . . |
guitarVel     : | 6 . . . . . 3 . . . . . ' 5 . . . . . 3 . . . . . ' 6 . . . . . . . . . . . ' 7 . . . . . . . |
```
Varies verseCell1 in 1 step: the third group chord adds the eleventh, widening the chord before the tag.

```pattern
style: jazz-fusion-11-4
card: Jazz/Guitar/jazz-fusion-11-4
genre: Jazz
subgenre: jazz-fusion-11-4
part: turnaround
meter: 11/4
grouping: 12+12+12+8
grid: 16th
tempo: 70-140
register: MIDI 50..79
guitar[cluster] : | R+b7+9 ~ ~ . . . x . . . . . ' R+b7+9 ~ ~ . . . x . . . . . ' R+b7+9 ~ ~ . . . . . . . . . ' R+b7+9 ~ ~ ~ x . . . |
guitarVel     : | 6 . . . . . 3 . . . . . ' 5 . . . . . 3 . . . . . ' 6 . . . . . . . . . . . ' 7 . . . 4 . . . |
```
The first three groups keep their chords; the final 2-beat tag takes a held chord and a closing scratch so the bar points at the next group start.

### swing: 8-bar test charts

```pattern
style: swing
card: Jazz/Guitar/swing
genre: Jazz
subgenre: swing
part: verse8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
progression: | Cm7 | Cm7 | Fm7 | Fm7 | Cm7 | Cm7 | Ab7 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..72
guitar[shell] : | R+b7 ~ . . . . ' R+b7 ~ . . . . ' R+b7 ~ . . . . ' R+b7 ~ . . . . | R+b7 ~ . . . . ' R+b7 ~ . . . . ' R+b7 ~ . . . . ' R+b7 ~ . . . . | R+b7 ~ . . . . ' R+b7 ~ . . . . ' R+b7+9 ~ . . . . ' R+b7 ~ . . . . | R+b7 ~ . . . . ' R+b7 ~ . . . . ' R+b7 ~ . . . . ' R+b7 ~ . R+b7 ~ . | R+b7 ~ . . . . ' R+b7 ~ . . . . ' R+b7 ~ . . . . ' R+b7 ~ . . . . | R+b7 ~ . . . . ' R+b7 ~ . . . . ' R+b7 ~ . . . . ' R+b7 ~ . . . . | R+b7 ~ . . . . ' R+3+b7 ~ . . . . ' R+b7 ~ . . . . ' R+b7 ~ . . . . | R+b7 ~ . . . . ' R+b7 ~ . . . . ' R+b7 ~ . . . . ' R+b7 R+b7 R+b7 3+b7 R+b7+9 ~ |
guitarVel     : | 4 . . . . . ' 5 . . . . . ' 4 . . . . . ' 5 . . . . . | 4 . . . . . ' 5 . . . . . ' 4 . . . . . ' 5 . . . . . | 4 . . . . . ' 5 . . . . . ' 4 . . . . . ' 5 . . . . . | 4 . . . . . ' 5 . . . . . ' 4 . . . . . ' 5 . . 4 . . | 4 . . . . . ' 5 . . . . . ' 4 . . . . . ' 5 . . . . . | 4 . . . . . ' 5 . . . . . ' 4 . . . . . ' 5 . . . . . | 4 . . . . . ' 5 . . . . . ' 4 . . . . . ' 5 . . . . . | 4 . . . . . ' 5 . . . . . ' 4 . . . . . ' 5 5 5 6 6 . |```
Verse8 over | Cm7 | Cm7 | Fm7 | Fm7 | Cm7 | Cm7 | Ab7 | G7 |. Bars 1, 2, 5 and 6 are the two-note root-seventh chops on every beat. Bar 3 opens the beat-3 shell to a ninth (1 step). Bar 4 answers on the last triplet of beat 4 with a short shell (2 steps). Bar 7 changes beat 2 to a root, third and seventh shell for the Ab7 (1 step). Bar 8 replaces the beat-4 chop with a four-step run of chords that climbs to a ninth shell on the swung 'and' of 4 (5 steps).

```pattern
style: swing
card: Jazz/Guitar/swing
genre: Jazz
subgenre: swing
part: chorus8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
progression: | Fm7 | Fm7 | Bb7 | Bb7 | Ebmaj7 | Ebmaj7 | Dm7b5 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..76
guitar[cluster]: R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ | R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ | R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+b7+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ | R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ R+5+9 R+5+9 R+5+9 ~ | R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ | R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ | R+5+9 ~ R+5+9 . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ | R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ R+5+9 R+5+9 R+5+b7+9 ~ |
guitarVel     : 5 . . . 6 . ' 5 . . . 6 . ' 5 . . . 6 . ' 5 . . . 6 . | 5 . . . 6 . ' 5 . . . 6 . ' 5 . . . 6 . ' 5 . . . 6 . | 5 . . . 6 . ' 5 . . . 6 . ' 5 . . . 6 . ' 5 . . . 6 . | 5 . . . 6 . ' 5 . . . 6 . ' 5 . . . 6 . ' 5 . 6 6 6 . | 5 . . . 6 . ' 5 . . . 6 . ' 5 . . . 6 . ' 5 . . . 6 . | 5 . . . 6 . ' 5 . . . 6 . ' 5 . . . 6 . ' 5 . . . 6 . | 5 . 5 . 6 . ' 5 . . . 6 . ' 5 . . . 6 . ' 5 . . . 6 . | 6 . . . 6 . ' 6 . . . 6 . ' 6 . . . 6 . ' 6 . 6 7 8 . |```
Chorus8 over | Fm7 | Fm7 | Bb7 | Bb7 | Ebmaj7 | Ebmaj7 | Dm7b5 | G7 |. The part doubles into swung 8th-note comping with root, fifth and ninth stacks, so total velocity is well above the verse. Bars 1, 2, 5 and 6 are identical. Bar 3 adds the flat seventh to the swung 'and' of 2 (1 step). Bar 4 splits the last two triplets into two extra chords (2 steps). Bar 7 alters the swung 'and' of 3 to root, flat fifth, fifth and ninth for the Dm7b5 (1 step). Bar 8 presses the last two triplets with root-fifth-ninth and root-fifth-flat-seventh-ninth chords (3 steps).
