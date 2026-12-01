# African / Horns: Pattern Figures

Structure-only idiomatic horn figures for all nine African styles. The seven 4/4 styles use a 16-step bar with a 4+4+4+4 grouping; ethio-jazz and gnawa use a 12-step bar with a 6+6 grouping. One token per step: `.` rest, `~` hold, a degree or `+` stack on an attack. Each block has one horns lane and one `hornsVel` lane. `[triad]` is a three-note section voicing, `[mono]` a single horn or a unison section.

No dataset in _datasets covers African horn sections, so these blocks carry rhythm, voicing and register only; feel must come from recordings.


## 1. afrobeat


```pattern
style: afrobeat
card: African/Horns/afrobeat
genre: African
subgenre: afrobeat
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 50..79
horns[triad]   : | . . . R+3+5 ' . . R+3+5 . ' . . . R+3+5 ' . . . . |
hornsVel       : | . . . 6 ' . . 5 . ' . . . 7 ' . . . . |
```
Three short section stabs: the 'a' of 1, the 'and' of 2 and the 'a' of 3, each a close triad voiced in thirds. The horns leave the rest of the bar to the vocal and answer only where the phrase opens.

```pattern
style: afrobeat
card: African/Horns/afrobeat
genre: African
subgenre: afrobeat
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 50..79
horns[triad]   : | . . . 3+5+8 ' . . R+4+5 . ' . . . R+3+5 ' . . . . |
hornsVel       : | . . . 6 ' . . 6 . ' . . . 7 ' . . . . |
```
Varies verseCell1 in two steps: the first stab opens to a first inversion and the second becomes a sus4, so the three stabs are not the same chord shape.

```pattern
style: afrobeat
card: African/Horns/afrobeat
genre: African
subgenre: afrobeat
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 50..79
horns[triad]   : | . . . R+3+5 ' . . R+3+5 . ' R+3+5 . 3+5+8 . ' R+3+5 . R+5+8 . |
hornsVel       : | . . . 6 ' . . 5 . ' 6 . 6 . ' 7 . 8 . |
```
Keeps the first two stabs, then answers through beats 3 and 4 with a rising figure: root triad, first inversion, root triad and a root-fifth-octave shape on the 'and' of 4.

```pattern
style: afrobeat
card: African/Horns/afrobeat
genre: African
subgenre: afrobeat
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
progression: | Cm | Cm | Fm | Fm | Cm | Cm | Ab | Bb |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 50..79
horns[triad]   : | . . . R+3+5 ' . . R+3+5 . ' . . . R+3+5 ' . . . . | . . . R+3+5 ' . . R+3+5 . ' . . . R+3+5 ' . . . . | . . . 3+5+8 ' . . R+3+5 . ' . . R+3+5 R+3+5 ' . . . . | . . . R+3+5 ' . . R+3+5 . ' . . . R+3+5 ' . . R+3+5 3+5+8 | . . . R+3+5 ' . . R+3+5 . ' . . . R+3+5 ' . . . . | . . . R+3+5 ' . . R+3+5 . ' . . . R+3+5 ' . . . . | . . . R+4+5 ' . . R+3+5 . ' . . . 3+5+8 ' . . . . | . . . R+3+5 ' . . R+3+5 . ' R+3+5 . . R+3+5 ' R+3+5 3+5+8 R+3+5 . |
hornsVel       : | . . . 6 ' . . 5 . ' . . . 7 ' . . . . | . . . 6 ' . . 5 . ' . . . 7 ' . . . . | . . . 6 ' . . 5 . ' . . 5 7 ' . . . . | . . . 6 ' . . 5 . ' . . . 7 ' . . 6 7 | . . . 6 ' . . 5 . ' . . . 7 ' . . . . | . . . 6 ' . . 5 . ' . . . 7 ' . . . . | . . . 6 ' . . 5 . ' . . . 7 ' . . . . | . . . 6 ' . . 5 . ' 6 . . 7 ' 7 6 8 . |
```
Bars 1, 2, 5 and 6 are the same three stabs. Bar 3 opens the first stab and adds a new one on the 'and' of 3 (2 steps). Bar 4 answers on the 'and' of 4 and the 'a' of 4 (2 steps, last beat). Bar 7 opens two stabs (2 steps). Bar 8 answers on beat 3, beat 4, the 'e' of 4 and the 'and' of 4 (4 steps).

