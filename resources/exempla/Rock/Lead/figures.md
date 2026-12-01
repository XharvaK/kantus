# Rock / Lead: Pattern Figures

Structure-only idiomatic lead-guitar lines for all ten Rock styles. Degrees are relative to the key tonic, one note per attack; bends and vibrato are described in the cards and are not encoded as pitch motion. Real timing and velocity come from recordings (see `_datasets/`).

```pattern
style: classic-rock
card: Rock/Lead/classic-rock
genre: Rock
subgenre: classic-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
register: MIDI 55..84
degrees: key
lead      : | R ~ ~ ~ ' . b3 ~ . ' 4 ~ ~ . ' . 5 ~ ~ |
leadVel   : | 7 . . . ' . 6 . . ' 6 . . . ' . 6 . . |
```
Minor-pentatonic call: the tonic held across beat 1, a bent b3 on the 'e' of 2, a fourth on beat 3 and a fifth on the 'e' of 4, with the rests left for the vocal.

```pattern
style: classic-rock
card: Rock/Lead/classic-rock
genre: Rock
subgenre: classic-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
register: MIDI 55..84
degrees: key
lead      : | R ~ ~ ~ ' . b3 ~ . ' 4 ~ 5 ~ ' . 5 ~ ~ |
leadVel   : | 7 . . . ' . 6 . . ' 6 . 6 . ' . 5 . . |
```
Varies verseCell1 in 2 steps: walks from the fourth to the fifth on the 'and' of 3 and rings the fifth into the 'a', leaving the last beat open.

```pattern
style: classic-rock
card: Rock/Lead/classic-rock
genre: Rock
subgenre: classic-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
register: MIDI 55..84
degrees: key
lead      : | R ~ ~ ~ ' ~ ~ 5 ~ ' b3 ~ 4 ~ ' R ~ . . |
leadVel   : | 7 . . . ' . . 6 . ' 6 . 5 . ' 6 . . . |
```
Holds the tonic into beat 2, lifts to the fifth on the 'and' of 2, then descends b3, fourth, tonic across beats 3-4 as the classic turnaround.

```pattern
style: classic-rock
card: Rock/Lead/classic-rock
genre: Rock
subgenre: classic-rock
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-124
progression: | Em | C | G | D | Em | C | Am | B7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..84
degrees: key
lead      : | R ~ ~ ~ ' . 5 ~ . ' 8 ~ ~ . ' . 5 ~ ~ | R ~ ~ ~ ' . 5 ~ . ' 8 ~ ~ . ' . 5 ~ ~ | R ~ ~ ~ ' . 5 ~ . ' 8 ~ ~ . ' b3 ~ b7 ~ | R ~ ~ ~ ' . 5 ~ . ' 8 ~ ~ . ' . 5 4 ~ | R ~ ~ ~ ' . 5 ~ . ' 8 ~ ~ . ' . 5 ~ ~ | R ~ ~ ~ ' . 5 ~ . ' 8 ~ ~ . ' . 5 ~ ~ | R ~ ~ ~ ' . 5 ~ . ' 8 ~ ~ . ' . 4 8 ~ | 5 ~ 9 ~ ' 4 ~ 7 ~ ' 5 ~ 9 ~ ' 7 ~ 5 ~ |
leadVel   : | 7 . . . ' . 6 . . ' 6 . . . ' . 5 . . | 7 . . . ' . 6 . . ' 6 . . . ' . 5 . . | 7 . . . ' . 6 . . ' 6 . . . ' 7 . 6 . | 7 . . . ' . 6 . . ' 6 . . . ' . 5 5 . | 7 . . . ' . 6 . . ' 6 . . . ' . 5 . . | 7 . . . ' . 6 . . ' 6 . . . ' . 5 . . | 7 . . . ' . 6 . . ' 6 . . . ' . 5 6 . | 8 . 7 . ' 7 . 6 . ' 8 . 7 . ' 6 . 5 . |
```
Bars 1, 2, 5 and 6 use tonic, fifth and octave, which sit correctly over both Em and C. Bar 3 lands on the b3 (the root of G) on beat 4 and moves the 'and' of 4 to the b7 (the fifth of G), ringing the 'e' (3 steps). Bar 4 moves the 'and' of 4 from the fifth to the fourth (1 step). Bar 7 puts the fourth (the root of Am) on the 'e' of 4 and the octave on the 'and' (2 steps). Bar 8 avoids the b3 over B7 and plays fifth, ninth, fourth and seventh, a bigger fill than bar 4.

