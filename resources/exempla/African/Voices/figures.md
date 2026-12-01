# African / Voices: Pattern Figures

Structure-only idiomatic vocal figures for all nine African styles. The seven 4/4 styles use a 16-step bar with a 4+4+4+4 grouping; ethio-jazz and gnawa use a 12-step bar with a 6+6 grouping. One token per step: `.` rest, `~` hold, a degree or `+` stack on an attack. Each block has one voices lane and one `voicesVel` lane. `[triad]` is a three-part backing stack, `[mono]` a unison group, `[unison+12]` an octave doubling.

No dataset in _datasets covers African vocal groups, so these blocks carry entry, cut-off, voicing and register only. Syllables, breath and blend must come from recordings.


## 1. afrobeat


```pattern
style: afrobeat
card: African/Voices/afrobeat
genre: African
subgenre: afrobeat
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 48..74
voices[triad]  : | . . . R+3+5 ' ~ ~ . . ' . . . R+3+5 ' ~ ~ . . |
voicesVel      : | . . . 5 ' . . . . ' . . . 5 ' . . . . |
```
The backing group answers the lead with two short triads, one on the 'a' of 1 and one on the 'a' of 3, each held for three steps. The answer is in three-part harmony, with the top voice on the lead's last note.

```pattern
style: afrobeat
card: African/Voices/afrobeat
genre: African
subgenre: afrobeat
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 48..74
voices[triad]  : | . . . 3+5+8 ' ~ ~ . . ' . . . R+4+5 ' ~ ~ . . |
voicesVel      : | . . . 5 ' . . . . ' . . . 6 ' . . . . |
```
Varies verseCell1 in two steps: the first answer opens to a first inversion and the second becomes a sus4, so the two answers are not the same chord.

```pattern
style: afrobeat
card: African/Voices/afrobeat
genre: African
subgenre: afrobeat
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 48..74
voices[triad]  : | . . . R+3+5 ' ~ ~ . . ' . . . R+3+5 ' ~ ~ 3+5+8 . |
voicesVel      : | . . . 5 ' . . . . ' . . . 5 ' . . 6 . |
```
Keeps both answers, then adds a first inversion on the 'and' of 4, a short rising answer that hands the phrase back to the lead.

```pattern
style: afrobeat
card: African/Voices/afrobeat
genre: African
subgenre: afrobeat
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
progression: | Cm | Cm | Fm | Fm | Cm | Cm | Ab | Bb |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..74
voices[triad]  : | . . . R+3+5 ' ~ ~ . . ' . . . R+3+5 ' ~ ~ . . | . . . R+3+5 ' ~ ~ . . ' . . . R+3+5 ' ~ ~ . . | . . . 3+5+8 ' ~ ~ . . ' . . . R+4+5 ' ~ ~ . . | . . . R+3+5 ' ~ ~ . . ' . . . R+3+5 ' ~ ~ R+3+5 3+5+8 | . . . R+3+5 ' ~ ~ . . ' . . . R+3+5 ' ~ ~ . . | . . . R+3+5 ' ~ ~ . . ' . . . R+3+5 ' ~ ~ . . | . . . R+4+5 ' ~ ~ . . ' . . . 3+5+8 ' ~ ~ . . | . . . R+3+5 ' ~ ~ . . ' R+3+5 . 3+5+8 R+3+5 ' R+3+5 ~ 3+5+8 . |
voicesVel      : | . . . 5 ' . . . . ' . . . 5 ' . . . . | . . . 5 ' . . . . ' . . . 5 ' . . . . | . . . 5 ' . . . . ' . . . 5 ' . . . . | . . . 5 ' . . . . ' . . . 5 ' . . 5 6 | . . . 5 ' . . . . ' . . . 5 ' . . . . | . . . 5 ' . . . . ' . . . 5 ' . . . . | . . . 5 ' . . . . ' . . . 5 ' . . . . | . . . 5 ' . . . . ' 5 . 5 5 ' 5 . 6 . |
```
Bars 1, 2, 5 and 6 are the same two answers. Bar 3 opens the first answer and the second (2 steps). Bar 4 adds an answer on the 'and' of 4 and one on the 'a' of 4 (2 steps, last beat). Bar 7 opens both answers (2 steps). Bar 8 answers through beat 3, the 'and' of 3, beat 4 and the 'and' of 4 (4 steps).

