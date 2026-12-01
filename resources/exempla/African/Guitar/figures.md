# African / Guitar: Pattern Figures

Structure-only idiomatic guitar figures for all nine African styles. The seven 4/4 styles use a 16-step bar with a 4+4+4+4 grouping; ethio-jazz and gnawa use a 12-step bar with a 6+6 grouping. One token per step: `.` rest, `~` hold, a degree or `+` stack on an attack, `x` for a dead note. Each block has one guitar lane and one `guitarVel` lane, groups are separated by `'` and bars by `|`. Voicings: `[mono]` one note, `[triad]` three notes.

No dataset in _datasets covers African guitar playing, so these blocks carry rhythm, voicing and register only; feel must come from recordings.


## 1. afrobeat


```pattern
style: afrobeat
card: African/Guitar/afrobeat
genre: African
subgenre: afrobeat
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 47..74
guitar[mono]   : | x x R x ' x x 5 x ' x x R x ' x x 5 x |
guitarVel      : | 3 2 5 2 ' 3 2 5 2 ' 3 2 6 2 ' 3 2 5 2 |
```
A continuous 16th scratch: dead notes on twelve positions and a chord tone only on the 'and' of 1, the 'and' of 2, the 'and' of 3 and the 'and' of 4. The fretting hand holds a root-fifth shape and lifts for every dead note.

```pattern
style: afrobeat
card: African/Guitar/afrobeat
genre: African
subgenre: afrobeat
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 47..74
guitar[mono]   : | x x R x ' x x 8 x ' x x R x ' x x 3 x |
guitarVel      : | 3 2 5 2 ' 3 2 5 2 ' 3 2 6 2 ' 3 2 4 2 |
```
Varies verseCell1 in two steps: the 'and' of 2 rises from the fifth to the octave and the 'and' of 4 drops from the fifth to the third, so the four chord tones stop being a fixed shape.

```pattern
style: afrobeat
card: African/Guitar/afrobeat
genre: African
subgenre: afrobeat
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 47..74
guitar[mono]   : | x x R x ' x x 5 x ' x x R x ' R 8 5 R |
guitarVel      : | 3 2 5 2 ' 3 2 5 2 ' 3 2 6 2 ' 6 5 5 7 |
```
Keeps the scratch in beats 1 to 3, then turns in beat 4 with a root on beat 4, an octave on the 'e' of 4 and a root on the 'a' of 4, pointing at the next vamp.

```pattern
style: afrobeat
card: African/Guitar/afrobeat
genre: African
subgenre: afrobeat
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
progression: | Cm | Cm | Fm | Fm | Cm | Cm | Ab | Bb |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 47..74
guitar[mono]   : | x x R x ' x x 5 x ' x x R x ' x x 5 x | x x R x ' x x 5 x ' x x R x ' x x 5 x | x x R x ' x x 8 x ' x x 5 x ' x x 5 x | x x R x ' x x 5 x ' x x R x ' 5 x 5 R | x x R x ' x x 5 x ' x x R x ' x x 5 x | x x R x ' x x 5 x ' x x R x ' x x 5 x | x x 5 x ' x x 5 x ' x x R x ' x x 3 x | x x R x ' x x 5 x ' 5 x R x ' 5 8 R 5 |
guitarVel      : | 3 2 5 2 ' 3 2 5 2 ' 3 2 6 2 ' 3 2 5 2 | 3 2 5 2 ' 3 2 5 2 ' 3 2 6 2 ' 3 2 5 2 | 3 2 5 2 ' 3 2 5 2 ' 3 2 6 2 ' 3 2 5 2 | 3 2 5 2 ' 3 2 5 2 ' 3 2 6 2 ' 6 2 5 7 | 3 2 5 2 ' 3 2 5 2 ' 3 2 6 2 ' 3 2 5 2 | 3 2 5 2 ' 3 2 5 2 ' 3 2 6 2 ' 3 2 5 2 | 3 2 5 2 ' 3 2 5 2 ' 3 2 6 2 ' 3 2 4 2 | 3 2 5 2 ' 3 2 5 2 ' 5 2 6 2 ' 6 5 6 7 |
```
Bars 1, 2, 5 and 6 are the same scratch. Bar 3 lifts the 'and' of 2 to the octave and the 'and' of 3 to the fifth (2 steps). Bar 4 puts a fifth on beat 4 and a root on the 'a' of 4 (2 steps, last beat). Bar 7 puts a fifth on the 'and' of 1 and a third on the 'and' of 4 (2 steps). Bar 8 climbs through the fifth on beat 3, a fifth on beat 4, an octave on the 'e' of 4, a root on the 'and' and a fifth on the 'a' (5 steps).

