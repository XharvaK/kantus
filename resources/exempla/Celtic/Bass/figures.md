# Celtic / Bass: Pattern Figures

Structure-only session-bass figures for the eight Celtic dance styles. The bass is an accompaniment voice, not a melody: root and fifth under the tune's strong pulses, modal chord plans, and a phrase-end approach. The 8-bar blocks are tune parts, so bars 1 to 4 and 5 to 8 are the two phrases of the part.

## 1. reel

```pattern
style: reel
card: Celtic/Bass/reel
genre: Celtic
subgenre: reel
part: verseCell1
meter: 2/2
grouping: 8+8
grid: 16th
tempo: 96-120
register: MIDI 28..52
bass    : R ~ ~ ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ~ ~ |
bassVel : 7 . . . . . . . ' 6 . . . . . . . |```
Root on the first strong pulse and fifth on the second, each held for the half bar; nothing else until the chord changes.

```pattern
style: reel
card: Celtic/Bass/reel
genre: Celtic
subgenre: reel
part: verseCell2
meter: 2/2
grouping: 8+8
grid: 16th
tempo: 96-120
register: MIDI 28..52
bass    : R ~ ~ x ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ 8 ~ |
bassVel : 7 . . 2 . . . . ' 6 . . . . . 7 . |```
Varies verseCell1 in 2 steps: a dead note on the 'a' of 1 and an octave on the '&' of 4, the two moves a bassist uses at a 4-bar join.

```pattern
style: reel
card: Celtic/Bass/reel
genre: Celtic
subgenre: reel
part: turnaround
meter: 2/2
grouping: 8+8
grid: 16th
tempo: 96-120
register: MIDI 28..52
bass    : R ~ ~ ~ ~ ~ ~ ~ ' 5 ~ 4 ~ 3 ~ A ~ |
bassVel : 7 . . . . . . . ' 6 . 5 . 5 . 6 . |```
Holds the root-fifth in beats 1-2, then walks fifth, fourth, third and a chromatic approach across beats 3-4.

```pattern
style: reel
card: Celtic/Bass/reel
genre: Celtic
subgenre: reel
part: verse8
meter: 2/2
grouping: 8+8
grid: 16th
tempo: 96-120
progression: | D | D | G | D | D | G | A | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..52
bass    : R ~ ~ ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ~ ~ | R ~ ~ ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ~ ~ | R ~ ~ ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ 8 ~ | R ~ ~ ~ ~ ~ ~ ~ ' 5 ~ ~ ~ 5 ~ A ~ | R ~ ~ ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ~ ~ | R ~ ~ ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ~ ~ | R ~ ~ ~ ~ ~ 5 ~ ' 5 ~ ~ ~ ~ ~ 8 ~ | 8 . . . . . 5 . ' R . 5 . 4 . A . |
bassVel : 7 . . . . . . . ' 6 . . . . . . . | 7 . . . . . . . ' 6 . . . . . . . | 7 . . . . . . . ' 6 . . . . . 7 . | 7 . . . . . . . ' 6 . . . 6 . 6 . | 7 . . . . . . . ' 6 . . . . . . . | 7 . . . . . . . ' 6 . . . . . . . | 7 . . . . . 5 . ' 6 . . . . . 7 . | 8 . . . . . 5 . ' 7 . 6 . 5 . 6 . |```
Tune A part, 8 bars: bars 1, 2, 5 and 6 hold the root-fifth cell; bar 3 lifts to the octave on the '&' of 4 (1 step); bar 4 closes the first 4-bar phrase with a fifth and a chromatic approach in its last beat; bar 7 adds a fifth on the '&' of 2 and an octave on the '&' of 4 (2 steps); bar 8 opens with an octave and adds a fifth in its first half, then walks root, fifth, fourth and approach across its last two beats into the B part.

