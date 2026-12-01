# Nordic / Keys: Pattern Figures

Structure-only idiomatic keyboard figures for the five Nordic styles. The cards name the voice each style represents: harmonium or piano for polska and waltz, accordion or piano for halling and schottis, harmonium for drone-tunes. Real timing and velocity feel must come from recorded performances; no dataset in `_datasets/datasets.jsonl` covers Nordic.

## 1. polska

Voice: harmonium or piano. LH open fifth and drone; RH light triads on the long beat and the lift.

```pattern
style: polska
card: Nordic/Keys/polska
genre: Nordic
subgenre: polska
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 104-124
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ . ' . . . . ' . . . . |
keysLHVel     : | 6 . . . ' . . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . . . ' R+3+5 ~ . . |
keysRHVel     : | 6 . . . ' . . . . ' 5 . . . |
```
Main polska keys anchor: left-hand open fifth on the long beat 1, right-hand triad on beat 1 and the lift on beat 3, with beat 2 open. The bar is not a waltz chord on every beat.

```pattern
style: polska
card: Nordic/Keys/polska
genre: Nordic
subgenre: polska
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 104-124
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ . ' . . . . ' . . . . |
keysLHVel     : | 6 . . . ' . . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . . . ' R+3+8 ~ . 3+5+9 |
keysRHVel     : | 6 . . . ' . . . . ' 5 . . 6 |
```
Varies verseCell1 in 2 steps: colours the beat-3 chord with an added octave and adds a 9th on the 'a' of 3.

```pattern
style: polska
card: Nordic/Keys/polska
genre: Nordic
subgenre: polska
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 104-124
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ . ' . . . . ' R+5 ~ . . |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . 3+5+8 . ' R+3+5 ~ . . |
keysRHVel     : | 6 . . . ' . . 4 . ' 5 . . . |
```
Holds the long beat, then turns around in the last two beats with a passing chord on the 'and' of 2 and a fifth on beat 3.

```pattern
style: polska
card: Nordic/Keys/polska
genre: Nordic
subgenre: polska
part: verse8
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 104-120
progression: | Dm | Dm | C | Dm | Dm | Dm | Bb | A |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ . ' . . . . ' . . . . | R+5 ~ ~ . ' . . . . ' . . . . | R+5 ~ ~ . ' . . . . ' . . . . | R+5 ~ ~ . ' . . . . ' . . . . | R+5 ~ ~ . ' . . . . ' . . . . | R+5 ~ ~ . ' . . . . ' . . . . | R+5 ~ ~ . ' . . . . ' R+5 ~ . . | R+5 ~ ~ . ' . . R+5 . ' R+5 ~ R+5 ~ |
keysLHVel     : | 6 . . . ' . . . . ' . . . . | 6 . . . ' . . . . ' . . . . | 6 . . . ' . . . . ' . . . . | 6 . . . ' . . . . ' . . . . | 6 . . . ' . . . . ' . . . . | 6 . . . ' . . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . | 6 . . . ' . . 5 . ' 5 . 5 . |
keysRH[triad] : | R+3+5 ~ . . ' . . . . ' R+3+5 ~ . . | R+3+5 ~ . . ' . . . . ' R+3+5 ~ . . | R+3+5 ~ . . ' . . . . ' R+3+8 ~ . 3+5+9 | R+3+5 ~ . . ' . . . . ' R+3+5 ~ 3+5+9 R+3+8 | R+3+5 ~ . . ' . . . . ' R+3+5 ~ . . | R+3+5 ~ . . ' . . . . ' R+3+5 ~ . . | R+3+5 ~ . . ' . . . . ' R+3+8 ~ . . | R+3+5 ~ . . ' . . 3+5+8 . ' R+3+5 ~ 3+5+9 R+3+8 |
keysRHVel     : | 6 . . . ' . . . . ' 5 . . . | 6 . . . ' . . . . ' 5 . . . | 6 . . . ' . . . . ' 5 . . 6 | 6 . . . ' . . . . ' 5 . 5 6 | 6 . . . ' . . . . ' 5 . . . | 6 . . . ' . . . . ' 5 . . . | 6 . . . ' . . . . ' 5 . . . | 6 . . . ' . . 4 . ' 5 . 5 6 |```
Bars 1, 2, 5 and 6 hold the long-short-short anchor; bar 3 adds a 9th and an octave colour (2 steps); bar 4 turns around in the last group (2 steps); bar 7 adds a left-hand fifth and a brighter right-hand chord (2 steps); bar 8 builds a chordal cadence across the last two beats.

