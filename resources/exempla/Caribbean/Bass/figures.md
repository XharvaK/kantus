# Caribbean / Bass: Pattern Figures

Structure-only idiomatic bass figures for all ten Caribbean styles. Real timing and velocity feel come from recorded performances (see `_datasets/`). The pockets are separated by where the bass meets the kick: empty beat 1 on the one-drop, beat 1 and 3 on rockers, all four beats on steppers.

## 1. ska

```pattern
style: ska
card: Caribbean/Bass/ska
genre: Caribbean
subgenre: ska
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
register: MIDI 28..52
bass          : | R . . . ' 5 . . . ' R . 5 . ' b7 . A . |
bassVel       : | 8 . . . ' 7 . . . ' 7 . 6 . ' 6 . 7 . |
```
Ska walking anchor: root on every beat except the last, fifth on beat 2, fifth again on the 'and' of 3, and a b7 to chromatic approach into the next bar. Quarter notes carry the walk and the two 8ths give it the push.

```pattern
style: ska
card: Caribbean/Bass/ska
genre: Caribbean
subgenre: ska
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
register: MIDI 28..52
bass          : | R . . . ' 5 . . . ' R . b7 . ' 4 . A . |
bassVel       : | 8 . . . ' 7 . . . ' 7 . 6 . ' 6 . 7 . |
```
Varies verseCell1 in 2 steps: the 'and' of 3 becomes the b7 and the last approach moves to 4, so the line leans harder into the next chord.

```pattern
style: ska
card: Caribbean/Bass/ska
genre: Caribbean
subgenre: ska
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
register: MIDI 28..52
bass          : | R . . . ' 5 . . . ' b7 . 6 . ' 5 . A ~ |
bassVel       : | 8 . . . ' 7 . . . ' 7 . 6 . ' 6 . 7 . |
```
Holds the walk in beats 1 and 2, then turns around in the last two beats with b7, 6, 5 and a chromatic A that resolves on the next downbeat.

```pattern
style: ska
card: Caribbean/Bass/ska
genre: Caribbean
subgenre: ska
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-165
progression: | Am | G | F | E7 | Am | G | F | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..52
bass          : | R . . . ' 5 . . . ' R . 5 . ' b7 . A . | R . . . ' 5 . . . ' R . 5 . ' b7 . A . | R . . . ' 5 . . . ' R . b7 . ' 4 . A . | R . . . ' 5 . . . ' R . 5 . ' b7 . 5 6 | R . . . ' 5 . . . ' R . 5 . ' b7 . A . | R . . . ' 5 . . . ' R . 5 . ' b7 . A . | R . . . ' 5 . . . ' R . 8 . ' 5 . A . | R . . . ' 5 . . . ' 8 . b7 . ' 6 5 A ~ |
bassVel       : | 8 . . . ' 7 . . . ' 7 . 6 . ' 6 . 7 . | 8 . . . ' 7 . . . ' 7 . 6 . ' 6 . 7 . | 8 . . . ' 7 . . . ' 7 . 6 . ' 6 . 7 . | 8 . . . ' 7 . . . ' 7 . 6 . ' 6 . 6 7 | 8 . . . ' 7 . . . ' 7 . 6 . ' 6 . 7 . | 8 . . . ' 7 . . . ' 7 . 6 . ' 6 . 7 . | 8 . . . ' 7 . . . ' 7 . 6 . ' 6 . 7 . | 8 . . . ' 7 . . . ' 8 . 7 . ' 6 6 7 . |```
Bars 1, 2, 5 and 6 walk the anchor; bar 3 turns the 'and' of 3 to b7 and the approach to 4 (2 steps); bar 4 plays a 5-6 pickup in its last beat; bar 7 lifts to the octave on the 'and' of 3 and takes the approach to 5 (2 steps); bar 8 climbs 8-b7-6-5-A into the chorus.

