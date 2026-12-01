# Latin / Keys: Pattern Figures

Structure-only idiomatic keyboard figures for all eleven Latin styles. Real timing and velocity curves come from recorded performances where available (see `_datasets/`). The montuno is the salsa and son figure, the guajira is the cha-cha-cha comp, mambo piano is a percussive shell-and-triad layer, bolero is a triplet arpeggio, cumbia and merengue are 2/4 chord layers, bachata is a pad with punctual chords, reggaeton is a dembow stab, tango is the marcato, and latin-pop is a pop comp.

## 1. salsa (Kantus id: `latinMontuno`)

```pattern
style: latinMontuno
card: Latin/Keys/salsa
genre: Latin
subgenre: salsa
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 180-200
register: MIDI 40..84
keysLH[unison+12] : | . . . . ' . . R+8 ~ ' . . . . ' R+8 ~ . . |
keysLHVel      : | . . . . ' . . 7 . ' . . . . ' 7 . . . |
keysRH[triad]  : | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . |
keysRHVel      : | . . 5 . ' . . 6 . ' . . 5 . ' . . 6 . |
```
The salsa montuno: the left hand plays the tumbao in octaves on the "and" of 2 and beat 4, the right hand answers on the four offbeats (the "and" of every beat) with a closed triad. The chord changes under the right hand while the left hand keeps the anticipation, and beat 1 stays empty for the bass.

## 1. salsa (Kantus id: `latinMontuno`)

```pattern
style: latinMontuno
card: Latin/Keys/salsa
genre: Latin
subgenre: salsa
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 180-200
register: MIDI 40..84
keysLH[unison+12] : | . . . . ' . . R+8 ~ ' . . . . ' R+8 ~ . . |
keysLHVel      : | . . . . ' . . 7 . ' . . . . ' 7 . . . |
keysRH[triad]  : | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' R+3+5 . R+3+5 . |
keysRHVel      : | . . 5 . ' . . 6 . ' . . 5 . ' 5 . 6 . |
```
Varies verseCell1 in 1 step: adds a right-hand chord on beat 4, so the offbeats and the downbeat of beat 4 both speak.

## 1. salsa (Kantus id: `latinMontuno`)

```pattern
style: latinMontuno
card: Latin/Keys/salsa
genre: Latin
subgenre: salsa
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 180-200
register: MIDI 40..84
keysLH[unison+12] : | . . . . ' . . R+8 ~ ' . . 5+8 . ' . . . . |
keysLHVel      : | . . . . ' . . 7 . ' . . 6 . ' . . . . |
keysRH[triad]  : | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' R+3+5 . R+3+5 . |
keysRHVel      : | . . 5 . ' . . 6 . ' . . 5 . ' 6 . 6 . |
```
Holds the montuno through beat 2, then turns around on the last two beats with a fifth octave in the left hand and three chord pushes in the right.

## 1. salsa (Kantus id: `latinMontuno`)

```pattern
style: latinMontuno
card: Latin/Keys/salsa
genre: Latin
subgenre: salsa
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 180-196
progression: | Am | Dm | E7 | Am | F | Dm | E7 | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
keysLH[unison+12] : | . . . . ' . . R+8 ~ ' . . . . ' R+8 ~ . . | . . . . ' . . R+8 ~ ' . . . . ' R+8 ~ . . | . . . . ' . . R+8 ~ ' . . . . ' R+8 ~ . . | . . . . ' . . R+8 ~ ' . . . . ' . . . . | . . . . ' . . R+8 ~ ' . . . . ' R+8 ~ . . | . . . . ' . . R+8 ~ ' . . . . ' R+8 ~ . . | . . . . ' . . R+8 ~ ' . . 5+8 . ' . . . . | . . . . ' . . R+8 ~ ' . . 5+8 . ' . . . . |
keysLHVel      : | . . . . ' . . 7 . ' . . . . ' 7 . . . | . . . . ' . . 7 . ' . . . . ' 7 . . . | . . . . ' . . 7 . ' . . . . ' 7 . . . | . . . . ' . . 7 . ' . . . . ' . . . . | . . . . ' . . 7 . ' . . . . ' 7 . . . | . . . . ' . . 7 . ' . . . . ' 7 . . . | . . . . ' . . 7 . ' . . 6 . ' . . . . | . . . . ' . . 7 . ' . . 6 . ' . . . . |
keysRH[triad]  : | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | R+3+5 . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' R+3+5 . . . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . . . ' . . R+3+5 . | . . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . |
keysRHVel      : | . . 5 . ' . . 6 . ' . . 5 . ' . . 6 . | . . 5 . ' . . 6 . ' . . 5 . ' . . 6 . | 4 . 5 . ' . . 6 . ' . . 5 . ' . . 6 . | . . 5 . ' . . 5 . ' . . 5 . ' 6 . . . | . . 5 . ' . . 6 . ' . . 5 . ' . . 6 . | . . 5 . ' . . 6 . ' . . 5 . ' . . 6 . | . . 5 . ' . . 6 . ' . . . . ' . . 6 . | . . 5 . ' 4 . 6 . ' 5 . 6 . ' 6 . 7 . |```
Bars 1, 2, 5 and 6 hold the montuno. Bar 3 adds a right-hand chord on beat 1 (1 step), bar 4 drops the left-hand octave on beat 4 and answers with a chord on beat 4 in the right hand (3 steps), bar 7 drops the right-hand "and" of 3 (1 step) and moves the left hand to the fifth octave (2 steps), and bar 8 opens into a seven-chord run across beats 2 to 4. The left hand keeps the anticipation; the right hand does the varying.

