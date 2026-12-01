# Jazz / Horns: Pattern Figures

Structure-only idiomatic horn-section figures for all fourteen Jazz styles. Swing, bebop, two-feel, ballad, waltz, hard-bop, modal, gypsy-jazz and big-band blocks use the sixteenth-triplet grid (24 steps in 4/4, 18 in 3/4, grouping 6+6+6+6 and 6+6+6); straight-eighth, second-line and 4/4 fusion blocks use the straight 16th grid with 4+4+4+4; the 7/4 and 11/4 fusion blocks use 28 and 44 straight steps with 16+12 and 12+12+8. Pitched lanes use one token per step: `.` rest, `~` hold, a degree or `+` stack on an attack. Every lane has a matching `hornsVel` lane, groups are separated by `'` and bars by `|`. Real timing and velocity curves are measured separately from recorded players (see `_datasets/`); these blocks carry section rhythm, voicing and register only.

Horn voicings are chord-relative. Short stabs are an attack plus rests so the section cuts off; sustained pads use `~` on every held step so the section rings. The written voicings avoid the third where the chart moves between minor and dominant chords, and add it only where the bar's quality is known.


## 1. swing

```pattern
style: swing
card: Jazz/Horns/swing
genre: Jazz
subgenre: swing
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
register: MIDI 46..74
horns[cluster] : | . . . . . . ' R+5+b7 ~ . . R+5+b7 ~ ' . . . . . . ' R+5+b7 ~ . . R+5+b7 ~ |
hornsVel      : | . . . . . . ' 5 . . . 6 . ' . . . . . . ' 5 . . . 6 . |
```
Section anchor: two short stabs on beats 2 and 4 and the same pair on the swung 'and' of 2 and 'and' of 4, each two triplet steps long, with the section breathing between them so the melody is heard.

```pattern
style: swing
card: Jazz/Horns/swing
genre: Jazz
subgenre: swing
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
register: MIDI 46..74
horns[cluster] : | . . . . . . ' R+5+b7 ~ . . R+5+b7 ~ ' . . . . . . ' R+5+b7 ~ . . R+5+b7+9 ~ |
hornsVel      : | . . . . . . ' 5 . . . 6 . ' . . . . . . ' 5 . . . 6 . |
```
Varies verseCell1 in 1 step: the last stab opens to a ninth while the other three stay identical.

```pattern
style: swing
card: Jazz/Horns/swing
genre: Jazz
subgenre: swing
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
register: MIDI 46..74
horns[cluster] : | R+5+b7 ~ ~ ~ ~ ~ ' R+5+b7 ~ ~ ~ ~ ~ ' R+5+b7 ~ . . . . ' R+5+b7+9 ~ . . R+5+b7 ~ |
hornsVel      : | 4 . . . . . ' 5 . . . . . ' 6 . . . . . ' 6 . . . 7 . |
```
Beats 1 and 2 hold two sustained pads; the last two beats turn with a short push on 3, a ninth stab on beat 4 and a final stab on the swung 'and' of 4.


## 2. bebop

```pattern
style: bebop
card: Jazz/Horns/bebop
genre: Jazz
subgenre: bebop
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 200-300
register: MIDI 48..76
horns[shell]  : | . . . . b3+b7 . ' . . . . R+b3 . ' . . . . . . ' . . . . b3+b7 . |
hornsVel      : | . . . . 7 . ' . . . . 6 . ' . . . . . . ' . . . . 6 . |
```
Front-line punches: a one-step flat-third-and-seventh stab on the swung 'and' of 1, a root-and-flat-third answer on the swung 'and' of 2 and a final punch on the swung 'and' of 4, all very short.

```pattern
style: bebop
card: Jazz/Horns/bebop
genre: Jazz
subgenre: bebop
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 200-300
register: MIDI 48..76
horns[shell]  : | . . . . b3+b7 . ' . . . . R+b3 . ' . . . . . . ' . . . . b3+b7+9 . |
hornsVel      : | . . . . 7 . ' . . . . 6 . ' . . . . . . ' . . . . 6 . |
```
Varies verseCell1 in 1 step: the final punch opens to a ninth and is released a triplet later.

