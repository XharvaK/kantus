# African / Lead: Pattern Figures

Structure-only idiomatic lead figures for all nine African styles. The seven 4/4 styles use a 16-step bar with a 4+4+4+4 grouping; ethio-jazz and gnawa use a 12-step bar with a 6+6 grouping. One token per step: `.` rest, `~` hold, one degree on each attack. Every block carries `degrees: key`, so the figures are relative to the tonic and the flat third is the key's minor third, not a blue note over a major chord.

No dataset in _datasets covers African lead playing or singing, so these blocks carry phrasing, rests and mode only; ornaments, bends and slides must come from recordings.


## 1. afrobeat


```pattern
style: afrobeat
card: African/Lead/afrobeat
genre: African
subgenre: afrobeat
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 55..86
degrees: key
lead           : | . . . 5 ' ~ b3 . 4 ' . . . R ' ~ b7 . 5 |
leadVel        : | . . . 6 ' . 5 . 5 ' . . . 6 ' . 5 . 5 |
```
A sax answer in the middle of the bar: fifth on the 'a' of 1, flat third on the 'e' of 2, fourth on the 'a' of 2, root on the 'a' of 3, flat seventh on the 'e' of 4 and fifth on the 'a' of 4. Short phrases, wide rests, a blues bend into the flat third.

```pattern
style: afrobeat
card: African/Lead/afrobeat
genre: African
subgenre: afrobeat
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 55..86
degrees: key
lead           : | . . . 5 ' ~ 4 . 4 ' . . . R ' ~ 5 . 5 |
leadVel        : | . . . 6 ' . 5 . 5 ' . . . 6 ' . 5 . 5 |
```
Varies verseCell1 in two steps: the flat third on the 'e' of 2 becomes a fourth and the flat seventh on the 'e' of 4 becomes a fifth, so the phrase turns upward instead of down.

```pattern
style: afrobeat
card: African/Lead/afrobeat
genre: African
subgenre: afrobeat
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 55..86
degrees: key
lead           : | . . . 5 ' ~ b3 . 4 ' 5 . b3 . ' 4 . R . |
leadVel        : | . . . 6 ' . 5 . 5 ' 6 . 5 . ' 5 . 6 . |
```
Keeps the first half of the phrase, then turns through the fifth on beat 3, the flat third on the 'and' of 3, the fourth on beat 4 and the root on the 'and' of 4.

```pattern
style: afrobeat
card: African/Lead/afrobeat
genre: African
subgenre: afrobeat
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
progression: | Cm | Cm | Fm | Fm | Cm | Cm | Ab | Bb |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..86
degrees: key
lead           : | . . . 5 ' ~ b3 . 4 ' . . . R ' ~ b7 . 5 | . . . 5 ' ~ b3 . 4 ' . . . R ' ~ b7 . 5 | . . . 5 ' ~ b7 . 4 ' . . . R ' ~ 4 . 5 | . . . 5 ' ~ b3 . 4 ' . . . R ' ~ b7 4 R | . . . 5 ' ~ b3 . 4 ' . . . R ' ~ b7 . 5 | . . . 5 ' ~ b3 . 4 ' . . . R ' ~ b7 . 5 | . . . b3 ' ~ b3 . 4 ' . . . 4 ' ~ b7 . 5 | . . . 5 ' ~ b3 . 4 ' b3 . 4 R ' b7 b7 5 5 |
leadVel        : | . . . 6 ' . 5 . 5 ' . . . 6 ' . 5 . 5 | . . . 6 ' . 5 . 5 ' . . . 6 ' . 5 . 5 | . . . 6 ' . 5 . 5 ' . . . 6 ' . 5 . 5 | . . . 6 ' . 5 . 5 ' . . . 6 ' . 5 5 6 | . . . 6 ' . 5 . 5 ' . . . 6 ' . 5 . 5 | . . . 6 ' . 5 . 5 ' . . . 6 ' . 5 . 5 | . . . 6 ' . 5 . 5 ' . . . 5 ' . 5 . 5 | . . . 6 ' . 5 . 5 ' 5 . 5 6 ' 5 5 6 5 |
```
Bars 1, 2, 5 and 6 are the same phrase. Bar 3 moves the flat third to the flat seventh and the last flat seventh to a fourth (2 steps). Bar 4 adds a fourth on the 'and' of 4 and a root on the 'a' of 4 (2 steps, last beat). Bar 7 starts on the flat third and turns to a fourth on the 'a' of 3 (2 steps). Bar 8 answers through beat 3, the 'and' of 3, beat 4 and the 'and' of 4 (4 steps).