```pattern
style: afrobeat
card: African/Guitar/afrobeat
genre: African
subgenre: afrobeat
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
progression: | Fm | Fm | Cm | Cm | Ab | Bb | Cm | Cm |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 47..74
guitar[triad]  : | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . | R+3+5 . R+3+5 . ' R+3+5 . 3+5+8 . ' R+3+5 . R+3+5 . ' R+3+5 . R+4+5 . | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 R+3+5 R+3+5 3+5+8 | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . | 3+5+8 . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+4+5 . ' R+3+5 . R+3+5 . | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . ' 3+5+8 . R+3+5 . ' R+4+5 R+3+5 3+5+8 R+5+8 |
guitarVel      : | 8 . 7 . ' 8 . 7 . ' 8 . 7 . ' 8 . 7 . | 8 . 7 . ' 8 . 7 . ' 8 . 7 . ' 8 . 7 . | 8 . 7 . ' 8 . 7 . ' 8 . 7 . ' 8 . 7 . | 8 . 7 . ' 8 . 7 . ' 8 . 7 . ' 8 6 7 8 | 8 . 7 . ' 8 . 7 . ' 8 . 7 . ' 8 . 7 . | 8 . 7 . ' 8 . 7 . ' 8 . 7 . ' 8 . 7 . | 8 . 7 . ' 8 . 7 . ' 8 . 7 . ' 8 . 7 . | 8 . 7 . ' 8 . 7 . ' 8 . 7 . ' 8 7 8 9 |
```
Bars 1, 2, 5 and 6 play the chorus comp: a three-note triad on every 8th, damped between strokes. Bar 3 opens the 'and' of 2 to a first inversion and the 'and' of 4 to a sus4 (2 steps). Bar 4 adds a triad on the 'e' of 4 and a first inversion on the 'a' of 4 (2 steps, last beat). Bar 7 opens the first and sixth strokes (2 steps). Bar 8 opens the beat-3 chord to a first inversion, then plays a sus4 on beat 4, a triad on the 'e', a first inversion on the 'and' and a root-fifth-octave shape on the 'a' (5 steps).


## 2. afrobeats


```pattern
style: afrobeats
card: African/Guitar/afrobeats
genre: African
subgenre: afrobeats
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 52..79
guitar[triad]  : | . . R+3+5 . ' . . . . ' . . R+3+5 . ' . . . . |
guitarVel      : | . . 5 . ' . . . . ' . . 5 . ' . . . . |
```
Two short plucks answer the vocal: a close triad on the 'and' of 1 and another on the 'and' of 3, each left to ring for a beat. The guitar is a colour here, not a rhythm engine.

```pattern
style: afrobeats
card: African/Guitar/afrobeats
genre: African
subgenre: afrobeats
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 52..79
guitar[triad]  : | . . 3+5+8 . ' . . . . ' . . R+4+5 . ' . . . . |
guitarVel      : | . . 5 . ' . . . . ' . . 4 . ' . . . . |
```
Varies verseCell1 in two steps: the first pluck opens to a first inversion and the second becomes a sus4, so the two answers stop being identical.

