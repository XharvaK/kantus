# Metal / Lead: Pattern Figures

Structure-only idiomatic lead-guitar figures for all twelve Metal styles. A lead line is a single voice, never chord-block comping: the figures show the mode, the rests, the target notes and where the line bends or holds, with one scale degree per attack. Timing and velocity come from recordings; no open dataset covers Metal/Lead, so the figures are structure only.

## 1. doom-metal

```pattern
style: doom-metal
card: Metal/Lead/doom-metal
genre: Metal
subgenre: doom-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
register: MIDI 52..79
degrees: key
lead : | R ~ ~ ~ ' ~ ~ . . ' b3 ~ ~ ~ ' ~ ~ . . |
leadVel : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
A slow modal line on the tonic: the root is held for six 16ths with a wide vibrato, then the flat third answers on beat 3 and is held with a wide vibrato to the bar end. The rests are as long as the notes.

```pattern
style: doom-metal
card: Metal/Lead/doom-metal
genre: Metal
subgenre: doom-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
register: MIDI 52..79
degrees: key
lead : | R ~ ~ ~ ' ~ ~ . . ' b3 ~ ~ ~ ' b3 ~ 4 ~ |
leadVel : | 6 . . . ' . . . . ' 5 . . . ' 6 . 5 . |
```
Varies verseCell1 in 3 places: the held note is re-attacked on beat 4, a new fourth enters on the 'and' of 4 and the new note is held through the 'a' of 4.

```pattern
style: doom-metal
card: Metal/Lead/doom-metal
genre: Metal
subgenre: doom-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
register: MIDI 52..79
degrees: key
lead : | R ~ ~ ~ ' ~ ~ ~ ~ ' b3 ~ ~ ~ ' 5 ~ ~ ~ |
leadVel : | 6 . . . ' . . . . ' 5 . . . ' 6 . . . |
```
One bar: the first two beats keep the anchor. In the rest of the bar, the held note is re-attacked on beat 4, the new note is held through the 'and' of 4 and the new note is held through the 'a' of 4.

```pattern
style: doom-metal
card: Metal/Lead/doom-metal
genre: Metal
subgenre: doom-metal
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
progression: | Em | Em | C | C | Em | Em | C | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..79
degrees: key
lead : | R ~ ~ ~ ' ~ ~ . . ' 5 ~ ~ ~ ' ~ ~ . . | R ~ ~ ~ ' ~ ~ . . ' 5 ~ ~ ~ ' ~ ~ . . | R ~ ~ ~ ' ~ ~ . . ' 5 ~ ~ ~ ' ~ ~ 5 ~ | R ~ ~ ~ ' ~ ~ . . ' 5 ~ ~ ~ ' 5 ~ 4 ~ | R ~ ~ ~ ' ~ ~ . . ' 5 ~ ~ ~ ' ~ ~ . . | R ~ ~ ~ ' ~ ~ . . ' 5 ~ ~ ~ ' ~ ~ . . | R ~ ~ ~ ' ~ ~ . . ' 5 ~ ~ ~ ' ~ ~ 5 ~ | R ~ ~ ~ ' ~ ~ . . ' 5 ~ 4 ~ ' 5 ~ R ~ |
leadVel : | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . 6 . | 6 . . . ' . . . . ' 5 . . . ' 6 . 5 . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . 6 . | 6 . . . ' . . . . ' 6 . 5 . ' 6 . 5 . |
```
Bars 1, 2, 5 and 6 keep the anchor. Bar 3: a new fifth enters on the 'and' of 4 and the new note is held through the 'a' of 4; bar 4: the held note is re-attacked on beat 4, a new fourth enters on the 'and' of 4 and the new note is held through the 'a' of 4; bar 7 repeats bar 3; bar 8: the held note is re-attacked on the 'and' of 3, the held note is re-attacked on beat 4, a new root enters on the 'and' of 4 and the new note is held through the 'a' of 4.

```pattern
style: doom-metal
card: Metal/Lead/doom-metal
genre: Metal
subgenre: doom-metal
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
progression: | Em | C | G | D | Em | C | D | Em |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..79
degrees: key
lead : | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' . . . . | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' . . . . | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' . . R ~ | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' 5 ~ R ~ | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' . . . . | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' . . . . | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' . . R ~ | R ~ ~ ~ ' . . . . ' b3 ~ 4 ~ ' 5 ~ R ~ |
leadVel : | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . 7 . | 7 . . . ' . . . . ' 7 . . . ' 7 . 6 . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . 7 . | 7 . . . ' . . . . ' 6 . 6 . ' 7 . 6 . |
```
The chorus lifts: the line holds the root and fifth longer and plays them louder. Bar 3: a new root enters on the 'and' of 4 and the new note is held through the 'a' of 4; bar 4: a new fifth enters on beat 4, the new note is held through the 'e' of 4, a new root enters on the 'and' of 4 and the new note is held through the 'a' of 4; bar 7 repeats bar 3; bar 8: the fifth on beat 3 moves to the flat third, the held note is re-attacked on the 'and' of 3, a new fifth enters on beat 4, the new note is held through the 'e' of 4, a new root enters on the 'and' of 4 and the new note is held through the 'a' of 4.

## 2. sludge

```pattern
style: sludge
card: Metal/Lead/sludge
genre: Metal
subgenre: sludge
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-86
register: MIDI 52..84
degrees: key
lead : | R ~ x b3 ' ~ . 4 ~ ' x 5 ~ ~ ' ~ ~ . . |
leadVel : | 7 . 4 6 ' . . 6 . ' 4 7 . . ' . . . . |
```
A blues-scale noise line: a bent root, a dead-note scrape, the flat third, the fourth, another scrape and a long fifth. The phrasing is behind the beat and the dead notes are as loud as the pitches.

```pattern
style: sludge
card: Metal/Lead/sludge
genre: Metal
subgenre: sludge
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-86
register: MIDI 52..84
degrees: key
lead : | R ~ x b3 ' ~ . 4 ~ ' x 5 ~ ~ ' ~ b7 ~ ~ |
leadVel : | 7 . 4 6 ' . . 6 . ' 4 7 . . ' . 6 . . |
```
Varies verseCell1 in 3 places: the held note is re-attacked on the 'e' of 4, the new note is held through the 'and' of 4 and the new note is held through the 'a' of 4.

```pattern
style: sludge
card: Metal/Lead/sludge
genre: Metal
subgenre: sludge
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-86
register: MIDI 52..84
degrees: key
lead : | R ~ x b3 ' ~ . 4 ~ ' 5 ~ x b7 ' ~ . R ~ |
leadVel : | 7 . 4 6 ' . . 6 . ' 7 . 4 6 ' . . 6 . |
```
One bar: the first two beats keep the anchor. In the rest of the bar, the dead note on beat 3 becomes a fifth, the fifth on the 'e' of 3 is absorbed into the hold, the held note is re-attacked on the 'and' of 3, the held note is re-attacked on the 'a' of 3, the hold on the 'e' of 4 is cut, a new root enters on the 'and' of 4 and the new note is held through the 'a' of 4.

## 3. thrash

```pattern
style: thrash
card: Metal/Lead/thrash
genre: Metal
subgenre: thrash
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-210
register: MIDI 55..88
degrees: key
lead : | R b3 4 5 ' b7 5 4 b3 ' R b3 4 5 ' b7 5 4 b3 |
leadVel : | 8 6 7 6 ' 8 6 7 5 ' 8 6 7 6 ' 8 6 7 5 |
```
A continuous alternate-picked 16th line: root, flat third, fourth, fifth, flat seventh, back down through the fourth to the flat third, then the same shape repeats from beat 3. The picking is even and the accents fall on the first and fifth 16th.

```pattern
style: thrash
card: Metal/Lead/thrash
genre: Metal
subgenre: thrash
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-210
register: MIDI 55..88
degrees: key
lead : | R b3 4 5 ' b7 5 4 x ' R b3 4 5 ' b7 5 4 x |
leadVel : | 8 6 7 6 ' 8 6 7 4 ' 8 6 7 6 ' 8 6 7 4 |
```
Varies verseCell1 in 2 places: the flat third on the 'a' of 2 becomes a dead note and the flat third on the 'a' of 4 becomes a dead note.

```pattern
style: thrash
card: Metal/Lead/thrash
genre: Metal
subgenre: thrash
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-210
register: MIDI 55..88
degrees: key
lead : | R b3 4 5 ' b7 5 4 b3 ' R b7 5 4 ' b3 R 5 R |
leadVel : | 8 6 7 6 ' 8 6 7 5 ' 8 7 8 7 ' 8 7 8 9 |
```
One bar: the first two beats keep the anchor. In the rest of the bar, the flat third on the 'e' of 3 moves to the flat seventh, the fourth on the 'and' of 3 moves to the fifth, the fifth on the 'a' of 3 moves to the fourth, the flat seventh on beat 4 moves to the flat third, the fifth on the 'e' of 4 moves to the root, the fourth on the 'and' of 4 moves to the fifth and the flat third on the 'a' of 4 moves to the root.

## 4. death-metal

```pattern
style: death-metal
card: Metal/Lead/death-metal
genre: Metal
subgenre: death-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 190-244
register: MIDI 52..88
degrees: key
lead : | R b2 b3 4 ' b5 5 b5 4 ' R b2 b3 4 ' b5 5 b5 4 |
leadVel : | 8 5 6 5 ' 8 5 6 5 ' 8 5 6 5 ' 8 5 6 5 |
```
A chromatic 16th line: root, flat second, flat third, fourth, tritone, fifth, back through the tritone to the fourth. The line is played with alternate picking and a wide vibrato on the tritone; the flat second is the passing tone that gives it the death-metal colour.

```pattern
style: death-metal
card: Metal/Lead/death-metal
genre: Metal
subgenre: death-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 190-244
register: MIDI 52..88
degrees: key
lead : | R b2 b3 4 ' b5 5 b5 x ' R b2 b3 4 ' b5 5 b5 x |
leadVel : | 8 5 6 5 ' 8 5 6 4 ' 8 5 6 5 ' 8 5 6 4 |
```
Varies verseCell1 in 2 places: the fourth on the 'a' of 2 becomes a dead note and the fourth on the 'a' of 4 becomes a dead note.

```pattern
style: death-metal
card: Metal/Lead/death-metal
genre: Metal
subgenre: death-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 190-244
register: MIDI 52..88
degrees: key
lead : | R b2 b3 4 ' b5 5 b5 4 ' R b2 b3 4 ' 5 b5 4 R |
leadVel : | 8 5 6 5 ' 8 5 6 5 ' 8 7 8 7 ' 8 7 8 9 |
```
One bar: the first two beats keep the anchor. In the rest of the bar, the tritone on beat 4 moves to the fifth, the fifth on the 'e' of 4 moves to the tritone, the tritone on the 'and' of 4 moves to the fourth and the fourth on the 'a' of 4 moves to the root.

## 5. black-metal

```pattern
style: black-metal
card: Metal/Lead/black-metal
genre: Metal
subgenre: black-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-212
register: MIDI 60..88
degrees: key
lead : | 5 b7 8 b7 ' 5 4 2 4 ' 5 b7 8 b7 ' 5 4 2 4 |
leadVel : | 7 5 6 5 ' 7 5 6 5 ' 7 5 6 5 ' 7 5 6 5 |
```
A high tremolo melody on the fifth: fifth, flat seventh, octave, flat seventh, fifth, fourth, second, fourth. The line is picked continuously and left to wash; the octave is the highest point and the second is the cold passing tone.

```pattern
style: black-metal
card: Metal/Lead/black-metal
genre: Metal
subgenre: black-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-212
register: MIDI 60..88
degrees: key
lead : | 5 b7 8 b7 ' 5 4 2 x ' 5 b7 8 b7 ' 5 4 2 x |
leadVel : | 7 5 6 5 ' 7 5 6 4 ' 7 5 6 5 ' 7 5 6 4 |
```
Varies verseCell1 in 2 places: the fourth on the 'a' of 2 becomes a dead note and the fourth on the 'a' of 4 becomes a dead note.

```pattern
style: black-metal
card: Metal/Lead/black-metal
genre: Metal
subgenre: black-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-212
register: MIDI 60..88
degrees: key
lead : | 5 b7 8 b7 ' 5 4 2 4 ' 5 b7 8 4 ' 2 4 5 R |
leadVel : | 7 5 6 5 ' 7 5 6 5 ' 7 6 7 6 ' 7 6 8 7 |
```
One bar: the first two beats keep the anchor. In the rest of the bar, the flat seventh on the 'a' of 3 moves to the fourth, the fifth on beat 4 moves to the second, the second on the 'and' of 4 moves to the fifth and the fourth on the 'a' of 4 moves to the root.

## 6. power-metal

```pattern
style: power-metal
card: Metal/Lead/power-metal
genre: Metal
subgenre: power-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-188
register: MIDI 59..88
degrees: key
lead : | R 2 b3 4 ' 5 7 8 7 ' R 2 b3 4 ' 5 7 8 7 |
leadVel : | 8 6 7 6 ' 8 6 7 6 ' 8 6 7 6 ' 8 6 7 6 |
```
A harmonic-minor run: root, second, flat third, fourth, fifth, major seventh, octave, major seventh. The major seventh is the leading tone that gives the line its classical lift; the picking is alternate and even.

```pattern
style: power-metal
card: Metal/Lead/power-metal
genre: Metal
subgenre: power-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-188
register: MIDI 59..88
degrees: key
lead : | R 2 b3 4 ' 5 7 8 x ' R 2 b3 4 ' 5 7 8 x |
leadVel : | 8 6 7 6 ' 8 6 7 4 ' 8 6 7 6 ' 8 6 7 4 |
```
Varies verseCell1 in 2 places: the major seventh on the 'a' of 2 becomes a dead note and the major seventh on the 'a' of 4 becomes a dead note.

```pattern
style: power-metal
card: Metal/Lead/power-metal
genre: Metal
subgenre: power-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-188
register: MIDI 59..88
degrees: key
lead : | R 2 b3 4 ' 5 7 8 7 ' R 2 b3 4 ' 5 7 8 R |
leadVel : | 8 6 7 6 ' 8 6 7 6 ' 8 7 8 7 ' 8 7 9 9 |
```
One bar: the first two beats keep the anchor. In the rest of the bar, the major seventh on the 'a' of 4 moves to the root.

## 7. metalcore

```pattern
style: metalcore
card: Metal/Lead/metalcore
genre: Metal
subgenre: metalcore
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-190
register: MIDI 55..86
degrees: key
lead : | R ~ ~ ~ ' . . 5 ~ ' . . b3 ~ ' . . R ~ |
leadVel : | 6 . . . ' . . 6 . ' . . 6 . ' . . 6 . |
```
A melodic lead phrase in the chorus mould: the root is held for four 16ths, then the fifth, the flat third and the root answer in two-16th notes with breath between them. The line is simple, vocal and leaves space for the singer.

```pattern
style: metalcore
card: Metal/Lead/metalcore
genre: Metal
subgenre: metalcore
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-190
register: MIDI 55..86
degrees: key
lead : | R ~ ~ ~ ' . . 5 ~ ' . . 4 ~ ' . . R ~ |
leadVel : | 6 . . . ' . . 6 . ' . . 6 . ' . . 6 . |
```
Varies verseCell1 in 1 place: the flat third on the 'and' of 3 moves to the fourth.

```pattern
style: metalcore
card: Metal/Lead/metalcore
genre: Metal
subgenre: metalcore
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-190
register: MIDI 55..86
degrees: key
lead : | R ~ ~ ~ ' . . 5 ~ ' R ~ 5 ~ ' 4 ~ R ~ |
leadVel : | 6 . . . ' . . 6 . ' 6 . 6 . ' 5 . 6 . |
```
One bar: the first two beats keep the anchor. In the rest of the bar, a new root enters on beat 3, the new note is held through the 'e' of 3, the flat third on the 'and' of 3 moves to the fifth, a new fourth enters on beat 4 and the new note is held through the 'e' of 4.

## 8. djent

```pattern
style: djent
card: Metal/Lead/djent
genre: Metal
subgenre: djent
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-150
register: MIDI 55..84
degrees: key
lead : | R ~ ~ ~ ' ~ ~ . . ' 5 ~ ~ ~ ' . . . . |
leadVel : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
A sparse clean lead: the root is held for six 16ths with a slow vibrato, then the fifth for four 16ths. The gaps are long and deliberate, so the line floats over the displaced riff instead of following it.