```pattern
style: afrobeat
card: African/Voices/afrobeat
genre: African
subgenre: afrobeat
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
progression: | Fm | Fm | Cm | Cm | Ab | Bb | Cm | Cm |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..74
voices[triad]  : | . R+3+5 ~ . ' . 3+5+8 ~ . ' . R+3+5 ~ . ' . R+5+8 ~ . | . R+3+5 ~ . ' . 3+5+8 ~ . ' . R+3+5 ~ . ' . R+5+8 ~ . | . R+3+5 ~ . ' . R+3+5 ~ . ' . R+3+5 ~ . ' . 3+5+8 ~ . | . R+3+5 ~ . ' . 3+5+8 ~ . ' . R+3+5 ~ . ' 3+5+8 R+5+8 ~ R+3+5 | . R+3+5 ~ . ' . 3+5+8 ~ . ' . R+3+5 ~ . ' . R+5+8 ~ . | . R+3+5 ~ . ' . 3+5+8 ~ . ' . R+3+5 ~ . ' . R+5+8 ~ . | . 3+5+8 ~ . ' . 3+5+8 ~ . ' . R+4+5 ~ . ' . R+5+8 ~ . | . R+3+5 ~ . ' . 3+5+8 ~ . ' R+3+5 R+3+5 ~ 3+5+8 ' R+3+5 R+5+8 ~ R+5+8 |
voicesVel      : | . 6 . . ' . 6 . . ' . 6 . . ' . 7 . . | . 6 . . ' . 6 . . ' . 6 . . ' . 7 . . | . 6 . . ' . 6 . . ' . 6 . . ' . 7 . . | . 6 . . ' . 6 . . ' . 6 . . ' 6 7 . 7 | . 6 . . ' . 6 . . ' . 6 . . ' . 7 . . | . 6 . . ' . 6 . . ' . 6 . . ' . 7 . . | . 6 . . ' . 6 . . ' . 6 . . ' . 7 . . | . 6 . . ' . 6 . . ' 6 6 . 6 ' 6 7 . 7 |
```
Bars 1, 2, 5 and 6 carry the chorus answer: four held triads from the 'e' of 1 to the 'e' of 4, higher and louder than the verse. Bar 3 changes the second and fourth answers (2 steps). Bar 4 adds a first inversion on beat 4 and a root triad on the 'a' of 4 (2 steps). Bar 7 opens the first and third answers (2 steps). Bar 8 answers through beat 3, the 'a' of 3, beat 4 and the 'a' of 4 (4 steps).


## 2. afrobeats


```pattern
style: afrobeats
card: African/Voices/afrobeats
genre: African
subgenre: afrobeats
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 50..76
voices[triad]  : | . . R+3+5 ~ ' ~ . . . ' . . 3+5+8 ~ ' ~ . . . |
voicesVel      : | . . 4 . ' . . . . ' . . 5 . ' . . . . |
```
The backing hook is two stacked triads, one on the 'and' of 1 and one on the 'and' of 3, each held for three steps. The group sings in close harmony and leaves the middle of the bar to the lead.

```pattern
style: afrobeats
card: African/Voices/afrobeats
genre: African
subgenre: afrobeats
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 50..76
voices[triad]  : | . . 3+5+8 ~ ' ~ . . . ' . . R+3+5 ~ ' ~ . . . |
voicesVel      : | . . 4 . ' . . . . ' . . 4 . ' . . . . |
```
Varies verseCell1 in two steps: the first stack opens to a first inversion and the second returns to a root triad, so the two answers cross.

```pattern
style: afrobeats
card: African/Voices/afrobeats
genre: African
subgenre: afrobeats
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 50..76
voices[triad]  : | . . R+3+5 ~ ' ~ . . . ' . . 3+5+8 ~ ' ~ R+3+5 . . |
voicesVel      : | . . 4 . ' . . . . ' . . 5 . ' . 6 . . |
```
Keeps both stacks, then adds a root triad on the 'e' of 4, a short pickup into the chorus.


## 3. highlife


```pattern
style: highlife
card: African/Voices/highlife
genre: African
subgenre: highlife
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
register: MIDI 48..76
voices[triad]  : | R+3+5 ~ ~ ~ ' . . . . ' 3+5+8 ~ ~ ~ ' . . . . |
voicesVel      : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
The chorus sings two long triads, one on the One and one on beat 3, each held for four steps, in thirds and sixths. The group is a pad behind the lead, not a rhythm part.

```pattern
style: highlife
card: African/Voices/highlife
genre: African
subgenre: highlife
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
register: MIDI 48..76
voices[triad]  : | 3+5+8 ~ ~ ~ ' . . . . ' R+5+8 ~ ~ ~ ' . . . . |
voicesVel      : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
Varies verseCell1 in two steps: the first triad opens to a first inversion and the second opens to a root-fifth-octave shape, brightening the second half.