```pattern
style: bebop
card: Jazz/Horns/bebop
genre: Jazz
subgenre: bebop
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 200-300
register: MIDI 48..76
horns[shell]  : | R+b7 ~ . . . . ' b3+b7 ~ . . . . ' b3+b7 ~ . . . . ' b3+b7+9 ~ . . b3+b7 ~ |
hornsVel      : | 6 . . . . . ' 6 . . . . . ' 7 . . . . . ' 6 . . . 6 . |
```
Beats 1 and 2 hold two clipped punches; the last two beats answer with a flat-third stab, a ninth stab and a final clipped punch on the swung 'and' of 4.


## 3. two-feel

```pattern
style: two-feel
card: Jazz/Horns/two-feel
genre: Jazz
subgenre: two-feel
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
register: MIDI 46..74
horns[cluster] : | R+5+b7 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+5+b7 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
hornsVel      : | 4 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . |
```
Two three-note pads, one on beat 1 and one on beat 3, each held for the whole half bar so the section sustains under the piano and bass.

```pattern
style: two-feel
card: Jazz/Horns/two-feel
genre: Jazz
subgenre: two-feel
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
register: MIDI 46..74
horns[cluster] : | R+5+b7 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+5+b7+9 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
hornsVel      : | 4 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . |
```
Varies verseCell1 in 1 step: the second pad adds the ninth, so the second half of the bar is brighter.

```pattern
style: two-feel
card: Jazz/Horns/two-feel
genre: Jazz
subgenre: two-feel
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
register: MIDI 46..74
horns[cluster] : | R+5+b7 ~ ~ ~ ~ ~ ' R+5+b7 ~ ~ ~ ~ ~ ' R+5+b7 ~ ~ ~ ~ ~ ' R+5+b7+9 ~ ~ ~ ~ ~ |
hornsVel      : | 4 . . . . . ' 4 . . . . . ' 4 . . . . . ' 6 . . . . . |
```
Beats 1 and 2 keep two pads; the last two beats move to a pad on 3 and a ninth pad on 4 that swells into the next section.


## 4. ballad-brushes

```pattern
style: ballad-brushes
card: Jazz/Horns/ballad-brushes
genre: Jazz
subgenre: ballad-brushes
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 50-80
register: MIDI 46..72
horns[cluster] : | b3+5+b7+9 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
hornsVel      : | 3 . . . . . ' . . . . . . ' . . . . . . ' . . . . . . |
```
One four-note cluster held for the entire bar at a whisper; the whole section breathes together and the lead controls the release.

```pattern
style: ballad-brushes
card: Jazz/Horns/ballad-brushes
genre: Jazz
subgenre: ballad-brushes
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 50-80
register: MIDI 46..72
horns[cluster] : | b3+5+b7+9 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' b3+5+b7+9 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
hornsVel      : | 3 . . . . . ' . . . . . . ' 3 . . . . . ' . . . . . . |
```
Varies verseCell1 in 1 step: the bar divides into two held clusters, the second entering on beat 3.

```pattern
style: ballad-brushes
card: Jazz/Horns/ballad-brushes
genre: Jazz
subgenre: ballad-brushes
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 50-80
register: MIDI 46..72
horns[cluster] : | b3+5+b7+9 ~ ~ ~ ~ ~ ' b3+5+b7+9 ~ ~ ~ ~ ~ ' b3+5+b7+9 ~ ~ ~ ~ ~ ' 4+b7+9 ~ ~ ~ ~ ~ |
hornsVel      : | 3 . . . . . ' 3 . . . . . ' 3 . . . . . ' 4 . . . . . |
```
Beats 1 and 2 hold two clusters; the last two beats change to a suspended fourth cluster under the piano's cadence.


## 5. jazz-waltz

```pattern
style: jazz-waltz
card: Jazz/Horns/jazz-waltz
genre: Jazz
subgenre: jazz-waltz
part: verseCell1
meter: 3/4
grouping: 6+6+6
grid: 16th-triplet
tempo: 120-200
register: MIDI 48..74
horns[cluster] : | R+5+b7 ~ ~ ~ ~ ~ ' b3+5+b7 ~ ~ ~ ~ ~ ' R+5+b7 ~ ~ ~ ~ ~ |
hornsVel      : | 4 . . . . . ' 5 . . . . . ' 4 . . . . . |
```
A three-note pad on beat 1, a minor-coloured pad on beat 2 and the same shape on beat 3, each held for a full beat with a small swell on beat 2.

