# Pop / Bass: Pattern Figures

Structure-only idiomatic bass figures for all ten Pop styles. Real timing and velocity feel come from recorded performances (see `_datasets/`).

## 1. modern-pop (Kantus id: `popModern`)

```pattern
style: popModern
card: Pop/Bass/modern-pop
genre: Pop
subgenre: modern-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
register: MIDI 28..52
bass    : | R ~ . . ' . . . R ' ~ . 5 ~ ' . . . . |
bassVel : | 8 . . . ' . . . 6 ' . . 7 . ' . . . . |
```
Main 1-bar modern pop bass anchor locking to beat 1, the 'a' of 2, and the 'and' of 3 while leaving clean breath on beats 2 and 4.

```pattern
style: popModern
card: Pop/Bass/modern-pop
genre: Pop
subgenre: modern-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
register: MIDI 28..52
bass    : | R ~ . . ' . . x R ' ~ . 8 ~ ' . . . . |
bassVel : | 8 . . . ' . . 4 6 ' . . 7 . ' . . . . |
```
Varies verseCell1 in 2 steps: adds a muted dead-note ghost on the 'and' of 2 and pops to the octave (8) on the 'and' of 3.

```pattern
style: popModern
card: Pop/Bass/modern-pop
genre: Pop
subgenre: modern-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
register: MIDI 28..52
bass    : | R ~ . . ' . . . R ' 5 ~ . . ' b7 ~ A ~ |
bassVel : | 8 . . . ' . . . 6 ' 7 . . . ' 6 . 7 . |
```
Holds the groove in beats 1-2, then plays a 2-beat turnaround via 5, b7, and chromatic approach (A) into the next section root.

```pattern
style: popModern
card: Pop/Bass/modern-pop
genre: Pop
subgenre: modern-pop
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | Am | F | C | G | Am | F | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..52
bass    : | R ~ . . ' . . . R ' ~ . 5 ~ ' . . . . | R ~ . . ' . . . R ' ~ . 5 ~ ' . . . . | R ~ . . ' . . x R ' ~ . 8 ~ ' . . . . | R ~ . . ' . . . R ' ~ . 5 ~ ' b7 ~ A ~ | R ~ . . ' . . . R ' ~ . 5 ~ ' . . . . | R ~ . . ' . . . R ' ~ . 5 ~ ' . . . . | R ~ . . ' . . . R ' ~ . 5 ~ ' . . 8 . | R ~ . . ' . . . R ' 5 . 6 . ' b7 ~ A ~ |
bassVel : | 8 . . . ' . . . 6 ' . . 7 . ' . . . . | 8 . . . ' . . . 6 ' . . 7 . ' . . . . | 8 . . . ' . . 4 6 ' . . 7 . ' . . . . | 8 . . . ' . . . 6 ' . . 7 . ' 6 . 7 . | 8 . . . ' . . . 6 ' . . 7 . ' . . . . | 8 . . . ' . . . 6 ' . . 7 . ' . . . . | 8 . . . ' . . . 6 ' . . 7 . ' . . 6 . | 8 . . . ' . . . 6 ' 7 . 6 . ' 7 . 8 . |```
Bars 1, 2, 5, and 6 hold the tight kick-locked verse anchor; bar 3 adds a muted pickup and octave pop (2 steps); bar 4 plays a 1-beat b7-to-A turnaround; bar 7 adds an 'and'-of-4 octave lift (1 step); bar 8 walks up 5-6-b7-A into the chorus downbeat.

```pattern
style: popModern
card: Pop/Bass/modern-pop
genre: Pop
subgenre: modern-pop
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | C | G | Am | F | C | G | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..55
bass    : | R ~ 8 . ' . . x R ' 8 . 5 ~ ' . . 8 . | R ~ 8 . ' . . x R ' 8 . 5 ~ ' . . 8 . | R ~ 8 . ' . . x R ' 8 . 5 ~ ' . . b7 . | R ~ 8 . ' . . x R ' 8 . 5 ~ ' 6 ~ A ~ | R ~ 8 . ' . . x R ' 8 . 5 ~ ' . . 8 . | R ~ 8 . ' . . x R ' 8 . 5 ~ ' . . 8 . | R ~ 8 . ' . 5 x R ' 8 . 5 ~ ' . . 8 . | R ~ 8 . ' . . R . ' 5 . 6 . ' 7 ~ A ~ |
bassVel : | 9 . 7 . ' . . 4 7 ' 8 . 7 . ' . . 7 . | 9 . 7 . ' . . 4 7 ' 8 . 7 . ' . . 7 . | 9 . 7 . ' . . 4 7 ' 8 . 7 . ' . . 7 . | 9 . 7 . ' . . 4 7 ' 8 . 7 . ' 7 . 8 . | 9 . 7 . ' . . 4 7 ' 8 . 7 . ' . . 7 . | 9 . 7 . ' . . 4 7 ' 8 . 7 . ' . . 7 . | 9 . 7 . ' . 6 4 7 ' 8 . 7 . ' . . 7 . | 9 . 7 . ' . . 7 . ' 7 . 7 . ' 8 . 9 . |```
Chorus8 lifts over verse8 with higher velocity, active beat-1/beat-3 octave bounces, muted ghost pickups, and beat-4 lift; bar 3 swaps the final octave to b7 (1 step), bar 4 adds a last-group 6-A fill, bar 7 adds a fifth pickup on the 'e' of 2 (1 step), and bar 8 climbs 5-6-7-A into the next section.