```pattern
style: afrobeat
card: African/Horns/afrobeat
genre: African
subgenre: afrobeat
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
progression: | Fm | Fm | Cm | Cm | Ab | Bb | Cm | Cm |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 50..79
horns[triad]   : | . R+3+5 . R+3+5 ' . . R+3+5 . ' . R+3+5 . R+3+5 ' . R+3+5 . . | . R+3+5 . R+3+5 ' . . R+3+5 . ' . R+3+5 . R+3+5 ' . R+3+5 . . | . R+3+5 . R+3+5 ' . . 3+5+8 . ' . R+3+5 . R+3+5 ' . R+4+5 . . | . R+3+5 . R+3+5 ' . . R+3+5 . ' . R+3+5 . R+3+5 ' . R+3+5 R+3+5 3+5+8 | . R+3+5 . R+3+5 ' . . R+3+5 . ' . R+3+5 . R+3+5 ' . R+3+5 . . | . R+3+5 . R+3+5 ' . . R+3+5 . ' . R+3+5 . R+3+5 ' . R+3+5 . . | . 3+5+8 . R+3+5 ' . . R+3+5 . ' . R+3+5 . R+4+5 ' . R+3+5 . . | . R+3+5 . R+3+5 ' . . R+3+5 . ' R+3+5 R+3+5 . R+3+5 ' R+3+5 R+3+5 R+3+5 3+5+8 |
hornsVel       : | . 7 . 6 ' . . 6 . ' . 7 . 6 ' . 8 . . | . 7 . 6 ' . . 6 . ' . 7 . 6 ' . 8 . . | . 7 . 6 ' . . 6 . ' . 7 . 6 ' . 8 . . | . 7 . 6 ' . . 6 . ' . 7 . 6 ' . 8 7 8 | . 7 . 6 ' . . 6 . ' . 7 . 6 ' . 8 . . | . 7 . 6 ' . . 6 . ' . 7 . 6 ' . 8 . . | . 7 . 6 ' . . 6 . ' . 7 . 6 ' . 8 . . | . 7 . 6 ' . . 6 . ' 7 7 . 6 ' 7 8 8 9 |
```
Bars 1, 2, 5 and 6 play the chorus riff: six stabs from the 'e' of 1 to the 'e' of 4, higher and denser than the verse. Bar 3 opens the third and sixth stabs (2 steps). Bar 4 adds a stab on the 'and' of 4 and a first inversion on the 'a' of 4 (2 steps). Bar 7 opens the first and fifth stabs (2 steps). Bar 8 answers on beat 3, beat 4, the 'and' of 4 and the 'a' of 4 (4 steps).


## 2. afrobeats


```pattern
style: afrobeats
card: African/Horns/afrobeats
genre: African
subgenre: afrobeats
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 52..79
horns[triad]   : | . . R+3+5 . ' . . . . ' . . R+3+5 . ' . . . . |
hornsVel       : | . . 5 . ' . . . . ' . . 5 . ' . . . . |
```
Two synth-horn stabs, one on the 'and' of 1 and one on the 'and' of 3, both close triads and both short. The section answers the vocal and never plays a riff of its own.

```pattern
style: afrobeats
card: African/Horns/afrobeats
genre: African
subgenre: afrobeats
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 52..79
horns[triad]   : | . . 3+5+8 . ' . . . . ' . . R+4+5 . ' . . . . |
hornsVel       : | . . 5 . ' . . . . ' . . 4 . ' . . . . |
```
Varies verseCell1 in two steps: the first stab opens to a first inversion and the second becomes a sus4, the two shapes a producer uses to keep a two-stab hook from looping.

```pattern
style: afrobeats
card: African/Horns/afrobeats
genre: African
subgenre: afrobeats
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 52..79
horns[triad]   : | . . R+3+5 . ' . . . . ' . . 3+5+8 . ' R+3+5 . 3+5+8 . |
hornsVel       : | . . 5 . ' . . . . ' . . 5 . ' 6 . 6 . |
```
Keeps the first stab, opens the second, then adds two answers on beat 4 and the 'and' of 4, a short lift into the chorus.


## 3. highlife


```pattern
style: highlife
card: African/Horns/highlife
genre: African
subgenre: highlife
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
register: MIDI 50..81
horns[triad]   : | R+3+5 ~ . . ' 3+5+8 . . . ' . . R+3+5 . ' . . 3+5+8 . |
hornsVel       : | 6 . . . ' 6 . . . ' . . 5 . ' . . 6 . |
```
The section states a short riff: a held triad on the One, a first inversion on beat 2, a root triad on the 'and' of 3 and a first inversion on the 'and' of 4. The riff is written in thirds and sixths, the highlife horn sound.

```pattern
style: highlife
card: African/Horns/highlife
genre: African
subgenre: highlife
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
register: MIDI 50..81
horns[triad]   : | R+3+5 ~ . . ' R+4+5 . . . ' . . R+3+5 . ' . . R+5+8 . |
hornsVel       : | 6 . . . ' 6 . . . ' . . 5 . ' . . 6 . |
```
Varies verseCell1 in two steps: the beat-2 stab becomes a sus4 and the last stab opens to a root-fifth-octave shape, the small turn before the chorus.

