# Brazilian / Bass: Pattern Figures

Structure-only idiomatic bass figures for all eight Brazilian styles. Real timing and velocity feel come from recorded performances (see `_datasets/`). The styles do not share one line: bossa keeps a long root-fifth frame with one anticipation, samba locks to the surdo's two beats, batucada has no bass at all, partido-alto answers the tamborim, baião doubles the zabumba's bom, forró pushes 8ths, MPB follows the harmony's inversions, and samba-funk plays a syncopated sixteenth riff with dead notes.

## 1. bossa-nova

```pattern
style: bossa-nova
card: Brazilian/Bass/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-140
register: MIDI 28..55
bass    : | R ~ . . ' . . . . ' 5 ~ . . ' . . A ~ |
bassVel : | 8 . . . ' . . . . ' 6 . . . ' . . 5 . |
```
The bossa frame: root on beat 1, fifth on beat 3, both long, and a chromatic approach on the "and" of 4. The line stays legato and lets the guitar's offbeat batida carry the syncopation.

```pattern
style: bossa-nova
card: Brazilian/Bass/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-140
register: MIDI 28..55
bass    : | R ~ . . ' . . 5 . ' 5 ~ . 6 ' . . A ~ |
bassVel : | 8 . . . ' . . 5 . ' 6 . . 5 ' . . 5 . |
```
Varies verseCell1 in 2 steps: an early fifth on the "&" of 2 and a passing sixth on the "a" of 3, the two small moves a bossa bassist uses when the chord lasts two bars.

```pattern
style: bossa-nova
card: Brazilian/Bass/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-140
register: MIDI 28..55
bass    : | R ~ . . ' . . . . ' 5 . 6 . ' b7 ~ A ~ |
bassVel : | 8 . . . ' . . . . ' 6 . 5 . ' 6 . 5 . |
```
Holds the root through beats 1 and 2, then turns around with a 5-6-b7-A climb in beats 3 and 4, the chromatic approach into the next section.

```pattern
style: bossa-nova
card: Brazilian/Bass/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-134
progression: | Cmaj7 | Dm9 | Em7 | A7b9 | Dm9 | G13 | Cmaj7 | Bb13 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..55
bass    : | R ~ . . ' . . . . ' 5 ~ . . ' . . A ~ | R ~ . . ' . . . . ' 5 ~ . . ' . . A ~ | R ~ . . ' . . 5 . ' 5 ~ . 6 ' . . A ~ | R ~ . . ' . . . . ' 5 ~ . . ' b7 . A ~ | R ~ . . ' . . . . ' 5 ~ . . ' . . A ~ | R ~ . . ' . . . . ' 5 ~ . . ' . . A ~ | R ~ . . ' . . . . ' 5 ~ . . ' . A ~ ~ | R ~ . . ' . . 5 . ' 5 . 6 . ' b7 . A 8 |
bassVel : | 8 . . . ' . . . . ' 6 . . . ' . . 5 . | 8 . . . ' . . . . ' 6 . . . ' . . 5 . | 8 . . . ' . . 5 . ' 6 . . 5 ' . . 5 . | 8 . . . ' . . . . ' 6 . . . ' 5 . 5 . | 8 . . . ' . . . . ' 6 . . . ' . . 5 . | 8 . . . ' . . . . ' 6 . . . ' . . 5 . | 8 . . . ' . . . . ' 6 . . . ' . 5 . . | 8 . . . ' . . 5 . ' 6 . 5 . ' 5 . 5 6 |```
Bars 1, 2, 5 and 6 hold the long root-fifth frame; bar 3 adds the early fifth and the passing sixth (2 steps); bar 4 anticipates the next chord with a b7 on beat 4 and keeps the A (1 step, in the last group); bar 7 moves the approach one sixteenth earlier, to the "e" of 4 (2 steps); bar 8 walks 5-6-b7-A and lands on the octave (5 steps) into the chorus.