```pattern
style: afrobeats
card: African/Guitar/afrobeats
genre: African
subgenre: afrobeats
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 52..79
guitar[triad]  : | . . R+3+5 . ' . . . . ' . . 3+5+8 . ' . R+3+5 . . |
guitarVel      : | . . 5 . ' . . . . ' . . 5 . ' . 6 . . |
```
Keeps the first pluck, opens the second to a first inversion and adds a third pluck on the 'e' of 4, a short lift into the next section.


## 3. highlife


```pattern
style: highlife
card: African/Guitar/highlife
genre: African
subgenre: highlife
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
register: MIDI 48..81
guitar[mono]   : | R 5 8 5 ' 3 5 8 6 ' R 5 8 5 ' 3 5 8 6 |
guitarVel      : | 6 4 5 4 ' 5 4 5 5 ' 6 4 5 4 ' 5 4 5 5 |
```
The mainline: a rolling 16th arpeggio from root to fifth to octave to fifth, with the third on the 'e' of 2 and the sixth on the 'a' of 2. One note at a time, the shape of the old palm-wine guitar part.

```pattern
style: highlife
card: African/Guitar/highlife
genre: African
subgenre: highlife
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
register: MIDI 48..81
guitar[mono]   : | R 5 8 5 ' 3 5 8 5 ' R 5 8 5 ' 3 5 8 3 |
guitarVel      : | 6 4 5 4 ' 5 4 5 4 ' 6 4 5 4 ' 5 4 5 4 |
```
Varies verseCell1 in two steps: the sixth on the 'a' of 2 becomes a fifth and the sixth on the 'a' of 4 becomes a third, the small turn a highlife guitarist uses at the end of a phrase.

```pattern
style: highlife
card: African/Guitar/highlife
genre: African
subgenre: highlife
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
register: MIDI 48..81
guitar[mono]   : | R 5 8 5 ' 3 5 8 6 ' R 5 8 5 ' 6 5 3 R |
guitarVel      : | 6 4 5 4 ' 5 4 5 5 ' 6 4 5 4 ' 5 4 5 6 |
```
Keeps the arpeggio through beat 3, then walks down through the sixth, fifth, third and root in beat 4, the standard highlife lift into a new section.


## 4. juju


```pattern
style: juju
card: African/Guitar/juju
genre: African
subgenre: juju
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
register: MIDI 50..79
guitar[mono]   : | R . 5 . ' . 3 . 5 ' R . 5 . ' . 3 . 5 |
guitarVel      : | 5 . 4 . ' . 4 . 4 ' 5 . 4 . ' . 4 . 4 |
```
One strand of the juju interlock: root on beat 1 and beat 3, fifth on the 'and' of 1 and the 'and' of 3, third on the 'e' of 2 and the 'e' of 4. The rests are as important as the notes, because a second guitar fills them.

```pattern
style: juju
card: African/Guitar/juju
genre: African
subgenre: juju
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
register: MIDI 50..79
guitar[mono]   : | R . 5 . ' . 8 . 5 ' R . 5 . ' . 3 . 6 |
guitarVel      : | 5 . 4 . ' . 5 . 4 ' 5 . 4 . ' . 4 . 5 |
```
Varies verseCell1 in two steps: the third on the 'e' of 2 rises to the octave and the last fifth becomes a sixth, so the strand moves under the talking drum instead of repeating.

```pattern
style: juju
card: African/Guitar/juju
genre: African
subgenre: juju
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
register: MIDI 50..79
guitar[mono]   : | R . 5 . ' . 3 . 5 ' R . 5 6 ' . 3 . A |
guitarVel      : | 5 . 4 . ' . 4 . 4 ' 5 . 4 5 ' . 4 . 6 |
```
Keeps the ostinato in beats 1 and 2, then answers the talking drum with a sixth on the 'a' of 3 and a chromatic approach to the next chord on the 'a' of 4.


## 5. soukous


