# Latin / Synth: Pattern Figures

Structure-only idiomatic synth figures for all eleven Latin styles. Real timing and velocity curves come from recorded performances where available (see `_datasets/`). Synth is a layer in this genre rather than the identity: a pad or brass substitute in salsa and mambo, a pad in son and bolero, a flute or organ line in cha-cha-cha and cumbia, a brass answer in merengue, a pad under the requinto in bachata, the dembow stab in reggaeton, a bandoneon substitute in tango, and a pluck hook in latin-pop.

## 1. salsa

```pattern
style: salsa
card: Latin/Synth/salsa
genre: Latin
subgenre: salsa
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 180-200
register: MIDI 52..88
synth[triad]   : | R+3+5 ~ ~ ~ ' . . R+3+5 ~ ' R+3+5 ~ ~ ~ ' . . . . |
synthVel       : | 5 . . . ' . . 6 . ' 6 . . . ' . . . . |
```
The salsa synth is a brass or pad layer, not a lead: sustained triads on beat 1 and beat 3 with a stab on the "and" of 2, all mid-register so the piano montuno and the horns keep their space. It doubles the arrangement, not the melody.

## 1. salsa

```pattern
style: salsa
card: Latin/Synth/salsa
genre: Latin
subgenre: salsa
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 180-200
register: MIDI 52..88
synth[triad]   : | R+3+5 ~ ~ ~ ' . . R+3+5 ~ ' R+3+5 ~ ~ ~ ' . . R+3+5 . |
synthVel       : | 5 . . . ' . . 6 . ' 6 . . . ' . . 7 . |
```
Varies verseCell1 in 1 step: adds a stab on the "and" of 4, the push into the next bar.

## 1. salsa

```pattern
style: salsa
card: Latin/Synth/salsa
genre: Latin
subgenre: salsa
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 180-200
register: MIDI 52..88
synth[triad]   : | R+3+5 ~ ~ ~ ' . . . . ' 5+8+9 ~ ~ ~ ' . . R+3+5 . |
synthVel       : | 5 . . . ' . . . . ' 6 . . . ' . . 7 . |
```
Holds the pad through beat 2, then moves to an add9 voicing on beat 3 and stabs on the "and" of 4 into the next section.

## 1. salsa

```pattern
style: salsa
card: Latin/Synth/salsa
genre: Latin
subgenre: salsa
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 180-196
progression: | Am | Dm | E7 | Am | F | Dm | E7 | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..88
synth[triad]   : | R+3+5 ~ ~ ~ ' . . R+3+5 ~ ' R+3+5 ~ ~ ~ ' . . . . | R+3+5 ~ ~ ~ ' . . R+3+5 ~ ' R+3+5 ~ ~ ~ ' . . . . | R+3+5 ~ ~ ~ ' . . R+3+5 ~ ' R+3+5 ~ ~ ~ ' R+3+5 . . . | R+3+5 ~ ~ ~ ' . . R+3+5 ~ ' R+3+5 ~ ~ ~ ' . R+3+5 . R+3+5 | R+3+5 ~ ~ ~ ' . . R+3+5 ~ ' R+3+5 ~ ~ ~ ' . . . . | R+3+5 ~ ~ ~ ' . . R+3+5 ~ ' R+3+5 ~ ~ ~ ' . . . . | R+3+5 ~ ~ ~ ' R+3+5 . R+3+5 ~ ' R+3+5 ~ ~ ~ ' . . . . | R+3+5 ~ ~ ~ ' . . R+3+5 ~ ' 5+8+9 ~ ~ ~ ' R+3+5 . R+3+5 . |
synthVel       : | 5 . . . ' . . 6 . ' 6 . . . ' . . . . | 5 . . . ' . . 6 . ' 6 . . . ' . . . . | 5 . . . ' . . 6 . ' 6 . . . ' 6 . . . | 5 . . . ' . . 6 . ' 6 . . . ' . 6 . 7 | 5 . . . ' . . 6 . ' 6 . . . ' . . . . | 5 . . . ' . . 6 . ' 6 . . . ' . . . . | 5 . . . ' 6 . 6 . ' 6 . . . ' . . . . | 5 . . . ' . . 6 . ' 7 . . . ' 6 . 7 . |```
Bars 1, 2, 5 and 6 hold the pad. Bar 3 adds a stab on beat 4 (1 step), bar 4 adds a stab on the "e" of 4 and one on the "a" of 4 (2 steps), bar 7 adds a stab on beat 2 (1 step), and bar 8 lifts to an add9 voicing on beat 3 and stabs on beat 4 and the "and" of 4. The pad stays under the piano montuno throughout.