```pattern
style: polska
card: Nordic/Keys/polska
genre: Nordic
subgenre: polska
part: chorus8
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 104-120
progression: | Dm | F | C | Dm | Dm | F | Bb | A |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..79
keysLH[unison+12]: | R+8 ~ ~ . ' . . . . ' R+8 ~ . . | R+8 ~ ~ . ' . . . . ' R+8 ~ . . | R+8 ~ ~ . ' . . . . ' R+8 ~ . . | R+8 ~ ~ . ' . . . . ' R+8 ~ . . | R+8 ~ ~ . ' . . . . ' R+8 ~ . . | R+8 ~ ~ . ' . . . . ' R+8 ~ . . | R+8 ~ ~ . ' . . R+8 . ' R+8 ~ . . | R+8 ~ ~ . ' . . R+8 . ' R+8 ~ R+8 ~ |
keysLHVel     : | 8 . . . ' . . . . ' 6 . . . | 8 . . . ' . . . . ' 6 . . . | 8 . . . ' . . . . ' 6 . . . | 8 . . . ' . . . . ' 6 . . . | 8 . . . ' . . . . ' 6 . . . | 8 . . . ' . . . . ' 6 . . . | 8 . . . ' . . 6 . ' 6 . . . | 8 . . . ' . . 6 . ' 6 . 6 . |
keysRH[triad] : | R+3+5 ~ . . ' . . 3+5+9 . ' R+3+8 ~ . . | R+3+5 ~ . . ' . . 3+5+9 . ' R+3+8 ~ . . | R+3+5 ~ . . ' . . 3+5+9 . ' R+3+9 ~ . 3+5+8 | R+3+5 ~ . . ' . . 3+5+9 . ' R+3+8 ~ 3+5+8 R+3+5 | R+3+5 ~ . . ' . . 3+5+9 . ' R+3+8 ~ . . | R+3+5 ~ . . ' . . 3+5+9 . ' R+3+8 ~ . . | R+3+5 ~ . . ' . . 3+5+9 . ' R+3+9 ~ . . | R+3+5 ~ . . ' . . 3+5+8 . ' R+3+8 ~ 3+5+9 R+3+5 |
keysRHVel     : | 8 . . . ' . . 5 . ' 6 . . . | 8 . . . ' . . 5 . ' 6 . . . | 8 . . . ' . . 5 . ' 6 . . 5 | 8 . . . ' . . 5 . ' 6 . 5 6 | 8 . . . ' . . 5 . ' 6 . . . | 8 . . . ' . . 5 . ' 6 . . . | 8 . . . ' . . 5 . ' 6 . . . | 8 . . . ' . . 5 . ' 6 . 5 6 |```
Chorus8 lifts over verse8 with left-hand octaves, a brighter right-hand voicing and higher velocity; bar 3 adds a 9th and an octave colour (2 steps), bar 4 turns around in the last group (2 steps), bar 7 adds a left-hand octave and a brighter chord (2 steps), and bar 8 builds a cadence across the last two beats.

## 2. halling

Voice: accordion or piano. LH bass and chord; RH chordal answer on beat 2.

```pattern
style: halling
card: Nordic/Keys/halling
genre: Nordic
subgenre: halling
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
register: MIDI 40..79
keysLH[shell] : | R+5 ~ . . ' R+5 ~ . . |
keysLHVel     : | 7 . . . ' 6 . . . |
keysRH[triad] : | . . . . ' R+3+5 ~ . . |
keysRHVel     : | . . . . ' 6 . . . |
```
Main halling keys anchor: left-hand root and fifth on beat 1 and beat 2, right-hand triad on beat 2. The second beat is a lift, not a backbeat.

```pattern
style: halling
card: Nordic/Keys/halling
genre: Nordic
subgenre: halling
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
register: MIDI 40..79
keysLH[shell] : | R+5 ~ . . ' R+5 ~ . . |
keysLHVel     : | 7 . . . ' 6 . . . |
keysRH[triad] : | . . . . ' R+3+8 ~ . . |
keysRHVel     : | . . . . ' 6 . . . |
```
Varies verseCell1 in 1 step: opens the beat-2 chord with an added octave.

```pattern
style: halling
card: Nordic/Keys/halling
genre: Nordic
subgenre: halling
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
register: MIDI 40..79
keysLH[shell] : | R+5 ~ . . ' 5+8 ~ . . |
keysLHVel     : | 7 . . . ' 5 . . . |
keysRH[triad] : | . . . . ' 3+5+8 ~ . . |
keysRHVel     : | . . . . ' 6 . . . |
```
Holds beat 1, then turns around on beat 2 with a fifth-and-octave left hand and a brighter right-hand chord.

## 3. waltz

Voice: piano or harmonium. LH bass on 1; RH chords on 2 and 3.

```pattern
style: waltz
card: Nordic/Keys/waltz
genre: Nordic
subgenre: waltz
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 92-124
register: MIDI 40..79
keysLH[shell] : | R+5 ~ . . ' . . . . ' . . . . |
keysLHVel     : | 7 . . . ' . . . . ' . . . . |
keysRH[triad] : | . . . . ' R+3+5 ~ . . ' R+3+5 ~ . . |
keysRHVel     : | . . . . ' 5 . . . ' 5 . . . |
```
Main waltz keys anchor: left-hand root and fifth on beat 1, right-hand triads on beats 2 and 3, light and even. Three even beats, unlike the polska.