```pattern
style: classic-rock
card: Rock/Lead/classic-rock
genre: Rock
subgenre: classic-rock
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-124
progression: | G | D | Em | C | G | D | C | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..86
degrees: key
lead      : | R ~ 3 ~ ' 5 ~ 3 ~ ' R ~ . . ' 5 ~ R ~ | R ~ 3 ~ ' 5 ~ 3 ~ ' R ~ . . ' 5 ~ R ~ | R ~ 3 ~ ' 6 ~ 3 ~ ' R ~ . . ' 5 ~ R ~ | R ~ 3 ~ ' 5 ~ 3 ~ ' R ~ . . ' 5 ~ 6 ~ | R ~ 3 ~ ' 5 ~ 3 ~ ' R ~ . . ' 5 ~ R ~ | R ~ 3 ~ ' 5 ~ 3 ~ ' R ~ . . ' 5 ~ R ~ | R ~ 3 ~ ' 5 ~ 4 ~ ' R ~ . . ' 5 ~ R ~ | R ~ 2 ~ ' 3 ~ 5 ~ ' 3 ~ 2 ~ ' R ~ 5 ~ |
leadVel   : | 8 . 7 . ' 8 . 6 . ' 7 . . . ' 7 . 8 . | 8 . 7 . ' 8 . 6 . ' 7 . . . ' 7 . 8 . | 8 . 7 . ' 8 . 6 . ' 7 . . . ' 7 . 8 . | 8 . 7 . ' 8 . 6 . ' 7 . . . ' 7 . 8 . | 8 . 7 . ' 8 . 6 . ' 7 . . . ' 7 . 8 . | 8 . 7 . ' 8 . 6 . ' 7 . . . ' 7 . 8 . | 8 . 7 . ' 8 . 6 . ' 7 . . . ' 7 . 8 . | 8 . 7 . ' 8 . 7 . ' 8 . 7 . ' 8 . 9 . |
```
Chorus moves to G major pentatonic and a higher register. Bar 3 changes the fifth to the sixth (the root of Em) on beat 2 (1 step). Bar 4 moves the 'and' of 4 to the sixth (1 step). Bar 7 changes the third to the fourth (the root of C) on the 'and' of 2 (1 step). Bar 8 turns the whole bar into a tonic-second-third-fifth run and closes on the fifth, a bigger fill than bar 4.

```pattern
style: hard-rock
card: Rock/Lead/hard-rock
genre: Rock
subgenre: hard-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-144
register: MIDI 55..86
degrees: key
lead      : | R ~ b3 ~ ' 4 ~ b3 ~ ' R ~ . . ' 5 ~ b3 ~ |
leadVel   : | 8 . 7 . ' 7 . 6 . ' 7 . . . ' 8 . 7 . |
```
Aeolian minor-pentatonic riff lead: tonic and b3 traded in 8ths, a fourth on beat 3 and a fifth-b3 pair on beat 4, played with wide vibrato on every held note.

```pattern
style: hard-rock
card: Rock/Lead/hard-rock
genre: Rock
subgenre: hard-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-144
register: MIDI 55..86
degrees: key
lead      : | R ~ b3 ~ ' 4 ~ b3 ~ ' R ~ . . ' 5 ~ 4 ~ |
leadVel   : | 8 . 7 . ' 7 . 6 . ' 7 . . . ' 8 . 7 . |
```
Varies verseCell1 in 1 step: swaps the final b3 for the fourth, opening the end of the phrase instead of closing on the blue note.

```pattern
style: hard-rock
card: Rock/Lead/hard-rock
genre: Rock
subgenre: hard-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-144
register: MIDI 55..86
degrees: key
lead      : | R ~ b3 ~ ' 4 ~ b3 ~ ' R ~ b3 ~ ' 4 ~ R ~ |
leadVel   : | 8 . 7 . ' 7 . 6 . ' 7 . 6 . ' 8 . 7 . |
```
Keeps the first half, then descends through b3 and the fourth to a held tonic, the standard hard-rock hand-back to the riff.