```pattern
style: highlife
card: African/Voices/highlife
genre: African
subgenre: highlife
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
register: MIDI 48..76
voices[triad]  : | R+3+5 ~ . . ' . . . . ' 3+5+8 ~ ~ ~ ' R+3+5 . 3+5+8 . |
voicesVel      : | 5 . . . ' . . . . ' 5 . . . ' 6 . 6 . |
```
Keeps the first triad for two steps, holds the second through beat 3, then answers on beat 4 and the 'and' of 4 with a root triad and a first inversion.


## 4. juju


```pattern
style: juju
card: African/Voices/juju
genre: African
subgenre: juju
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
register: MIDI 48..74
voices[triad]  : | . . . . ' R+3+5 ~ . . ' . . . . ' 3+5+8 ~ . . |
voicesVel      : | . . . . ' 4 . . . ' . . . . ' 5 . . . |
```
Two quiet answers in close harmony, one on beat 2 and one on beat 4, each held for two steps. The group answers the lead and the talking drum, and never takes the lead itself.

```pattern
style: juju
card: African/Voices/juju
genre: African
subgenre: juju
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
register: MIDI 48..74
voices[triad]  : | . . . . ' R+4+5 ~ . . ' . . . . ' R+3+5 ~ . . |
voicesVel      : | . . . . ' 4 . . . ' . . . . ' 4 . . . |
```
Varies verseCell1 in two steps: the first answer becomes a sus4 and the second returns to a root triad, so the pair stops being a fixed shape.

```pattern
style: juju
card: African/Voices/juju
genre: African
subgenre: juju
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
register: MIDI 48..74
voices[triad]  : | . . . . ' R+3+5 ~ . . ' . . R+3+5 . ' 3+5+8 ~ R+3+5 . |
voicesVel      : | . . . . ' 4 . . . ' . . 5 . ' 5 . 6 . |
```
Keeps the beat-2 answer, then adds a root triad on the 'and' of 3 and answers the drum on the 'and' of 4.


## 5. soukous


```pattern
style: soukous
card: African/Voices/soukous
genre: African
subgenre: soukous
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-136
register: MIDI 48..76
voices[triad]  : | . . R+3+5 . ' . . 3+5+8 . ' . . R+3+5 . ' . . 3+5+8 . |
voicesVel      : | . . 5 . ' . . 4 . ' . . 5 . ' . . 4 . |
```
Four short chorus answers on the 'and' of each beat, in thirds and sixths. The group answers the lead in the gaps the sebene leaves, and the top voice doubles the guitar line.

```pattern
style: soukous
card: African/Voices/soukous
genre: African
subgenre: soukous
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-136
register: MIDI 48..76
voices[triad]  : | . . R+3+5 . ' . . R+4+5 . ' . . R+3+5 . ' . . R+3+5 . |
voicesVel      : | . . 5 . ' . . 4 . ' . . 5 . ' . . 4 . |
```
Varies verseCell1 in two steps: the second answer becomes a sus4 and the fourth returns to a root triad, so the four answers are not identical.

```pattern
style: soukous
card: African/Voices/soukous
genre: African
subgenre: soukous
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-136
register: MIDI 48..76
voices[triad]  : | . . R+3+5 . ' . . 3+5+8 . ' R+3+5 . 3+5+8 . ' R+3+5 . 3+5+8 . |
voicesVel      : | . . 5 . ' . . 4 . ' 6 . 5 . ' 6 . 6 . |
```
Keeps the first two answers, then answers through beats 3 and 4 with a rising pair of root triads and first inversions.


## 6. mbalax


```pattern
style: mbalax
card: African/Voices/mbalax
genre: African
subgenre: mbalax
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 114-126
register: MIDI 45..72
voices[mono]   : | R ~ ~ . ' . . 3 . ' 5 ~ . . ' . . . . |
voicesVel      : | 5 . . . ' . . 4 . ' 5 . . . ' . . . . |
```
The group answers the griot in unison: a held root on the One, a third on the 'and' of 2 and a fifth on beat 3. One line, no harmony, the whole group on the same note.

```pattern
style: mbalax
card: African/Voices/mbalax
genre: African
subgenre: mbalax
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 114-126
register: MIDI 45..72
voices[mono]   : | R ~ ~ . ' . . 4 . ' 3 ~ . . ' . . . . |
voicesVel      : | 5 . . . ' . . 4 . ' 5 . . . ' . . . . |
```
Varies verseCell1 in two steps: the third becomes a fourth and the fifth becomes a third, so the answer leans back toward the root.

```pattern
style: mbalax
card: African/Voices/mbalax
genre: African
subgenre: mbalax
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 114-126
register: MIDI 45..72
voices[mono]   : | R ~ ~ . ' . . 3 . ' 4 . 5 . ' R . . . |
voicesVel      : | 5 . . . ' . . 4 . ' 5 . 5 . ' 5 . . . |
```
Keeps the held root and the third, then answers on beat 3, the 'and' of 3 and beat 4 with a fourth, fifth and root.


