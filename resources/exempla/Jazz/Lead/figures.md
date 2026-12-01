# Jazz / Lead: Pattern Figures

Structure-only idiomatic single-line figures for all fourteen Jazz styles. Swing, bebop, two-feel, ballad, waltz, hard-bop, modal, gypsy-jazz and big-band blocks use the sixteenth-triplet grid (24 steps in 4/4, 18 in 3/4, grouping 6+6+6+6 and 6+6+6); straight-eighth, second-line and 4/4 fusion blocks use the straight 16th grid with 4+4+4+4; the 7/4 and 11/4 fusion blocks use 28 and 44 straight steps with 16+12 and 12+12+8. Each block has one `lead` lane and one `leadVel` lane, a `degrees: key` header because every degree is measured from the key tonic, groups separated by `'` and bars by `|`. Real timing and velocity curves are measured separately from recorded players (see `_datasets/`); these blocks carry line shape, rests, register and articulation only.

A Lead part is one line, never chord-block comping: every attack is a single degree and held notes use `~` so Kantus knows the duration. The figures are written in C minor, the key of the genre's test charts, and are transposed with the key in use.


## 1. swing

```pattern
style: swing
card: Jazz/Lead/swing
genre: Jazz
subgenre: swing
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
register: MIDI 45..79
degrees: key
lead          : | R ~ ~ ~ ~ ~ ' b3 ~ ~ ~ 4 ~ ' 5 ~ ~ ~ ~ ~ ' 4 ~ ~ . 2 ~ |
leadVel       : | 5 . . . . . ' 5 . . . 5 . ' 6 . . . . . ' 5 . . . 4 . |
```
Guide-tone phrase: the root held for a beat, the flat third for two triplets, the fourth as a pickup, the fifth held for a beat, then the fourth and the ninth close the bar; the rests are as long as the notes.

```pattern
style: swing
card: Jazz/Lead/swing
genre: Jazz
subgenre: swing
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
register: MIDI 45..79
degrees: key
lead          : | R ~ ~ ~ ~ ~ ' b3 ~ ~ ~ 4 ~ ' 5 ~ ~ ~ ~ ~ ' 4 ~ ~ . 5 ~ |
leadVel       : | 5 . . . . . ' 5 . . . 5 . ' 6 . . . . . ' 5 . . . 4 . |
```
Varies verseCell1 in 1 step: the closing ninth becomes a fifth, so the phrase points back at the chord root.

```pattern
style: swing
card: Jazz/Lead/swing
genre: Jazz
subgenre: swing
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
register: MIDI 45..79
degrees: key
lead          : | R ~ ~ ~ ~ ~ ' b3 ~ ~ ~ ~ ~ ' 5 ~ ~ ~ 4 ~ ' b3 ~ ~ . 2 ~ |
leadVel       : | 5 . . . . . ' 5 . . . . . ' 6 . . . 5 . ' 5 . . . 4 . |
```
Beats 1 and 2 hold the root and the flat third; the last two beats turn down through the fifth, the fourth, the flat third and the ninth, with the last note held into the next section.


## 2. bebop

```pattern
style: bebop
card: Jazz/Lead/bebop
genre: Jazz
subgenre: bebop
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 200-300
register: MIDI 48..84
degrees: key
lead          : | R ~ ~ ~ b3 ~ ' 4 ~ ~ ~ 5 ~ ' b7 ~ ~ ~ 5 ~ ' 4 ~ ~ ~ b3 ~ |
leadVel       : | 5 . . . 6 . ' 5 . . . 6 . ' 6 . . . 5 . ' 5 . . . 5 . |
```
A continuous swung eighth-note line through root, flat third, fourth, fifth and flat seventh and back, with every note held into the next so the line is legato.

```pattern
style: bebop
card: Jazz/Lead/bebop
genre: Jazz
subgenre: bebop
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 200-300
register: MIDI 48..84
degrees: key
lead          : | R ~ ~ ~ b3 ~ ' 4 ~ ~ ~ 5 ~ ' b7 ~ ~ ~ 5 ~ ' 4 ~ ~ ~ 2 ~ |
leadVel       : | 5 . . . 6 . ' 5 . . . 6 . ' 6 . . . 5 . ' 5 . . . 5 . |
```
Varies verseCell1 in 1 step: the last note falls to the ninth instead of the flat third.