```pattern
style: ska
card: Caribbean/Bass/ska
genre: Caribbean
subgenre: ska
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-165
progression: | C | Am | F | G | C | Am | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..55
bass          : | R . 5 . ' 8 . 5 . ' R . 5 . ' 8 . 5 . | R . 5 . ' 8 . 5 . ' R . 5 . ' 8 . 5 . | R . 5 . ' 8 . 5 . ' R . b7 . ' 8 . 6 . | R . 5 . ' 8 . 5 . ' R . 5 . ' 8 6 5 4 | R . 5 . ' 8 . 5 . ' R . 5 . ' 8 . 5 . | R . 5 . ' 8 . 5 . ' R . 5 . ' 8 . 5 . | R . 8 . ' 8 . 5 . ' R . 5 . ' 5 . 5 . | R . 5 . ' 8 . 5 . ' 8 . b7 . ' 6 5 A ~ |
bassVel       : | 9 . 7 . ' 8 . 7 . ' 9 . 7 . ' 8 . 7 . | 9 . 7 . ' 8 . 7 . ' 9 . 7 . ' 8 . 7 . | 9 . 7 . ' 8 . 7 . ' 9 . 7 . ' 8 . 7 . | 9 . 7 . ' 8 . 7 . ' 9 . 7 . ' 8 7 6 6 | 9 . 7 . ' 8 . 7 . ' 9 . 7 . ' 8 . 7 . | 9 . 7 . ' 8 . 7 . ' 9 . 7 . ' 8 . 7 . | 9 . 8 . ' 8 . 7 . ' 9 . 7 . ' 7 . 6 . | 9 . 7 . ' 8 . 7 . ' 8 . 7 . ' 6 6 7 . |```
Chorus lifts over verse8 with twice the attacks, octave pops on every 8th, higher velocities and the 5-6-5-4 run in bar 4; bar 3 turns the 'and' of 3 to b7 and the last 8th to 6 (2 steps); bar 4 fills the last beat with 8-6-5-4; bar 7 lifts to the octave on the 'e' of 1 and turns beat 4 into 5-5 (2 steps); bar 8 climbs 8-b7-6-5-A into the next section.

## 2. rocksteady

```pattern
style: rocksteady
card: Caribbean/Bass/rocksteady
genre: Caribbean
subgenre: rocksteady
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
register: MIDI 28..52
bass          : | R ~ . . ' . . 5 . ' R ~ . . ' b7 . 6 . |
bassVel       : | 8 . . . ' . . 6 . ' 7 . . . ' 6 . 5 . |
```
Rocksteady anchor: a long root on beat 1, a fifth answer on the 'and' of 2, a root on beat 3 and a b7 to 6 descent in beat 4. The bass leaves the vocal's first beat alone and answers in the gaps.

```pattern
style: rocksteady
card: Caribbean/Bass/rocksteady
genre: Caribbean
subgenre: rocksteady
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
register: MIDI 28..52
bass          : | R ~ . . ' . . 6 . ' R ~ . . ' b7 . 5 . |
bassVel       : | 8 . . . ' . . 6 . ' 7 . . . ' 6 . 5 . |
```
Varies verseCell1 in 2 steps: the answer on the 'and' of 2 moves to 6 and the last descent lands on 5, which pulls the phrase back to the root.

```pattern
style: rocksteady
card: Caribbean/Bass/rocksteady
genre: Caribbean
subgenre: rocksteady
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
register: MIDI 28..52
bass          : | R ~ . . ' . . 5 . ' b7 ~ . . ' 6 . A ~ |
bassVel       : | 8 . . . ' . . 6 . ' 7 . . . ' 6 . 7 . |
```
Keeps the long root and the fifth answer in beats 1 and 2, then turns around with b7, 6 and a chromatic A in the last two beats.

## 3. reggae-one-drop (Kantus id: `reggaeOneDrop`)

