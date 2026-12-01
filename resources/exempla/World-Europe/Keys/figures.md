# World-Europe / Keys: Pattern Figures

Structure-only idiomatic keyboard figures for all six World-Europe styles. In this genre the keys change instrument from style to style: nylon-string flamenco guitar comping in the two flamenco forms, accordion in musette, the klezmer accompaniment that sits around a clarinet, and the sparse guitar-and-voice backing of fado. Each block states which voice it is imitating. Real timing and velocity feel come from recorded performances; no dataset in the bank covers World-Europe/Keys (see `sources.md`).

## 1. flamenco-buleria (voice: nylon-string flamenco guitar)

```pattern
style: flamenco-buleria
card: World-Europe/Keys/flamenco-buleria
genre: World-Europe
subgenre: flamenco-buleria
part: verseCell1
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 96-132
register: MIDI 41..76
keysLH[mono]  : | R ~ . ' R ~ . ' 5 ~ . ' . . . |
keysLHVel     : | 8 . . ' 6 . . ' 7 . . ' . . . |
keysRH[triad] : | . R+3+5 . ' . R+3+5 . ' . R+3+5 . ' R+3+5 . R+3+5 |
keysRHVel     : | . 5 . ' . 6 . ' . 5 . ' 6 . 7 |
```
Guitar comping, thumb and fingers on one keyboard. The left hand is the thumb: root on counts 12 and 3, fifth on count 6. The right hand is the rasgueo: a three-note strum on the eighths between the accents (steps 2, 5, 8, 10 and 12) so the compas never stops.

```pattern
style: flamenco-buleria
card: World-Europe/Keys/flamenco-buleria
genre: World-Europe
subgenre: flamenco-buleria
part: verseCell2
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 96-132
register: MIDI 41..76
keysLH[mono]  : | R ~ . ' R ~ . ' 5 . R ' . . . |
keysLHVel     : | 8 . . ' 6 . . ' 7 . 6 ' . . . |
keysRH[triad] : | . R+3+5 . ' . R+3+5 . ' . R+3+5 . ' R+3+5 R+3+5 R+3+5 |
keysRHVel     : | . 5 . ' . 6 . ' . 5 . ' 6 5 7 |
```
Varies verseCell1 in 2 steps: the thumb repeats the root on count 8 (step 9) and the fingers add a strum on count 10 (step 11).

```pattern
style: flamenco-buleria
card: World-Europe/Keys/flamenco-buleria
genre: World-Europe
subgenre: flamenco-buleria
part: turnaround
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 96-132
register: MIDI 41..76
keysLH[mono]  : | R ~ . ' R ~ . ' 5 . b7 ' . A . |
keysLHVel     : | 8 . . ' 6 . . ' 7 . 6 ' . 6 . |
keysRH[triad] : | . R+3+5 . ' . R+3+5 . ' R+3+5 ~ . ' R+3+5 ~ . |
keysRHVel     : | . 5 . ' . 6 . ' 6 . . ' 6 . . |
```
Keeps the thumb and rasgueo in counts 12 and 3, then turns in the last two counts: thumb on fifth, b7 and the chromatic approach, with a strum on count 6 and count 9.