## 1. salsa (Kantus id: `latinMontuno`)

```pattern
style: latinMontuno
card: Latin/Keys/salsa
genre: Latin
subgenre: salsa
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 184-200
progression: | Am | F | C | G | Am | F | E7 | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
keysLH[unison+12] : | . . . . ' . . R+8 ~ ' . . . . ' R+8 ~ . . | . . . . ' . . R+8 ~ ' . . . . ' R+8 ~ . . | . . . . ' . . R+8 ~ ' . . . . ' R+8 ~ . . | . . . . ' . . R+8 ~ ' . . . . ' R+8 ~ . . | . . . . ' . . R+8 ~ ' . . . . ' R+8 ~ . . | . . . . ' . . R+8 ~ ' . . . . ' R+8 ~ . . | . . . . ' . . R+8 ~ ' . . . . ' R+8 ~ . . | . . . . ' . . R+8 ~ ' . . 5+8 . ' . . . . |
keysLHVel      : | . . . . ' . . 8 . ' . . . . ' 8 . . . | . . . . ' . . 8 . ' . . . . ' 8 . . . | . . . . ' . . 8 . ' . . . . ' 8 . . . | . . . . ' . . 8 . ' . . . . ' 8 . . . | . . . . ' . . 8 . ' . . . . ' 8 . . . | . . . . ' . . 8 . ' . . . . ' 8 . . . | . . . . ' . . 8 . ' . . . . ' 8 . . . | . . . . ' . . 8 . ' . . 7 . ' . . . . |
keysRH[triad]  : | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 R+3+5 | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' . . R+3+5 R+3+5 | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 R+3+5 R+3+5 . | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . 5+8+9 . ' R+3+5 . R+3+5 5+8+9 |
keysRHVel      : | 6 . 7 . ' 6 . 7 . ' 6 . 7 . ' 6 . 7 . | 6 . 7 . ' 6 . 7 . ' 6 . 7 . ' 6 . 7 . | 6 . 7 . ' 6 . 7 . ' 6 . 7 . ' 6 . 7 5 | 6 . 7 . ' 6 . 7 . ' 6 . 7 . ' . . 7 8 | 6 . 7 . ' 6 . 7 . ' 6 . 7 . ' 6 . 7 . | 6 . 7 . ' 6 . 7 . ' 6 . 7 . ' 6 . 7 . | 6 . 7 . ' 6 . 7 . ' 6 . 7 . ' 6 5 7 . | 7 . 8 . ' 7 . 8 . ' 7 . 8 . ' 7 . 8 7 |```
The coro doubles the right hand to every 8th, with the downbeat of each beat lighter than its "and", and raises both velocities. Bar 3 adds a chord on the "a" of 4, bar 4 replaces the beat-4 chord with a two-chord push, bar 7 adds the "e" of 4, and bar 8 climbs to an add9 voicing and a last chord on the "a" of 4. It lifts over verse8 with twice the right-hand attacks and a louder left hand.

## 2. son-montuno