```pattern
style: jazz-waltz
card: Jazz/Horns/jazz-waltz
genre: Jazz
subgenre: jazz-waltz
part: verseCell2
meter: 3/4
grouping: 6+6+6
grid: 16th-triplet
tempo: 120-200
register: MIDI 48..74
horns[cluster] : | R+5+b7 ~ ~ ~ ~ ~ ' b3+5+b7+9 ~ ~ ~ ~ ~ ' R+5+b7 ~ ~ ~ ~ ~ |
hornsVel      : | 4 . . . . . ' 5 . . . . . ' 4 . . . . . |
```
Varies verseCell1 in 1 step: the beat-2 pad adds the ninth on top.

```pattern
style: jazz-waltz
card: Jazz/Horns/jazz-waltz
genre: Jazz
subgenre: jazz-waltz
part: turnaround
meter: 3/4
grouping: 6+6+6
grid: 16th-triplet
tempo: 120-200
register: MIDI 48..74
horns[cluster] : | R+5+b7 ~ ~ ~ ~ ~ ' b3+5+b7 ~ ~ . b3+5+b7 ~ ' b3+5+b7 ~ ~ ~ ~ ~ |
hornsVel      : | 4 . . . . . ' 5 . . . 6 . ' 5 . . . . . |
```
Beats 1 and 2 keep the pad and the swell; beat 3 turns with a held minor pad and a short ninth stab on the last triplet.


## 6. hard-bop

```pattern
style: hard-bop
card: Jazz/Horns/hard-bop
genre: Jazz
subgenre: hard-bop
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-260
register: MIDI 46..76
horns[cluster] : | . . . . . . ' b3+4+b7 ~ . . . . ' . . . . . . ' b3+4+b7 ~ . . . . |
hornsVel      : | . . . . . . ' 7 . . . . . ' . . . . . . ' 7 . . . . . |
```
A bluesy three-note riff on the backbeat of 2 and 4, each two triplet steps, with the flat third and flat seventh doubled in the section.

```pattern
style: hard-bop
card: Jazz/Horns/hard-bop
genre: Jazz
subgenre: hard-bop
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-260
register: MIDI 46..76
horns[cluster] : | . . . . . . ' b3+4+b7 ~ . . . . ' . . . . . . ' b3+4+b7+9 ~ . . . . |
hornsVel      : | . . . . . . ' 7 . . . . . ' . . . . . . ' 7 . . . . . |
```
Varies verseCell1 in 1 step: the beat-4 riff adds the ninth above the flat seventh.

```pattern
style: hard-bop
card: Jazz/Horns/hard-bop
genre: Jazz
subgenre: hard-bop
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-260
register: MIDI 46..76
horns[cluster] : | R+4+b7 ~ . . . . ' b3+4+b7 ~ . . . . ' b3+4+b7 ~ . . . . ' b3+4+b7+9 ~ . . R+4+b7 ~ |
hornsVel      : | 6 . . . . . ' 7 . . . . . ' 7 . . . . . ' 7 . . . 6 . |
```
Beats 1 and 2 keep the riff; the last two beats add a three-note stack on 3, a wider stack on 4 and a short punch on the last triplet.


## 7. modal

```pattern
style: modal
card: Jazz/Horns/modal
genre: Jazz
subgenre: modal
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-200
register: MIDI 48..77
horns[cluster] : | R+4+b7 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
hornsVel      : | 4 . . . . . ' . . . . . . ' . . . . . . ' . . . . . . |
```
One quartal cluster held for the whole bar; the section moves in parallel and never plays a cadence.

```pattern
style: modal
card: Jazz/Horns/modal
genre: Jazz
subgenre: modal
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-200
register: MIDI 48..77
horns[cluster] : | R+4+b7+9 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
hornsVel      : | 4 . . . . . ' . . . . . . ' . . . . . . ' . . . . . . |
```
Varies verseCell1 in 1 step: the quartal cluster adds the ninth at the top while the fourths stay.