```pattern
style: bebop
card: Jazz/Lead/bebop
genre: Jazz
subgenre: bebop
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 200-300
register: MIDI 48..84
degrees: key
lead          : | R ~ b3 ~ 4 ~ ' b5 ~ 5 ~ ~ ~ ' b7 ~ 5 ~ 4 ~ ' b3 ~ 2 ~ R ~ |
leadVel       : | 5 . 5 . 6 . ' 5 . 6 . . . ' 5 . 5 . 5 . ' 5 . 5 . 5 . |
```
Beats 1 and 2 run an eighth-note figure; the last two beats take a chromatic run down from the flat seventh through the fifth, fourth, flat third and ninth to the root.


## 3. two-feel

```pattern
style: two-feel
card: Jazz/Lead/two-feel
genre: Jazz
subgenre: two-feel
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
register: MIDI 45..79
degrees: key
lead          : | R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ b3 ~ ' 5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
leadVel       : | 4 . . . . . ' . . . . 5 . ' 5 . . . . . ' . . . . . . |
```
A long-note phrase: the root held for two beats, a flat-third pickup on the swung 'and' of 2 and the fifth held through the second half of the bar.

```pattern
style: two-feel
card: Jazz/Lead/two-feel
genre: Jazz
subgenre: two-feel
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
register: MIDI 45..79
degrees: key
lead          : | R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ 4 ~ ' 5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
leadVel       : | 4 . . . . . ' . . . . 5 . ' 5 . . . . . ' . . . . . . |
```
Varies verseCell1 in 1 step: the pickup is the fourth instead of the flat third.

```pattern
style: two-feel
card: Jazz/Lead/two-feel
genre: Jazz
subgenre: two-feel
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
register: MIDI 45..79
degrees: key
lead          : | R ~ ~ ~ ~ ~ ' b3 ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' 4 ~ ~ . b3 ~ |
leadVel       : | 4 . . . . . ' 5 . . . . . ' 5 . . . . . ' 5 . . . 4 . |
```
Beats 1 and 2 hold the root and the flat third; the last two beats move to the fifth, a fourth pickup and a held flat third that leans into the next bar.


## 4. ballad-brushes

```pattern
style: ballad-brushes
card: Jazz/Lead/ballad-brushes
genre: Jazz
subgenre: ballad-brushes
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 50-80
register: MIDI 50..82
degrees: key
lead          : | b3 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
leadVel       : | 4 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . |
```
Two long notes a bar: the flat third held for two beats and the fifth held for two, with the line floating over the slow pulse and no runs.

```pattern
style: ballad-brushes
card: Jazz/Lead/ballad-brushes
genre: Jazz
subgenre: ballad-brushes
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 50-80
register: MIDI 50..82
degrees: key
lead          : | b3 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' 4 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
leadVel       : | 4 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . |
```
Varies verseCell1 in 1 step: the second long note is the fourth instead of the fifth.

```pattern
style: ballad-brushes
card: Jazz/Lead/ballad-brushes
genre: Jazz
subgenre: ballad-brushes
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 50-80
register: MIDI 50..82
degrees: key
lead          : | b3 ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' 4 ~ ~ ~ b3 ~ ' 5 ~ ~ ~ ~ ~ |
leadVel       : | 4 . . . . . ' 4 . . . . . ' 5 . . . 4 . ' 4 . . . . . |
```
Beats 1 and 2 hold two long notes; the last two beats sigh down through the fourth and the flat third and hold the fifth into the last chord.


## 5. jazz-waltz

```pattern
style: jazz-waltz
card: Jazz/Lead/jazz-waltz
genre: Jazz
subgenre: jazz-waltz
part: verseCell1
meter: 3/4
grouping: 6+6+6
grid: 16th-triplet
tempo: 120-200
register: MIDI 48..81
degrees: key
lead          : | R ~ ~ ~ ~ ~ ' b3 ~ ~ ~ 4 ~ ' 5 ~ ~ ~ ~ ~ |
leadVel       : | 5 . . . . . ' 6 . . . 5 . ' 6 . . . . . |
```
A 3/4 phrase: the root on beat 1, the flat third sliding in on beat 2, the fourth as a pickup and the fifth held across beat 3.