```pattern
style: reggaeOneDrop
card: Caribbean/Bass/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 28..52
bass          : | . . . . ' . . R . ' R ~ . 5 ' 8 ~ . . |
bassVel       : | . . . . ' . . 6 . ' 8 . . 6 ' 7 . . . |
```
One-drop anchor: beat 1 is empty, a pickup root on the 'and' of 2 arrives with beat 3, the root holds on 3, the fifth answers on the 'a' of 3, and the octave lands on beat 4. The hook lives between 3 and 4; beat 1 belongs to the drums and the vocal.

```pattern
style: reggaeOneDrop
card: Caribbean/Bass/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 28..52
bass          : | . . . . ' . . R . ' R ~ b7 5 ' 8 ~ 6 . |
bassVel       : | . . . . ' . . 6 . ' 8 . 6 6 ' 7 . 6 . |
```
Varies verseCell1 in 2 steps: the b7 slides into the fifth on the 'a' of 3 and a 6 answers on the 'e' of 4, which is the small melodic turn most one-drop lines use.

```pattern
style: reggaeOneDrop
card: Caribbean/Bass/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 28..52
bass          : | . . . . ' . . R . ' 5 ~ 4 ~ ' b7 ~ A ~ |
bassVel       : | . . . . ' . . 6 . ' 7 . 6 . ' 6 . 7 . |
```
Keeps the pickup and the beat-3 root in beats 1 and 2, then walks down 5-4-b7-A in the last two beats to meet the next chord.

```pattern
style: reggaeOneDrop
card: Caribbean/Bass/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-76
progression: | Am | G | F | E7 | Am | G | F | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..52
bass          : | . . . . ' . . R . ' R ~ . 5 ' 8 ~ . . | . . . . ' . . R . ' R ~ . 5 ' 8 ~ . . | . . . . ' . . R . ' R ~ b7 5 ' 8 ~ 6 . | . . . . ' . . R . ' R ~ . 5 ' 8 . 6 5 | . . . . ' . . R . ' R ~ . 5 ' 8 ~ . . | . . . . ' . . R . ' R ~ . 5 ' 8 ~ . . | . . . . ' . . 5 . ' R ~ . 5 ' 8 ~ 5 . | . . . . ' . . R . ' 8 ~ b7 . ' 6 5 A ~ |
bassVel       : | . . . . ' . . 6 . ' 8 . . 6 ' 7 . . . | . . . . ' . . 6 . ' 8 . . 6 ' 7 . . . | . . . . ' . . 6 . ' 8 . 6 6 ' 7 . 6 . | . . . . ' . . 6 . ' 8 . . 6 ' 7 . 6 6 | . . . . ' . . 6 . ' 8 . . 6 ' 7 . . . | . . . . ' . . 6 . ' 8 . . 6 ' 7 . . . | . . . . ' . . 6 . ' 8 . . 6 ' 7 . 6 . | . . . . ' . . 6 . ' 8 . 6 . ' 6 6 7 . |```
Bars 1, 2, 5 and 6 state the one-drop hook with an empty beat 1; bar 3 slides b7-5 on the 'a' of 3 and adds a 6 (2 steps); bar 4 turns the last beat into 8-6-5; bar 7 starts the pickup on 5 instead of the root and lands the octave on 5 (2 steps); bar 8 climbs 8-b7-6-5-A into the chorus.