```pattern
style: modal
card: Jazz/Horns/modal
genre: Jazz
subgenre: modal
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-200
register: MIDI 48..77
horns[cluster] : | R+4+b7 ~ ~ ~ ~ ~ ' R+4+b7 ~ ~ ~ ~ ~ ' R+4+b7 ~ ~ ~ ~ ~ ' 5+R+4 ~ ~ ~ ~ ~ |
hornsVel      : | 4 . . . . . ' 4 . . . . . ' 4 . . . . . ' 5 . . . . . |
```
Beats 1 and 2 keep the quartal pad; the last two beats repeat the shape a step higher and hold it into the solo.


## 8. straight-eighth

```pattern
style: straight-eighth
card: Jazz/Horns/straight-eighth
genre: Jazz
subgenre: straight-eighth
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-220
register: MIDI 50..77
horns[cluster] : | R+5+b7 ~ ~ ~ ' R+5+b7 ~ ~ ~ ' b3+5+b7 ~ ~ ~ ' b3+5+b7 ~ ~ ~ |
hornsVel      : | 4 . . . ' 4 . . . ' 4 . . . ' 4 . . . |
```
Even quarter-note pads, one per beat, each held for the full beat with no swing and no accent.

```pattern
style: straight-eighth
card: Jazz/Horns/straight-eighth
genre: Jazz
subgenre: straight-eighth
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-220
register: MIDI 50..77
horns[cluster] : | R+5+b7 ~ ~ ~ ' R+5+b7 ~ ~ ~ ' b3+5+b7 ~ ~ ~ ' b3+5+b7+9 ~ ~ ~ |
hornsVel      : | 4 . . . ' 4 . . . ' 4 . . . ' 4 . . . |
```
Varies verseCell1 in 1 step: the beat-4 pad adds the ninth and rings with the same weight as the first two.

```pattern
style: straight-eighth
card: Jazz/Horns/straight-eighth
genre: Jazz
subgenre: straight-eighth
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-220
register: MIDI 50..77
horns[cluster] : | R+5+b7 ~ ~ ~ ' R+5+b7 ~ ~ ~ ' b3+5+b7 ~ b3+5+b7+9 ~ ' b3+5+b7 ~ b3+5+b7 ~ |
hornsVel      : | 4 . . . ' 4 . . . ' 5 . 6 . ' 5 . 6 . |
```
Beats 1 and 2 keep the quarter pads; the last two beats split beat 4 and add a ninth cluster on the 'and' of 4.


## 9. new-orleans-second-line

```pattern
style: new-orleans-second-line
card: Jazz/Horns/new-orleans-second-line
genre: Jazz
subgenre: new-orleans-second-line
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-140
register: MIDI 46..74
horns[cluster] : | R+5+b7 ~ . R+b3+5 ' . R+5+b7 ~ . ' R+b3+5 ~ . . ' R+5+b7 ~ R+b3+5 ~ |
hornsVel      : | 7 . . 6 ' . 6 . . ' 6 . . . ' 7 . 6 . |
```
A brass-band riff in the first half of the bar, answered by the upper voices on the offbeats, with the last note held into the next downbeat.

```pattern
style: new-orleans-second-line
card: Jazz/Horns/new-orleans-second-line
genre: Jazz
subgenre: new-orleans-second-line
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-140
register: MIDI 46..74
horns[cluster] : | R+5+b7 ~ . R+b3+5 ' . R+5+b7 ~ . ' R+b3+5 ~ . . ' R+5+b7 ~ R+b3+5+b7 ~ |
hornsVel      : | 7 . . 6 ' . 6 . . ' 6 . . . ' 7 . 6 . |
```
Varies verseCell1 in 1 step: the last upper-voice answer gains the flat seventh.