```pattern
style: bossa-nova
card: Brazilian/Bass/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-134
progression: | Fmaj7 | Bb7 | Am7 | D7b9 | Gm7 | C7 | Fmaj7 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..55
bass: R ~ . . ' . . 5 . ' R ~ . . ' . 5 A . | R ~ . . ' . . 5 . ' R ~ . . ' . 5 A . | R ~ . . ' . . 5 . ' R ~ . 6 ' . 5 A . | R ~ . . ' . . 5 . ' R ~ . . ' b7 5 A . | R ~ . . ' . . 5 . ' R ~ . . ' . 5 A . | R ~ . . ' . . 5 . ' R ~ . . ' . 5 A . | R ~ . . ' . . 8 . ' R ~ . . ' . 5 A . | R ~ . . ' . . 5 . ' b7 b7 A . ' 5 . A 8 |
bassVel : | 9 . . . ' . . 6 . ' 7 . . . ' . 6 6 . | 9 . . . ' . . 6 . ' 7 . . . ' . 6 6 . | 9 . . . ' . . 6 . ' 7 . . 5 ' . 6 6 . | 9 . . . ' . . 7 . ' 7 . . . ' 5 6 6 . | 9 . . . ' . . 6 . ' 7 . . . ' . 6 6 . | 9 . . . ' . . 6 . ' 7 . . . ' . 6 6 . | 9 . . . ' . . 7 . ' 7 . . . ' . 6 6 . | 9 . . . ' . . 6 . ' 5 5 5 . ' 6 . 7 8 |```
Chorus8 lifts over verse8 with a louder root, an extra re-statement of the root on beat 3 and a fifth on the "e" of 4, so the bar has five attacks instead of three; bar 3 adds a sixth on the "a" of 3 (1 step); bar 4 turns in its last group with b7-5-A (1 step); bar 7 lifts the fifth to the octave (1 step); bar 8 walks b7-7-A and lands on the octave (6 steps).

## 2. samba

```pattern
style: samba
card: Brazilian/Bass/samba
genre: Brazilian
subgenre: samba
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-112
register: MIDI 28..55
bass    : | R ~ . . ' 5 ~ . A |
bassVel : | 8 . . . ' 7 . . 5 |
```
The samba frame in 2/4: root on beat 1, fifth on beat 2, and a chromatic approach on the last sixteenth. The beat-1 note is short and muted, the beat-2 note longer, matching the surdo's damped and open strokes.

```pattern
style: samba
card: Brazilian/Bass/samba
genre: Brazilian
subgenre: samba
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-112
register: MIDI 28..55
bass    : | R ~ . 8 ' 5 ~ 6 A |
bassVel : | 8 . . 6 ' 7 . 5 5 |
```
Varies verseCell1 in 2 steps: an octave on the "a" of 1 and a passing sixth before the approach, the two moves that make the second bar of a samba phrase lift.

```pattern
style: samba
card: Brazilian/Bass/samba
genre: Brazilian
subgenre: samba
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-112
register: MIDI 28..55
bass    : | R ~ . . ' 5 . 6 A |
bassVel : | 8 . . . ' 7 . 5 5 |
```
Holds the root through beat 1, then turns around with 5-6-A across beat 2, the approach into the next section.

## 3. batucada

```pattern
style: batucada
card: Brazilian/Bass/batucada
genre: Brazilian
subgenre: batucada
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-126
register: MIDI 28..50
bass    : | R . . . ' 5 ~ ~ . |
bassVel : | 7 . . . ' 6 . . . |
```
Batucada is unaccompanied percussion. When a bass is added, it doubles the surdo: a short root on beat 1 and a long fifth on beat 2, with no syncopation at all, because the sixteenths belong to the caixa, tamborim and agogô.

```pattern
style: batucada
card: Brazilian/Bass/batucada
genre: Brazilian
subgenre: batucada
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-126
register: MIDI 28..50
bass    : | R . . 8 ' 5 ~ ~ . |
bassVel : | 7 . . 5 ' 6 . . . |
```
Varies verseCell1 in 1 step: an octave pickup on the "a" of 1, the only decoration the surdo doubling allows.