## 1. salsa

```pattern
style: salsa
card: Latin/Synth/salsa
genre: Latin
subgenre: salsa
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 184-200
progression: | Am | F | C | G | Am | F | E7 | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..88
synth[triad]   : | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ R+3+5 | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ R+3+5 | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ R+3+5 R+3+5 | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 R+3+5 . 5+8+9 | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ R+3+5 | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ R+3+5 | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ 5+8+9 R+3+5 | R+3+5 ~ ~ ~ ' 5+8+9 ~ ~ ~ ' R+3+5 ~ ~ ~ ' 5+8+9 R+3+5 R+3+5 5+8+9 |
synthVel       : | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . 7 | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . 7 | 7 . . . ' 6 . . . ' 7 . . . ' 6 . 6 7 | 7 . . . ' 6 . . . ' 7 . . . ' 6 6 . 7 | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . 7 | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . 7 | 7 . . . ' 6 . . . ' 7 . . . ' 6 . 6 7 | 8 . . . ' 7 . . . ' 8 . . . ' 7 7 8 8 |```
The coro pad hits every beat, holds through each beat and restates on the next, with the "and" of 4 as an extra stab and an add9 in the top voice. Bar 3 adds the "and" of 4, bar 4 replaces the last hold with two stabs, bar 7 moves the add9 to the "and" of 4, and bar 8 climbs to the top voicing. It lifts over verse8 with five attacks per bar instead of three and higher velocities.

## 2. son-montuno

```pattern
style: son-montuno
card: Latin/Synth/son-montuno
genre: Latin
subgenre: son-montuno
part: verseCell1
same_as: Electronic/Synth/techno
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-116
register: MIDI 52..84
synth[open5]   : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel       : | 6 . . . ' . . . . ' 6 . . . ' . . . . |```
Son is a song form, so the synth is a pad: an open fifth on beat 1 and beat 3, each held for a whole beat, with no rhythm inside the bar. It fills the midrange under the voice and leaves the guajeo to the piano or tres. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

## 2. son-montuno