## 2. 80s-pop

```pattern
style: 80s-pop
card: Pop/Bass/80s-pop
genre: Pop
subgenre: 80s-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
register: MIDI 28..52
bass    : | R . R . ' 8 . R . ' R . 8 . ' R . 5 . |
bassVel : | 8 . 6 . ' 7 . 6 . ' 8 . 7 . ' 6 . 7 . |
```
Propulsive 80s driving 8th-note synth/electric bassline alternating low roots with crisp upper-octave and fifth bounces.

```pattern
style: 80s-pop
card: Pop/Bass/80s-pop
genre: Pop
subgenre: 80s-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
register: MIDI 28..52
bass    : | R . R . ' 8 . R . ' R . 8 . ' 5 . b7 . |
bassVel : | 8 . 6 . ' 7 . 6 . ' 8 . 7 . ' 7 . 7 . |
```
Varies verseCell1 in 2 steps: replaces the beat-4 root-5 with an ascending 5-b7 push.

```pattern
style: 80s-pop
card: Pop/Bass/80s-pop
genre: Pop
subgenre: 80s-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
register: MIDI 28..52
bass    : | R . R . ' 8 . R . ' 5 . 6 . ' b7 . A . |
bassVel : | 8 . 6 . ' 7 . 6 . ' 7 . 7 . ' 7 . 8 . |
```
Drives the 80s 8th-note pulse through beat 2, then climbs 5-6-b7-A across beats 3 and 4.

## 3. dance-pop

```pattern
style: dance-pop
card: Pop/Bass/dance-pop
genre: Pop
subgenre: dance-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
register: MIDI 28..55
bass    : | R . 8 . ' . . 8 . ' R . 8 . ' . . 5 . |
bassVel : | 7 . 8 . ' . . 8 . ' 7 . 8 . ' . . 7 . |
```
Club-pop offbeat octave bass leaving beats 2 and 4 clear for the four-on-the-floor kick and snare backbeat.

```pattern
style: dance-pop
card: Pop/Bass/dance-pop
genre: Pop
subgenre: dance-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
register: MIDI 28..55
bass    : | R . 8 . ' . . 8 . ' R . 8 . ' . . 8 R |
bassVel : | 7 . 8 . ' . . 8 . ' 7 . 8 . ' . . 8 6 |
```
Varies verseCell1 in 2 steps: pops to 8 on the 'and' of 4 and adds a 16th-note root rebound on the 'a' of 4.

```pattern
style: dance-pop
card: Pop/Bass/dance-pop
genre: Pop
subgenre: dance-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
register: MIDI 28..55
bass    : | R . 8 . ' . . 8 . ' 5 . 8 . ' b7 . A . |
bassVel : | 7 . 8 . ' . . 8 . ' 7 . 8 . ' 7 . 8 . |
```
Bounces on the offbeats in beats 1-2, then drives 5-8-b7-A in beats 3-4 into the drop.

## 4. synth-pop

```pattern
style: synth-pop
card: Pop/Bass/synth-pop
genre: Pop
subgenre: synth-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-124
register: MIDI 28..52
bass    : | R . 8 . ' R . 8 . ' R . 8 . ' R . 8 . |
bassVel : | 8 . 7 . ' 7 . 7 . ' 8 . 7 . ' 7 . 7 . |
```
Clockwork sequenced 8th-note root-and-octave synth-pop bass ostinato.

```pattern
style: synth-pop
card: Pop/Bass/synth-pop
genre: Pop
subgenre: synth-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-124
register: MIDI 28..52
bass    : | R . 8 . ' R . 8 . ' R . 5 . ' R . 8 8 |
bassVel : | 8 . 7 . ' 7 . 7 . ' 8 . 7 . ' 7 . 7 6 |
```
Varies verseCell1 in 2 steps: dips to the fifth (5) on the 'and' of 3 and adds a 16th-note octave double on the 'a' of 4.