```pattern
style: garage-rock
card: Rock/Lead/garage-rock
genre: Rock
subgenre: garage-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-144
register: MIDI 52..79
degrees: key
lead      : | R ~ ~ ~ ' . b3 ~ . ' 4 ~ . . ' R ~ ~ ~ |
leadVel   : | 6 . . . ' . 5 . . ' 5 . . . ' 6 . . . |
```
Loose fuzz lead: a held tonic, a flat b3 on the 'and' of 2, a fourth on beat 3 and a tonic on beat 4, with the note lengths left uneven.

```pattern
style: garage-rock
card: Rock/Lead/garage-rock
genre: Rock
subgenre: garage-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-144
register: MIDI 52..79
degrees: key
lead      : | R ~ ~ ~ ' . b3 ~ . ' 4 ~ 5 ~ ' R ~ ~ ~ |
leadVel   : | 6 . . . ' . 5 . . ' 5 . 5 . ' 6 . . . |
```
Varies verseCell1 in 2 steps: walks up to the fifth on the 'and' of 3 and holds it into the 'a' before falling back to the tonic.

```pattern
style: garage-rock
card: Rock/Lead/garage-rock
genre: Rock
subgenre: garage-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-144
register: MIDI 52..79
degrees: key
lead      : | R ~ ~ ~ ' . b3 ~ . ' 4 ~ b3 ~ ' R ~ . . |
leadVel   : | 6 . . . ' . 5 . . ' 5 . 5 . ' 6 . . . |
```
Keeps the first half, then turns the fourth back through b3 to the tonic, ending early so the band can land the last hit alone.

```pattern
style: punk
card: Rock/Lead/punk
genre: Rock
subgenre: punk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-192
register: MIDI 52..84
degrees: key
lead      : | R ~ b3 ~ ' R ~ b3 ~ ' 4 ~ R ~ ' . . . . |
leadVel   : | 8 . 8 . ' 8 . 7 . ' 8 . 8 . ' . . . . |
```
Short pentatonic burst: tonic and b3 hammered in 8ths, a fourth on beat 3 and a tonic on the 'and' of 3; beat 4 is left empty.

```pattern
style: punk
card: Rock/Lead/punk
genre: Rock
subgenre: punk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-192
register: MIDI 52..84
degrees: key
lead      : | R ~ b3 ~ ' R ~ b3 ~ ' 4 ~ 5 ~ ' . . x . |
leadVel   : | 8 . 8 . ' 8 . 7 . ' 8 . 8 . ' . . 3 . |
```
Varies verseCell1 in 2 steps: climbs to the fifth on the 'and' of 3 and adds a muted scrape on the 'and' of 4, a punk phrase ending.

```pattern
style: punk
card: Rock/Lead/punk
genre: Rock
subgenre: punk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-192
register: MIDI 52..84
degrees: key
lead      : | R ~ b3 ~ ' R ~ b3 ~ ' 4 ~ R ~ ' 5 ~ R ~ |
leadVel   : | 8 . 8 . ' 8 . 7 . ' 8 . 8 . ' 8 . 8 . |
```
Keeps the first two beats, then fourth to tonic on beat 3 and fifth to tonic on beat 4, two quick calls into the chorus.

```pattern
style: pop-punk
card: Rock/Lead/pop-punk
genre: Rock
subgenre: pop-punk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 156-184
register: MIDI 55..86
degrees: key
lead      : | R ~ 3 ~ ' 5 ~ 3 ~ ' R ~ . . ' 5 ~ R ~ |
leadVel   : | 7 . 6 . ' 7 . 6 . ' 6 . . . ' 7 . 7 . |
```
Major-pentatonic hook: tonic, third and fifth traded in 8ths with the fifth on the 'e' of 4 and an octave-free ending, ready to repeat.

```pattern
style: pop-punk
card: Rock/Lead/pop-punk
genre: Rock
subgenre: pop-punk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 156-184
register: MIDI 55..86
degrees: key
lead      : | R ~ 3 ~ ' 5 ~ 3 ~ ' R ~ 2 ~ ' 5 ~ R ~ |
leadVel   : | 7 . 6 . ' 7 . 6 . ' 6 . 6 . ' 7 . 7 . |
```
Varies verseCell1 in 2 steps: inserts the second on the 'and' of 3 and holds it into the 'a', a brighter pop-punk turn.