```pattern
style: son-montuno
card: Latin/Synth/son-montuno
genre: Latin
subgenre: son-montuno
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-116
register: MIDI 52..84
synth[open5]   : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel       : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the second pad moves to a fifth octave, the lift into the montuno.

## 2. son-montuno

```pattern
style: son-montuno
card: Latin/Synth/son-montuno
genre: Latin
subgenre: son-montuno
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-116
register: MIDI 52..84
synth[open5]   : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' . . 5+8 ~ ' ~ ~ ~ ~ |
synthVel       : | 6 . . . ' . . . . ' . . 6 . ' . . . . |
```
Holds the first half, then moves the pad to the fifth octave on the "and" of 3 and holds it to the barline, a slow turnaround that does not add rhythm.

## 3. cha-cha-cha

```pattern
style: cha-cha-cha
card: Latin/Synth/cha-cha-cha
genre: Latin
subgenre: cha-cha-cha
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 52..84
synth[mono]    : | R . 3 . ' 5 . 3 . ' 5 . 3 . ' 5 . R . |
synthVel       : | 6 . 5 . ' 5 . 5 . ' 6 . 5 . ' 5 . 5 . |
```
The cha-cha synth is a single-line flute or organ substitute: an 8th-note line that walks root, third, fifth, third under the melody. One note at a time, so the lane is mono, and it stays out of the octave where the flute or violin is playing.

## 3. cha-cha-cha

```pattern
style: cha-cha-cha
card: Latin/Synth/cha-cha-cha
genre: Latin
subgenre: cha-cha-cha
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 52..84
synth[mono]    : | R . 3 . ' 5 . 3 . ' 5 . 3 . ' 5 . 3 . |
synthVel       : | 6 . 5 . ' 5 . 5 . ' 6 . 5 . ' 5 . 5 . |
```
Varies verseCell1 in 1 step: the last note becomes the third, so the line closes open into the next bar.

## 3. cha-cha-cha

```pattern
style: cha-cha-cha
card: Latin/Synth/cha-cha-cha
genre: Latin
subgenre: cha-cha-cha
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 52..84
synth[mono]    : | R . 3 . ' 5 . 3 . ' 5 . 6 . ' b7 . A . |
synthVel       : | 6 . 5 . ' 5 . 5 . ' 6 . 5 . ' 5 . 6 . |
```
Keeps the line through beat 2, then walks 5, 6, b7, A across beats 3 and 4, the same turnaround the bass plays.

## 4. mambo

```pattern
style: mambo
card: Latin/Synth/mambo
genre: Latin
subgenre: mambo
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 176-196
register: MIDI 52..88
synth[triad]   : | R+3+5 . R+3+5 . ' R+3+5 . . . ' R+3+5 . R+3+5 . ' R+3+5 . . . |
synthVel       : | 7 . 6 . ' 7 . . . ' 7 . 6 . ' 7 . . . |
```
The mambo synth is a brass substitute: short triads on 1, the "and" of 1, beat 2, 3, the "and" of 3 and beat 4, all barred to the bell and played as riffs rather than pads. It answers the coro in the gaps, like the horn section it replaces.

## 4. mambo

```pattern
style: mambo
card: Latin/Synth/mambo
genre: Latin
subgenre: mambo
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 176-196
register: MIDI 52..88
synth[triad]   : | R+3+5 . R+3+5 . ' R+3+5 . . . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . |
synthVel       : | 7 . 6 . ' 7 . . . ' 7 . 6 . ' 7 . 6 . |
```
Varies verseCell1 in 1 step: adds a stab on the "and" of 4 into the next bar.

## 4. mambo

```pattern
style: mambo
card: Latin/Synth/mambo
genre: Latin
subgenre: mambo
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 176-196
register: MIDI 52..88
synth[triad]   : | R+3+5 . 5+8+9 . ' R+3+5 . . . ' R+3+5 . 5+8+9 . ' R+3+5 . 5+8+9 . |
synthVel       : | 7 . 6 . ' 7 . . . ' 7 . 6 . ' 7 . 7 . |
```
Keeps the riff through beat 2, then alternates root triads with add9 voicings across beats 3 and 4 into the mambo break.

## 5. bolero

```pattern
style: bolero
card: Latin/Synth/bolero
genre: Latin
subgenre: bolero
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 62-76
register: MIDI 52..84
synth[open5]   : | R+5 ~ ~ ~ ~ ~ ' . . . . . . ' R+5 ~ ~ ~ ~ ~ ' . . . . . . |
synthVel       : | 5 . . . . . ' . . . . . . ' 5 . . . . . ' . . . . . . |
```
Bolero synth is a string or pad layer, not an arpeggio: an open fifth on beat 1 and beat 3, each held for a whole beat, on a triplet grid so the pad breathes with the guitar's triplet arpeggio. Nothing rhythmic, nothing bright.

## 5. bolero

```pattern
style: bolero
card: Latin/Synth/bolero
genre: Latin
subgenre: bolero
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 62-76
register: MIDI 52..84
synth[open5]   : | R+5 ~ ~ ~ ~ ~ ' . . . . . . ' R+5 ~ ~ ~ ~ ~ ' . . 5+9 . . . |
synthVel       : | 5 . . . . . ' . . . . . . ' 5 . . . . . ' . . 4 . . . |
```
Varies verseCell1 in 1 step: adds a soft ninth on the last triplet of beat 4, the only movement in the pad.

## 5. bolero

```pattern
style: bolero
card: Latin/Synth/bolero
genre: Latin
subgenre: bolero
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 62-76
register: MIDI 52..84
synth[open5]   : | R+5 ~ ~ ~ ~ ~ ' . . . . . . ' 5+8 ~ ~ ~ ~ ~ ' . . . . 5+A . |
synthVel       : | 5 . . . . . ' . . . . . . ' 5 . . . . . ' . . . . 5 . |
```
Holds the first half, then moves to a fifth octave on beat 3 and a single chromatic A on the last triplet into the next section.

## 6. cumbia

```pattern
style: cumbia
card: Latin/Synth/cumbia
genre: Latin
subgenre: cumbia
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 88-108
register: MIDI 52..84
synth[mono]    : | R ~ 5 . ' 3 . R . |
synthVel       : | 6 . 5 . ' 5 . 5 . |
```
Cumbia synth is the melody substitute for the accordion or organ: a single line, root held into the first beat, fifth on the "and" of 1, third on beat 2, root on the "and" of 2. One note at a time, so mono.

## 6. cumbia

```pattern
style: cumbia
card: Latin/Synth/cumbia
genre: Latin
subgenre: cumbia
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 88-108
register: MIDI 52..84
synth[mono]    : | R ~ 5 . ' 3 . 5 . |
synthVel       : | 6 . 5 . ' 5 . 5 . |
```
Varies verseCell1 in 1 step: the closing note becomes the fifth, so the phrase hangs and leads back.

## 6. cumbia

```pattern
style: cumbia
card: Latin/Synth/cumbia
genre: Latin
subgenre: cumbia
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 88-108
register: MIDI 52..84
synth[mono]    : | R ~ 5 . ' 6 b7 A . |
synthVel       : | 6 . 5 . ' 5 5 6 . |
```
Holds the root through beat 1, then walks 5, 6, b7, A inside beat 2 into the next section.

## 7. merengue

```pattern
style: merengue
card: Latin/Synth/merengue
genre: Latin
subgenre: merengue
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-160
register: MIDI 52..88
synth[triad]   : | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . |
synthVel       : | 7 . 5 . ' 7 . 5 . |
```
Merengue synth is a brass or accordion substitute: short triads on the beat and the "and" of each beat, 8th-note rhythm, nothing sustained. It answers the vocal in two-bar riffs and then gets out of the way of the guira.

## 7. merengue

```pattern
style: merengue
card: Latin/Synth/merengue
genre: Latin
subgenre: merengue
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-160
register: MIDI 52..88
synth[triad]   : | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 R+3+5 |
synthVel       : | 7 . 5 . ' 7 . 5 5 |
```
Varies verseCell1 in 1 step: adds a stab on the "a" of 2, the pickup into the jaleo.

## 7. merengue

```pattern
style: merengue
card: Latin/Synth/merengue
genre: Latin
subgenre: merengue
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-160
register: MIDI 52..88
synth[triad]   : | R+3+5 . 5+8+9 . ' R+3+5 5+8+9 R+3+5 5+8+9 |
synthVel       : | 7 . 5 . ' 7 5 5 6 |
```
Keeps the riff through beat 1, then alternates root triads with add9 voicings through beat 2 into the next section.

## 8. bachata

```pattern
style: bachata
card: Latin/Synth/bachata
genre: Latin
subgenre: bachata
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-136
register: MIDI 52..84
synth[open5]   : | R+5 ~ ~ ~ ' ~ ~ . . ' R+5 ~ ~ ~ ' ~ ~ . . |
synthVel       : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
Bachata synth is a pad or string layer under the requinto: an open fifth on beat 1 and beat 3, held through the half bar, with no rhythm of its own. It widens the guitar without taking its register.