## 7. amapiano


```pattern
style: amapiano
card: African/Voices/amapiano
genre: African
subgenre: amapiano
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
register: MIDI 52..78
voices[unison+12] : | . . . R+8 ' ~ ~ . . ' . . . R+8 ' ~ ~ . . |
voicesVel      : | . . . 4 ' . . . . ' . . . 4 ' . . . . |
```
A soft hook doubled at the octave: the root on the 'a' of 1 and the root on the 'a' of 3, each held for three steps. The group is mixed low and filtered, a texture rather than a lead.

```pattern
style: amapiano
card: African/Voices/amapiano
genre: African
subgenre: amapiano
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
register: MIDI 52..78
voices[unison+12] : | . . . 8 ' ~ ~ . . ' . . . -8 ' ~ ~ . . |
voicesVel      : | . . . 4 ' . . . . ' . . . 4 ' . . . . |
```
Varies verseCell1 in two steps: the first note becomes a single octave and the second drops an octave, so the two halves of the hook answer each other.

```pattern
style: amapiano
card: African/Voices/amapiano
genre: African
subgenre: amapiano
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
register: MIDI 52..78
voices[unison+12] : | . . . R+8 ' ~ ~ . . ' . . . 8 ' ~ R+8 . . |
voicesVel      : | . . . 4 ' . . . . ' . . . 5 ' . 5 . . |
```
Keeps the first octave, turns the second into a single octave and adds a doubled root on the 'a' of 4, a soft lift before the drop.


## 8. ethio-jazz


```pattern
style: ethio-jazz
card: African/Voices/ethio-jazz
genre: African
subgenre: ethio-jazz
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 86-110
register: MIDI 48..74
voices[mono]   : | R ~ ~ . 3 . ' 4 ~ 5 . b7 . |
voicesVel      : | 5 . . . 5 . ' 5 . 5 . 5 . |
```
The group sings the head in unison: root held from beat 1 through the 3rd 16th, third on the 5th 16th, fourth on the 7th, fifth on the 9th and flat seventh on the 11th. One line, the whole group on the same note, the tezeta colour in the flat seventh.

```pattern
style: ethio-jazz
card: African/Voices/ethio-jazz
genre: African
subgenre: ethio-jazz
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 86-110
register: MIDI 48..74
voices[mono]   : | R ~ ~ . 4 . ' 4 ~ 5 . 5 . |
voicesVel      : | 5 . . . 4 . ' 5 . 5 . 4 . |
```
Varies verseCell1 in two steps: the fourth becomes the third and the flat seventh becomes the fifth, turning the phrase toward the relative major.

```pattern
style: ethio-jazz
card: African/Voices/ethio-jazz
genre: African
subgenre: ethio-jazz
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 86-110
register: MIDI 48..74
voices[mono]   : | R ~ ~ . 3 . ' 4 . 5 3 R . |
voicesVel      : | 5 . . . 5 . ' 5 . 5 4 5 . |
```
Keeps the first group, then turns inside the second group with a fifth, third and root, the cadence the horns answer.


## 9. gnawa


```pattern
style: gnawa
card: African/Voices/gnawa
genre: African
subgenre: gnawa
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 96-124
register: MIDI 45..70
voices[mono]   : | R ~ ~ 5 . . ' R ~ b7 . 4 . |
voicesVel      : | 5 . . 5 . . ' 5 . 5 . 5 . |
```
The group response in unison: root held across the first group, fifth on the 4th 16th, root on the second group, flat seventh on the 9th and fourth on the 11th. One line, answered by the guembri's call.

```pattern
style: gnawa
card: African/Voices/gnawa
genre: African
subgenre: gnawa
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 96-124
register: MIDI 45..70
voices[mono]   : | R ~ ~ 4 . . ' R ~ 5 . 4 . |
voicesVel      : | 5 . . 5 . . ' 5 . 5 . 5 . |
```
Varies verseCell1 in two steps: the first fifth becomes a fourth and the flat seventh becomes a fifth, so the response leans toward the next cycle.

```pattern
style: gnawa
card: African/Voices/gnawa
genre: African
subgenre: gnawa
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 96-124
register: MIDI 45..70
voices[mono]   : | R ~ ~ 5 . . ' R . 4 3 R . |
voicesVel      : | 5 . . 5 . . ' 5 . 5 5 6 . |
```
Keeps the drone and the first group, then turns in the second group with a fourth, third and root, the small lift that starts a new cycle.