```pattern
style: flamenco-buleria
card: World-Europe/Keys/flamenco-buleria
genre: World-Europe
subgenre: flamenco-buleria
part: verse8
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 96-132
progression: | Am | G | F | E | Am | G | F | E |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 41..76
keysLH[mono]  : | R ~ . ' R ~ . ' 5 ~ . ' . . . | R ~ . ' R ~ . ' 5 ~ . ' . . . | R ~ . ' R ~ . ' 5 . R ' . . . | R ~ . ' R ~ . ' 5 ~ . ' . . . | R ~ . ' R ~ . ' 5 ~ . ' . . . | R ~ . ' R ~ . ' 5 ~ . ' . . . | R ~ . ' R ~ . ' 5 ~ . ' . . . | R ~ . ' R ~ . ' 5 . b7 ' . A . |
keysLHVel     : | 8 . . ' 6 . . ' 7 . . ' . . . | 8 . . ' 6 . . ' 7 . . ' . . . | 8 . . ' 6 . . ' 7 . 6 ' . . . | 8 . . ' 6 . . ' 7 . . ' . . . | 8 . . ' 6 . . ' 7 . . ' . . . | 8 . . ' 6 . . ' 7 . . ' . . . | 8 . . ' 6 . . ' 7 . . ' . . . | 8 . . ' 6 . . ' 7 . 6 ' . 6 . |
keysRH[triad] : | . R+3+5 . ' . R+3+5 . ' . R+3+5 . ' R+3+5 . R+3+5 | . R+3+5 . ' . R+3+5 . ' . R+3+5 . ' R+3+5 . R+3+5 | . R+3+5 . ' . R+3+5 . ' . R+3+5 . ' R+3+5 . R+3+5 | . R+3+5 . ' . R+3+5 . ' . R+3+5 . ' R+3+5 R+3+5 . | . R+3+5 . ' . R+3+5 . ' . R+3+5 . ' R+3+5 . R+3+5 | . R+3+5 . ' . R+3+5 . ' . R+3+5 . ' R+3+5 . R+3+5 | . R+3+5 . ' . R+3+5 R+3+5 ' . R+3+5 . ' R+3+5 . R+3+5 | . R+3+5 . ' . R+3+5 . ' R+3+5 R+3+5 R+3+5 ' R+3+5 R+3+5 . |
keysRHVel     : | . 5 . ' . 6 . ' . 5 . ' 6 . 7 | . 5 . ' . 6 . ' . 5 . ' 6 . 7 | . 5 . ' . 6 . ' . 5 . ' 6 . 7 | . 5 . ' . 6 . ' . 5 . ' 6 5 . | . 5 . ' . 6 . ' . 5 . ' 6 . 7 | . 5 . ' . 6 . ' . 5 . ' 6 . 7 | . 5 . ' . 6 5 ' . 5 . ' 6 . 7 | . 5 . ' . 6 . ' 7 6 5 ' 6 7 . |```
Bars 1, 2, 5 and 6 hold the compas. Bar 3 repeats the thumb root on count 8 (step 9, one step). Bar 4 adds a strum on count 10 (step 11) and drops the strum on count 11 (step 12), two steps inside the last group. Bar 7 adds a strum on count 5 (step 6, one step). Bar 8 is the llamada: thumb on fifth, b7 and the approach, and a five-strum rasgueo across counts 6 to 10.

```pattern
style: flamenco-buleria
card: World-Europe/Keys/flamenco-buleria
genre: World-Europe
subgenre: flamenco-buleria
part: chorus8
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 96-132
progression: | F | G | Am | E7 | F | G | Am | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 41..76
keysLH[mono]  : | R ~ . ' R ~ . ' 8 ~ . ' . . . | R ~ . ' R ~ . ' 8 ~ . ' . . . | R ~ . ' R ~ . ' 8 ~ . ' . . . | R ~ . ' R ~ . ' 8 ~ . ' . . . | R ~ . ' R ~ . ' 8 ~ . ' . . . | R ~ . ' R ~ . ' 8 ~ . ' . . . | R ~ . ' R ~ . ' 8 . R ' . . . | R ~ . ' R ~ . ' 8 . b7 ' . A . |
keysLHVel     : | 9 . . ' 7 . . ' 8 . . ' . . . | 9 . . ' 7 . . ' 8 . . ' . . . | 9 . . ' 7 . . ' 8 . . ' . . . | 9 . . ' 7 . . ' 8 . . ' . . . | 9 . . ' 7 . . ' 8 . . ' . . . | 9 . . ' 7 . . ' 8 . . ' . . . | 9 . . ' 7 . . ' 8 . 8 ' . . . | 9 . . ' 7 . . ' 8 . 8 ' . 8 . |
keysRH[triad] : | . R+3+5 . ' . R+3+5 . ' . R+3+5 . ' R+3+5 . R+3+5 | . R+3+5 . ' . R+3+5 . ' . R+3+5 . ' R+3+5 . R+3+5 | . R+3+5 . ' . R+3+5 . ' . R+3+5 R+3+5 ' R+3+5 . R+3+5 | . R+3+5 . ' . R+3+5 . ' . R+3+5 . ' R+3+5 R+3+5 . | . R+3+5 . ' . R+3+5 . ' . R+3+5 . ' R+3+5 . R+3+5 | . R+3+5 . ' . R+3+5 . ' . R+3+5 . ' R+3+5 . R+3+5 | . R+3+5 . ' . R+3+5 . ' . R+3+5 . ' R+3+5 . R+3+5 | . R+3+5 . ' . R+3+5 . ' R+3+5 R+3+5 R+3+5 ' R+3+5 R+3+5 . |
keysRHVel     : | . 7 . ' . 8 . ' . 8 . ' 7 . 8 | . 7 . ' . 8 . ' . 8 . ' 7 . 8 | . 7 . ' . 8 . ' . 8 7 ' 7 . 8 | . 7 . ' . 8 . ' . 8 . ' 7 8 . | . 7 . ' . 8 . ' . 8 . ' 7 . 8 | . 7 . ' . 8 . ' . 8 . ' 7 . 8 | . 7 . ' . 8 . ' . 8 . ' 7 . 8 | . 7 . ' . 8 . ' 9 8 7 ' 8 8 . |```
Chorus lifts over verse8 with the thumb on the octave instead of the fifth and every strum two steps louder. Bar 3 adds a strum on count 8 (1 step), bar 4 moves the last strum one step earlier (counts 10 and 11 change, 2 steps), bar 7 repeats the thumb root on count 8 (1 step), and bar 8 plays the full llamada with five strums across counts 6 to 10.