```pattern
style: batucada
card: Brazilian/Bass/batucada
genre: Brazilian
subgenre: batucada
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-126
register: MIDI 28..50
bass    : | R . . . ' 5 . 6 A |
bassVel : | 7 . . . ' 6 . 5 5 |
```
Holds the root through beat 1, then climbs 5-6-A across beat 2 into the next parada.

## 4. partido-alto

```pattern
style: partido-alto
card: Brazilian/Bass/partido-alto
genre: Brazilian
subgenre: partido-alto
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-116
register: MIDI 28..55
bass    : | R . . 5 ' . . R . ' 8 . . 5 ' . A . . |
bassVel : | 8 . . 6 ' . . 7 . ' 7 . . 6 ' . 5 . . |
```
The partido-alto bass answers the tamborim: root on 1, fifth on the "a" of 1, root on the "&" of 2, octave on 3, fifth on the "a" of 3, approach on the "e" of 4. The last sixteenth is left open for the sung pickup.

```pattern
style: partido-alto
card: Brazilian/Bass/partido-alto
genre: Brazilian
subgenre: partido-alto
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-116
register: MIDI 28..55
bass    : | R . . 5 ' . 5 R . ' 8 . . 8 ' . A . . |
bassVel : | 8 . . 6 ' . 5 7 . ' 7 . . 6 ' . 5 . . |
```
Varies verseCell1 in 2 steps: a fifth on the "e" of 2 and the octave instead of the fifth on the "a" of 3, the answer the tamborim gets in the second half of a refrain.

```pattern
style: partido-alto
card: Brazilian/Bass/partido-alto
genre: Brazilian
subgenre: partido-alto
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-116
register: MIDI 28..55
bass    : | R . . 5 ' . . R . ' 5 . 6 . ' b7 . A . |
bassVel : | 8 . . 6 ' . . 7 . ' 6 . 5 . ' 6 . 5 . |
```
Holds the answering cell through beats 1 and 2, then turns around with 5-6-b7-A across beats 3 and 4.

## 5. baiao

```pattern
style: baiao
card: Brazilian/Bass/baiao
genre: Brazilian
subgenre: baiao
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-126
register: MIDI 28..55
bass    : | R ~ . . ' 5 . 8 . |
bassVel : | 8 . . . ' 6 . 6 . |
```
The baião two-beat: root on beat 1, fifth on beat 2, with an octave on the "&" of 2. Both notes are short; the bass doubles the zabumba's bom and leaves the stick tá to the drum.

```pattern
style: baiao
card: Brazilian/Bass/baiao
genre: Brazilian
subgenre: baiao
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-126
register: MIDI 28..55
bass    : | R ~ . 6 ' 5 . 8 . |
bassVel : | 8 . . 5 ' 6 . 6 . |
```
Varies verseCell1 in 1 step: a passing sixth on the "a" of 1, which is the note that leans into the fifth on beat 2.

```pattern
style: baiao
card: Brazilian/Bass/baiao
genre: Brazilian
subgenre: baiao
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-126
register: MIDI 28..55
bass    : | R ~ . . ' 5 . 6 A |
bassVel : | 8 . . . ' 6 . 5 5 |
```
Holds the root through beat 1, then turns around with 5-6-A across beat 2 into the refrain.

## 6. forro

```pattern
style: forro
card: Brazilian/Bass/forro
genre: Brazilian
subgenre: forro
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-142
register: MIDI 28..55
bass    : | R . 5 . ' 8 . 5 . |
bassVel : | 8 . 6 . ' 7 . 6 . |
```
The forró push: root on beat 1, fifth on the "&" of 1, octave on beat 2 and fifth on the "&" of 2, a continuous 8th-note line. The bass locks to the zabumba's bom and pushes with its tá.