```pattern
style: jazz-waltz
card: Jazz/Lead/jazz-waltz
genre: Jazz
subgenre: jazz-waltz
part: verseCell2
meter: 3/4
grouping: 6+6+6
grid: 16th-triplet
tempo: 120-200
register: MIDI 48..81
degrees: key
lead          : | R ~ ~ ~ ~ ~ ' b3 ~ ~ ~ 2 ~ ' 5 ~ ~ ~ ~ ~ |
leadVel       : | 5 . . . . . ' 6 . . . 5 . ' 6 . . . . . |
```
Varies verseCell1 in 1 step: the pickup is the ninth instead of the fourth.

```pattern
style: jazz-waltz
card: Jazz/Lead/jazz-waltz
genre: Jazz
subgenre: jazz-waltz
part: turnaround
meter: 3/4
grouping: 6+6+6
grid: 16th-triplet
tempo: 120-200
register: MIDI 48..81
degrees: key
lead          : | R ~ ~ ~ ~ ~ ' b3 ~ ~ ~ ~ ~ ' 5 ~ ~ b7 ~ . |
leadVel       : | 5 . . . . . ' 5 . . . . . ' 6 . . 5 . . |
```
Beats 1 and 2 hold the root and the flat third; beat 3 turns with a held fifth and a flat seventh on the last triplet.


## 6. hard-bop

```pattern
style: hard-bop
card: Jazz/Lead/hard-bop
genre: Jazz
subgenre: hard-bop
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-260
register: MIDI 45..82
degrees: key
lead          : | b3 ~ 4 ~ b3 ~ ' ~ . . . R ~ ' b7 ~ ~ ~ 5 ~ ' 4 ~ ~ . b3 ~ |
leadVel       : | 6 . 6 . 6 . ' . . . . 5 . ' 6 . . . 5 . ' 6 . . . 6 . |
```
A bluesy riff: the flat third bending into the fourth, the flat third again, the root and flat seventh, then the fifth and fourth before the fall back to the flat third.

```pattern
style: hard-bop
card: Jazz/Lead/hard-bop
genre: Jazz
subgenre: hard-bop
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-260
register: MIDI 45..82
degrees: key
lead          : | b3 ~ 4 ~ b3 ~ ' ~ . . . R ~ ' b7 ~ ~ ~ 5 ~ ' 4 ~ ~ . 5 ~ |
leadVel       : | 6 . 6 . 6 . ' . . . . 5 . ' 6 . . . 5 . ' 6 . . . 6 . |
```
Varies verseCell1 in 1 step: the last note rises to the fifth instead of falling to the flat third.

```pattern
style: hard-bop
card: Jazz/Lead/hard-bop
genre: Jazz
subgenre: hard-bop
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-260
register: MIDI 45..82
degrees: key
lead          : | b3 ~ ~ ~ 4 ~ ' 5 ~ ~ ~ . . ' b7 ~ 5 ~ 4 ~ ' b3 ~ ~ . R ~ |
leadVel       : | 6 . . . 6 . ' 6 . . . . . ' 6 . 6 . 6 . ' 6 . . . 5 . |
```
Beats 1 and 2 keep the riff; the last two beats climb through the flat seventh, fifth and fourth before a held flat third.


## 7. modal

```pattern
style: modal
card: Jazz/Lead/modal
genre: Jazz
subgenre: modal
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-200
register: MIDI 48..84
degrees: key
lead          : | R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' 4 ~ ~ ~ ~ ~ ' b7 ~ ~ ~ ~ ~ |
leadVel       : | 4 . . . . . ' . . . . . . ' 4 . . . . . ' 5 . . . . . |
```
Long modal notes: the root held for two beats, the fourth for one and the flat seventh for one; the third is left out and the fourth is the centre of gravity.

```pattern
style: modal
card: Jazz/Lead/modal
genre: Jazz
subgenre: modal
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-200
register: MIDI 48..84
degrees: key
lead          : | R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' b7 ~ ~ ~ ~ ~ |
leadVel       : | 4 . . . . . ' . . . . . . ' 4 . . . . . ' 5 . . . . . |
```
Varies verseCell1 in 1 step: the middle note is the fifth instead of the fourth.