```pattern
style: afrobeat
card: African/Lead/afrobeat
genre: African
subgenre: afrobeat
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
progression: | Fm | Fm | Cm | Cm | Ab | Bb | Cm | Cm |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..86
degrees: key
lead           : | 8 ~ ~ b7 ' ~ 5 . 4 ' 8 ~ ~ b3 ' . 5 ~ b7 | 8 ~ ~ b7 ' ~ 5 . 4 ' 8 ~ ~ b3 ' . 5 ~ b7 | 8 ~ ~ 5 ' ~ 5 . 4 ' 8 ~ ~ 4 ' . 5 ~ b7 | 8 ~ ~ b7 ' ~ 5 . 4 ' 8 ~ ~ b3 ' b3 5 4 b7 | 8 ~ ~ b7 ' ~ 5 . 4 ' 8 ~ ~ b3 ' . 5 ~ b7 | 8 ~ ~ b7 ' ~ 5 . 4 ' 8 ~ ~ b3 ' . 5 ~ b7 | 5 ~ ~ b7 ' ~ 5 . 4 ' b7 ~ ~ b3 ' . 5 ~ b7 | 8 ~ ~ b7 ' ~ 5 . 4 ' b3 ~ 4 b3 ' b7 5 5 b7 |
leadVel        : | 7 . . 6 ' . 6 . 5 ' 7 . . 6 ' . 6 . 7 | 7 . . 6 ' . 6 . 5 ' 7 . . 6 ' . 6 . 7 | 7 . . 6 ' . 6 . 5 ' 7 . . 6 ' . 6 . 7 | 7 . . 6 ' . 6 . 5 ' 7 . . 6 ' 6 6 6 7 | 7 . . 6 ' . 6 . 5 ' 7 . . 6 ' . 6 . 7 | 7 . . 6 ' . 6 . 5 ' 7 . . 6 ' . 6 . 7 | 7 . . 6 ' . 6 . 5 ' 7 . . 6 ' . 6 . 7 | 7 . . 6 ' . 6 . 5 ' 6 . 6 6 ' 6 6 7 7 |
```
Bars 1, 2, 5 and 6 play the chorus line an octave up: octave on the One, flat seventh on the 'a' of 1, fifth on the 'e' of 2, fourth on the 'a' of 2 and octave again on beat 3. Bar 3 moves the flat seventh to a fifth and the flat third to a fourth (2 steps). Bar 4 adds a flat third on beat 4 and a fourth on the 'and' of 4 (2 steps). Bar 7 starts on the fifth and turns to the flat seventh (2 steps). Bar 8 answers through beat 3, the 'and' of 3, beat 4 and the 'and' of 4 (4 steps).


## 2. afrobeats


```pattern
style: afrobeats
card: African/Lead/afrobeats
genre: African
subgenre: afrobeats
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 60..88
degrees: key
lead           : | . . 5 . ' b3 . R . ' . . 4 . ' b3 . R . |
leadVel        : | . . 5 . ' 4 . 5 . ' . . 4 . ' 5 . 4 . |
```
A pentatonic hook: fifth on the 'and' of 1, flat third on beat 2, root on the 'and' of 2, fourth on the 'and' of 3, flat third on beat 4 and root on the 'and' of 4. Short, singable and played on guitar or a soft synth lead.

```pattern
style: afrobeats
card: African/Lead/afrobeats
genre: African
subgenre: afrobeats
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 60..88
degrees: key
lead           : | . . 5 . ' 4 . R . ' . . 4 . ' 5 . R . |
leadVel        : | . . 5 . ' 4 . 5 . ' . . 4 . ' 4 . 4 . |
```
Varies verseCell1 in two steps: the flat third on beat 2 becomes a fourth and the flat third on beat 4 becomes a fifth, so the hook opens at the end.