```pattern
style: djent
card: Metal/Lead/djent
genre: Metal
subgenre: djent
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-150
register: MIDI 55..84
degrees: key
lead : | R ~ ~ ~ ' ~ ~ . . ' 5 ~ 4 ~ ' . . . . |
leadVel : | 6 . . . ' . . . . ' 6 . 5 . ' . . . . |
```
Varies verseCell1 in 1 place: the held note is re-attacked on the 'and' of 3.

```pattern
style: djent
card: Metal/Lead/djent
genre: Metal
subgenre: djent
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-150
register: MIDI 55..84
degrees: key
lead : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' 4 ~ ~ ~ |
leadVel : | 6 . . . ' . . . . ' 6 . . . ' 5 . . . |
```
One bar: the first two beats keep the anchor. In the rest of the bar, a new fourth enters on beat 4, the new note is held through the 'e' of 4, the new note is held through the 'and' of 4 and the new note is held through the 'a' of 4.

## 9. nu-metal

```pattern
style: nu-metal
card: Metal/Lead/nu-metal
genre: Metal
subgenre: nu-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-106
register: MIDI 52..79
degrees: key
lead : | R ~ R ~ ' 5 ~ R ~ ' 5 ~ b7 ~ ' R ~ 5 ~ |
leadVel : | 7 . 7 . ' 6 . 7 . ' 6 . 6 . ' 7 . 6 . |
```
A short repeated motif on the root and fifth, with the flat seventh as the answer; every note is two 16ths and the phrase loops without a breath, sitting behind the vocal.