```pattern
style: modal
card: Jazz/Lead/modal
genre: Jazz
subgenre: modal
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-200
register: MIDI 48..84
degrees: key
lead          : | R ~ ~ ~ ~ ~ ' b7 ~ ~ ~ ~ ~ ' 4 ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ |
leadVel       : | 4 . . . . . ' 4 . . . . . ' 5 . . . . . ' 5 . . . . . |
```
Beats 1 and 2 hold the root and the flat seventh; the last two beats move to the fourth and the fifth and hold the fifth into the solo.


## 8. straight-eighth

```pattern
style: straight-eighth
card: Jazz/Lead/straight-eighth
genre: Jazz
subgenre: straight-eighth
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-220
register: MIDI 50..84
degrees: key
lead          : | R ~ b3 ~ ' 4 ~ 5 ~ ' b7 ~ 5 ~ ' 4 ~ b3 ~ |
leadVel       : | 5 . 5 . ' 5 . 6 . ' 5 . 5 . ' 5 . 5 . |
```
Even eighth-note line through root, flat third, fourth, fifth, flat seventh and back, with no swing and no ornament.

```pattern
style: straight-eighth
card: Jazz/Lead/straight-eighth
genre: Jazz
subgenre: straight-eighth
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-220
register: MIDI 50..84
degrees: key
lead          : | R ~ b3 ~ ' 4 ~ 5 ~ ' b7 ~ 5 ~ ' 4 ~ 2 ~ |
leadVel       : | 5 . 5 . ' 5 . 6 . ' 5 . 5 . ' 5 . 5 . |
```
Varies verseCell1 in 1 step: the last eighth is the ninth instead of the flat third.

```pattern
style: straight-eighth
card: Jazz/Lead/straight-eighth
genre: Jazz
subgenre: straight-eighth
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-220
register: MIDI 50..84
degrees: key
lead          : | R ~ b3 ~ ' 4 ~ 5 ~ ' b7 ~ 5 ~ ' 4 ~ b3 ~ |
leadVel       : | 5 . 5 . ' 5 . 6 . ' 6 . 5 . ' 5 . 5 . |
```
Beats 1 and 2 keep the even eighths; the last two beats add the flat seventh and a held fifth that points at the next section.


## 9. new-orleans-second-line

```pattern
style: new-orleans-second-line
card: Jazz/Lead/new-orleans-second-line
genre: Jazz
subgenre: new-orleans-second-line
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-140
register: MIDI 48..82
degrees: key
lead          : | R ~ . b3 ' . 4 ~ . ' 5 ~ . b3 ' . R ~ . |
leadVel       : | 6 . . 6 ' . 6 . . ' 7 . . 6 ' . 5 . . |
```
A call-and-response riff: root and flat third in the first half of the bar, fifth and flat seventh in the second, with the last note held into the next downbeat.

```pattern
style: new-orleans-second-line
card: Jazz/Lead/new-orleans-second-line
genre: Jazz
subgenre: new-orleans-second-line
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-140
register: MIDI 48..82
degrees: key
lead          : | R ~ . b3 ' . 4 ~ . ' 5 ~ . 4 ' . R ~ . |
leadVel       : | 6 . . 6 ' . 6 . . ' 7 . . 6 ' . 5 . . |
```
Varies verseCell1 in 1 step: the pickup is the fourth instead of the flat third.

```pattern
style: new-orleans-second-line
card: Jazz/Lead/new-orleans-second-line
genre: Jazz
subgenre: new-orleans-second-line
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-140
register: MIDI 48..82
degrees: key
lead          : | R ~ . b3 ' . 4 ~ . ' 5 ~ b7 ~ ' . 5 ~ . |
leadVel       : | 6 . . 6 ' . 6 . . ' 7 . 6 . ' . 6 . . |
```
Beats 1 and 2 keep the call; the last two beats answer with the flat seventh and a held fifth.


## 10. gypsy-jazz

```pattern
style: gypsy-jazz
card: Jazz/Lead/gypsy-jazz
genre: Jazz
subgenre: gypsy-jazz
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 140-280
register: MIDI 55..88
degrees: key
lead          : | 5 ~ ~ ~ 4 ~ ' b3 ~ ~ ~ R ~ ' b7 ~ ~ ~ 5 ~ ' 4 ~ ~ ~ b3 ~ |
leadVel       : | 6 . . . 5 . ' 6 . . . 5 . ' 6 . . . 5 . ' 5 . . . 5 . |
```
A violin-style line: the fifth and fourth in the first half, the flat third and root in the second, the flat seventh held and the line falling to the flat third at the end.