```pattern
style: new-orleans-second-line
card: Jazz/Horns/new-orleans-second-line
genre: Jazz
subgenre: new-orleans-second-line
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-140
register: MIDI 46..74
horns[cluster] : | R+5+b7 ~ . R+b3+5 ' . R+5+b7 ~ . ' R+b3+5 ~ . . ' R+5+b7 ~ R+b3+5 ~ |
hornsVel      : | 7 . . 6 ' . 6 . . ' 6 . . . ' 7 . 7 . |
```
Beats 1 and 2 keep the call and answer; the last two beats repeat the riff a step higher and hold the final note.


## 10. gypsy-jazz

```pattern
style: gypsy-jazz
card: Jazz/Horns/gypsy-jazz
genre: Jazz
subgenre: gypsy-jazz
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 140-280
register: MIDI 55..79
horns[shell]  : | . . . . . . ' b3+5 ~ . . . . ' R+5 ~ . . . . ' b3+5 ~ ~ ~ ~ ~ |
hornsVel      : | . . . . . . ' 5 . . . . . ' 4 . . . . . ' 4 . . . . . |
```
A muted guest horn: a short flat-third-and-fifth obligato on beat 2, a root-fifth on beat 3 and a held third below the violin on beat 4.

```pattern
style: gypsy-jazz
card: Jazz/Horns/gypsy-jazz
genre: Jazz
subgenre: gypsy-jazz
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 140-280
register: MIDI 55..79
horns[shell]  : | . . . . . . ' b3+5 ~ . . . . ' R+5 ~ . . . . ' b3+5+b7 ~ ~ ~ ~ ~ |
hornsVel      : | . . . . . . ' 5 . . . . . ' 4 . . . . . ' 4 . . . . . |
```
Varies verseCell1 in 1 step: the held beat-4 chord adds the flat seventh under the violin.

```pattern
style: gypsy-jazz
card: Jazz/Horns/gypsy-jazz
genre: Jazz
subgenre: gypsy-jazz
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 140-280
register: MIDI 55..79
horns[shell]  : | R+5 ~ . . . . ' b3+5 ~ . . . . ' b3+5 ~ ~ ~ ~ ~ ' b3+5+b7 ~ ~ ~ ~ ~ |
hornsVel      : | 4 . . . . . ' 5 . . . . . ' 4 . . . . . ' 5 . . . . . |
```
Beats 1 and 2 keep the obligato; the last two beats hold a third below the violin and add the flat seventh.


## 11. big-band

```pattern
style: big-band
card: Jazz/Horns/big-band
genre: Jazz
subgenre: big-band
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-260
register: MIDI 48..82
horns[cluster] : | R+b3+5+b7 ~ . . . . ' R+b3+5+b7 ~ . . . . ' R+b3+5+b7 ~ . . . . ' R+b3+5+b7 ~ . . . . |
hornsVel      : | 8 . . . . . ' 7 . . . . . ' 7 . . . . . ' 8 . . . . . |
```
The written ensemble figure: a four-note stack on beat 1, the same on beat 2, then the push on beat 3 and the last hit on beat 4, all short and cut together.

```pattern
style: big-band
card: Jazz/Horns/big-band
genre: Jazz
subgenre: big-band
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-260
register: MIDI 48..82
horns[cluster] : | R+b3+5+b7 ~ . . . . ' R+b3+5+b7 ~ . . . . ' R+b3+5+b7 ~ . . . . ' R+b3+5+b7+9 ~ . . . . |
hornsVel      : | 8 . . . . . ' 7 . . . . . ' 7 . . . . . ' 8 . . . . . |
```
Varies verseCell1 in 1 step: the beat-4 stack adds the ninth, the top note of the written figure.

```pattern
style: big-band
card: Jazz/Horns/big-band
genre: Jazz
subgenre: big-band
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-260
register: MIDI 48..82
horns[cluster] : | R+b3+5+b7 ~ . . . . ' R+b3+5+b7 ~ . . . . ' R+b3+5+b7 ~ . R+b3+5+b7 ~ . ' . . . . R+b3+5+b7+9 ~ |
hornsVel      : | 8 . . . . . ' 7 . . . . . ' 8 . . 8 . . ' . . . . 9 . |
```
Beats 1 and 2 keep the written figure; the last two beats add the push on 3, a low stack on the second triplet of beat 3 and the final high stack on the swung 'and' of 4.


## 12. jazz-fusion-4-4