```pattern
style: soukous
card: African/Guitar/soukous
genre: African
subgenre: soukous
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-136
register: MIDI 52..83
guitar[mono]   : | 5 8 5 8 ' 3 5 3 5 ' 5 8 5 8 ' 3 5 3 5 |
guitarVel      : | 6 4 5 4 ' 5 4 5 4 ' 6 4 5 4 ' 5 4 5 4 |
```
A sebene strand in continuous 16ths: the fifth and octave alternate on the top two strings while the third and fifth answer below. One note at a time, fast and even, built to interlock with a second guitar.

```pattern
style: soukous
card: African/Guitar/soukous
genre: African
subgenre: soukous
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-136
register: MIDI 52..83
guitar[mono]   : | 5 8 5 6 ' 3 5 3 5 ' 5 8 5 6 ' 3 5 3 5 |
guitarVel      : | 6 4 5 4 ' 5 4 5 4 ' 6 4 5 4 ' 5 4 5 4 |
```
Varies verseCell1 in two steps: the octave on the 'a' of 1 and the 'a' of 3 drops to the sixth, the small displacement that keeps the sebene from sounding looped.

```pattern
style: soukous
card: African/Guitar/soukous
genre: African
subgenre: soukous
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-136
register: MIDI 52..83
guitar[mono]   : | 5 8 5 8 ' 3 5 3 5 ' 5 8 5 8 ' 5 8 3 8 |
guitarVel      : | 6 4 5 4 ' 5 4 5 4 ' 6 4 5 4 ' 6 5 5 6 |
```
Keeps the 16th strand through beat 3, then turns beat 4 upward through the fifth and octave to a last octave on the 'a' of 4.


## 6. mbalax


```pattern
style: mbalax
card: African/Guitar/mbalax
genre: African
subgenre: mbalax
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 114-126
register: MIDI 45..74
guitar[triad]  : | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . |
guitarVel      : | . . 5 . ' . . 4 . ' . . 5 . ' . . 4 . |
```
Four clipped offbeat triads on the 'and' of each beat, damped between, over a clean amp. The guitar doubles the keys' stabs and stays out of the sabar's 16ths.

```pattern
style: mbalax
card: African/Guitar/mbalax
genre: African
subgenre: mbalax
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 114-126
register: MIDI 45..74
guitar[triad]  : | . . R+3+5 . ' . . 3+5+8 . ' . . R+3+5 . ' . . R+4+5 . |
guitarVel      : | . . 5 . ' . . 4 . ' . . 5 . ' . . 5 . |
```
Varies verseCell1 in two steps: the second stab opens to a first inversion and the fourth becomes a sus4, so the four offbeats are not a fixed shape.

```pattern
style: mbalax
card: African/Guitar/mbalax
genre: African
subgenre: mbalax
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 114-126
register: MIDI 45..74
guitar[triad]  : | . . R+3+5 . ' . . R+3+5 . ' R+3+5 . 3+5+8 . ' R+4+5 . R+3+5 . |
guitarVel      : | . . 5 . ' . . 4 . ' 6 . 5 . ' 6 . 4 . |
```
Keeps the first two offbeats, then moves onto the beat in beats 3 and 4 with a root triad, a first inversion and a sus4, answering the nder rather than copying it.


## 7. amapiano


```pattern
style: amapiano
card: African/Guitar/amapiano
genre: African
subgenre: amapiano
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
register: MIDI 52..79
guitar[mono]   : | . . . 8 ' . . . 5 ' . . . 3 ' . . . R |
guitarVel      : | . . . 5 ' . . . 4 ' . . . 5 ' . . . 5 |
```
Four sparse plucks, one at the 'a' of each beat, falling from the octave to the fifth to the third to the root. The guitar is optional in the style; when it appears it is a clean, filtered line under the pads.

