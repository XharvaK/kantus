# Celtic / Guitar: Pattern Figures

Structure-only rhythm-guitar figures for the eight Celtic dance styles. The accompaniment is DADGAD or standard-tuning steel-string: a bass grip on the pulse, short chords off the beat, and dead-string mutes where the tune needs air. The figures are written in chord-relative degrees, so `R+3+5` is the chord's own third and fifth in every bar. No block strums through a 4/4 backbeat.

Pitched lanes use one token per grid step: `.` rest, `~` hold, a degree or `+` stack on an attack, `x` for a dead note. Each block has one `guitar[shell]` lane and one `guitarVel` lane. Groups are separated by `'` and bars by `|`; every held chord is written with `~`.

```pattern
style: reel
card: Celtic/Guitar/reel
genre: Celtic
subgenre: reel
part: verseCell1
meter: 2/2
grouping: 8+8
grid: 16th
tempo: 96-120
register: MIDI 45..79
guitar[shell] : | R+5 ~ ~ ~ R+3+5 ~ x . ' R+5 ~ ~ ~ R+3+5 ~ x . |
guitarVel     : | 6 . . . 5 . 2 . ' 7 . . . 5 . 2 . |
```
DADGAD rhythm grip: root and fifth held for four 16ths at the start of the first half-note pulse (steps 1 to 4), a three-note chord on the offbeat (step 5), a dead-string mute at step 7, then the same shape on the second pulse. The thumb keeps the pulse; the fingers do not play on every 8th.

```pattern
style: reel
card: Celtic/Guitar/reel
genre: Celtic
subgenre: reel
part: verseCell2
meter: 2/2
grouping: 8+8
grid: 16th
tempo: 96-120
register: MIDI 45..79
guitar[shell] : | R+5 ~ ~ ~ 5+8+R ~ x . ' R+5 ~ ~ ~ R+3+9 ~ x . |
guitarVel     : | 6 . . . 5 . 2 . ' 7 . . . 5 . 2 . |
```
Varies verseCell1 in 2 steps: the offbeat at step 5 inverts to fifth-octave-root, and the second offbeat opens from R+3+5 to R+3+9.

```pattern
style: reel
card: Celtic/Guitar/reel
genre: Celtic
subgenre: reel
part: turnaround
meter: 2/2
grouping: 8+8
grid: 16th
tempo: 96-120
register: MIDI 45..79
guitar[shell] : | R+5 ~ ~ ~ R+3+5 ~ x . ' R+5 ~ R+3+5 ~ 5+8+R ~ R+3+5 ~ |
guitarVel     : | 6 . . . 5 . 2 . ' 6 . 5 . 6 . 6 . |
```
The first and second half-note pulses keep the grip and mute; the last two beats turn around with a root-fifth, an offbeat chord, an inverted chord and a closing offbeat, so the phrase hands over to the repeat.

```pattern
style: jig
card: Celtic/Guitar/jig
genre: Celtic
subgenre: jig
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 116-138
register: MIDI 45..79
guitar[shell] : | R+5 ~ R+3+5 . R+3+5 . ' R+5 ~ R+3+5 . R+3+5 . |
guitarVel     : | 6 . 4 . 4 . ' 6 . 4 . 4 . |
```
Dum-cha-cha inside each 6/8 pulse: the root-fifth on the first 8th (steps 1 and 7), then a short chord on the second and third 8ths (steps 3, 5, 9 and 11). The bass grip is held for two 16ths; the answers are short so the fiddle's rolls stay clear.

```pattern
style: jig
card: Celtic/Guitar/jig
genre: Celtic
subgenre: jig
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 116-138
register: MIDI 45..79
guitar[shell] : | R+5 ~ R+3+5 . 5+8+R . ' R+5 ~ R+3+5 . R+3+9 . |
guitarVel     : | 6 . 4 . 4 . ' 6 . 4 . 4 . |
```
Varies verseCell1 in 2 steps: the third 8th of the first pulse inverts to fifth-octave-root, and the third 8th of the second pulse opens to R+3+9.