```pattern
style: nu-metal
card: Metal/Lead/nu-metal
genre: Metal
subgenre: nu-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-106
register: MIDI 52..79
degrees: key
lead : | R ~ R x ' 5 ~ R ~ ' 5 ~ b7 x ' R ~ 5 ~ |
leadVel : | 7 . 7 5 ' 6 . 7 . ' 6 . 6 5 ' 7 . 6 . |
```
Varies verseCell1 in 2 places: the held note is re-attacked on the 'a' of 1 and the held note is re-attacked on the 'a' of 3.

```pattern
style: nu-metal
card: Metal/Lead/nu-metal
genre: Metal
subgenre: nu-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-106
register: MIDI 52..79
degrees: key
lead : | R ~ R ~ ' 5 ~ R ~ ' 5 ~ b7 ~ ' R ~ R ~ |
leadVel : | 7 . 7 . ' 6 . 7 . ' 6 . 6 . ' 7 . 7 . |
```
One bar: the first two beats keep the anchor. In the rest of the bar, the fifth on the 'and' of 4 moves to the root.

## 10. prog-metal-7-8

```pattern
style: prog-metal-7-8
card: Metal/Lead/prog-metal-7-8
genre: Metal
subgenre: prog-metal-7-8
part: verseCell1
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 104-142
register: MIDI 55..88
degrees: key
lead : | R ~ ~ 4 ' ~ ~ 5 ~ ' b7 ~ 8 ~ R ~ |
leadVel : | 6 . . 5 ' . . 6 . ' 5 . 6 . 5 . |
```
A modal line that follows the 4+4+6 grouping: root for three 16ths, fourth for three, then the fifth late in the second 4-group and the flat seventh, octave and root in two-16th notes inside the 6-group. The rests between the long notes are what make the 7/8 group audible.