```pattern
style: son-montuno
card: Latin/Keys/son-montuno
genre: Latin
subgenre: son-montuno
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-116
register: MIDI 40..84
keysLH[open5]  : | . . . . ' . . R+5 ~ ' . . . . ' R+5 ~ . . |
keysLHVel      : | . . . . ' . . 6 . ' . . . . ' 6 . . . |
keysRH[triad]  : | . . . . ' R+3+5 . . . ' R+3+5 . . . ' R+3+5 . . . |
keysRHVel      : | . . . . ' 5 . . . ' 6 . . . ' 5 . . . |
```
The son montuno is slower and sparser than salsa: the left hand holds open fifths on the "and" of 2 and beat 4, the right hand answers on beats 2, 3 and 4 with a closed triad, and beat 1 is left to the bass and the voice. The figure is a guajeo, not a chord stab: it is barred to the clave, so the third answer falls on beat 4 of the two-side.

## 2. son-montuno

```pattern
style: son-montuno
card: Latin/Keys/son-montuno
genre: Latin
subgenre: son-montuno
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-116
register: MIDI 40..84
keysLH[open5]  : | . . . . ' . . R+5 ~ ' . . . . ' R+5 ~ . . |
keysLHVel      : | . . . . ' . . 6 . ' . . . . ' 6 . . . |
keysRH[triad]  : | R+3+5 . . . ' R+3+5 . . . ' R+3+5 . . . ' R+3+5 . . . |
keysRHVel      : | 4 . . . ' 5 . . . ' 6 . . . ' 5 . . . |
```
Varies verseCell1 in 1 step: adds a light chord on beat 1, the pickup the montuno uses when the coro starts.

## 2. son-montuno

```pattern
style: son-montuno
card: Latin/Keys/son-montuno
genre: Latin
subgenre: son-montuno
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-116
register: MIDI 40..84
keysLH[open5]  : | . . . . ' . . R+5 ~ ' . . 5+8 . ' . . . . |
keysLHVel      : | . . . . ' . . 6 . ' . . 6 . ' . . . . |
keysRH[triad]  : | . . . . ' R+3+5 . . . ' R+3+5 . . . ' R+3+5 . R+3+5 . |
keysRHVel      : | . . . . ' 5 . . . ' 6 . . . ' 5 . 5 . |
```
Holds the guajeo through beat 2, then turns around with a fifth octave in the left hand and a fourth answer in the right across beats 3 and 4.

## 3. cha-cha-cha

```pattern
style: cha-cha-cha
card: Latin/Keys/cha-cha-cha
genre: Latin
subgenre: cha-cha-cha
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 40..84
keysLH[unison+12] : | R+8 ~ . . ' . . . . ' R+8 ~ . . ' . . . . |
keysLHVel      : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad]  : | R+3+5 . . . ' R+3+5 . . . ' R+3+5 . . . ' R+3+5 . . . |
keysRHVel      : | 6 . . . ' 5 . . . ' 6 . . . ' 5 . . . |
```
The cha-cha piano comps a guajira: left-hand octaves on 1 and 3, right-hand triads on the beats, and the cha-cha-cha cell itself handled by the toms or the flute. This is block-chord comping, not a montuno, which is what makes the style lighter than salsa.

## 3. cha-cha-cha

```pattern
style: cha-cha-cha
card: Latin/Keys/cha-cha-cha
genre: Latin
subgenre: cha-cha-cha
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 40..84
keysLH[unison+12] : | R+8 ~ . . ' . . . . ' R+8 ~ . . ' . . . . |
keysLHVel      : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad]  : | R+3+5 . . . ' R+3+5 . . . ' R+3+5 . . . ' R+3+5 . R+3+5 . |
keysRHVel      : | 6 . . . ' 5 . . . ' 6 . . . ' 5 . 6 . |
```
Varies verseCell1 in 1 step: adds a chord on the "and" of 4, exactly where the bass takes its cha pickup.

## 3. cha-cha-cha

```pattern
style: cha-cha-cha
card: Latin/Keys/cha-cha-cha
genre: Latin
subgenre: cha-cha-cha
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 40..84
keysLH[unison+12] : | R+8 ~ . . ' . . . . ' . . 5+8 . ' . . . . |
keysLHVel      : | 7 . . . ' . . . . ' . . 6 . ' . . . . |
keysRH[triad]  : | R+3+5 . . . ' R+3+5 . . . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . |
keysRHVel      : | 6 . . . ' 5 . . . ' 6 . 5 . ' 5 . 6 . |
```
Keeps the comping in beats 1 and 2, then pushes a fifth octave and four chords across beats 3 and 4 into the coro.