```pattern
style: gypsy-jazz
card: Jazz/Lead/gypsy-jazz
genre: Jazz
subgenre: gypsy-jazz
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 140-280
register: MIDI 55..88
degrees: key
lead          : | 5 ~ ~ ~ 4 ~ ' b3 ~ ~ ~ R ~ ' b7 ~ ~ ~ 5 ~ ' 4 ~ ~ ~ 2 ~ |
leadVel       : | 6 . . . 5 . ' 6 . . . 5 . ' 6 . . . 5 . ' 5 . . . 5 . |
```
Varies verseCell1 in 1 step: the final note is the ninth instead of the flat third.

```pattern
style: gypsy-jazz
card: Jazz/Lead/gypsy-jazz
genre: Jazz
subgenre: gypsy-jazz
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 140-280
register: MIDI 55..88
degrees: key
lead          : | 5 ~ b5 ~ 4 ~ ' b3 ~ 2 ~ R ~ ' b7 ~ 5 ~ b5 ~ ' 4 ~ b3 ~ 2 ~ |
leadVel       : | 6 . 6 . 6 . ' 6 . 6 . 6 . ' 6 . 6 . 6 . ' 6 . 6 . 6 . |
```
Beats 1 and 2 keep the violin figure; the last two beats run chromatically down through the flat fifth, fourth, flat third and ninth.


## 11. big-band

```pattern
style: big-band
card: Jazz/Lead/big-band
genre: Jazz
subgenre: big-band
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-260
register: MIDI 60..88
degrees: key
lead          : | b3 ~ ~ . 4 ~ ' 5 ~ ~ ~ ~ ~ ' b7 ~ ~ . 5 ~ ' 4 ~ ~ ~ b3 ~ |
leadVel       : | 7 . . . 7 . ' 8 . . . . . ' 7 . . . 7 . ' 7 . . . 6 . |
```
Lead-trumpet line in the upper register: the flat third, the fourth as a pickup, the fifth held for a beat at velocity 8, then the flat seventh and a falling close.

```pattern
style: big-band
card: Jazz/Lead/big-band
genre: Jazz
subgenre: big-band
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-260
register: MIDI 60..88
degrees: key
lead          : | b3 ~ ~ . 2 ~ ' 5 ~ ~ ~ ~ ~ ' b7 ~ ~ . 5 ~ ' 4 ~ ~ ~ b3 ~ |
leadVel       : | 7 . . . 7 . ' 8 . . . . . ' 7 . . . 7 . ' 7 . . . 6 . |
```
Varies verseCell1 in 1 step: the pickup is the ninth instead of the fourth, so the line reaches higher before the held fifth.

```pattern
style: big-band
card: Jazz/Lead/big-band
genre: Jazz
subgenre: big-band
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-260
register: MIDI 60..88
degrees: key
lead          : | b3 ~ ~ ~ 4 ~ ' 5 ~ ~ ~ b7 ~ ' R ~ ~ ~ ~ ~ ' b3 ~ ~ . 5 ~ |
leadVel       : | 8 . . . 7 . ' 8 . . . 7 . ' 7 . . . . . ' 7 . . . 8 . |
```
Beats 1 and 2 keep the lead figure; the last two beats push the flat seventh, a held root and the flat third before the final fifth.


## 12. jazz-fusion-4-4

```pattern
style: jazz-fusion-4-4
card: Jazz/Lead/jazz-fusion-4-4
genre: Jazz
subgenre: jazz-fusion-4-4
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 52..86
degrees: key
lead          : | R ~ b3 4 ' ~ 5 b7 ~ ' 5 ~ 4 b3 ' ~ 2 ~ . |
leadVel       : | 6 . 6 6 ' . 6 6 . ' 6 . 6 6 ' . 6 . . |
```
A syncopated 16th line: root, flat third, fourth, fifth and flat seventh, with the offbeat entries held across the beat and the last note left hanging.

```pattern
style: jazz-fusion-4-4
card: Jazz/Lead/jazz-fusion-4-4
genre: Jazz
subgenre: jazz-fusion-4-4
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 52..86
degrees: key
lead          : | R ~ b3 4 ' ~ 5 b7 ~ ' 5 ~ 4 b3 ' ~ R ~ . |
leadVel       : | 6 . 6 6 ' . 6 6 . ' 6 . 6 6 ' . 6 . . |
```
Varies verseCell1 in 1 step: the last note returns to the root instead of the ninth.