```pattern
style: highlife
card: African/Horns/highlife
genre: African
subgenre: highlife
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
register: MIDI 50..81
horns[triad]   : | R+3+5 ~ . . ' 3+5+8 . . . ' R+3+5 . 3+5+8 . ' R+3+5 . R+5+8 . |
hornsVel       : | 6 . . . ' 6 . . . ' 6 . 5 . ' 6 . 7 . |
```
Keeps the held One and the beat-2 stab, then answers on beats 3 and 4 with a root triad, a first inversion, a root triad and an open fifth, the cadence into the next section.


## 4. juju


```pattern
style: juju
card: African/Horns/juju
genre: African
subgenre: juju
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
register: MIDI 48..77
horns[triad]   : | . . . . ' R+3+5 . . . ' . . . . ' 3+5+8 . . . |
hornsVel       : | . . . . ' 5 . . . ' . . . . ' 5 . . . |
```
Two quiet answers, one on beat 2 and one on beat 4, both close triads and both short. The horn section is a colour in juju, and the talking drum keeps the conversation.

```pattern
style: juju
card: African/Horns/juju
genre: African
subgenre: juju
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
register: MIDI 48..77
horns[triad]   : | . . . . ' R+4+5 . . . ' . . . . ' R+3+5 . . . |
hornsVel       : | . . . . ' 4 . . . ' . . . . ' 4 . . . |
```
Varies verseCell1 in two steps: the first answer becomes a sus4 and the second returns to a root triad, so the pair stops being a fixed shape.

```pattern
style: juju
card: African/Horns/juju
genre: African
subgenre: juju
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
register: MIDI 48..77
horns[triad]   : | . . . . ' R+3+5 . . . ' . . R+3+5 . ' 3+5+8 . R+3+5 . |
hornsVel       : | . . . . ' 5 . . . ' . . 5 . ' 5 . 6 . |
```
Keeps the beat-2 answer, then adds a root triad on the 'and' of 3 and one on the 'and' of 4, answering the talking drum.


## 5. soukous


```pattern
style: soukous
card: African/Horns/soukous
genre: African
subgenre: soukous
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-136
register: MIDI 48..80
horns[triad]   : | . . R+3+5 . ' . 3+5+8 . . ' . . R+3+5 . ' . 3+5+8 . . |
hornsVel       : | . . 6 . ' . 5 . . ' . . 6 . ' . 5 . . |
```
A tight sebene riff: root triad on the 'and' of 1, first inversion on the 'e' of 2, root triad on the 'and' of 3 and first inversion on the 'e' of 4. Short, bright and locked to the guitars.

```pattern
style: soukous
card: African/Horns/soukous
genre: African
subgenre: soukous
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-136
register: MIDI 48..80
horns[triad]   : | . . R+3+5 . ' . R+4+5 . . ' . . R+3+5 . ' . R+3+5 . . |
hornsVel       : | . . 6 . ' . 5 . . ' . . 6 . ' . 5 . . |
```
Varies verseCell1 in two steps: the second and fourth stabs become a sus4 and a root triad, so the riff turns back on itself instead of repeating.

```pattern
style: soukous
card: African/Horns/soukous
genre: African
subgenre: soukous
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-136
register: MIDI 48..80
horns[triad]   : | . . R+3+5 . ' . 3+5+8 . . ' R+3+5 . 3+5+8 . ' R+3+5 . 3+5+8 . |
hornsVel       : | . . 6 . ' . 5 . . ' 6 . 6 . ' 7 . 7 . |
```
Keeps the first two stabs, then answers through beats 3 and 4 with a rising pair of root triads and first inversions that push into the next phrase.


## 6. mbalax


```pattern
style: mbalax
card: African/Horns/mbalax
genre: African
subgenre: mbalax
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 114-126
register: MIDI 48..78
horns[triad]   : | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . |
hornsVel       : | . . 5 . ' . . 4 . ' . . 5 . ' . . 4 . |
```
Four short offbeat stabs on the 'and' of each beat, close triads, damped by the tongue. The section doubles the keys and leaves the sabar's 16ths alone.

```pattern
style: mbalax
card: African/Horns/mbalax
genre: African
subgenre: mbalax
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 114-126
register: MIDI 48..78
horns[triad]   : | . . R+3+5 . ' . . 3+5+8 . ' . . R+3+5 . ' . . R+4+5 . |
hornsVel       : | . . 5 . ' . . 4 . ' . . 5 . ' . . 5 . |
```
Varies verseCell1 in two steps: the second stab opens to a first inversion and the fourth becomes a sus4, the two changes that keep the offbeats alive.