```pattern
style: waltz
card: Nordic/Keys/waltz
genre: Nordic
subgenre: waltz
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 92-124
register: MIDI 40..79
keysLH[shell] : | R+5 ~ . . ' . . . . ' . . . . |
keysLHVel     : | 7 . . . ' . . . . ' . . . . |
keysRH[triad] : | . . . . ' R+3+5 ~ . . ' 3+5+8 ~ . . |
keysRHVel     : | . . . . ' 5 . . . ' 5 . . . |
```
Varies verseCell1 in 1 step: brightens the beat-3 chord with an added octave.

```pattern
style: waltz
card: Nordic/Keys/waltz
genre: Nordic
subgenre: waltz
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 92-124
register: MIDI 40..79
keysLH[shell] : | R+5 ~ . . ' . . . . ' 5+8 ~ . . |
keysLHVel     : | 7 . . . ' . . . . ' 5 . . . |
keysRH[triad] : | . . . . ' . . 3+5+8 . ' R+3+8 ~ . . |
keysRHVel     : | . . . . ' . . 5 . ' 6 . . . |
```
Holds beat 1, then turns around across beats 2 and 3 with a passing chord on the 'and' of 2 and a brighter chord on beat 3.

## 4. schottis

Voice: accordion or piano. LH bass and chord; RH offbeat chords.

```pattern
style: schottis
card: Nordic/Keys/schottis
genre: Nordic
subgenre: schottis
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-128
register: MIDI 40..79
keysLH[shell] : | R+5 ~ . . ' R+5 ~ . . |
keysLHVel     : | 8 . . . ' 6 . . . |
keysRH[triad] : | . . R+3+5 . ' . . R+3+5 . |
keysRHVel     : | . . 6 . ' . . 6 . |
```
Main schottis keys anchor: left-hand root and fifth on beats 1 and 2, right-hand offbeat chords on the 'and' of 1 and the 'and' of 2. The offbeat is the schottis signature.

```pattern
style: schottis
card: Nordic/Keys/schottis
genre: Nordic
subgenre: schottis
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-128
register: MIDI 40..79
keysLH[shell] : | R+5 ~ . . ' R+5 ~ . . |
keysLHVel     : | 8 . . . ' 6 . . . |
keysRH[triad] : | . . 3+5+9 . ' . . R+3+8 . |
keysRHVel     : | . . 6 . ' . . 6 . |
```
Varies verseCell1 in 2 steps: adds a 9th to the first offbeat and an octave to the second.

```pattern
style: schottis
card: Nordic/Keys/schottis
genre: Nordic
subgenre: schottis
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-128
register: MIDI 40..79
keysLH[shell] : | R+5 ~ . . ' 5+8 ~ . . |
keysLHVel     : | 8 . . . ' 6 . . . |
keysRH[triad] : | . . R+3+5 . ' . . 3+5+8 . |
keysRHVel     : | . . 6 . ' . . 7 . |
```
Holds beat 1, then turns around on beat 2 with a fifth-and-octave left hand and a brighter second offbeat.

## 5. drone-tunes

Voice: harmonium. LH open fifth drone; RH modal line.

```pattern
style: drone-tunes
card: Nordic/Keys/drone-tunes
genre: Nordic
subgenre: drone-tunes
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' . . . . ' . . . . |
keysRH[mono]  : | R ~ 2 ~ ' b3 ~ 2 ~ ' R ~ ~ ~ ' . . . . |
keysRHVel     : | 5 . 4 . ' 4 . 4 . ' 5 . . . ' . . . . |
```
Main drone-tune keys anchor: left-hand open fifth held through the bar, right-hand modal line over the drone. The tune is modal, not a chord progression.

```pattern
style: drone-tunes
card: Nordic/Keys/drone-tunes
genre: Nordic
subgenre: drone-tunes
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' . . . . ' . . . . |
keysRH[mono]  : | R ~ 2 ~ ' b3 ~ 2 ~ ' 4 ~ b3 ~ ' . . . . |
keysRHVel     : | 5 . 4 . ' 4 . 4 . ' 5 . 4 . ' . . . . |
```
Varies verseCell1 in 3 steps: moves the modal line to the fourth, then b3, then back to the tonic.

```pattern
style: drone-tunes
card: Nordic/Keys/drone-tunes
genre: Nordic
subgenre: drone-tunes
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' . . . . ' . . . . |
keysRH[mono]  : | R ~ 2 ~ ' b3 ~ 2 ~ ' 4 ~ 5 ~ ' 4 ~ R ~ |
keysRHVel     : | 5 . 4 . ' 4 . 4 . ' 5 . 5 . ' 4 . 5 . |
```
Holds the drone, then turns the modal line around in the last two beats with fourth, fifth, fourth and a return to the tonic. No chord change and no cadence.