```pattern
style: jig
card: Celtic/Guitar/jig
genre: Celtic
subgenre: jig
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 116-138
register: MIDI 45..79
guitar[shell] : | R+5 ~ R+3+5 . R+3+5 . ' R+5 ~ R+3+9 . R+5+8 . |
guitarVel     : | 6 . 4 . 4 . ' 6 . 5 . 5 . |
```
The first pulse stays as the groove; the second pulse replaces its two short answers with R+3+9 and R+5+8, a two-chord lift into the next part.

```pattern
style: slip-jig
card: Celtic/Guitar/slip-jig
genre: Celtic
subgenre: slip-jig
part: verseCell1
meter: 9/8
grouping: 6+6+6
grid: 16th
tempo: 108-126
register: MIDI 45..79
guitar[shell] : | R+5 ~ ~ ~ R+3+5 ~ ' R+5 ~ ~ ~ R+3+9 ~ ' R+3+5 ~ ~ ~ 5+8+R ~ |
guitarVel     : | 6 . . . 4 . ' 6 . . . 4 . ' 5 . . . 4 . |
```
The 9/8 accompaniment breathes: a root-fifth held for four 16ths on pulse 1 (step 1), a short answer inside the pulse (step 5), then the same shape on pulse 2. Pulse 3 drops to the third and ends on an inverted chord, so the bar has one long line rather than three equal beats.

```pattern
style: slip-jig
card: Celtic/Guitar/slip-jig
genre: Celtic
subgenre: slip-jig
part: verseCell2
meter: 9/8
grouping: 6+6+6
grid: 16th
tempo: 108-126
register: MIDI 45..79
guitar[shell] : | R+5 ~ ~ ~ R+3+9 ~ ' R+5 ~ ~ ~ R+3+9 ~ ' R+3+5 ~ ~ ~ R+3+5 ~ |
guitarVel     : | 6 . . . 4 . ' 6 . . . 4 . ' 5 . . . 4 . |
```
Varies verseCell1 in 2 steps: the answer at step 5 opens to R+3+9 and the final inverted chord at step 17 returns to R+3+5.

```pattern
style: slip-jig
card: Celtic/Guitar/slip-jig
genre: Celtic
subgenre: slip-jig
part: turnaround
meter: 9/8
grouping: 6+6+6
grid: 16th
tempo: 108-126
register: MIDI 45..79
guitar[shell] : | R+5 ~ R+3+5 ~ R+5 ~ ' R+3+9 ~ R+5+8 ~ R+3+5 ~ ' R+5 ~ R+3+9 ~ 5+8+R ~ |
guitarVel     : | 5 . 4 . 5 . ' 4 . 5 . 4 . ' 5 . 4 . 5 . |
```
The first two pulses keep the groove; the third pulse turns around with a root-fifth, an offbeat ninth chord, a third chord, a fifth-octave and a closing inverted chord.

```pattern
style: slide
card: Celtic/Guitar/slide
genre: Celtic
subgenre: slide
part: verseCell1
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 128-148
register: MIDI 45..79
guitar[shell] : | R+5 R+3+5 . ' R+5 R+3+5 . ' R+5 R+3+5 . ' R+5 R+3+5 . |
guitarVel     : | 6 4 . ' 6 4 . ' 6 4 . ' 6 4 . |
```
One bass grip and one short chord per beat: root-fifth on the beat (steps 1, 4, 7 and 10) and a three-note chord on the second 8th (2, 5, 8 and 11). The third 8th of each beat is left empty, which is what makes a slide bounce without a backbeat.

```pattern
style: slide
card: Celtic/Guitar/slide
genre: Celtic
subgenre: slide
part: verseCell2
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 128-148
register: MIDI 45..79
guitar[shell] : | R+5 R+3+5 . ' R+5 R+3+9 . ' R+5 R+3+5 . ' R+5 5+8+R . |
guitarVel     : | 6 4 . ' 6 4 . ' 6 4 . ' 6 4 . |
```
Varies verseCell1 in 2 steps: beat 2's chord opens to R+3+9 and beat 4's chord inverts to fifth-octave-root.

```pattern
style: slide
card: Celtic/Guitar/slide
genre: Celtic
subgenre: slide
part: turnaround
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 128-148
register: MIDI 45..79
guitar[shell] : | R+5 R+3+5 . ' R+5 R+3+5 . ' R+5 R+5+8 R+3+9 ' R+3+5 5+8+R R+5 |
guitarVel     : | 6 4 . ' 5 4 . ' 6 5 4 ' 5 5 6 |
```
Beats 1 and 2 keep the groove; the last two beats turn around with a fifth-octave, a ninth chord, a third chord and a closing inverted chord across the 8th grid.