## 4. mambo

```pattern
style: mambo
card: Latin/Keys/mambo
genre: Latin
subgenre: mambo
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 176-196
register: MIDI 40..84
keysLH[shell]  : | R+b7 ~ . . ' . . . . ' R+b7 ~ . . ' . . . . |
keysLHVel      : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad]  : | R+3+5 . R+3+5 . ' . . R+3+5 . ' R+3+5 . R+3+5 . ' . . R+3+5 . |
keysRHVel      : | 7 . 6 . ' . . 6 . ' 7 . 6 . ' . . 6 . |
```
Mambo piano is dense: left-hand shells (root and flat seventh) on 1 and 3, right-hand triads on 1, the "and" of 1, the "and" of 2, 3, the "and" of 3 and the "and" of 4. The chords are short and rhythmic, close to a percussive comp, and the figure is barred to the bell.

## 4. mambo

```pattern
style: mambo
card: Latin/Keys/mambo
genre: Latin
subgenre: mambo
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 176-196
register: MIDI 40..84
keysLH[shell]  : | R+b7 ~ . . ' . . . . ' R+b7 ~ . . ' . . . . |
keysLHVel      : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad]  : | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' . . R+3+5 . |
keysRHVel      : | 7 . 6 . ' 6 . 6 . ' 7 . 6 . ' . . 6 . |
```
Varies verseCell1 in 1 step: adds a chord on beat 2, the extra push before the second half of the bar.

## 4. mambo

```pattern
style: mambo
card: Latin/Keys/mambo
genre: Latin
subgenre: mambo
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 176-196
register: MIDI 40..84
keysLH[shell]  : | R+b7 ~ . . ' . . . . ' . . 5+b7 . ' . . . . |
keysLHVel      : | 7 . . . ' . . . . ' . . 6 . ' . . . . |
keysRH[triad]  : | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . 5+8+9 . |
keysRHVel      : | 7 . 6 . ' 6 . 6 . ' 7 . 6 . ' 6 . 7 . |
```
Keeps the shell through beat 2, then runs a chord on every 8th across beats 3 and 4 and closes on an add9 voicing.

## 5. bolero

```pattern
style: bolero
card: Latin/Keys/bolero
genre: Latin
subgenre: bolero
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 62-76
register: MIDI 40..84
keysLH[open5]  : | R+5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
keysLHVel      : | 5 . . . . . ' . . . . . . ' 5 . . . . . ' . . . . . . |
keysRH[mono]   : | R . 3 . 5 . ' 8 . 5 . 3 . ' R . 3 . 5 . ' 8 . 5 . 3 . |
keysRHVel      : | 5 . 4 . 4 . ' 5 . 4 . 4 . ' 5 . 4 . 4 . ' 5 . 4 . 4 . |
```
The bolero is a triplet-arpeggio style: the left hand holds open fifths for half a bar each, and the right hand runs a one-note-at-a-time arpeggio in 8th triplets (root, third, fifth, octave) that keeps turning over. A broken chord played one note at a time is mono, not a triad, and that is what a bolero arpeggio is.

## 5. bolero

```pattern
style: bolero
card: Latin/Keys/bolero
genre: Latin
subgenre: bolero
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 62-76
register: MIDI 40..84
keysLH[open5]  : | R+5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
keysLHVel      : | 5 . . . . . ' . . . . . . ' 5 . . . . . ' . . . . . . |
keysRH[mono]   : | R . 3 . 5 . ' 8 . 5 . 3 . ' R . 3 . 5 . ' 8 . 5 . 5 . |
keysRHVel      : | 5 . 4 . 4 . ' 5 . 4 . 4 . ' 5 . 4 . 4 . ' 5 . 4 . 4 . |
```
Varies verseCell1 in 1 step: the arpeggio's last note becomes the fifth instead of the third, so the bar closes upward into the next chord.

## 5. bolero