```pattern
style: afrobeats
card: African/Lead/afrobeats
genre: African
subgenre: afrobeats
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 60..88
degrees: key
lead           : | . . 5 . ' b3 . . . ' 4 . R . ' b7 . R . |
leadVel        : | . . 5 . ' 4 . . . ' 6 . 5 . ' 5 . 6 . |
```
Keeps the first two notes, then turns through the fourth on beat 3, the root on the 'and' of 3, the flat seventh on beat 4 and the root on the 'and' of 4.


## 3. highlife


```pattern
style: highlife
card: African/Lead/highlife
genre: African
subgenre: highlife
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
register: MIDI 55..88
degrees: key
lead           : | 8 . 5 . ' 6 . 5 . ' 3 . 5 . ' 6 . 8 . |
leadVel        : | 6 . 5 . ' 5 . 5 . ' 5 . 5 . ' 5 . 6 . |
```
A major-pentatonic lead line: octave on the One, fifth on the 'and' of 1, sixth on the 'e' of 2, fifth on the 'and' of 2, major third on beat 3, fifth on the 'and' of 3, sixth on beat 4 and octave on the 'and' of 4. The major third is the highlife sound and the line is played on guitar or horn.

```pattern
style: highlife
card: African/Lead/highlife
genre: African
subgenre: highlife
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
register: MIDI 55..88
degrees: key
lead           : | 8 . 5 . ' 6 . 3 . ' 3 . 5 . ' 5 . 8 . |
leadVel        : | 6 . 5 . ' 5 . 5 . ' 5 . 5 . ' 5 . 6 . |
```
Varies verseCell1 in two steps: the fifth on the 'and' of 2 drops to the major third and the sixth on the 'and' of 4 drops to the fifth, the small turn a highlife lead uses at the phrase end.

```pattern
style: highlife
card: African/Lead/highlife
genre: African
subgenre: highlife
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
register: MIDI 55..88
degrees: key
lead           : | 8 . 5 . ' . . . . ' 5 . 6 . ' 5 . 3 . |
leadVel        : | 6 . 5 . ' . . . . ' 6 . 5 . ' 5 . 6 . |
```
Keeps the first half, then walks down through the fifth, sixth, fifth and major third across beats 3 and 4.


## 4. juju


```pattern
style: juju
card: African/Lead/juju
genre: African
subgenre: juju
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
register: MIDI 57..86
degrees: key
lead           : | 5 ~ ~ . ' . . . 3 ' ~ ~ . . ' 6 . 5 . |
leadVel        : | 5 . . . ' . . . 5 ' . . . . ' 5 . 5 . |
```
A pedal-steel or guitar lead with long notes: fifth held for three steps from the One, major third held from the 'a' of 2, a sixth on beat 4 and a fifth on the 'and' of 4. The slides between the notes are the style.

```pattern
style: juju
card: African/Lead/juju
genre: African
subgenre: juju
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
register: MIDI 57..86
degrees: key
lead           : | 5 ~ ~ . ' . . . 4 ' ~ ~ . . ' 5 . 5 . |
leadVel        : | 5 . . . ' . . . 5 ' . . . . ' 5 . 5 . |
```
Varies verseCell1 in two steps: the major third on the 'a' of 2 becomes a fourth and the sixth on beat 4 becomes a fifth, so the line leans back to the root.

```pattern
style: juju
card: African/Lead/juju
genre: African
subgenre: juju
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
register: MIDI 57..86
degrees: key
lead           : | 5 ~ ~ . ' . . 3 ~ ' 5 . 6 . ' 5 . . . |
leadVel        : | 5 . . . ' . . 5 . ' 5 . 5 . ' 6 . . . |
```
Keeps the first held note, then turns through the major third on the 'and' of 2, the fifth on beat 3, the sixth on the 'and' of 3 and the fifth on beat 4.