```pattern
style: reel
card: Celtic/Bass/reel
genre: Celtic
subgenre: reel
part: chorus8
meter: 2/2
grouping: 8+8
grid: 16th
tempo: 96-120
progression: | G | D | G | A | D | G | A | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..52
bass    : R 8 ~ ~ ~ ~ 5 ~ ' 5 8 ~ ~ ~ ~ 5 ~ | R 8 ~ ~ ~ ~ 5 ~ ' 5 8 ~ ~ ~ ~ 5 ~ | R 8 ~ ~ ~ ~ 5 x ' 5 8 ~ 8 ~ ~ 5 ~ | R 8 ~ ~ ~ ~ 5 ~ ' 5 8 ~ ~ 5 ~ A ~ | R 8 ~ ~ ~ ~ 5 ~ ' 5 8 ~ ~ ~ ~ 5 ~ | R 8 ~ ~ ~ ~ 5 ~ ' 5 8 ~ ~ ~ ~ 5 ~ | R 8 ~ ~ ~ ~ 8 ~ ' 5 8 ~ ~ ~ ~ 5 x | 8 . . . . . 5 . ' R . 5 . 4 . A . |
bassVel : 8 7 . . . . 6 . ' 7 7 . . . . 6 . | 8 7 . . . . 6 . ' 7 7 . . . . 6 . | 8 7 . . . . 6 2 ' 7 7 . 7 . . 6 . | 8 7 . . . . 6 . ' 7 7 . . 6 . 6 . | 8 7 . . . . 6 . ' 7 7 . . . . 6 . | 8 7 . . . . 6 . ' 7 7 . . . . 6 . | 8 7 . . . . 6 . ' 7 7 . . . . 6 2 | 8 . . . . . 6 . ' 7 . 6 . 5 . 6 . |```
Tune B part, 8 bars: bars 1, 2, 5 and 6 hold the chorus anchor, which lifts over verse8 with octaves on the 'e' of 1 and 3 and louder velocities; bar 3 adds a ghost and an octave (2 steps); bar 4 ends the first phrase with a fifth and an approach in its last beat; bar 7 adds an octave on the '&' of 2 and a ghost on the 'a' of 4 (2 steps); bar 8 walks up in the last two beats into the repeat.

## 2. jig

```pattern
style: jig
card: Celtic/Bass/jig
genre: Celtic
subgenre: jig
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 116-138
register: MIDI 28..52
bass    : | R ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ |
bassVel : | 7 . . . . . ' 6 . . . . . |
```
Root on the first dotted-quarter pulse and fifth on the second, each held for the pulse; the phrase-end is left to the melody.

```pattern
style: jig
card: Celtic/Bass/jig
genre: Celtic
subgenre: jig
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 116-138
register: MIDI 28..52
bass    : | R ~ ~ x ~ ~ ' 5 ~ ~ 8 ~ ~ |
bassVel : | 7 . . 2 . . ' 6 . . 7 . . |
```
Varies verseCell1 in 2 steps: a dead note on the 4th 16th of the first pulse and an octave on the 4th 16th of the second.

```pattern
style: jig
card: Celtic/Bass/jig
genre: Celtic
subgenre: jig
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 116-138
register: MIDI 28..52
bass    : | R ~ ~ ~ ~ ~ ' 5 ~ 4 ~ A ~ |
bassVel : | 7 . . . . . ' 6 . 5 . 6 . |
```
Holds the first pulse, then walks fifth, fourth and a chromatic approach across the second pulse.

## 3. slip-jig

```pattern
style: slip-jig
card: Celtic/Bass/slip-jig
genre: Celtic
subgenre: slip-jig
part: verseCell1
meter: 9/8
grouping: 6+6+6
grid: 16th
tempo: 108-126
register: MIDI 28..52
bass    : | R ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' R ~ ~ ~ ~ ~ |
bassVel : | 7 . . . . . ' 6 . . . . . ' 6 . . . . . |
```
Root on the first pulse, fifth on the second, root on the third, each held; the third pulse sets up the repeat.