```pattern
style: bolero
card: Latin/Keys/bolero
genre: Latin
subgenre: bolero
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 62-76
register: MIDI 40..84
keysLH[open5]  : | R+5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
keysLHVel      : | 5 . . . . . ' . . . . . . ' 5 . . . . . ' . . . . . . |
keysRH[mono]   : | R . 3 . 5 . ' 8 . 5 . 3 . ' R . 3 . 5 . ' b7 . 9 . A . |
keysRHVel      : | 5 . 4 . 4 . ' 5 . 4 . 4 . ' 5 . 4 . 4 . ' 5 . 4 . 5 . |
```
Holds the fifths, then turns the arpeggio around inside beat 4 with b7, 9 and a chromatic A, the bolero's gentle version of a turnaround.

## 6. cumbia

```pattern
style: cumbia
card: Latin/Keys/cumbia
genre: Latin
subgenre: cumbia
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 88-108
register: MIDI 40..79
keysLH[open5]  : | R+5 ~ . . ' R+5 ~ . . |
keysLHVel      : | 6 . . . ' 6 . . . |
keysRH[triad]  : | . . R+3+5 . ' . . R+3+5 . |
keysRHVel      : | . . 5 . ' . . 5 . |
```
Cumbia keys play off the beat: left-hand fifths on the two beats, right-hand triads on the "and" of each beat. The organ or accordion carries the melody, so the piano stays a rhythmic layer under it.

## 6. cumbia

```pattern
style: cumbia
card: Latin/Keys/cumbia
genre: Latin
subgenre: cumbia
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 88-108
register: MIDI 40..79
keysLH[open5]  : | R+5 ~ . . ' R+5 ~ . . |
keysLHVel      : | 6 . . . ' 6 . . . |
keysRH[triad]  : | . . R+3+5 . ' 3+5+8 . R+3+5 . |
keysRHVel      : | . . 5 . ' 4 . 5 . |
```
Varies verseCell1 in 1 step: adds a first-inversion triad on beat 2, the push into the second half of the bar.

## 6. cumbia

```pattern
style: cumbia
card: Latin/Keys/cumbia
genre: Latin
subgenre: cumbia
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 88-108
register: MIDI 40..79
keysLH[open5]  : | R+5 ~ . . ' 5+8 ~ . . |
keysLHVel      : | 6 . . . ' 6 . . . |
keysRH[triad]  : | . . R+3+5 . ' R+3+5 . 5+8+9 . |
keysRHVel      : | . . 5 . ' 5 . 6 . |
```
Moves the second fifth up an octave and closes on an add9 voicing inside beat 2, the keyboard version of the bass turnaround.

## 7. merengue

```pattern
style: merengue
card: Latin/Keys/merengue
genre: Latin
subgenre: merengue
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-160
register: MIDI 40..84
keysLH[unison+12] : | R+8 ~ . . ' R+8 ~ . . |
keysLHVel      : | 7 . . . ' 7 . . . |
keysRH[triad]  : | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . |
keysRHVel      : | 6 . 5 . ' 6 . 5 . |
```
Merengue piano plays 8th-note chords against the tambora: octaves in the left hand on both beats, triads in the right on the beats and the "and"s. Short, percussive, and loud enough to be heard over the guira without covering it.

## 7. merengue

```pattern
style: merengue
card: Latin/Keys/merengue
genre: Latin
subgenre: merengue
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-160
register: MIDI 40..84
keysLH[unison+12] : | R+8 ~ . . ' R+8 ~ . . |
keysLHVel      : | 7 . . . ' 7 . . . |
keysRH[triad]  : | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 R+3+5 |
keysRHVel      : | 6 . 5 . ' 6 . 5 4 |
```
Varies verseCell1 in 1 step: adds a chord on the "a" of 2, the pickup into the next bar.

## 7. merengue

```pattern
style: merengue
card: Latin/Keys/merengue
genre: Latin
subgenre: merengue
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-160
register: MIDI 40..84
keysLH[unison+12] : | R+8 ~ . . ' R+8 ~ 5+8 . |
keysLHVel      : | 7 . . . ' 7 . 6 . |
keysRH[triad]  : | R+3+5 . R+3+5 . ' R+3+5 R+3+5 R+3+5 5+8+9 |
keysRHVel      : | 6 . 5 . ' 6 5 5 6 |
```
Keeps the chords through beat 1, then pushes a fifth octave and a run of chords through beat 2 into the jaleo.

## 8. bachata