```pattern
style: pop-punk
card: Rock/Lead/pop-punk
genre: Rock
subgenre: pop-punk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 156-184
register: MIDI 55..86
degrees: key
lead      : | R ~ 3 ~ ' 5 ~ 3 ~ ' 5 ~ 6 ~ ' R ~ . . |
leadVel   : | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 7 . . . |
```
Keeps the hook through beat 2, climbs through the fifth and sixth across beat 3 and lands on the tonic on beat 4 before the chorus.

```pattern
style: grunge
card: Rock/Lead/grunge
genre: Rock
subgenre: grunge
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-132
register: MIDI 50..82
degrees: key
lead      : | R ~ ~ ~ ' . . b3 ~ ' 4 ~ . . ' R ~ ~ ~ |
leadVel   : | 6 . . . ' . . 5 . ' 5 . . . ' 6 . . . |
```
Sparse minor-pentatonic fragment: a held tonic, a late b3 on the 'and' of 2 and a fourth on beat 3, with long gaps left for feedback.

```pattern
style: grunge
card: Rock/Lead/grunge
genre: Rock
subgenre: grunge
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-132
register: MIDI 50..82
degrees: key
lead      : | R ~ ~ ~ ' . . b3 ~ ' 4 ~ b3 ~ ' R ~ ~ ~ |
leadVel   : | 6 . . . ' . . 5 . ' 5 . 4 . ' 6 . . . |
```
Varies verseCell1 in 2 steps: turns the fourth back to b3 on the 'and' of 3 and holds it into the 'a', a slower, heavier answer.

```pattern
style: grunge
card: Rock/Lead/grunge
genre: Rock
subgenre: grunge
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-132
register: MIDI 50..82
degrees: key
lead      : | R ~ ~ ~ ' . . b3 ~ ' 4 ~ b3 ~ ' R ~ . . |
leadVel   : | 6 . . . ' . . 5 . ' 5 . 4 . ' 5 . . . |
```
Keeps the opening tonic and b3, then fourth to b3 across beat 3 and a quiet tonic on beat 4 that fades before the noise section.

```pattern
style: alt-indie-rock
card: Rock/Lead/alt-indie-rock
genre: Rock
subgenre: alt-indie-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 116-152
register: MIDI 55..84
degrees: key
lead      : | R ~ ~ ~ ' . 5 ~ . ' 8 ~ . . ' 5 ~ ~ ~ |
leadVel   : | 5 . . . ' . 4 . . ' 5 . . . ' 4 . . . |
```
Modal hook built from tonic, fifth and octave: long notes, no blues bends, and the fifth left ringing into beat 4.

```pattern
style: alt-indie-rock
card: Rock/Lead/alt-indie-rock
genre: Rock
subgenre: alt-indie-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 116-152
register: MIDI 55..84
degrees: key
lead      : | R ~ ~ ~ ' . 5 ~ . ' 8 ~ 9 ~ ' 5 ~ ~ ~ |
leadVel   : | 5 . . . ' . 4 . . ' 5 . 4 . ' 4 . . . |
```
Varies verseCell1 in 2 steps: adds the ninth on the 'and' of 3 and holds it into the 'a', a brighter colour without leaving the mode.

```pattern
style: alt-indie-rock
card: Rock/Lead/alt-indie-rock
genre: Rock
subgenre: alt-indie-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 116-152
register: MIDI 55..84
degrees: key
lead      : | R ~ ~ ~ ' . 5 ~ . ' 8 ~ 5 ~ ' R ~ . . |
leadVel   : | 5 . . . ' . 4 . . ' 5 . 4 . ' 5 . . . |
```
Keeps the first half, then closes octave to fifth on beat 3 and fifth to tonic on beat 4, a quiet two-note cadence.