## 2. flamenco-rumba (voice: rumba flamenca guitar)

```pattern
style: flamenco-rumba
card: World-Europe/Keys/flamenco-rumba
genre: World-Europe
subgenre: flamenco-rumba
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-118
register: MIDI 40..79
keysLH[mono]  : | R ~ . . ' . . . . ' R ~ . . ' . . . . |
keysLHVel     : | 8 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad] : | . . . . ' R+3+5 . R+3+5 . ' . . . . ' R+3+5 . R+3+5 . |
keysRHVel     : | . . . . ' 6 . 5 . ' . . . . ' 6 . 5 . |
```
Rumba guitar, not a 12-count compas. Thumb root on 1 and 3; the fingers strum on 2 and 4 with an upstroke on the 'and' of each (steps 5, 7, 13, 15). The pattern is a straight 4/4 strum with no displaced accents.

```pattern
style: flamenco-rumba
card: World-Europe/Keys/flamenco-rumba
genre: World-Europe
subgenre: flamenco-rumba
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-118
register: MIDI 40..79
keysLH[mono]  : | R ~ . . ' . . . . ' R ~ . . ' 5 ~ . . |
keysLHVel     : | 8 . . . ' . . . . ' 7 . . . ' 6 . . . |
keysRH[triad] : | . . . . ' R+3+5 . R+3+5 . ' . . R+3+5 . ' R+3+5 . R+3+5 . |
keysRHVel     : | . . . . ' 6 . 5 . ' . . 5 . ' 6 . 5 . |
```
Varies verseCell1 in 2 steps: the thumb adds the fifth on beat 4 (step 13) and the fingers add a strum on the 'and' of 3 (step 11).

```pattern
style: flamenco-rumba
card: World-Europe/Keys/flamenco-rumba
genre: World-Europe
subgenre: flamenco-rumba
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-118
register: MIDI 40..79
keysLH[mono]  : | R ~ . . ' . . . . ' R ~ . . ' b7 . A . |
keysLHVel     : | 8 . . . ' . . . . ' 7 . . . ' 6 . 5 . |
keysRH[triad] : | . . . . ' R+3+5 . R+3+5 . ' . . R+3+5 . ' . R+3+5 . . |
keysRHVel     : | . . . . ' 6 . 5 . ' . . 6 . ' . 5 . . |
```
Keeps the strum in beats 1 and 2, then the thumb walks b7 and the chromatic approach across beats 3 and 4 under two closing strums.

## 3. musette-waltz (voice: French musette accordion)