```pattern
style: bachata
card: Latin/Keys/bachata
genre: Latin
subgenre: bachata
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-136
register: MIDI 40..84
keysLH[open5]  : | R+5 ~ ~ ~ ' ~ ~ . . ' R+5 ~ ~ ~ ' ~ ~ . . |
keysLHVel      : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]  : | R+3+5 . . . ' . . R+3+5 . ' . . . . ' R+3+5 . . . |
keysRHVel      : | 5 . . . ' . . 5 . ' . . . . ' 5 . . . |
```
Bachata keys stay out of the guitar's way: left-hand fifths held for half a bar, right-hand triads on 1, the "and" of 2 and 4. In derecho the guitar and bongo carry the rhythm; the keys are a pad with three punctual chords.

## 8. bachata

```pattern
style: bachata
card: Latin/Keys/bachata
genre: Latin
subgenre: bachata
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-136
register: MIDI 40..84
keysLH[open5]  : | R+5 ~ ~ ~ ' ~ ~ . . ' R+5 ~ ~ ~ ' ~ ~ . . |
keysLHVel      : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]  : | R+3+5 . . . ' R+3+5 . R+3+5 . ' . . . . ' R+3+5 . . . |
keysRHVel      : | 5 . . . ' 4 . 5 . ' . . . . ' 5 . . . |
```
Varies verseCell1 in 1 step: adds a chord on beat 2, which the majao section keeps.

## 8. bachata

```pattern
style: bachata
card: Latin/Keys/bachata
genre: Latin
subgenre: bachata
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-136
register: MIDI 40..84
keysLH[open5]  : | R+5 ~ ~ ~ ' ~ ~ . . ' . . 5+8 . ' . . . . |
keysLHVel      : | 6 . . . ' . . . . ' . . 6 . ' . . . . |
keysRH[triad]  : | R+3+5 . . . ' R+3+5 . R+3+5 . ' R+3+5 . . . ' R+3+5 . . . |
keysRHVel      : | 5 . . . ' 4 . 5 . ' 5 . . . ' 5 . . . |
```
Holds the fifths through beat 2, then lifts to a fifth octave and three chords across beats 3 and 4 into the majao.

## 9. reggaeton

```pattern
style: reggaeton
card: Latin/Keys/reggaeton
genre: Latin
subgenre: reggaeton
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-98
register: MIDI 40..84
keysLH[unison+12] : | R+8 ~ . . ' . . . . ' R+8 ~ . . ' . . . . |
keysLHVel      : | 8 . . . ' . . . . ' 8 . . . ' . . . . |
keysRH[triad]  : | . . . R+3+5 ' . . R+3+5 . ' . . . R+3+5 ' . . R+3+5 . |
keysRHVel      : | . . . 7 ' . . 6 . ' . . . 7 ' . . 6 . |
```
Reggaeton keys play the dembow: a synth or piano stab on the same four snare positions (the "a" of 1, the "and" of 2, the "a" of 3, the "and" of 4), doubled by a low octave. The stab is short and identical every bar; it is a percussion layer as much as a chord.

## 9. reggaeton

```pattern
style: reggaeton
card: Latin/Keys/reggaeton
genre: Latin
subgenre: reggaeton
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-98
register: MIDI 40..84
keysLH[unison+12] : | R+8 ~ . . ' . . . . ' R+8 ~ . . ' . . . . |
keysLHVel      : | 8 . . . ' . . . . ' 8 . . . ' . . . . |
keysRH[triad]  : | . . . R+3+5 ' . . R+3+5 . ' . . . R+3+5 ' . . R+3+5 R+3+5 |
keysRHVel      : | . . . 7 ' . . 6 . ' . . . 7 ' . . 6 5 |
```
Varies verseCell1 in 1 step: adds a soft stab on the "a" of 4, the pickup into the next bar.

## 9. reggaeton

```pattern
style: reggaeton
card: Latin/Keys/reggaeton
genre: Latin
subgenre: reggaeton
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-98
register: MIDI 40..84
keysLH[unison+12] : | R+8 ~ . . ' . . . . ' R+8 ~ 5+8 . ' . . . . |
keysLHVel      : | 8 . . . ' . . . . ' 8 . 7 . ' . . . . |
keysRH[triad]  : | . . . R+3+5 ' . . R+3+5 . ' . . . R+3+5 ' . . R+3+5 5+8+9 |
keysRHVel      : | . . . 7 ' . . 6 . ' . . . 7 ' . . 6 7 |
```
Keeps the dembow stabs to the "a" of 3, then adds a fifth octave and an add9 stab on the last two 16ths before the drop.