```pattern
style: mbalax
card: African/Horns/mbalax
genre: African
subgenre: mbalax
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 114-126
register: MIDI 48..78
horns[triad]   : | . . R+3+5 . ' . . R+3+5 . ' R+3+5 . 3+5+8 . ' R+4+5 . R+3+5 . |
hornsVel       : | . . 5 . ' . . 4 . ' 6 . 6 . ' 6 . 5 . |
```
Keeps the first two stabs, then moves onto the beat in beats 3 and 4 with a root triad, a first inversion and a sus4, answering the nder.


## 7. amapiano


```pattern
style: amapiano
card: African/Horns/amapiano
genre: African
subgenre: amapiano
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
register: MIDI 52..76
horns[mono]    : | . . . 5 ' ~ ~ . . ' . . . 3 ' . . . . |
hornsVel       : | . . . 4 ' . . . . ' . . . 4 ' . . . . |
```
A single soft flugel or sax note on the 'a' of 1, held for three steps, and a third on the 'a' of 3, also held. The horn is a pad colour under the vocal, not a riff.

```pattern
style: amapiano
card: African/Horns/amapiano
genre: African
subgenre: amapiano
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
register: MIDI 52..76
horns[mono]    : | . . . 3 ' ~ ~ . . ' . . . 5 ' . . . . |
hornsVel       : | . . . 4 ' . . . . ' . . . 4 ' . . . . |
```
Varies verseCell1 in two steps: the first note becomes the third and the second becomes the fifth, so the two held notes cross instead of repeating.

```pattern
style: amapiano
card: African/Horns/amapiano
genre: African
subgenre: amapiano
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
register: MIDI 52..76
horns[mono]    : | . . . 5 ' ~ ~ . . ' . . . 3 ' . 5 . R |
hornsVel       : | . . . 4 ' . . . . ' . . . 4 ' . 5 . 5 |
```
Keeps the two held notes, then adds a fifth on the 'e' of 4 and a root on the 'a' of 4, a soft lift before the drop.


## 8. ethio-jazz


```pattern
style: ethio-jazz
card: African/Horns/ethio-jazz
genre: African
subgenre: ethio-jazz
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 86-110
register: MIDI 48..81
horns[mono]    : | R . 3 . 4 . ' 5 . b7 . R . |
hornsVel       : | 5 . 5 . 5 . ' 5 . 5 . 5 . |
```
The head phrase in unison: root on beat 1, third on the 3rd 16th, fourth on the 5th, fifth on the 7th, flat seventh on the 9th and root on the 11th. The flat seventh is the tezeta colour, and the line is played by trumpet and tenor together.

```pattern
style: ethio-jazz
card: African/Horns/ethio-jazz
genre: African
subgenre: ethio-jazz
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 86-110
register: MIDI 48..81
horns[mono]    : | R . 3 . 3 . ' 5 . b7 . 5 . |
hornsVel       : | 5 . 5 . 4 . ' 5 . 5 . 4 . |
```
Varies verseCell1 in two steps: the fourth becomes the third and the last root becomes the fifth, turning the phrase toward the relative major for one cycle.

```pattern
style: ethio-jazz
card: African/Horns/ethio-jazz
genre: African
subgenre: ethio-jazz
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 86-110
register: MIDI 48..81
horns[mono]    : | R . 3 . 4 . ' R . b7 5 3 R |
hornsVel       : | 5 . 5 . 5 . ' 5 . 5 4 4 5 |
```
Keeps the first group, then turns inside the second group with root, flat seventh, fifth, third and root, the cadence the piano answers.


## 9. gnawa


```pattern
style: gnawa
card: African/Horns/gnawa
genre: African
subgenre: gnawa
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 96-124
register: MIDI 45..74
horns[mono]    : | R ~ . 4 . . ' 5 . b7 . 3 . |
hornsVel       : | 5 . . 5 . . ' 5 . 5 . 5 . |
```
A single sax or trumpet takes the guembri's call: root held across the first group, fourth on the 4th 16th, fifth on the 7th, flat seventh on the 9th and third on the 11th. The line is modal and never harmonised.

```pattern
style: gnawa
card: African/Horns/gnawa
genre: African
subgenre: gnawa
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 96-124
register: MIDI 45..74
horns[mono]    : | R ~ . 5 . . ' 5 . 5 . 3 . |
hornsVel       : | 5 . . 5 . . ' 5 . 5 . 5 . |
```
Varies verseCell1 in two steps: the first fourth becomes a fifth and the flat seventh becomes a fifth, so the call leans toward the next cycle.

```pattern
style: gnawa
card: African/Horns/gnawa
genre: African
subgenre: gnawa
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 96-124
register: MIDI 45..74
horns[mono]    : | R ~ ~ 4 . . ' 5 . 4 3 R . |
hornsVel       : | 5 . . 5 . . ' 5 . 5 5 6 . |
```
Keeps the drone and the first group, then turns in the second group with a fourth, third and root, the small lift that starts a new cycle.