```pattern
style: hornpipe
card: Celtic/Guitar/hornpipe
genre: Celtic
subgenre: hornpipe
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 80-100
register: MIDI 45..79
guitar[shell] : | R+5 ~ ~ ~ R+3+5 ~ ' R+5 ~ ~ ~ R+3+9 ~ ' R+5 ~ ~ ~ R+3+5 ~ ' R+5 ~ ~ ~ 5+8+R ~ |
guitarVel     : | 7 . . . 5 . ' 6 . . . 5 . ' 7 . . . 5 . ' 6 . . . 5 . |
```
On the triplet grid the guitar plays long-short pairs: the grip is held for four triplet steps (steps 1, 7, 13 and 19) and the answer lasts two (steps 5, 11, 17 and 23). The pair is the hornpipe swing, not a shuffle of every 16th.

```pattern
style: hornpipe
card: Celtic/Guitar/hornpipe
genre: Celtic
subgenre: hornpipe
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 80-100
register: MIDI 45..79
guitar[shell] : | R+5 ~ ~ ~ R+3+5 ~ ' R+5 ~ ~ ~ R+3+5 ~ ' R+5 ~ ~ ~ R+3+5 ~ ' R+5 ~ ~ ~ R+3+9 ~ |
guitarVel     : | 7 . . . 5 . ' 6 . . . 5 . ' 7 . . . 5 . ' 6 . . . 5 . |
```
Varies verseCell1 in 2 steps: the answer on beat 2 drops its ninth to R+3+5 and the last answer opens to R+3+9.

```pattern
style: hornpipe
card: Celtic/Guitar/hornpipe
genre: Celtic
subgenre: hornpipe
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 80-100
register: MIDI 45..79
guitar[shell] : | R+5 ~ ~ ~ R+3+5 ~ ' R+5 ~ ~ ~ R+3+9 ~ ' R+5 ~ R+3+5 ~ R+5+8 ~ ' R+3+5 ~ R+3+9 ~ R+5 ~ |
guitarVel     : | 7 . . . 5 . ' 6 . . . 5 . ' 6 . 5 . 6 . ' 5 . 5 . 6 . |
```
Beats 1 and 2 keep the swung pairs; beats 3 and 4 turn around with four short chord answers and a closing root-fifth.

```pattern
style: polka
card: Celtic/Guitar/polka
genre: Celtic
subgenre: polka
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 118-138
register: MIDI 45..79
guitar[shell] : | R+5 ~ R+3+5 . ' R+5 ~ R+3+5 . |
guitarVel     : | 6 . 4 . ' 6 . 5 . |
```
Two beats, four strokes: root-fifth on beat 1 (steps 1 to 2), a short chord on the 'and' (step 3), root-fifth on beat 2 (steps 5 to 6) and a short chord on its 'and' (step 7). The chords are off the beat so the polka's second beat can push.

```pattern
style: polka
card: Celtic/Guitar/polka
genre: Celtic
subgenre: polka
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 118-138
register: MIDI 45..79
guitar[shell] : | R+5 ~ R+3+9 . ' R+5 ~ 5+8+R . |
guitarVel     : | 6 . 4 . ' 6 . 5 . |
```
Varies verseCell1 in 2 steps: the first offbeat chord opens to R+3+9 and the second inverts to fifth-octave-root.

```pattern
style: polka
card: Celtic/Guitar/polka
genre: Celtic
subgenre: polka
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 118-138
register: MIDI 45..79
guitar[shell] : | R+5 ~ R+3+5 R+5 ' R+3+5 R+5+8 R+3+9 R+5 |
guitarVel     : | 6 . 4 5 ' 5 5 5 6 |
```
Beat 1 keeps its grip and offbeat; beat 2 turns around with a root-fifth, a third chord, a fifth-octave, a ninth chord and a closing root, all short.