```pattern
style: slip-jig
card: Celtic/Bass/slip-jig
genre: Celtic
subgenre: slip-jig
part: verseCell2
meter: 9/8
grouping: 6+6+6
grid: 16th
tempo: 108-126
register: MIDI 28..52
bass    : | R ~ ~ x ~ ~ ' 5 ~ ~ ~ ~ ~ ' R ~ ~ 8 ~ ~ |
bassVel : | 7 . . 2 . . ' 6 . . . . . ' 6 . . 7 . . |
```
Varies verseCell1 in 2 steps: a dead note on the 4th 16th of the first pulse and an octave on the 4th 16th of the third.

```pattern
style: slip-jig
card: Celtic/Bass/slip-jig
genre: Celtic
subgenre: slip-jig
part: turnaround
meter: 9/8
grouping: 6+6+6
grid: 16th
tempo: 108-126
register: MIDI 28..52
bass    : | R ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' 5 ~ 4 ~ A ~ |
bassVel : | 7 . . . . . ' 6 . . . . . ' 6 . 5 . 6 . |
```
Holds the first two pulses, then walks fifth, fourth and a chromatic approach across the third pulse.

## 4. slide

```pattern
style: slide
card: Celtic/Bass/slide
genre: Celtic
subgenre: slide
part: verseCell1
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 128-148
register: MIDI 28..52
bass    : | R ~ ~ ' 5 ~ ~ ' R ~ ~ ' 5 ~ ~ |
bassVel : | 7 . . ' 6 . . ' 6 . . ' 6 . . |
```
Root on beat 1, fifth on beat 2, root on beat 3, fifth on beat 4, each held through its beat; the last beat leans forward.

```pattern
style: slide
card: Celtic/Bass/slide
genre: Celtic
subgenre: slide
part: verseCell2
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 128-148
register: MIDI 28..52
bass    : | R x ~ ' 5 ~ ~ ' R ~ ~ ' 5 8 ~ |
bassVel : | 7 2 . ' 6 . . ' 6 . . ' 6 7 . |
```
Varies verseCell1 in 2 steps: a dead note on the 2nd eighth of beat 1 and an octave on the 2nd eighth of beat 4.

```pattern
style: slide
card: Celtic/Bass/slide
genre: Celtic
subgenre: slide
part: turnaround
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 128-148
register: MIDI 28..52
bass    : | R ~ ~ ' 5 ~ ~ ' R ~ 5 ' 4 ~ A |
bassVel : | 7 . . ' 6 . . ' 6 . 5 ' 5 . 6 |
```
Holds the first two beats, then walks root, fifth, fourth and a chromatic approach across beats 3-4.

## 5. hornpipe

```pattern
style: hornpipe
card: Celtic/Bass/hornpipe
genre: Celtic
subgenre: hornpipe
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 80-100
register: MIDI 28..52
bass    : | R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
bassVel : | 7 . . . . . ' . . . . . . ' 6 . . . . . ' . . . . . . |
```
Root on beat 1 and fifth on beat 3, each held across the swing; a fifth or an octave pickup at the 4-bar join.

```pattern
style: hornpipe
card: Celtic/Bass/hornpipe
genre: Celtic
subgenre: hornpipe
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 80-100
register: MIDI 28..52
bass    : | R ~ ~ ~ ~ ~ ' ~ ~ ~ x ~ ~ ' 5 ~ ~ ~ ~ ~ ' ~ ~ 8 ~ ~ ~ |
bassVel : | 7 . . . . . ' . . . 2 . . ' 6 . . . . . ' . . 7 . . . |
```
Varies verseCell1 in 2 steps: a dead note on the swung offbeat of beat 2 and an octave on the 3rd triplet of beat 4.

```pattern
style: hornpipe
card: Celtic/Bass/hornpipe
genre: Celtic
subgenre: hornpipe
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 80-100
register: MIDI 28..52
bass    : | R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' 5 ~ 4 ~ 3 ~ ' 2 ~ A ~ ~ ~ |
bassVel : | 7 . . . . . ' . . . . . . ' 6 . 5 . 5 . ' 5 . 6 . . . |
```
Holds beats 1-2, then walks fifth, fourth, third, second and a chromatic approach across beats 3-4.