```pattern
style: musette-waltz
card: World-Europe/Keys/musette-waltz
genre: World-Europe
subgenre: musette-waltz
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 168-204
register: MIDI 43..84
keysLH[mono]  : | R ~ . . ' 5 ~ . . ' 5 ~ . . |
keysLHVel     : | 8 . . . ' 5 . . . ' 5 . . . |
keysRH[triad] : | . . . . ' R+3+5 ~ . . ' R+3+5 ~ . . |
keysRHVel     : | . . . . ' 6 . . . ' 6 . . . |
```
Accordion, not guitar. Left hand on the bass buttons: root on beat 1, fifth on beats 2 and 3. Right hand on the 'pah-pah' chords, one per beat 2 and 3. The register is the musette's bright middle; the third of each chord is what makes the sour-sweet musette sound.

```pattern
style: musette-waltz
card: World-Europe/Keys/musette-waltz
genre: World-Europe
subgenre: musette-waltz
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 168-204
register: MIDI 43..84
keysLH[mono]  : | R ~ . . ' 5 ~ . . ' 5 . 8 . |
keysLHVel     : | 8 . . . ' 5 . . . ' 5 . 5 . |
keysRH[triad] : | . . . . ' R+3+5 ~ . . ' R+3+5 . R+3+5 . |
keysRHVel     : | . . . . ' 6 . . . ' 6 . 5 . |
```
Varies verseCell1 in 2 notes on one step: an octave lift in the left hand and a third 'pah' chord, both on the 'and' of 3, push into the next bar.

```pattern
style: musette-waltz
card: World-Europe/Keys/musette-waltz
genre: World-Europe
subgenre: musette-waltz
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 168-204
register: MIDI 43..84
keysLH[mono]  : | R ~ . . ' 5 ~ . . ' 5 b7 A . |
keysLHVel     : | 8 . . . ' 5 . . . ' 5 5 5 . |
keysRH[triad] : | . . . . ' R+3+5 ~ . . ' R+3+5 . R+3+5 . |
keysRHVel     : | . . . . ' 6 . . . ' 6 . 6 . |
```
Keeps the oom-pah-pah in beat 1 and the first half of beat 2, then turns with b7, the chromatic approach and a closing chord across the last two beats.

## 4. klezmer-freylekhs (voice: accompaniment around a clarinet)

```pattern
style: klezmer-freylekhs
card: World-Europe/Keys/klezmer-freylekhs
genre: World-Europe
subgenre: klezmer-freylekhs
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 45..84
keysLH[mono]  : | R ~ . . ' . . . . ' R ~ . . ' . . . . |
keysLHVel     : | 8 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad] : | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . |
keysRHVel     : | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . |
```
The klezmer accompaniment voice: left hand on the roots at 1 and 3 (the tuba or bass role), right hand on the offbeat 'tsum' chords at the 'and' of every beat (steps 3, 7, 11, 15). The chords sit in the clarinet's register without playing the melody, which is how a piano or accordion fills the space a clarinet leaves.

```pattern
style: klezmer-freylekhs
card: World-Europe/Keys/klezmer-freylekhs
genre: World-Europe
subgenre: klezmer-freylekhs
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 45..84
keysLH[mono]  : | R ~ . . ' . . 5 . ' R ~ . . ' . . . . |
keysLHVel     : | 8 . . . ' . . 6 . ' 7 . . . ' . . . . |
keysRH[triad] : | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' R+3+5 . R+3+5 . |
keysRHVel     : | . . 6 . ' . . 5 . ' . . 6 . ' 5 . 5 . |
```
Varies verseCell1 in 2 steps: the left hand answers with the fifth on the 'and' of 2 (step 7) and the right hand doubles the offbeat on the 'and' of 4 (step 13).

```pattern
style: klezmer-freylekhs
card: World-Europe/Keys/klezmer-freylekhs
genre: World-Europe
subgenre: klezmer-freylekhs
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 45..84
keysLH[mono]  : | R ~ . . ' . . . . ' R . b7 . ' 5 . A . |
keysLHVel     : | 8 . . . ' . . . . ' 7 . 6 . ' 6 . 5 . |
keysRH[triad] : | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . R+3+5 . . |
keysRHVel     : | . . 6 . ' . . 5 . ' . . 6 . ' . 5 . . |
```
Holds the roots and offbeat chords through beat 2, then the left hand walks b7, fifth and the approach across beats 3 and 4 while the right hand closes with one strum.