```pattern
style: jazz-fusion-4-4
card: Jazz/Lead/jazz-fusion-4-4
genre: Jazz
subgenre: jazz-fusion-4-4
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 52..86
degrees: key
lead          : | R ~ b3 4 ' ~ 5 b7 ~ ' 5 4 ~ b3 ' ~ b7 ~ . |
leadVel       : | 6 . 6 6 ' . 6 6 . ' 6 6 . 6 ' . 7 . . |
```
Beats 1 and 2 keep the syncopated line; the last two beats move to the fifth, a fourth and a held flat seventh.


## 13. jazz-fusion-7-4

```pattern
style: jazz-fusion-7-4
card: Jazz/Lead/jazz-fusion-7-4
genre: Jazz
subgenre: jazz-fusion-7-4
part: verseCell1
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 80-150
register: MIDI 50..84
degrees: key
lead          : | R ~ ~ ~ b3 ~ 4 ~ ~ ~ 5 ~ b7 ~ ~ ~ ' 5 ~ ~ ~ 4 ~ b3 ~ R ~ ~ ~ |
leadVel       : | 6 . . . 6 . 6 . . . 6 . 6 . . . ' 6 . . . 6 . 6 . 6 . . . |
```
A 4+3 line: the root through the first group, the flat third, fourth and fifth inside it, the flat seventh across the boundary and the root again at the top of the tag.

```pattern
style: jazz-fusion-7-4
card: Jazz/Lead/jazz-fusion-7-4
genre: Jazz
subgenre: jazz-fusion-7-4
part: verseCell2
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 80-150
register: MIDI 50..84
degrees: key
lead          : | R ~ ~ ~ b3 ~ 4 ~ ~ ~ 5 ~ b7 ~ ~ ~ ' 5 ~ ~ ~ 2 ~ b3 ~ R ~ ~ ~ |
leadVel       : | 6 . . . 6 . 6 . . . 6 . 6 . . . ' 6 . . . 6 . 6 . 6 . . . |
```
Varies verseCell1 in 1 step: the note inside the tag is the ninth instead of the fourth.

```pattern
style: jazz-fusion-7-4
card: Jazz/Lead/jazz-fusion-7-4
genre: Jazz
subgenre: jazz-fusion-7-4
part: turnaround
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 80-150
register: MIDI 50..84
degrees: key
lead          : | R ~ b3 ~ 4 ~ 5 ~ b7 ~ 5 ~ 4 ~ b3 ~ ' R ~ ~ ~ b3 ~ 4 ~ 5 ~ ~ ~ |
leadVel       : | 6 . 6 . 6 . 6 . 6 . 6 . 6 . 6 . ' 6 . . . 6 . 6 . 7 . . . |
```
The first four beats keep the group line; the last three beats take the turnaround with a held root, a flat third and a fourth, then a held fifth at the group start.


## 14. jazz-fusion-11-4

```pattern
style: jazz-fusion-11-4
card: Jazz/Lead/jazz-fusion-11-4
genre: Jazz
subgenre: jazz-fusion-11-4
part: verseCell1
meter: 11/4
grouping: 12+12+12+8
grid: 16th
tempo: 70-140
register: MIDI 50..84
degrees: key
lead          : | R ~ ~ ~ b3 ~ ~ . 4 ~ ~ . ' 5 ~ ~ ~ b7 ~ ~ ~ 5 ~ ~ . ' 4 ~ ~ ~ b3 ~ ~ . 2 ~ ~ ~ ' R ~ ~ ~ ~ ~ ~ ~ |
leadVel       : | 6 . . . 6 . . . 6 . . . ' 6 . . . 6 . . . 6 . . . ' 6 . . . 6 . . . 6 . . . ' 6 . . . . . . . |
```
A 3+3+3+2 line: root, flat third and fourth through the three groups, then the fifth, flat seventh and root again, with the held root across the tag.