```pattern
style: forro
card: Brazilian/Bass/forro
genre: Brazilian
subgenre: forro
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-142
register: MIDI 28..55
bass    : | R . 5 . ' 8 . A . |
bassVel : | 8 . 6 . ' 7 . 5 . |
```
Varies verseCell1 in 1 step: a chromatic approach on the last 8th, which pushes into the next bar.

```pattern
style: forro
card: Brazilian/Bass/forro
genre: Brazilian
subgenre: forro
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-142
register: MIDI 28..55
bass    : | R . 5 . ' 6 . b7 A |
bassVel : | 8 . 6 . ' 5 . 5 6 |
```
Holds the 8th-note push through beat 1, then climbs 6-b7-A across beat 2 into the refrain.

## 7. mpb

```pattern
style: mpb
card: Brazilian/Bass/mpb
genre: Brazilian
subgenre: mpb
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-94
register: MIDI 28..55
bass    : | R ~ ~ . ' . . 5 ~ ' ~ ~ . . ' . . A ~ |
bassVel : | 8 . . . ' . . 6 . ' . . . . ' . . 5 . |
```
The MPB line: a long root on 1, a fifth on the "&" of 2, and the next chord's approach on the "&" of 4. The line follows the harmony's inversions rather than a fixed pattern, and leaves the middle register to the piano and voice.

```pattern
style: mpb
card: Brazilian/Bass/mpb
genre: Brazilian
subgenre: mpb
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-94
register: MIDI 28..55
bass    : | R ~ ~ . ' . . 5 ~ ' ~ ~ 3 5 ' . . A ~ |
bassVel : | 8 . . . ' . . 6 . ' . . 5 5 ' . . 5 . |
```
Varies verseCell1 in 2 steps: a third and a fifth on the "and" and "a" of 3, a melodic move that fills the space under a long sung note.

```pattern
style: mpb
card: Brazilian/Bass/mpb
genre: Brazilian
subgenre: mpb
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-94
register: MIDI 28..55
bass    : | R ~ ~ . ' . . 5 ~ ' 5 ~ 6 . ' b7 ~ A ~ |
bassVel : | 8 . . . ' . . 6 . ' 6 . 5 . ' 6 . 5 . |
```
Holds the root and the fifth through beats 1 and 2, then walks 5-6-b7-A through beats 3 and 4 into the next section.

## 8. samba-funk

```pattern
style: samba-funk
card: Brazilian/Bass/samba-funk
genre: Brazilian
subgenre: samba-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-116
register: MIDI 28..55
bass    : | R . 8 . ' x . R . ' 5 . 8 . ' x . A . |
bassVel : | 9 . 7 . ' 4 . 8 . ' 6 . 7 . ' 4 . 5 . |
```
The samba-funk riff: root on 1, octave on the "&" of 1, dead note on beat 2, root on the "&" of 2, fifth on 3, octave on the "&" of 3, dead note on beat 4 and an approach on the "&" of 4. The dead notes are percussion, not filler.

```pattern
style: samba-funk
card: Brazilian/Bass/samba-funk
genre: Brazilian
subgenre: samba-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-116
register: MIDI 28..55
bass    : | R . 8 . ' x . R . ' 5 . 8 5 ' x . A 8 |
bassVel : | 9 . 7 . ' 4 . 8 . ' 6 . 7 5 ' 4 . 5 6 |
```
Varies verseCell1 in 2 steps: a fifth on the "a" of 3 and an octave on the last sixteenth, the pop that turns the riff around into the chorus.

```pattern
style: samba-funk
card: Brazilian/Bass/samba-funk
genre: Brazilian
subgenre: samba-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-116
register: MIDI 28..55
bass    : | R . 8 . ' x . R . ' 5 . 6 . ' b7 . A . |
bassVel : | 9 . 7 . ' 4 . 8 . ' 6 . 5 . ' 6 . 5 . |
```
Holds the riff through beats 1 and 2, then turns around with 5-6-b7-A across beats 3 and 4.