```pattern
style: jazz-fusion-4-4
card: Jazz/Horns/jazz-fusion-4-4
genre: Jazz
subgenre: jazz-fusion-4-4
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 50..79
horns[cluster] : | R+5+b7+9 ~ . R+5+b7+9 ' ~ . . . ' R+5+b7+9 ~ . R+5+b7+9 ' ~ . . . |
hornsVel      : | 6 . . 5 ' . . . . ' 6 . . 5 ' . . . . |
```
Four gated three- and four-note stabs, on 1, the 'a' of 1, 3 and the 'a' of 3, each held two 16ths and locked to the kick.

```pattern
style: jazz-fusion-4-4
card: Jazz/Horns/jazz-fusion-4-4
genre: Jazz
subgenre: jazz-fusion-4-4
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 50..79
horns[cluster] : | R+5+b7+9 ~ . R+5+b7+9 ' ~ . . . ' R+5+b7+9 ~ . R+5+b7+9+b3 ' ~ . . . |
hornsVel      : | 6 . . 5 ' . . . . ' 6 . . 5 ' . . . . |
```
Varies verseCell1 in 1 step: the last stab adds the flat third so the chord turns minor at the end of the bar.

```pattern
style: jazz-fusion-4-4
card: Jazz/Horns/jazz-fusion-4-4
genre: Jazz
subgenre: jazz-fusion-4-4
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 50..79
horns[cluster] : | R+5+b7+9 ~ . R+5+b7+9 ' ~ . . . ' R+5+b7+9 ~ R+5+b7+9 ~ ' R+5+b7+9 ~ R+5+b7+9 ~ |
hornsVel      : | 6 . . 5 ' . . . . ' 6 . 6 . ' 7 . 7 . |
```
Beats 1 and 2 keep the gate; the last two beats move to a stab on beat 3, a short stab on the 'and' of 3, a stab on beat 4 and a held ninth chord on the 'and' of 4.


## 13. jazz-fusion-7-4

```pattern
style: jazz-fusion-7-4
card: Jazz/Horns/jazz-fusion-7-4
genre: Jazz
subgenre: jazz-fusion-7-4
part: verseCell1
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 80-150
register: MIDI 48..77
horns[cluster] : | R+5+b7+9 ~ ~ ~ . . . . R+5+b7+9 ~ . . . . . . ' R+5+b7+9 ~ ~ ~ . . . . R+5+b7+9 ~ ~ ~ |
hornsVel      : | 7 . . . . . . . 6 . . . . . . . ' 7 . . . . . . . 6 . . . |
```
Hits at the top of each group and inside the first group, held for the group; the section counts 4+3 and never accents a phantom eighth beat.

```pattern
style: jazz-fusion-7-4
card: Jazz/Horns/jazz-fusion-7-4
genre: Jazz
subgenre: jazz-fusion-7-4
part: verseCell2
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 80-150
register: MIDI 48..77
horns[cluster] : | R+5+b7+9 ~ ~ ~ . . . . R+5+b7+9+11 ~ . . . . . . ' R+5+b7+9 ~ ~ ~ . . . . R+5+b7+9 ~ ~ ~ |
hornsVel      : | 7 . . . . . . . 6 . . . . . . . ' 7 . . . . . . . 6 . . . |
```
Varies verseCell1 in 1 step: the chord inside the first group adds the eleventh on top.

```pattern
style: jazz-fusion-7-4
card: Jazz/Horns/jazz-fusion-7-4
genre: Jazz
subgenre: jazz-fusion-7-4
part: turnaround
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 80-150
register: MIDI 48..77
horns[cluster] : | R+5+b7+9 ~ ~ ~ . . . . R+5+b7+9 ~ . . . . . . ' R+5+b7+9 ~ R+5+b7+9 ~ . . . . R+5+b7+9 ~ ~ ~ |
hornsVel      : | 7 . . . . . . . 6 . . . . . . . ' 7 . 6 . . . . . 7 . . . |
```
The first four beats keep the group hit; the last three beats take the turnaround with a stab on the boundary, a second inside the tag and a held chord at the end.


## 14. jazz-fusion-11-4