## 6. polka

```pattern
style: polka
card: Celtic/Bass/polka
genre: Celtic
subgenre: polka
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 118-138
register: MIDI 28..52
bass    : | R ~ ~ ~ ' 5 ~ ~ ~ |
bassVel : | 7 . . . ' 6 . . . |
```
Root on beat 1, fifth on beat 2, each short; the second beat pushes into the next bar.

```pattern
style: polka
card: Celtic/Bass/polka
genre: Celtic
subgenre: polka
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 118-138
register: MIDI 28..52
bass    : | R x ~ ~ ' 5 ~ 8 ~ |
bassVel : | 7 2 . . ' 6 . 7 . |
```
Varies verseCell1 in 2 steps: a dead note on the 'e' of 1 and an octave on the '&' of 2.

```pattern
style: polka
card: Celtic/Bass/polka
genre: Celtic
subgenre: polka
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 118-138
register: MIDI 28..52
bass    : | R ~ ~ ~ ' 5 ~ A ~ |
bassVel : | 7 . . . ' 6 . 6 . |
```
Holds beat 1, then walks fifth and a chromatic approach across beat 2.

## 7. strathspey

```pattern
style: strathspey
card: Celtic/Bass/strathspey
genre: Celtic
subgenre: strathspey
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
register: MIDI 28..52
bass    : | R ~ ~ ~ ' 5 8 ~ ~ ' R ~ ~ ~ ' 5 8 ~ ~ |
bassVel : | 7 . . . ' 6 5 . . ' 6 . . . ' 6 5 . . |
```
Root on beat 1, fifth on beat 2, root on beat 3, fifth on beat 4, with a snapped octave after each fifth.

```pattern
style: strathspey
card: Celtic/Bass/strathspey
genre: Celtic
subgenre: strathspey
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
register: MIDI 28..52
bass    : | R ~ ~ 8 ' 5 8 ~ ~ ' R ~ ~ ~ ' x 8 ~ ~ |
bassVel : | 7 . . 7 ' 6 5 . . ' 6 . . . ' 2 5 . . |
```
Varies verseCell1 in 2 steps: an octave on the 'a' of 1 and a dead note on beat 4.

```pattern
style: strathspey
card: Celtic/Bass/strathspey
genre: Celtic
subgenre: strathspey
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
register: MIDI 28..52
bass    : | R ~ ~ ~ ' 5 8 ~ ~ ' R ~ 5 ~ ' 4 ~ A ~ |
bassVel : | 7 . . . ' 6 5 . . ' 6 . 5 . ' 5 . 6 . |
```
Holds beats 1-2, then walks root, fifth, fourth and a chromatic approach across beats 3-4, keeping the snap on the fifth.

## 8. march

```pattern
style: march
card: Celtic/Bass/march
genre: Celtic
subgenre: march
part: verseCell1
same_as: Celtic/Bass/polka
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 88-108
register: MIDI 28..52
bass    : | R ~ ~ ~ ' 5 ~ ~ ~ |
bassVel : | 7 . . . ' 6 . . . |```
Root on beat 1, fifth on beat 2, each held for the beat; the first is the strong one. Both styles share the same root-and-fifth scaffold; tempo, note length and the surrounding fills carry the style difference.

```pattern
style: march
card: Celtic/Bass/march
genre: Celtic
subgenre: march
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 88-108
register: MIDI 28..52
bass    : | R x ~ ~ ' 5 ~ 8 ~ |
bassVel : | 7 2 . . ' 6 . 7 . |
```
Varies verseCell1 in 2 steps: a dead note on the 'e' of 1 and an octave on the '&' of 2.

```pattern
style: march
card: Celtic/Bass/march
genre: Celtic
subgenre: march
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 88-108
register: MIDI 28..52
bass    : | R ~ ~ ~ ' 5 ~ A ~ |
bassVel : | 7 . . . ' 6 . 6 . |
```
Holds beat 1, then walks fifth and a chromatic approach across beat 2.