```pattern
style: prog-metal-7-8
card: Metal/Lead/prog-metal-7-8
genre: Metal
subgenre: prog-metal-7-8
part: verseCell2
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 104-142
register: MIDI 55..88
degrees: key
lead : | R ~ ~ 4 ' ~ ~ 5 ~ ' x . 8 ~ R x |
leadVel : | 6 . . 5 ' . . 6 . ' 4 . 6 . 5 4 |
```
Varies verseCell1 in 3 places: the flat seventh on the first 16th of the closing 6-group becomes a dead note, the hold on the second 16th of the closing 6-group is cut and the held note is re-attacked on the last 16th of the closing 6-group.

```pattern
style: prog-metal-7-8
card: Metal/Lead/prog-metal-7-8
genre: Metal
subgenre: prog-metal-7-8
part: turnaround
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 104-142
register: MIDI 55..88
degrees: key
lead : | R ~ ~ 4 ' ~ ~ 5 ~ ' b7 ~ 8 ~ R ~ |
leadVel : | 7 . . 6 ' . . 7 . ' 6 . 7 . 6 . |
```
One bar: the opening two groups keep the anchor and the beat repeats.

## 11. prog-metal-11-8

```pattern
style: prog-metal-11-8
card: Metal/Lead/prog-metal-11-8
genre: Metal
subgenre: prog-metal-11-8
part: verseCell1
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 92-136
register: MIDI 55..88
degrees: key
lead : | R ~ ~ 4 ' ~ ~ 5 ~ ' ~ ~ ~ ~ b7 ~ ' ~ ~ 8 ~ ' ~ ~ ~ ~ |
leadVel : | 6 . . 5 ' . . 6 . ' . . . . 5 . ' . . 6 . ' . . . . |
```
An 11/8 line that breathes with the 4+4+6+4+4 bar: root and fourth in the first two 4-groups, a long fifth that begins late in the second 4-group and runs through the 6-group, then the flat seventh and octave through the closing 4-groups.