```pattern
style: reggaeOneDrop
card: Caribbean/Bass/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-76
progression: | C | Am | F | G | C | Am | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..55
bass          : | . . . . ' . . R 8 ' 8 ~ . 5 ' R ~ . . | . . . . ' . . R 8 ' 8 ~ . 5 ' R ~ . . | . . . . ' . . R 8 ' 8 ~ b7 5 ' R ~ . . | . . . . ' . . R 8 ' 8 ~ . 5 ' R . 5 6 | . . . . ' . . R 8 ' 8 ~ . 5 ' R ~ . . | . . . . ' . . R 8 ' 8 ~ . 5 ' R ~ . . | . . . . ' . . R 8 ' 8 ~ . 5 ' 8 . 6 . | . . . . ' . . R 8 ' 8 ~ b7 . ' 6 5 A ~ |
bassVel       : | . . . . ' . . 8 7 ' 9 . . 7 ' 8 . . . | . . . . ' . . 8 7 ' 9 . . 7 ' 8 . . . | . . . . ' . . 8 7 ' 9 . 7 7 ' 8 . . . | . . . . ' . . 8 7 ' 9 . . 7 ' 8 . 6 7 | . . . . ' . . 8 7 ' 9 . . 7 ' 8 . . . | . . . . ' . . 8 7 ' 9 . . 7 ' 8 . . . | . . . . ' . . 8 7 ' 9 . . 7 ' 8 . 6 . | . . . . ' . . 8 7 ' 9 . 7 . ' 6 6 7 . |```
Chorus lifts over verse8 with an octave pickup on the 'a' of 2, a louder beat-3 octave, an extra fifth on the 'a' of 3 and a root answer on beat 4; bar 3 slides b7-5 (1 step); bar 4 turns the last beat into a 5-6 pickup; bar 7 rests the hold, keeps the octave on beat 4 and adds a 6 (3 steps); bar 8 climbs 8-b7-6-5-A into the next section.

## 4. rockers

```pattern
style: rockers
card: Caribbean/Bass/rockers
genre: Caribbean
subgenre: rockers
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
register: MIDI 28..52
bass          : | R . R . ' 5 . R . ' R . 8 . ' 5 . b7 . |
bassVel       : | 9 . 7 . ' 7 . 7 . ' 8 . 7 . ' 6 . 6 . |
```
Rockers anchor: root on 1 and 3 with an 8th-note push between, fifth on beat 2, octave on the 'and' of 3 and a b7 on the 'a' of 4. Denser than a one-drop and locked to a kick that also plays beat 1.

```pattern
style: rockers
card: Caribbean/Bass/rockers
genre: Caribbean
subgenre: rockers
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
register: MIDI 28..52
bass          : | R . R . ' 5 . 5 . ' R . 8 . ' 5 . 6 . |
bassVel       : | 9 . 7 . ' 7 . 7 . ' 8 . 7 . ' 6 . 6 . |
```
Varies verseCell1 in 2 steps: the 'and' of 2 doubles the fifth and the last note becomes a 6, so the phrase points up into the next bar.

```pattern
style: rockers
card: Caribbean/Bass/rockers
genre: Caribbean
subgenre: rockers
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
register: MIDI 28..52
bass          : | R . R . ' 5 . R . ' 8 . b7 . ' 6 . A ~ |
bassVel       : | 9 . 7 . ' 7 . 7 . ' 8 . 6 . ' 6 . 7 . |
```
Holds the rockers push in beats 1 and 2, then descends 8-b7-6-A across the last two beats.

## 5. steppers

```pattern
style: steppers
card: Caribbean/Bass/steppers
genre: Caribbean
subgenre: steppers
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
register: MIDI 28..52
bass          : | R . 8 . ' R . 8 . ' R . 8 . ' 5 . b7 . |
bassVel       : | 9 . 7 . ' 8 . 7 . ' 9 . 7 . ' 6 . 6 . |
```
Steppers anchor: root and octave on every beat, so the bass marks the same four positions as the four-on-the-floor kick. The fifth and b7 at the end keep it from sounding like a loop.

```pattern
style: steppers
card: Caribbean/Bass/steppers
genre: Caribbean
subgenre: steppers
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
register: MIDI 28..52
bass          : | R . 8 . ' R . R . ' R . 8 . ' 5 . 6 . |
bassVel       : | 9 . 7 . ' 8 . 7 . ' 9 . 7 . ' 6 . 6 . |
```
Varies verseCell1 in 2 steps: the octave on the 'and' of 2 returns to the root and the last b7 becomes 6, which tucks the phrase back under the kick.