## 8. bachata

```pattern
style: bachata
card: Latin/Synth/bachata
genre: Latin
subgenre: bachata
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-136
register: MIDI 52..84
synth[open5]   : | R+5 ~ ~ ~ ' ~ ~ R+5 ~ ' R+5 ~ ~ ~ ' ~ ~ . . |
synthVel       : | 5 . . . ' . . 4 . ' 5 . . . ' . . . . |
```
Varies verseCell1 in 1 step: adds a soft pad restatement on the "and" of 2, which the majao keeps.

## 8. bachata

```pattern
style: bachata
card: Latin/Synth/bachata
genre: Latin
subgenre: bachata
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-136
register: MIDI 52..84
synth[open5]   : | R+5 ~ ~ ~ ' ~ ~ . . ' . . 5+8 ~ ' ~ ~ R+5 ~ |
synthVel       : | 5 . . . ' . . . . ' . . 5 . ' . . 5 . |
```
Holds the first half, then moves to the fifth octave on the "and" of 3, returns to the fifth on beat 4 and holds into the majao.

## 9. reggaeton

```pattern
style: reggaeton
card: Latin/Synth/reggaeton
genre: Latin
subgenre: reggaeton
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-98
register: MIDI 52..84
synth[triad]   : | . . . R+3+5 ' . . R+3+5 . ' . . . R+3+5 ' . . R+3+5 . |
synthVel       : | . . . 7 ' . . 6 . ' . . . 7 ' . . 6 . |
```
Reggaeton synth is the dembow stab: a short triad on the four snare positions (the "a" of 1, the "and" of 2, the "a" of 3, the "and" of 4), identical every bar. It is a percussion layer, so the envelope is short and the voicing narrow.