```pattern
style: jazz-fusion-11-4
card: Jazz/Horns/jazz-fusion-11-4
genre: Jazz
subgenre: jazz-fusion-11-4
part: verseCell1
meter: 11/4
grouping: 12+12+12+8
grid: 16th
tempo: 70-140
register: MIDI 48..77
horns[cluster] : | R+5+b7+9 ~ ~ . . . . . . . . . ' R+5+b7+9 ~ ~ . . . . . . . . . ' R+5+b7+9 ~ ~ . . . . . . . . . ' R+5+b7+9 ~ ~ ~ ~ ~ ~ ~ |
hornsVel      : | 7 . . . . . . . . . . . ' 6 . . . . . . . . . . . ' 7 . . . . . . . . . . . ' 8 . . . . . . . |
```
Hits on the three 3-beat group starts and a long held chord through the final 2-beat tag.

```pattern
style: jazz-fusion-11-4
card: Jazz/Horns/jazz-fusion-11-4
genre: Jazz
subgenre: jazz-fusion-11-4
part: verseCell2
meter: 11/4
grouping: 12+12+12+8
grid: 16th
tempo: 70-140
register: MIDI 48..77
horns[cluster] : | R+5+b7+9 ~ ~ . . . . . . . . . ' R+5+b7+9 ~ ~ . . . . . . . . . ' R+5+b7+9+11 ~ ~ . . . . . . . . . ' R+5+b7+9 ~ ~ ~ ~ ~ ~ ~ |
hornsVel      : | 7 . . . . . . . . . . . ' 6 . . . . . . . . . . . ' 7 . . . . . . . . . . . ' 8 . . . . . . . |
```
Varies verseCell1 in 1 step: the third group chord adds the eleventh.

```pattern
style: jazz-fusion-11-4
card: Jazz/Horns/jazz-fusion-11-4
genre: Jazz
subgenre: jazz-fusion-11-4
part: turnaround
meter: 11/4
grouping: 12+12+12+8
grid: 16th
tempo: 70-140
register: MIDI 48..77
horns[cluster] : | R+5+b7+9 ~ ~ . . . R+5+b7+9 ~ ~ . . . ' R+5+b7+9 ~ ~ . . . R+5+b7+9 ~ ~ . . . ' R+5+b7+9 ~ ~ . . . . . . . . . ' R+5+b7+9 ~ ~ ~ ~ ~ ~ ~ |
hornsVel      : | 7 . . . . . 6 . . . . . ' 6 . . . . . 6 . . . . . ' 7 . . . . . . . . . . . ' 8 . . . . . . . |
```
The first three groups keep their hits; the final 2-beat tag takes a held chord that points at the next group start.

### swing: 8-bar test charts