## 5. soukous


```pattern
style: soukous
card: African/Lead/soukous
genre: African
subgenre: soukous
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-136
register: MIDI 64..91
degrees: key
lead           : | 8 5 6 5 ' 8 5 3 5 ' 8 5 6 5 ' 8 5 3 5 |
leadVel        : | 6 4 5 4 ' 5 4 5 5 ' 6 4 5 4 ' 5 4 5 5 |
```
A sebene lead in continuous 16ths: octave, fifth, sixth and fifth, then octave, fifth, major third and fifth, repeated with the octave on beat 3. One note at a time, fast and even, the top line over the guitar interlock.

```pattern
style: soukous
card: African/Lead/soukous
genre: African
subgenre: soukous
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-136
register: MIDI 64..91
degrees: key
lead           : | 8 5 6 6 ' 8 5 3 5 ' 8 5 6 6 ' 8 5 3 5 |
leadVel        : | 6 4 5 4 ' 5 4 5 5 ' 6 4 5 4 ' 5 4 5 5 |
```
Varies verseCell1 in two steps: the fifth on the 'a' of 1 and the 'a' of 3 rises to the sixth, the small displacement that keeps the sebene from sounding looped.

```pattern
style: soukous
card: African/Lead/soukous
genre: African
subgenre: soukous
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-136
register: MIDI 64..91
degrees: key
lead           : | 8 5 6 5 ' 8 5 . . ' . . . . ' 5 8 3 8 |
leadVel        : | 6 4 5 4 ' 5 4 . . ' . . . . ' 5 6 5 6 |
```
Keeps the first two beats, then drops beat 3 and turns beat 4 upward through the fifth and octave to a last octave on the 'a' of 4.


## 6. mbalax


```pattern
style: mbalax
card: African/Lead/mbalax
genre: African
subgenre: mbalax
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 114-126
register: MIDI 58..86
degrees: key
lead           : | 5 b3 . 4 ' . 5 . b7 ' . . 5 . ' 4 . b3 . |
leadVel        : | 6 5 . 5 ' . 5 . 6 ' . . 5 . ' 5 . 5 . |
```
A sabar-derived sax line: fifth on the One, flat third on the 'e' of 1, fourth on the 'a' of 1, fifth on the 'e' of 2, flat seventh on the 'a' of 2, then fifth, fourth and flat third across beats 3 and 4. The rhythm of the line follows the nder.

```pattern
style: mbalax
card: African/Lead/mbalax
genre: African
subgenre: mbalax
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 114-126
register: MIDI 58..86
degrees: key
lead           : | 5 b3 . b3 ' . 5 . b7 ' . . 5 . ' 5 . b3 . |
leadVel        : | 6 5 . 5 ' . 5 . 6 ' . . 5 . ' 5 . 5 . |
```
Varies verseCell1 in two steps: the fourth on the 'a' of 1 becomes a flat third and the fourth on beat 4 becomes a fifth, so the line closes upward.

```pattern
style: mbalax
card: African/Lead/mbalax
genre: African
subgenre: mbalax
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 114-126
register: MIDI 58..86
degrees: key
lead           : | 5 b3 . 4 ' . . . . ' 5 . b7 . ' 5 . R . |
leadVel        : | 6 5 . 5 ' . . . . ' 6 . 5 . ' 5 . 6 . |
```
Keeps the first half, then turns through the fifth on beat 3, the flat seventh on the 'and' of 3, the fifth on beat 4 and the root on the 'and' of 4.


## 7. amapiano


```pattern
style: amapiano
card: African/Lead/amapiano
genre: African
subgenre: amapiano
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
register: MIDI 60..84
degrees: key
lead           : | . . . 5 ' ~ ~ . . ' . . . 4 ' ~ R . . |
leadVel        : | . . . 4 ' . . . . ' . . . 4 ' . 5 . . |
```
A soft flute or synth lead: fifth on the 'a' of 1, held for three steps, then a fourth on the 'a' of 3 and a root on the 'e' of 4. Two long notes and one answer, filtered and laid back.