```pattern
style: steppers
card: Caribbean/Bass/steppers
genre: Caribbean
subgenre: steppers
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
register: MIDI 28..52
bass          : | R . 8 . ' R . 8 . ' 5 . b7 . ' 6 . A ~ |
bassVel       : | 9 . 7 . ' 8 . 7 . ' 6 . 6 . ' 6 . 7 . |
```
Keeps the beat-locked octaves in beats 1 and 2, then walks 5-b7-6-A in the last two beats.

## 6. dub

```pattern
style: dub
card: Caribbean/Bass/dub
genre: Caribbean
subgenre: dub
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 28..45
bass          : | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' . . . . |
bassVel       : | 9 . . . ' . . . . ' 7 . . . ' . . . . |
```
Dub anchor: two notes in the bar, a root held over beat 1 and a fifth held over beat 3. The rests are as important as the notes because the delay throws need silence to answer into.

```pattern
style: dub
card: Caribbean/Bass/dub
genre: Caribbean
subgenre: dub
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 28..45
bass          : | R ~ ~ ~ ' . . . . ' b7 ~ ~ ~ ' . . 4 . |
bassVel       : | 9 . . . ' . . . . ' 7 . . . ' . . 6 . |
```
Varies verseCell1 in 2 steps: the second note falls to b7 and a short 4 answers on the 'a' of 4, which the mix can echo.

```pattern
style: dub
card: Caribbean/Bass/dub
genre: Caribbean
subgenre: dub
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 28..45
bass          : | R ~ ~ ~ ' . . . . ' 5 ~ . . ' b7 ~ A ~ |
bassVel       : | 9 . . . ' . . . . ' 7 . . . ' 6 . 7 . |
```
Holds the root through beat 2, then turns around with a short fifth and a b7 to chromatic A in the last two beats.

## 7. dancehall

```pattern
style: dancehall
card: Caribbean/Bass/dancehall
genre: Caribbean
subgenre: dancehall
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
register: MIDI 28..52
bass          : | R . x . ' R . x R ' . . 5 . ' x . R . |
bassVel       : | 9 . 4 . ' 8 . 3 7 ' . . 7 . ' 4 . 8 . |
```
Dancehall anchor: a short repeating figure with dead notes on the 'e' of 1 and 3, a root on 1 and 3, a dead-note pickup into 4 and a fifth on the 'a' of 3. Quantised, short and low.

```pattern
style: dancehall
card: Caribbean/Bass/dancehall
genre: Caribbean
subgenre: dancehall
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
register: MIDI 28..52
bass          : | R . x . ' R . x 5 ' . . 5 . ' x . 8 . |
bassVel       : | 9 . 4 . ' 8 . 3 7 ' . . 7 . ' 4 . 7 . |
```
Varies verseCell1 in 2 steps: the dead-note pickup on the 'a' of 2 becomes a fifth and the last root pops to the octave.

```pattern
style: dancehall
card: Caribbean/Bass/dancehall
genre: Caribbean
subgenre: dancehall
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
register: MIDI 28..52
bass          : | R . x . ' R . x R ' 5 . b7 . ' 6 . A . |
bassVel       : | 9 . 4 . ' 8 . 3 7 ' 7 . 6 . ' 6 . 7 . |
```
Keeps the dead-note figure in beats 1 and 2, then steps down 5-b7-6-A in the last two beats for the next riddim.

## 8. soca

```pattern
style: soca
card: Caribbean/Bass/soca
genre: Caribbean
subgenre: soca
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
register: MIDI 28..52
bass          : | R . R . ' 5 . R . ' R . 8 . ' 5 . A . |
bassVel       : | 9 . 7 . ' 7 . 8 . ' 9 . 7 . ' 6 . 7 . |
```
Soca anchor: root on 1 and the 'and' of 1, fifth on beat 2, root on the 'and' of 2, root on 3, octave on the 'and' of 3, fifth on beat 4 and a chromatic approach into the next bar. Driving, even and locked to the four-on-the-floor.