```pattern
style: strathspey
card: Celtic/Guitar/strathspey
genre: Celtic
subgenre: strathspey
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
register: MIDI 45..79
guitar[shell] : | R+5 ~ ~ ~ ' R+3+5 R+5 ~ ~ ' R+5 ~ ~ ~ ' R+3+5 R+5 ~ ~ |
guitarVel     : | 6 . . . ' 6 5 . . ' 6 . . . ' 6 5 . . |
```
The Scotch snap is in the guitar too: a short chord on beats 2 and 4 (steps 5 and 13) answered by a long root-fifth on the next 16th (steps 6 and 14). Beats 1 and 3 are plain root-fifth holds. The short chord carries the accent; the long note is the release, and the snap is short-long, never dotted long-short.

```pattern
style: strathspey
card: Celtic/Guitar/strathspey
genre: Celtic
subgenre: strathspey
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
register: MIDI 45..79
guitar[shell] : | R+5 ~ ~ ~ ' R+3+5 R+5+8 ~ ~ ' R+5 ~ ~ ~ ' R+3+5 5+8+R ~ ~ |
guitarVel     : | 6 . . . ' 6 5 . . ' 6 . . . ' 6 5 . . |
```
Varies verseCell1 in 2 steps: the first snapped long note opens to R+5+8 and the second inverts to fifth-octave-root.

```pattern
style: strathspey
card: Celtic/Guitar/strathspey
genre: Celtic
subgenre: strathspey
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
register: MIDI 45..79
guitar[shell] : | R+5 ~ ~ ~ ' R+3+5 R+5 ~ ~ ' R+5 R+3+5 R+5 ~ ' R+3+5 R+5 R+3+9 R+5 |
guitarVel     : | 6 . . . ' 6 5 . . ' 5 5 6 . ' 6 5 5 6 |
```
Beats 1 and 2 keep the snap pair; beats 3 and 4 turn around with a broken chord run that keeps the short-long shape at steps 9 to 16.

```pattern
style: march
card: Celtic/Guitar/march
genre: Celtic
subgenre: march
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 88-108
register: MIDI 45..79
guitar[shell] : | R+5 ~ ~ R+3+5 ' R+5 ~ R+3+5 . |
guitarVel     : | 6 . . 5 ' 6 . 4 . |
```
A broad march grip: root-fifth held for three 16ths on beat 1 (steps 1 to 3), a short chord at step 4, root-fifth on beat 2 (steps 5 to 6), and a short answer at step 7. The first beat is heavier; the second is a lift, not a second downbeat.

```pattern
style: march
card: Celtic/Guitar/march
genre: Celtic
subgenre: march
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 88-108
register: MIDI 45..79
guitar[shell] : | R+5 ~ ~ R+3+9 ' R+5 ~ R+3+9 . |
guitarVel     : | 6 . . 5 ' 6 . 4 . |
```
Varies verseCell1 in 2 steps: the chord at step 4 opens to R+3+9 and step 7's answer also opens to R+3+9.

```pattern
style: march
card: Celtic/Guitar/march
genre: Celtic
subgenre: march
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 88-108
register: MIDI 45..79
guitar[shell] : | R+5 ~ ~ R+3+5 ' R+5 R+3+5 R+5+8 R+3+9 |
guitarVel     : | 6 . . 5 ' 5 5 6 6 |
```
Beat 1 keeps its grip and step-4 chord; beat 2 turns around with a root-fifth, a third chord, a fifth-octave and a ninth chord across steps 5 to 8.