```pattern
style: prog-metal-11-8
card: Metal/Lead/prog-metal-11-8
genre: Metal
subgenre: prog-metal-11-8
part: verseCell2
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 92-136
register: MIDI 55..88
degrees: key
lead : | R ~ ~ 4 ' ~ ~ 5 ~ ' ~ ~ ~ ~ 5 ~ ' ~ ~ b7 ~ ' ~ ~ ~ ~ |
leadVel : | 6 . . 5 ' . . 6 . ' . . . . 6 . ' . . 5 . ' . . . . |
```
Varies verseCell1 in 2 places: the flat seventh on the fifth 16th of the third 6-group moves to the fifth and the octave on the third 16th of the fourth 4-group moves to the flat seventh.

```pattern
style: prog-metal-11-8
card: Metal/Lead/prog-metal-11-8
genre: Metal
subgenre: prog-metal-11-8
part: turnaround
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 92-136
register: MIDI 55..88
degrees: key
lead : | R ~ ~ 4 ' ~ ~ 5 ~ ' b7 ~ ~ ~ 8 ~ ' ~ ~ 5 ~ ' ~ R ~ ~ |
leadVel : | 7 . . 6 ' . . 7 . ' 6 . . . 7 . ' . . 6 . ' . 7 . . |
```
One bar: the opening two groups keep the anchor. In the rest of the bar, the held note is re-attacked on the first 16th of the third 6-group, the flat seventh on the fifth 16th of the third 6-group moves to the octave, the octave on the third 16th of the fourth 4-group moves to the fifth and the held note is re-attacked on the second 16th of the closing 4-group.