```pattern
style: amapiano
card: African/Guitar/amapiano
genre: African
subgenre: amapiano
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
register: MIDI 52..79
guitar[mono]   : | . . . 8 ' . . . 6 ' . . . 3 ' . . . 5 |
guitarVel      : | . . . 5 ' . . . 4 ' . . . 5 ' . . . 4 |
```
Varies verseCell1 in two steps: the second pluck becomes a sixth and the last becomes a fifth, so the descending line ends open rather than closed.

```pattern
style: amapiano
card: African/Guitar/amapiano
genre: African
subgenre: amapiano
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
register: MIDI 52..79
guitar[mono]   : | . . . 8 ' . . . 5 ' . . . 3 ' ~ 5 . R |
guitarVel      : | . . . 5 ' . . . 4 ' . . . 5 ' . 5 . 5 |
```
Keeps the first two plucks, then holds the third from the 'a' of 3 through beat 4 and adds a fifth before the root, a soft lift into the drop.


## 8. ethio-jazz


```pattern
style: ethio-jazz
card: African/Guitar/ethio-jazz
genre: African
subgenre: ethio-jazz
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 86-110
register: MIDI 45..76
guitar[mono]   : | R . 5 . 8 . ' b7 . 5 . R . |
guitarVel      : | 5 . 4 . 5 . ' 4 . 5 . 4 . |
```
A modal 6/8 arpeggio on the 8ths: root, fifth, octave, flat seventh, fifth, root. The flat seventh is the tezeta colour, and the line leaves the second half of each group to the horns.

```pattern
style: ethio-jazz
card: African/Guitar/ethio-jazz
genre: African
subgenre: ethio-jazz
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 86-110
register: MIDI 45..76
guitar[mono]   : | R . 5 . 3 . ' b7 . 5 . 5 . |
guitarVel      : | 5 . 4 . 4 . ' 4 . 5 . 4 . |
```
Varies verseCell1 in two steps: the octave in the first group becomes the third and the last root becomes the fifth, turning the arpeggio toward the relative major for one cycle.

```pattern
style: ethio-jazz
card: African/Guitar/ethio-jazz
genre: African
subgenre: ethio-jazz
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 86-110
register: MIDI 45..76
guitar[mono]   : | R . 5 . 8 . ' R . b7 5 3 R |
guitarVel      : | 5 . 4 . 5 . ' 5 . 5 4 4 5 |
```
Keeps the first group, then turns inside the second group with a root, flat seventh, fifth, third and root figure, the cadence the horns answer.


## 9. gnawa


```pattern
style: gnawa
card: African/Guitar/gnawa
genre: African
subgenre: gnawa
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 96-124
register: MIDI 40..67
guitar[mono]   : | R ~ ~ 5 . . ' R . b7 . 4 5 |
guitarVel      : | 6 . . 5 . . ' 6 . 5 . 5 5 |
```
The guitar takes the guembri's low ostinato: root held across the first group, fifth on the 4th 16th, root on the second group, flat seventh, fourth and fifth. Low, dry and unvaried.

```pattern
style: gnawa
card: African/Guitar/gnawa
genre: African
subgenre: gnawa
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 96-124
register: MIDI 40..67
guitar[mono]   : | R ~ ~ 4 . . ' R . 5 . 4 5 |
guitarVel      : | 6 . . 5 . . ' 6 . 5 . 5 5 |
```
Varies verseCell1 in two steps: the first fifth becomes a fourth and the flat seventh becomes a fifth, so the riff leans toward the next cycle without losing the drone.

```pattern
style: gnawa
card: African/Guitar/gnawa
genre: African
subgenre: gnawa
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 96-124
register: MIDI 40..67
guitar[mono]   : | R ~ ~ 5 . . ' R . 5 4 b7 R |
guitarVel      : | 6 . . 5 . . ' 6 . 5 5 5 6 |
```
Keeps the drone and the first group, then turns in the second group with a fifth, fourth, flat seventh and root, the small lift that starts a new cycle.