```pattern
style: reel
card: Celtic/Guitar/reel
genre: Celtic
subgenre: reel
part: verse8
meter: 2/2
grouping: 8+8
grid: 16th
tempo: 96-120
progression: | D | D | G | D | D | G | A | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..79
guitar[shell] : | R+5 ~ ~ ~ R+3+5 ~ x . ' R+5 ~ ~ ~ R+3+5 ~ x . | R+5 ~ ~ ~ R+3+5 ~ x . ' R+5 ~ ~ ~ R+3+5 ~ x . | R+5 ~ ~ ~ 5+8+R ~ x . ' R+5 ~ ~ ~ R+3+9 ~ x . | R+5 ~ ~ ~ R+3+5 ~ x . ' R+5 ~ ~ ~ R+3+5 ~ R+3+5 ~ | R+5 ~ ~ ~ R+3+5 ~ x . ' R+5 ~ ~ ~ R+3+5 ~ x . | R+5 ~ ~ ~ R+3+5 ~ x . ' R+5 ~ ~ ~ R+3+5 ~ x . | R+5 ~ ~ ~ R+3+5 ~ x . ' R+5 ~ ~ ~ R+3+9 ~ R+5 . | R+5 ~ ~ ~ R+3+5 ~ x . ' R+5 ~ ~ ~ R+3+9 ~ R+3+5 ~ |
guitarVel     : | 6 . . . 5 . 2 . ' 7 . . . 5 . 2 . | 6 . . . 5 . 2 . ' 7 . . . 5 . 2 . | 6 . . . 5 . 2 . ' 7 . . . 5 . 2 . | 6 . . . 5 . 2 . ' 7 . . . 5 . 6 . | 6 . . . 5 . 2 . ' 7 . . . 5 . 2 . | 6 . . . 5 . 2 . ' 7 . . . 5 . 2 . | 6 . . . 5 . 2 . ' 7 . . . 5 . 5 . | 6 . . . 5 . 2 . ' 7 . . . 5 . 6 . |
```
Tune A part over 8 bars: bars 1, 2, 5 and 6 hold the DADGAD grip; bar 3 inverts the offbeat at step 5 and opens the second offbeat to R+3+9 (2 steps); bar 4 closes the first 4-bar phrase with a short chord on steps 15 and 16 instead of the mute (2 steps); bar 7 opens the second offbeat to R+3+9 and replaces the mute at step 15 with a root-fifth (2 steps); bar 8 ends the part with the ninth chord at step 13 and a held chord across steps 15 and 16 (3 steps).

```pattern
style: reel
card: Celtic/Guitar/reel
genre: Celtic
subgenre: reel
part: chorus8
meter: 2/2
grouping: 8+8
grid: 16th
tempo: 96-120
progression: | G | D | G | A | D | G | A | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..79
guitar[shell] : | R+5 ~ R+3+5 ~ R+5 ~ R+3+5 . ' R+5 ~ R+3+5 ~ R+5 ~ R+3+5 . | R+5 ~ R+3+5 ~ R+5 ~ R+3+5 . ' R+5 ~ R+3+5 ~ R+5 ~ R+3+5 . | R+5 ~ R+3+5 ~ R+5 ~ R+3+5 . ' R+5 ~ R+3+9 ~ R+5 ~ 5+8+R . | R+5 ~ R+3+5 ~ R+5 ~ R+3+5 . ' R+5 ~ R+3+5 ~ R+5 ~ R+5 ~ | R+5 ~ R+3+5 ~ R+5 ~ R+3+5 . ' R+5 ~ R+3+5 ~ R+5 ~ R+3+5 . | R+5 ~ R+3+5 ~ R+5 ~ R+3+5 . ' R+5 ~ R+3+5 ~ R+5 ~ R+3+5 . | R+5 ~ R+3+9 ~ R+5 ~ x . ' R+5 ~ R+3+5 ~ R+5 ~ R+3+5 . | R+5 ~ R+3+5 ~ R+5 ~ R+3+5 . ' R+5 ~ R+3+5 ~ 5+8+R ~ R+3+9 ~ |
guitarVel     : | 7 . 6 . 7 . 5 . ' 8 . 6 . 7 . 6 . | 7 . 6 . 7 . 5 . ' 8 . 6 . 7 . 6 . | 7 . 6 . 7 . 5 . ' 8 . 7 . 7 . 6 . | 7 . 6 . 7 . 5 . ' 8 . 6 . 7 . 7 . | 7 . 6 . 7 . 5 . ' 8 . 6 . 7 . 6 . | 7 . 6 . 7 . 5 . ' 8 . 6 . 7 . 6 . | 7 . 7 . 7 . 3 . ' 8 . 6 . 7 . 6 . | 7 . 6 . 7 . 5 . ' 8 . 6 . 7 . 8 . |
```
Tune B part, 8 bars: bars 1, 2, 5 and 6 strum the chorus grip on every 8th, which lifts over verse8 with more attacks and higher velocities. Bar 3 opens the step-11 chord to R+3+9 and inverts the step-15 chord (2 steps); bar 4 holds a root-fifth across steps 15 and 16 instead of the short answer (2 steps); bar 7 opens the step-3 chord to R+3+9 and mutes step 7 (2 steps); bar 8 ends with an inverted chord at step 13 and a ninth chord at step 15 (3 steps).