## 5. fado (voice: sparse guitar and voice support)

```pattern
style: fado
card: World-Europe/Keys/fado
genre: World-Europe
subgenre: fado
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-84
register: MIDI 40..79
keysLH[mono]  : | R ~ . . ' . . . . ' . . . . ' . . . . |
keysLHVel     : | 6 . . . ' . . . . ' . . . . ' . . . . |
keysRH[triad] : | . . . . ' R+3+5 ~ . . ' . . . . ' R+3+5 ~ . . |
keysRHVel     : | . . . . ' 5 . . . ' . . . . ' 4 . . . |
```
Fado keys imitate the viola, not a piano comp: one root in the left hand at the top of the bar and two quiet chords in the right hand on beats 2 and 4. The voice is the melody and the guitarra portuguesa is the ornament; the keys are the floor they stand on.

```pattern
style: fado
card: World-Europe/Keys/fado
genre: World-Europe
subgenre: fado
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-84
register: MIDI 40..79
keysLH[mono]  : | R ~ . . ' . . . . ' 5 ~ . . ' . . . . |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[triad] : | . . . . ' R+3+5 ~ . . ' . . R+3+5 . ' R+3+5 ~ . . |
keysRHVel     : | . . . . ' 5 . . . ' . . 4 . ' 4 . . . |
```
Varies verseCell1 in 2 steps: the left hand moves to the fifth on beat 3 (step 9) and the right hand adds a soft chord on the 'and' of 3 (step 11).

```pattern
style: fado
card: World-Europe/Keys/fado
genre: World-Europe
subgenre: fado
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-84
register: MIDI 40..79
keysLH[mono]  : | R ~ . . ' . . . . ' b7 ~ . . ' 6 . A . |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' 4 . 4 . |
keysRH[triad] : | . . . . ' R+3+5 ~ . . ' R+3+5 ~ . . ' R+3+5 ~ . . |
keysRHVel     : | . . . . ' 5 . . . ' 4 . . . ' 4 . . . |
```
Keeps the root and first chord, then the left hand descends b7, 6 and the chromatic approach under three quiet chords in beats 2 to 4.

## 6. tarantella (voice: organetto and dance-band keys)

```pattern
style: tarantella
card: World-Europe/Keys/tarantella
genre: World-Europe
subgenre: tarantella
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 152-184
register: MIDI 43..84
keysLH[mono]  : | R ~ . . . . ' 5 ~ . . . . |
keysLHVel     : | 8 . . . . . ' 6 . . . . . |
keysRH[triad] : | . . R+3+5 . . . ' . . R+3+5 . . . |
keysRHVel     : | . . 6 . . . ' . . 6 . . . |
```
Organetto comping in 6/8: left hand root on the first dotted-quarter (step 1) and fifth on the second (step 7); right hand chords on the last eighth of each group (steps 3 and 9), where the tambourine also accents.

```pattern
style: tarantella
card: World-Europe/Keys/tarantella
genre: World-Europe
subgenre: tarantella
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 152-184
register: MIDI 43..84
keysLH[mono]  : | R ~ . . R . ' 5 ~ . . . . |
keysLHVel     : | 8 . . . 6 . ' 6 . . . . . |
keysRH[triad] : | . . R+3+5 . R+3+5 . ' . . R+3+5 . R+3+5 . |
keysRHVel     : | . . 6 . 5 . ' . . 6 . 5 . |
```
Varies verseCell1 in 2 steps: a left-hand root and a right-hand chord on the fifth eighth (step 5), and a right-hand chord on the last eighth of the second group (step 11), answer the dance step.

```pattern
style: tarantella
card: World-Europe/Keys/tarantella
genre: World-Europe
subgenre: tarantella
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 152-184
register: MIDI 43..84
keysLH[mono]  : | R ~ . . . . ' 5 . 8 . A . |
keysLHVel     : | 8 . . . . . ' 6 . 6 . 5 . |
keysRH[triad] : | . . R+3+5 . . . ' . . R+3+5 . . . |
keysRHVel     : | . . 6 . . . ' . . 5 . . . |
```
Keeps the two-beat comp, then an octave lift and a chromatic approach in the last three eighths push into the next strain.