## 10. tango

```pattern
style: tango
card: Latin/Keys/tango
genre: Latin
subgenre: tango
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 40..84
keysLH[shell]  : | R+b7 ~ . . ' . . . . ' R+b7 ~ . . ' . . . . |
keysLHVel      : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad]  : | R+3+5 . . . ' . . . . ' R+3+5 . . . ' R+3+5 . R+3+5 . |
keysRHVel      : | 7 . . . ' . . . . ' 7 . . . ' 6 . 6 . |
```
Tango piano doubles the marcato with chords: left-hand shells on 1 and 3, right-hand triads on the two marcato beats and the chan-chan on beat 4 and the "and" of 4. The chords are short and accented, and there is nothing on beat 2.

## 10. tango

```pattern
style: tango
card: Latin/Keys/tango
genre: Latin
subgenre: tango
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 40..84
keysLH[shell]  : | R+b7 ~ . . ' . . . . ' R+b7 ~ . . ' . . . . |
keysLHVel      : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad]  : | R+3+5 . . . ' R+3+5 . . . ' R+3+5 . . . ' R+3+5 . R+3+5 . |
keysRHVel      : | 7 . . . ' 5 . . . ' 7 . . . ' 6 . 6 . |
```
Varies verseCell1 in 1 step: adds a light chord on beat 2, the arrastre push into the beat-3 marcato.

## 10. tango

```pattern
style: tango
card: Latin/Keys/tango
genre: Latin
subgenre: tango
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 40..84
keysLH[shell]  : | R+b7 ~ . . ' . . . . ' R+b7 ~ 5+b7 . ' . . . . |
keysLHVel      : | 7 . . . ' . . . . ' 7 . 6 . ' . . . . |
keysRH[triad]  : | R+3+5 . . . ' R+3+5 . . . ' R+3+5 . R+3+5 . ' R+3+5 . 5+8+9 . |
keysRHVel      : | 7 . . . ' 5 . . . ' 7 . 6 . ' 6 . 7 . |
```
Holds the marcato through beat 3, then closes with the chan-chan and an add9 voicing, the piano's version of the bandoneon's two stabs.

## 11. latin-pop

```pattern
style: latin-pop
card: Latin/Keys/latin-pop
genre: Latin
subgenre: latin-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 40..84
keysLH[unison+12] : | R+8 ~ . . ' . . . . ' R+8 ~ . . ' . . . . |
keysLHVel      : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad]  : | R+3+5 . . . ' . . R+3+5 . ' R+3+5 . . . ' . . R+3+5 . |
keysRHVel      : | 6 . . . ' . . 5 . ' 6 . . . ' . . 5 . |
```
Latin pop keys are a pop comp with a Latin accent: octaves on 1 and 3, triads on the downbeats and the "and" of 2 and 4, and a pad underneath. The piano or synth pad is a texture layer; the guitar and the percussion carry the Latin identity.

## 11. latin-pop

```pattern
style: latin-pop
card: Latin/Keys/latin-pop
genre: Latin
subgenre: latin-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 40..84
keysLH[unison+12] : | R+8 ~ . . ' . . . . ' R+8 ~ . . ' . . . . |
keysLHVel      : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad]  : | R+3+5 . . . ' . . R+3+5 . ' R+3+5 . . . ' R+3+5 . . . |
keysRHVel      : | 6 . . . ' . . 5 . ' 6 . . . ' 5 . . . |
```
Varies verseCell1 in 2 steps: the last chord moves from the "and" of 4 to beat 4, landing with the bass octave.

## 11. latin-pop

```pattern
style: latin-pop
card: Latin/Keys/latin-pop
genre: Latin
subgenre: latin-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 40..84
keysLH[unison+12] : | R+8 ~ . . ' . . . . ' . . 5+8 . ' . . . . |
keysLHVel      : | 7 . . . ' . . . . ' . . 6 . ' . . . . |
keysRH[triad]  : | R+3+5 . . . ' R+3+5 . R+3+5 . ' R+3+5 . . . ' R+3+5 . 5+8+9 . |
keysRHVel      : | 6 . . . ' 5 . 5 . ' 6 . . . ' 5 . 6 . |
```
Keeps the comp through beat 2, then pushes four chords and a fifth octave across beats 3 and 4 into the chorus.