```pattern
style: synth-pop
card: Pop/Bass/synth-pop
genre: Pop
subgenre: synth-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-124
register: MIDI 28..52
bass    : | R . 8 . ' R . 8 . ' 5 . 6 . ' 7 . 8 . |
bassVel : | 8 . 7 . ' 7 . 7 . ' 7 . 7 . ' 7 . 8 . |
```
Runs the sequenced octave pulse through beat 2, then walks crisply 5-6-7-8 across beats 3 and 4.

## 5. indie-pop

```pattern
style: indie-pop
card: Pop/Bass/indie-pop
genre: Pop
subgenre: indie-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-136
register: MIDI 33..57
bass    : | R . R . ' 5 . 3 . ' R . 5 . ' 6 . 5 . |
bassVel : | 8 . 6 . ' 7 . 6 . ' 7 . 7 . ' 7 . 6 . |
```
Buoyant picked indie-pop bassline weaving chord tones (R, 5, 3, 6) in crisp straight 8th notes.

```pattern
style: indie-pop
card: Pop/Bass/indie-pop
genre: Pop
subgenre: indie-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-136
register: MIDI 33..57
bass    : | R . R . ' 5 . 3 . ' R . 8 . ' 6 . 5 . |
bassVel : | 8 . 6 . ' 7 . 6 . ' 7 . 8 . ' 7 . 6 . |
```
Varies verseCell1 in 1 step: jumps to a bright octave pop (8) on the 'and' of 3.

```pattern
style: indie-pop
card: Pop/Bass/indie-pop
genre: Pop
subgenre: indie-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-136
register: MIDI 33..57
bass    : | R . R . ' 5 . 3 . ' 5 . 6 . ' 7 . A . |
bassVel : | 8 . 6 . ' 7 . 6 . ' 7 . 7 . ' 7 . 8 . |
```
Continues the picked melodic line in beats 1-2, then climbs 5-6-7-A across beats 3-4 into the next section.

## 6. acoustic-pop

```pattern
style: acoustic-pop
card: Pop/Bass/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-112
register: MIDI 28..48
bass    : | R ~ ~ ~ ' ~ ~ 5 ~ ' R ~ ~ ~ ' ~ ~ . . |
bassVel : | 6 . . . ' . . 5 . ' 6 . . . ' . . . . |
```
Warm, spacious acoustic-pop bass holding resonant roots and a gentle 'and'-of-2 fifth pickup matching the light kick.

```pattern
style: acoustic-pop
card: Pop/Bass/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-112
register: MIDI 28..48
bass    : | R ~ ~ ~ ' ~ ~ 5 ~ ' R ~ 5 ~ ' ~ ~ . . |
bassVel : | 6 . . . ' . . 5 . ' 6 . 5 . ' . . . . |
```
Varies verseCell1 in 1 step: adds a soft fifth bounce on the 'and' of 3.

```pattern
style: acoustic-pop
card: Pop/Bass/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-112
register: MIDI 28..48
bass    : | R ~ ~ ~ ' ~ ~ 5 ~ ' 5 ~ 6 ~ ' 7 ~ A ~ |
bassVel : | 6 . . . ' . . 5 . ' 5 . 5 . ' 6 . 6 . |
```
Sustains the warm acoustic groove through beat 2, then walks gently 5-6-7-A in 8th notes across beats 3-4.

## 7. power-ballad

```pattern
style: power-ballad
card: Pop/Bass/power-ballad
genre: Pop
subgenre: power-ballad
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 26..48
bass    : | R ~ ~ ~ ' ~ ~ R ~ ' ~ ~ 5 ~ ' ~ ~ ~ ~ |
bassVel : | 8 . . . ' . . 6 . ' . . 7 . ' . . . . |
```
Deep, sustained power-ballad bass foundation locking to slow beat-1, 'and'-of-2, and 'and'-of-3 kick placements.

```pattern
style: power-ballad
card: Pop/Bass/power-ballad
genre: Pop
subgenre: power-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 26..48
bass    : | R ~ ~ ~ ' ~ ~ R ~ ' R ~ 5 ~ ' ~ ~ ~ ~ |
bassVel : | 8 . . . ' . . 6 . ' 7 . 7 . ' . . . . |
```
Varies verseCell1 in 1 step: re-articulates the low root on beat 3 before rising to the fifth on the 'and' of 3.