```pattern
style: jazz-fusion-11-4
card: Jazz/Lead/jazz-fusion-11-4
genre: Jazz
subgenre: jazz-fusion-11-4
part: verseCell2
meter: 11/4
grouping: 12+12+12+8
grid: 16th
tempo: 70-140
register: MIDI 50..84
degrees: key
lead          : | R ~ ~ ~ b3 ~ ~ . 4 ~ ~ . ' 5 ~ ~ ~ b7 ~ ~ ~ 5 ~ ~ . ' 4 ~ ~ ~ R ~ ~ . 2 ~ ~ ~ ' R ~ ~ ~ ~ ~ ~ ~ |
leadVel       : | 6 . . . 6 . . . 6 . . . ' 6 . . . 6 . . . 6 . . . ' 6 . . . 6 . . . 6 . . . ' 6 . . . . . . . |
```
Varies verseCell1 in 1 step: the third group note returns to the root instead of the flat third.

```pattern
style: jazz-fusion-11-4
card: Jazz/Lead/jazz-fusion-11-4
genre: Jazz
subgenre: jazz-fusion-11-4
part: turnaround
meter: 11/4
grouping: 12+12+12+8
grid: 16th
tempo: 70-140
register: MIDI 50..84
degrees: key
lead          : | R ~ b3 ~ 4 ~ 5 ~ b7 ~ 5 ~ ' 4 ~ b3 ~ R ~ b3 ~ 4 ~ 5 ~ ' b7 ~ 5 ~ 4 ~ b3 ~ R ~ ~ ~ ' 5 ~ ~ ~ R ~ ~ ~ |
leadVel       : | 6 . 6 . 6 . 6 . 6 . 6 . ' 6 . 6 . 6 . 6 . 6 . 6 . ' 6 . 6 . 6 . 6 . 6 . . . ' 7 . . . 7 . . . |
```
The first three groups keep their line; the final 2-beat tag holds the fifth and then the root, pointing at the next group start.

### swing: 8-bar test charts

```pattern
style: swing
card: Jazz/Lead/swing
genre: Jazz
subgenre: swing
part: verse8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
progression: | Cm7 | Cm7 | Fm7 | Fm7 | Cm7 | Cm7 | Ab7 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..79
degrees: key
lead          : | R ~ ~ ~ ~ ~ ' b3 ~ ~ ~ 4 ~ ' 5 ~ ~ ~ ~ ~ ' 4 ~ ~ . 2 ~ | R ~ ~ ~ ~ ~ ' b3 ~ ~ ~ 4 ~ ' 5 ~ ~ ~ ~ ~ ' 4 ~ ~ . 2 ~ | R ~ ~ ~ ~ ~ ' b3 ~ ~ ~ 4 ~ ' 5 ~ ~ ~ ~ ~ ' b3 ~ ~ . 2 ~ | R ~ ~ ~ ~ ~ ' b3 ~ ~ ~ 4 ~ ' 5 ~ ~ ~ ~ ~ ' 4 ~ ~ 5 2 ~ | R ~ ~ ~ ~ ~ ' b3 ~ ~ ~ 4 ~ ' 5 ~ ~ ~ ~ ~ ' 4 ~ ~ . 2 ~ | R ~ ~ ~ ~ ~ ' b3 ~ ~ ~ 4 ~ ' 5 ~ ~ ~ ~ ~ ' 4 ~ ~ . 2 ~ | R ~ ~ ~ ~ ~ ' R ~ ~ ~ 5 ~ ' 5 ~ ~ ~ ~ ~ ' 4 ~ ~ . 2 ~ | R ~ ~ ~ ~ ~ ' 5 ~ ~ ~ 7 ~ ' b7 ~ ~ ~ ~ ~ ' 4 ~ ~ 2 2 ~ |
leadVel       : | 5 . . . . . ' 5 . . . 5 . ' 6 . . . . . ' 5 . . . 4 . | 5 . . . . . ' 5 . . . 5 . ' 6 . . . . . ' 5 . . . 4 . | 5 . . . . . ' 5 . . . 5 . ' 6 . . . . . ' 5 . . . 4 . | 5 . . . . . ' 5 . . . 5 . ' 6 . . . . . ' 5 . . 4 4 . | 5 . . . . . ' 5 . . . 5 . ' 6 . . . . . ' 5 . . . 4 . | 5 . . . . . ' 5 . . . 5 . ' 6 . . . . . ' 5 . . . 4 . | 5 . . . . . ' 5 . . . 5 . ' 6 . . . . . ' 5 . . . 4 . | 5 . . . . . ' 5 . . . 5 . ' 6 . . . . . ' 5 . . 5 4 . |
```
Verse8 over | Cm7 | Cm7 | Fm7 | Fm7 | Cm7 | Cm7 | Ab7 | G7 |. Bars 1, 2, 5 and 6 are the same guide-tone phrase: root held, flat third, a fourth pickup, the fifth held, then the fourth and the ninth. Bar 3 moves the fourth to the flat third, which is the flat seventh of Fm7 (1 step). Bar 4 adds a fifth on the last triplet of beat 4 (1 step). Bar 7 changes beat 2 to the root and the pickup to the fifth, so no flat third sounds over the Ab7 (2 steps). Bar 8 moves to the fifth, the key's major seventh and the flat seventh for the G7 and adds a ninth on the 'a' of 4 (4 steps).