## 9. reggaeton

```pattern
style: reggaeton
card: Latin/Synth/reggaeton
genre: Latin
subgenre: reggaeton
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-98
register: MIDI 52..84
synth[triad]   : | . . . R+3+5 ' . . R+3+5 . ' . . . R+3+5 ' . . R+3+5 R+3+5 |
synthVel       : | . . . 7 ' . . 6 . ' . . . 7 ' . . 6 5 |
```
Varies verseCell1 in 1 step: adds a soft stab on the "a" of 4 into the next bar.

## 9. reggaeton

```pattern
style: reggaeton
card: Latin/Synth/reggaeton
genre: Latin
subgenre: reggaeton
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-98
register: MIDI 52..84
synth[triad]   : | . . . R+3+5 ' . . R+3+5 . ' . . . R+3+5 ' . . 5+8+9 R+3+5 |
synthVel       : | . . . 7 ' . . 6 . ' . . . 7 ' . . 7 6 |
```
Keeps the four stabs to the "a" of 3, then closes with an add9 on the "and" of 4 and a soft stab on the "a" of 4 before the drop.

## 10. tango

```pattern
style: tango
card: Latin/Synth/tango
genre: Latin
subgenre: tango
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 52..84
synth[mono]    : | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' b7 . A . |
synthVel       : | 7 . . . ' . . . . ' 7 . . . ' 6 . 6 . |
```
The tango synth stands in for the bandoneon: a single line, root held through beat 1, fifth through beat 3, the flat seventh on beat 4 and a chromatic A on the "and" of 4. One note at a time, and the line is shaped by the marcato rather than by a rhythm.

## 10. tango

```pattern
style: tango
card: Latin/Synth/tango
genre: Latin
subgenre: tango
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 52..84
synth[mono]    : | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' b7 . R . |
synthVel       : | 7 . . . ' . . . . ' 7 . . . ' 6 . 6 . |
```
Varies verseCell1 in 1 step: the last note returns to the root instead of the chromatic A, closing the phrase on the tonic.

## 10. tango

```pattern
style: tango
card: Latin/Synth/tango
genre: Latin
subgenre: tango
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 52..84
synth[mono]    : | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' b7 9 A . |
synthVel       : | 7 . . . ' . . . . ' 7 . . . ' 6 5 6 . |
```
Holds the marcato through beat 3, then bends the line up through the flat seventh, the ninth and a chromatic A on the last two 8ths, the bandoneon's version of an arrastre.

## 11. latin-pop

```pattern
style: latin-pop
card: Latin/Synth/latin-pop
genre: Latin
subgenre: latin-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 52..84
synth[mono]    : | R . 3 . ' 5 . 3 . ' R . 5 . ' 3 . 5 . |
synthVel       : | 7 . 5 . ' 5 . 5 . ' 7 . 5 . ' 5 . 5 . |
```
Latin pop synth is a pluck hook or a lead line: an 8th-note figure that walks root, third, fifth, third, one note at a time, doubled by the guitar in the chorus. It is the hook, so it is written to be sung, not to fill.

## 11. latin-pop

```pattern
style: latin-pop
card: Latin/Synth/latin-pop
genre: Latin
subgenre: latin-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 52..84
synth[mono]    : | R . 3 . ' 5 . 3 . ' R . 5 . ' 3 . R . |
synthVel       : | 7 . 5 . ' 5 . 5 . ' 7 . 5 . ' 5 . 5 . |
```
Varies verseCell1 in 1 step: the last note returns to the root, closing the hook before the chorus.

## 11. latin-pop

```pattern
style: latin-pop
card: Latin/Synth/latin-pop
genre: Latin
subgenre: latin-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 52..84
synth[mono]    : | R . 3 . ' 5 . 3 . ' 6 . b7 . ' 7 . A . |
synthVel       : | 7 . 5 . ' 5 . 5 . ' 6 . 6 . ' 6 . 7 . |
```
Keeps the hook through beat 2, then walks 6, b7, 7, A across beats 3 and 4 into the chorus.