```pattern
style: amapiano
card: African/Lead/amapiano
genre: African
subgenre: amapiano
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
register: MIDI 60..84
degrees: key
lead           : | . . . b3 ' ~ ~ . . ' . . . 5 ' ~ R . . |
leadVel        : | . . . 4 ' . . . . ' . . . 4 ' . 5 . . |
```
Varies verseCell1 in two steps: the first fifth becomes a flat third and the fourth becomes a fifth, so the two held notes cross.

```pattern
style: amapiano
card: African/Lead/amapiano
genre: African
subgenre: amapiano
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
register: MIDI 60..84
degrees: key
lead           : | . . . 5 ' ~ ~ . . ' . . . 4 ' ~ b3 . R |
leadVel        : | . . . 4 ' . . . . ' . . . 4 ' . 5 . 5 |
```
Keeps the first held note, then turns the second into a fourth and adds a flat third on the 'e' of 4 and a root on the 'a' of 4.


## 8. ethio-jazz


```pattern
style: ethio-jazz
card: African/Lead/ethio-jazz
genre: African
subgenre: ethio-jazz
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 86-110
register: MIDI 55..84
degrees: key
lead           : | 5 . 4 . b3 . ' 4 . 5 . b7 . |
leadVel        : | 5 . 5 . 5 . ' 5 . 5 . 5 . |
```
A tezeta sax line: fifth on beat 1, fourth on the 3rd 16th, flat third on the 5th, fourth on the 7th, fifth on the 9th and flat seventh on the 11th. The flat third and flat seventh are the mode, and the line is played with a wide, vocal vibrato.

```pattern
style: ethio-jazz
card: African/Lead/ethio-jazz
genre: African
subgenre: ethio-jazz
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 86-110
register: MIDI 55..84
degrees: key
lead           : | 5 . 4 . 4 . ' 4 . 5 . 5 . |
leadVel        : | 5 . 5 . 5 . ' 5 . 5 . 5 . |
```
Varies verseCell1 in two steps: the flat third becomes a fourth and the flat seventh becomes a fifth, turning the phrase toward the relative major for one cycle.

```pattern
style: ethio-jazz
card: African/Lead/ethio-jazz
genre: African
subgenre: ethio-jazz
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 86-110
register: MIDI 55..84
degrees: key
lead           : | 5 . 4 . b3 . ' 4 . b7 5 b3 R |
leadVel        : | 5 . 5 . 5 . ' 5 . 5 4 5 6 |
```
Keeps the first group, then turns inside the second group with a fourth, flat seventh, fifth, flat third and root, the cadence the piano answers.


## 9. gnawa


```pattern
style: gnawa
card: African/Lead/gnawa
genre: African
subgenre: gnawa
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 96-124
register: MIDI 48..77
degrees: key
lead           : | R . 4 . 5 . ' b7 5 4 . b3 . |
leadVel        : | 5 . 5 . 5 . ' 5 5 5 . 5 . |
```
A guembri-like vocal line on sax or voice: root on beat 1, fourth on the 3rd 16th, fifth on the 5th, flat seventh on the 7th, fifth on the 8th, fourth on the 9th and flat third on the 11th. The line is modal and never harmonised.

```pattern
style: gnawa
card: African/Lead/gnawa
genre: African
subgenre: gnawa
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 96-124
register: MIDI 48..77
degrees: key
lead           : | R . 5 . 5 . ' b7 5 b3 . b3 . |
leadVel        : | 5 . 5 . 5 . ' 5 5 5 . 5 . |
```
Varies verseCell1 in two steps: the first fourth becomes a fifth and the second fourth becomes a flat third, so the line leans toward the next cycle.

```pattern
style: gnawa
card: African/Lead/gnawa
genre: African
subgenre: gnawa
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 96-124
register: MIDI 48..77
degrees: key
lead           : | R . 4 . 5 . ' 5 . b7 4 R . |
leadVel        : | 5 . 5 . 5 . ' 5 . 5 5 6 . |
```
Keeps the drone and the first group, then turns in the second group with a fifth, flat seventh, fourth and root, the small lift that starts a new cycle.