## 12. prog-metal-13-8

```pattern
style: prog-metal-13-8
card: Metal/Lead/prog-metal-13-8
genre: Metal
subgenre: prog-metal-13-8
part: verseCell1
meter: 13/8
grouping: 6+6+6+8
grid: 16th
tempo: 92-136
register: MIDI 55..88
degrees: key
lead : | R ~ ~ ~ 4 ~ ' ~ ~ 5 ~ ~ ~ ' ~ ~ b7 ~ ~ ~ ' 8 ~ ~ ~ R ~ ~ ~ |
leadVel : | 6 . . . 5 . ' . . 6 . . . ' . . 5 . . . ' 6 . . . 5 . . . |
```
A 13/8 line that follows the three 3s and the final 4: root and fourth through the first 6-group, a long fifth in the second and third 6-groups, then the flat seventh inside the third group and the octave and root inside the closing 8-group.

```pattern
style: prog-metal-13-8
card: Metal/Lead/prog-metal-13-8
genre: Metal
subgenre: prog-metal-13-8
part: verseCell2
meter: 13/8
grouping: 6+6+6+8
grid: 16th
tempo: 92-136
register: MIDI 55..88
degrees: key
lead : | R ~ ~ ~ 4 ~ ' ~ ~ 5 ~ ~ ~ ' b7 ~ ~ ~ ~ ~ ' 8 ~ ~ ~ R ~ 5 ~ |
leadVel : | 6 . . . 5 . ' . . 6 . . . ' 6 . . . . . ' 6 . . . 5 . 5 . |
```
Varies verseCell1 in 3 places: the held note is re-attacked on the first 16th of the third 6-group, the flat seventh on the third 16th of the third 6-group is absorbed into the hold and the held note is re-attacked on the seventh 16th of the closing 8-group.

```pattern
style: prog-metal-13-8
card: Metal/Lead/prog-metal-13-8
genre: Metal
subgenre: prog-metal-13-8
part: turnaround
meter: 13/8
grouping: 6+6+6+8
grid: 16th
tempo: 92-136
register: MIDI 55..88
degrees: key
lead : | R ~ ~ ~ 4 ~ ' ~ ~ 5 ~ ~ ~ ' b7 ~ ~ ~ 8 ~ ' ~ ~ 5 ~ ~ R ~ ~ |
leadVel : | 7 . . . 6 . ' . . 7 . . . ' 6 . . . 7 . ' . . 6 . . 7 . . |
```
One bar: the opening two groups keep the anchor. In the rest of the bar, the held note is re-attacked on the first 16th of the third 6-group, the flat seventh on the third 16th of the third 6-group is absorbed into the hold, the held note is re-attacked on the fifth 16th of the third 6-group, the octave on the first 16th of the closing 8-group is absorbed into the hold, the held note is re-attacked on the third 16th of the closing 8-group, the root on the fifth 16th of the closing 8-group is absorbed into the hold and the held note is re-attacked on the sixth 16th of the closing 8-group.