```pattern
style: halftime-rock
card: Rock/Lead/halftime-rock
genre: Rock
subgenre: halftime-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-88
register: MIDI 48..81
degrees: key
lead      : | R ~ ~ ~ ' ~ ~ ~ ~ ' b3 ~ ~ ~ ' ~ ~ ~ ~ |
leadVel   : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Slow half-time line: the tonic held for two beats and the b3 held for two beats, with a wide slow bend into the b3 and space after it.

```pattern
style: halftime-rock
card: Rock/Lead/halftime-rock
genre: Rock
subgenre: halftime-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-88
register: MIDI 48..81
degrees: key
lead      : | R ~ ~ ~ ' ~ ~ ~ ~ ' b3 ~ ~ ~ ' ~ ~ 4 ~ |
leadVel   : | 5 . . . ' . . . . ' 4 . . . ' . . 4 . |
```
Varies verseCell1 in 1 step: adds a fourth on the 'and' of 4, a small lift at the end of the two-bar phrase.

```pattern
style: halftime-rock
card: Rock/Lead/halftime-rock
genre: Rock
subgenre: halftime-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-88
register: MIDI 48..81
degrees: key
lead      : | R ~ ~ ~ ' ~ ~ ~ ~ ' b3 ~ ~ ~ ' 4 ~ R ~ |
leadVel   : | 5 . . . ' . . . . ' 4 . . . ' 5 . 5 . |
```
Keeps the long tonic and b3, then fourth to tonic across beat 4, ending on a note that rings under the crash.

```pattern
style: southern-rock
card: Rock/Lead/southern-rock
genre: Rock
subgenre: southern-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
register: MIDI 55..86
degrees: key
lead      : | R ~ ~ ~ ' . 3 ~ . ' 5 ~ ~ . ' . 6 ~ ~ |
leadVel   : | 7 . . . ' . 6 . . ' 6 . . . ' . 6 . . |
```
Major-pentatonic southern line: a held tonic, the third on the 'e' of 2, the fifth on beat 3 and the sixth on the 'e' of 4, played with slide-like phrasing.

```pattern
style: southern-rock
card: Rock/Lead/southern-rock
genre: Rock
subgenre: southern-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
register: MIDI 55..86
degrees: key
lead      : | R ~ ~ ~ ' . 3 ~ . ' 5 ~ ~ . ' . 5 3 ~ |
leadVel   : | 7 . . . ' . 6 . . ' 6 . . . ' . 6 5 . |
```
Varies verseCell1 in 2 steps: turns the sixth down to the fifth on the 'e' of 4 and drops to the third on the 'and', a classic southern turn.

```pattern
style: southern-rock
card: Rock/Lead/southern-rock
genre: Rock
subgenre: southern-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
register: MIDI 55..86
degrees: key
lead      : | R ~ 3 ~ ' 5 ~ . . ' 6 ~ 5 ~ ' R ~ . . |
leadVel   : | 7 . 6 . ' 6 . . . ' 6 . 5 . ' 6 . . . |
```
Keeps tonic to third in beat 1, the fifth in beat 2, then sixth to fifth across beat 3 and the tonic on beat 4.

```pattern
style: post-rock
card: Rock/Lead/post-rock
genre: Rock
subgenre: post-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-124
register: MIDI 55..88
degrees: key
lead      : | R ~ ~ ~ ' 5 ~ ~ ~ ' 8 ~ ~ ~ ' 5 ~ ~ ~ |
leadVel   : | 4 . . . ' 4 . . . ' 5 . . . ' 4 . . . |
```
One motif, one note per beat: tonic, fifth, octave and fifth again, each held long and left to the delay.

```pattern
style: post-rock
card: Rock/Lead/post-rock
genre: Rock
subgenre: post-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-124
register: MIDI 55..88
degrees: key
lead      : | R ~ ~ ~ ' 5 ~ ~ ~ ' 8 ~ 9 ~ ' 5 ~ ~ ~ |
leadVel   : | 4 . . . ' 4 . . . ' 5 . 4 . ' 4 . . . |
```
Varies verseCell1 in 2 steps: adds the ninth on the 'and' of 3 and holds it into the 'a', the first small opening of the build.

```pattern
style: post-rock
card: Rock/Lead/post-rock
genre: Rock
subgenre: post-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-124
register: MIDI 55..88
degrees: key
lead      : | R ~ ~ ~ ' 5 ~ ~ ~ ' 8 ~ ~ ~ ' R ~ ~ ~ |
leadVel   : | 4 . . . ' 4 . . . ' 5 . . . ' 5 . . . |
```
Keeps tonic and fifth, then octave on beat 3 and tonic on beat 4, closing the phrase on the root so the next layer can enter.