```pattern
style: swing
card: Jazz/Lead/swing
genre: Jazz
subgenre: swing
part: chorus8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
progression: | Fm7 | Fm7 | Bb7 | Bb7 | Ebmaj7 | Ebmaj7 | Dm7b5 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..84
degrees: key
lead          : | R ~ ~ ~ ~ ~ ' 4 ~ ~ ~ 5 ~ ' b7 ~ ~ ~ ~ ~ ' 5 ~ ~ . 4 ~ | R ~ ~ ~ ~ ~ ' 4 ~ ~ ~ 5 ~ ' b7 ~ ~ ~ ~ ~ ' 5 ~ ~ . 4 ~ | R ~ ~ ~ ~ ~ ' 4 ~ ~ ~ 5 ~ ' b7 ~ ~ ~ ~ ~ ' b7 ~ ~ . 4 ~ | R ~ ~ ~ ~ ~ ' 4 ~ ~ ~ 5 ~ ' b7 ~ ~ ~ ~ ~ ' 5 ~ ~ 5 4 ~ | R ~ ~ ~ ~ ~ ' 4 ~ ~ ~ 5 ~ ' b7 ~ ~ ~ ~ ~ ' 5 ~ ~ . 4 ~ | R ~ ~ ~ ~ ~ ' 4 ~ ~ ~ 5 ~ ' b7 ~ ~ ~ ~ ~ ' 5 ~ ~ . 4 ~ | R ~ ~ ~ ~ ~ ' R ~ ~ ~ 2 ~ ' b7 ~ ~ ~ ~ ~ ' 5 ~ ~ . 4 ~ | R ~ ~ ~ ~ ~ ' 7 ~ ~ ~ 5 ~ ' 5 ~ ~ ~ ~ ~ ' 5 ~ ~ b7 4 ~ |
leadVel       : | 6 . . . . . ' 7 . . . 6 . ' 7 . . . . . ' 6 . . . 6 . | 6 . . . . . ' 7 . . . 6 . ' 7 . . . . . ' 6 . . . 6 . | 6 . . . . . ' 7 . . . 6 . ' 7 . . . . . ' 6 . . . 6 . | 6 . . . . . ' 7 . . . 6 . ' 7 . . . . . ' 6 . . 6 6 . | 6 . . . . . ' 7 . . . 6 . ' 7 . . . . . ' 6 . . . 6 . | 6 . . . . . ' 7 . . . 6 . ' 7 . . . . . ' 6 . . . 6 . | 6 . . . . . ' 7 . . . 6 . ' 7 . . . . . ' 6 . . . 6 . | 6 . . . . . ' 7 . . . 6 . ' 7 . . . . . ' 6 . . 6 6 . |
```
Chorus8 over | Fm7 | Fm7 | Bb7 | Bb7 | Ebmaj7 | Ebmaj7 | Dm7b5 | G7 |. The line moves up into the fifth octave and every note is louder, so total velocity is well above the verse. Bars 1, 2, 5 and 6 use root, fourth, fifth and flat seventh, which are chord tones on both the Fm7 and the Ebmaj7 bars. Bar 3 moves the fourth-beat note to the key's flat seventh, which is the root of Bb7 (1 step). Bar 4 splits the last triplet of beat 4 into an extra fifth (1 step). Bar 7 moves beat 2 to the root, which is the flat seventh of Dm7b5, and the pickup to the ninth (2 steps). Bar 8 moves to the key's major seventh and holds the fifth for the G7, with a flat seventh on the 'a' of 4 (3 steps).