```pattern
style: power-ballad
card: Pop/Bass/power-ballad
genre: Pop
subgenre: power-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 26..48
bass    : | R ~ ~ ~ ' ~ ~ R ~ ' R ~ 3 ~ ' 5 ~ A ~ |
bassVel : | 8 . . . ' . . 6 . ' 7 . 7 . ' 8 . 8 . |
```
Holds the slow ballad sustain in beats 1-2, then builds steadily R-3-5-A in beats 3-4 into the chorus climax.

## 8. k-pop

```pattern
style: k-pop
card: Pop/Bass/k-pop
genre: Pop
subgenre: k-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 26..55
bass    : | R ~ . . ' . . x R ' . . 8 . ' . . . . |
bassVel : | 9 . . . ' . . 4 7 ' . . 8 . ' . . . . |
```
Ultra-clean syncopated K-pop bass cell with a muted 16th pickup into the 'a' of 2, sharp octave pop on the 'and' of 3, and clean space on beat 4.

```pattern
style: k-pop
card: Pop/Bass/k-pop
genre: Pop
subgenre: k-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 26..55
bass    : | R ~ . . ' . . x R ' . . 8 . ' . . b7 . |
bassVel : | 9 . . . ' . . 4 7 ' . . 8 . ' . . 7 . |
```
Varies verseCell1 in 1 step: adds a snappy b7 anticipation on the 'and' of 4.

```pattern
style: k-pop
card: Pop/Bass/k-pop
genre: Pop
subgenre: k-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 26..55
bass    : | R ~ . . ' . . x R ' 8 . b7 5 ' . . . . |
bassVel : | 9 . . . ' . . 4 7 ' 8 . 7 7 ' . . . . |
```
Plays the pocket through beat 2, executes a sharp syncopated 8-b7-5 punch on beat 3, and cuts dead silent on beat 4 for the classic K-pop drop stop.

## 9. j-pop

```pattern
style: j-pop
card: Pop/Bass/j-pop
genre: Pop
subgenre: j-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 28..60
bass    : | R . 8 . ' . . 5 . ' R . 8 . ' 6 . 5 . |
bassVel : | 8 . 7 . ' . . 7 . ' 8 . 8 . ' 7 . 7 . |
```
Energetic, bright melodic J-pop bassline bouncing across roots, octaves, fifths, and sixths at brisk tempo.

```pattern
style: j-pop
card: Pop/Bass/j-pop
genre: Pop
subgenre: j-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 28..60
bass    : | R . 8 . ' . . 5 . ' R . 8 . ' 7 . 8 . |
bassVel : | 8 . 7 . ' . . 7 . ' 8 . 8 . ' 7 . 8 . |
```
Varies verseCell1 in 2 steps: lifts beat 4 from 6-5 to an ascending 7-8 cadence.

```pattern
style: j-pop
card: Pop/Bass/j-pop
genre: Pop
subgenre: j-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 28..60
bass    : | R . 8 . ' . . 5 . ' 5 . 6 . ' 7 . A . |
bassVel : | 8 . 7 . ' . . 7 . ' 7 . 7 . ' 8 . 8 . |
```
Holds the active octave figure through beat 2, then drives an energetic 5-6-7-A walk into the Sabi chorus.

## 10. city-pop

```pattern
style: city-pop
card: Pop/Bass/city-pop
genre: Pop
subgenre: city-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-116
register: MIDI 28..57
bass    : | R . x 8 ' . x . R ' 8 . 5 . ' x . b7 . |
bassVel : | 8 . 4 8 ' . 4 . 7 ' 8 . 7 . ' 4 . 7 . |
```
Glossy Tokyo studio city-pop slap/finger bass with crisp dead-note 16ths, popped octaves, kick-locked 'a'-of-2 root, and b7 offbeat bounce.

```pattern
style: city-pop
card: Pop/Bass/city-pop
genre: Pop
subgenre: city-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-116
register: MIDI 28..57
bass    : | R . x 8 ' . x . R ' 8 . 5 6 ' x . b7 . |
bassVel : | 8 . 4 8 ' . 4 . 7 ' 8 . 7 7 ' 4 . 7 . |
```
Varies verseCell1 in 1 step: adds a slick 16th-note 6th hammer-on on the 'a' of 3.

```pattern
style: city-pop
card: Pop/Bass/city-pop
genre: Pop
subgenre: city-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-116
register: MIDI 28..57
bass    : | R . x 8 ' . x . R ' 5 . 6 b7 ' 7 . A . |
bassVel : | 8 . 4 8 ' . 4 . 7 ' 7 . 7 7 ' 8 . 8 . |
```
Maintains the city-pop slap pocket in beats 1-2, then glides through a slick 5-6-b7-7-A chromatic jazz-pop turnaround.