```pattern
style: soca
card: Caribbean/Bass/soca
genre: Caribbean
subgenre: soca
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
register: MIDI 28..52
bass          : | R . R . ' 5 . 5 . ' R . 8 . ' 8 . A . |
bassVel       : | 9 . 7 . ' 7 . 7 . ' 9 . 7 . ' 8 . 7 . |
```
Varies verseCell1 in 2 steps: the 'and' of 2 doubles the fifth and beat 4 pops to the octave.

```pattern
style: soca
card: Caribbean/Bass/soca
genre: Caribbean
subgenre: soca
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
register: MIDI 28..52
bass          : | R . R . ' 5 . R . ' 8 . b7 . ' 6 . A ~ |
bassVel       : | 9 . 7 . ' 7 . 8 . ' 8 . 6 . ' 6 . 7 . |
```
Holds the driving 8ths in beats 1 and 2, then runs 8-b7-6-A across the last two beats.

## 9. calypso

```pattern
style: calypso
card: Caribbean/Bass/calypso
genre: Caribbean
subgenre: calypso
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 28..52
bass          : | R ~ . 5 ' . . R . ' 5 ~ . . ' R . A . |
bassVel       : | 8 . . 6 ' . . 6 . ' 6 . . . ' 7 . 6 . |
```
Calypso anchor: root on beat 1, fifth on the 'a' of 1, a soft root on the 'and' of 2, fifth held across beat 3 and a root with a chromatic approach in beat 4. A relaxed walk, not a 16th-note push.

```pattern
style: calypso
card: Caribbean/Bass/calypso
genre: Caribbean
subgenre: calypso
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 28..52
bass          : | R ~ . 3 ' . . R . ' 5 ~ . . ' R . 8 . |
bassVel       : | 8 . . 6 ' . . 6 . ' 6 . . . ' 7 . 6 . |
```
Varies verseCell1 in 2 steps: the pickup becomes the third and the last approach pops to the octave, which is the calypso answer to the vocal line.

```pattern
style: calypso
card: Caribbean/Bass/calypso
genre: Caribbean
subgenre: calypso
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 28..52
bass          : | R ~ . 5 ' . . R . ' 5 ~ . ~ ' b7 ~ A ~ |
bassVel       : | 8 . . 6 ' . . 6 . ' 6 . . . ' 6 . 7 . |
```
Keeps the relaxed root and fifth in beats 1 and 2, then walks 5-b7-A in the last two beats.

## 10. zouk

```pattern
style: zouk
card: Caribbean/Bass/zouk
genre: Caribbean
subgenre: zouk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
register: MIDI 28..52
bass          : | R . R 8 ' R . R 8 ' 5 . 5 8 ' 5 . A . |
bassVel       : | 9 . 7 8 ' 8 . 7 8 ' 8 . 7 8 ' 6 . 7 . |
```
Zouk anchor: a fast 8th-note line with octave pops on the 'a' of 1 and 2, fifth on 3, and a chromatic approach in beat 4. The bass is the lead instrument in zouk and this figure never stops moving.

```pattern
style: zouk
card: Caribbean/Bass/zouk
genre: Caribbean
subgenre: zouk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
register: MIDI 28..52
bass          : | R . R 5 ' R . R 8 ' 5 . b7 8 ' 5 . A . |
bassVel       : | 9 . 7 6 ' 8 . 7 8 ' 8 . 7 8 ' 6 . 7 . |
```
Varies verseCell1 in 2 steps: the first octave pop drops to the fifth and the second becomes a b7, which adds the minor colour the style uses on the way to the chorus.

```pattern
style: zouk
card: Caribbean/Bass/zouk
genre: Caribbean
subgenre: zouk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
register: MIDI 28..52
bass          : | R . R 8 ' R . R 8 ' 8 . b7 . ' 6 . A ~ |
bassVel       : | 9 . 7 8 ' 8 . 7 8 ' 8 . 6 . ' 6 . 7 . |
```
Keeps the octave line in beats 1 and 2, then climbs 8-b7-6-A in the last two beats.