```pattern
style: swing
card: Jazz/Horns/swing
genre: Jazz
subgenre: swing
part: verse8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
progression: | Cm7 | Cm7 | Fm7 | Fm7 | Cm7 | Cm7 | Ab7 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 46..74
horns[cluster] : | . . . . . . ' R+5+b7 ~ . . R+5+b7 ~ ' . . . . . . ' R+5+b7 ~ . . R+5+b7 ~ | . . . . . . ' R+5+b7 ~ . . R+5+b7 ~ ' . . . . . . ' R+5+b7 ~ . . R+5+b7 ~ | . . . . . . ' R+5+b7 ~ . . R+b3+5+b7 ~ ' . . . . . . ' R+5+b7 ~ . . R+5+b7 ~ | . . . . . . ' R+5+b7 ~ . . R+5+b7 ~ ' . . . . . . ' R+5+b7 ~ . R+5+b7 R+5+b7 ~ | . . . . . . ' R+5+b7 ~ . . R+5+b7 ~ ' . . . . . . ' R+5+b7 ~ . . R+5+b7 ~ | . . . . . . ' R+5+b7 ~ . . R+5+b7 ~ ' . . . . . . ' R+5+b7 ~ . . R+5+b7 ~ | . . . . . . ' R+5+b7 ~ . . R+3+5+b7 ~ ' . . . . . . ' R+5+b7 ~ . . R+5+b7 ~ | . . . . . . ' R+5+b7 ~ . . R+5+b7 ~ ' . . . R+5+b7 . R+5+b7 ' 3+5+b7 ~ . . R+5+b7+9 ~ |
hornsVel      : | . . . . . . ' 5 . . . 6 . ' . . . . . . ' 5 . . . 6 . | . . . . . . ' 5 . . . 6 . ' . . . . . . ' 5 . . . 6 . | . . . . . . ' 5 . . . 6 . ' . . . . . . ' 5 . . . 6 . | . . . . . . ' 5 . . . 6 . ' . . . . . . ' 5 . . 5 6 . | . . . . . . ' 5 . . . 6 . ' . . . . . . ' 5 . . . 6 . | . . . . . . ' 5 . . . 6 . ' . . . . . . ' 5 . . . 6 . | . . . . . . ' 5 . . . 6 . ' . . . . . . ' 5 . . . 6 . | . . . . . . ' 5 . . . 6 . ' . . . 5 . 5 ' 6 . . . 6 . |```
Verse8 over | Cm7 | Cm7 | Fm7 | Fm7 | Cm7 | Cm7 | Ab7 | G7 |. Bars 1, 2, 5 and 6 are the four-stab figure: beats 2 and 4 and their swung 'ands'. Bar 3 adds the minor third to the swung 'and' of 2 for the Fm7 (1 step). Bar 4 adds a one-triplet stab on the last triplet of beat 4 (1 step). Bar 7 changes the swung 'and' of 2 to a root, major third, fifth and flat seventh stack for the Ab7 (1 step). Bar 8 adds two short stabs late in beat 3 and turns the beat-4 stab into a major-third stack for the G7, then closes on a ninth stack (4 steps).

```pattern
style: swing
card: Jazz/Horns/swing
genre: Jazz
subgenre: swing
part: chorus8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
progression: | Fm7 | Fm7 | Bb7 | Bb7 | Ebmaj7 | Ebmaj7 | Dm7b5 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..82
horns[cluster]: R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ | R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ | R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+b7+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ | R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . R+5+9 R+5+9 ~ | R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ | R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ | R+5+9 ~ R+5+9 . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+9 ~ | R+5+9 ~ . . R+5+9 ~ ' R+5+9 ~ . . R+5+b7+9 ~ ' R+5+9 ~ . R+5+9 . R+5+9 ' R+5+9 ~ R+5+9 . R+5+b7+9 ~ |
hornsVel      : 6 . . . 7 . ' 6 . . . 7 . ' 6 . . . 7 . ' 6 . . . 7 . | 6 . . . 7 . ' 6 . . . 7 . ' 6 . . . 7 . ' 6 . . . 7 . | 6 . . . 7 . ' 6 . . . 7 . ' 6 . . . 7 . ' 6 . . . 7 . | 6 . . . 7 . ' 6 . . . 7 . ' 6 . . . 7 . ' 6 . . 6 7 . | 6 . . . 7 . ' 6 . . . 7 . ' 6 . . . 7 . ' 6 . . . 7 . | 6 . . . 7 . ' 6 . . . 7 . ' 6 . . . 7 . ' 6 . . . 7 . | 6 . 6 . 7 . ' 6 . . . 7 . ' 6 . . . 7 . ' 6 . . . 7 . | 6 . . . 7 . ' 6 . . . 7 . ' 6 . . 6 . 7 ' 6 . 6 . 8 . |```
Chorus8 over | Fm7 | Fm7 | Bb7 | Bb7 | Ebmaj7 | Ebmaj7 | Dm7b5 | G7 |. The section doubles into eight stabs a bar with root-fifth-ninth stacks, so total velocity is well above the verse. Bars 1, 2, 5 and 6 are identical. Bar 3 adds the flat seventh to the swung 'and' of 2 for the Bb7 (1 step). Bar 4 splits the last triplet of beat 4 into an extra stab (1 step). Bar 7 alters the swung 'and' of 3 to a root, flat fifth, fifth and ninth stack for the Dm7b5 (1 step). Bar 8 adds two short stabs late in beat 3 and a stab on the 'and' of 4, and closes on a flat-seventh ninth stack for the G7 (6 steps).
