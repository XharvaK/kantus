# Metal / Voices: Pattern Figures

Structure-only idiomatic vocal figures for all twelve Metal styles. The lane covers backing vocals, gang shouts and choir pads, not the lead vocal: the figures show the vowel, the entry, the cut-off and the breath a real metal singer or choir uses behind the riff. Timing and velocity come from recordings; no open dataset covers Metal/Voices, so the figures are structure only.

## 1. doom-metal

```pattern
style: doom-metal
card: Metal/Voices/doom-metal
genre: Metal
subgenre: doom-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
register: MIDI 40..64
voices[open5] : | R+5 ~ ~ ~ ' ~ ~ . . ' R+5 ~ ~ ~ ' ~ ~ . . |
voicesVel : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
Low male choir on the root and fifth: a six-16th vowel on beat 1, a breath, the same vowel on beat 3, then a breath. The entry is soft and the cut-off is left open so the chord rings under the riff.

```pattern
style: doom-metal
card: Metal/Voices/doom-metal
genre: Metal
subgenre: doom-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
register: MIDI 40..64
voices[open5] : | R+5 ~ ~ ~ ' ~ ~ . . ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
voicesVel : | 5 . . . ' . . . . ' 5 . . . ' 4 . . . |
```
Varies verseCell1 in 3 places: the held note is re-attacked on beat 4, the new note is held through the 'and' of 4 and the new note is held through the 'a' of 4.

```pattern
style: doom-metal
card: Metal/Voices/doom-metal
genre: Metal
subgenre: doom-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
register: MIDI 40..64
voices[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
voicesVel : | 5 . . . ' . . . . ' 4 . . . ' 5 . . . |
```
One bar: the first two beats keep the anchor. In the rest of the bar, the held note is re-attacked on beat 4, the new note is held through the 'and' of 4 and the new note is held through the 'a' of 4.

```pattern
style: doom-metal
card: Metal/Voices/doom-metal
genre: Metal
subgenre: doom-metal
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
progression: | Em | Em | C | C | Em | Em | C | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..64
voices[open5] : | R+5 ~ ~ ~ ' ~ ~ . . ' R+5 ~ ~ ~ ' ~ ~ . . | R+5 ~ ~ ~ ' ~ ~ . . ' R+5 ~ ~ ~ ' ~ ~ . . | R+5 ~ ~ ~ ' ~ ~ . . ' R+5 ~ ~ ~ ' ~ ~ R+5 ~ | R+5 ~ ~ ~ ' ~ ~ . . ' R+5 ~ ~ ~ ' R+5 ~ R+5 ~ | R+5 ~ ~ ~ ' ~ ~ . . ' R+5 ~ ~ ~ ' ~ ~ . . | R+5 ~ ~ ~ ' ~ ~ . . ' R+5 ~ ~ ~ ' ~ ~ . . | R+5 ~ ~ ~ ' ~ ~ . . ' R+5 ~ ~ ~ ' ~ ~ R+5 ~ | R+5 ~ ~ ~ ' ~ ~ . . ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ |
voicesVel : | 5 . . . ' . . . . ' 5 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' . . 5 . | 5 . . . ' . . . . ' 5 . . . ' 5 . 4 . | 5 . . . ' . . . . ' 5 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' . . 5 . | 5 . . . ' . . . . ' 5 . 5 . ' 4 . 5 . |```
Bars 1, 2, 5 and 6 keep the anchor. Bar 3: a new root-fifth enters on the 'and' of 4 and the new note is held through the 'a' of 4; bar 4: the held note is re-attacked on beat 4, a new root-fifth enters on the 'and' of 4 and the new note is held through the 'a' of 4; bar 7 repeats bar 3; bar 8: the held note is re-attacked on the 'and' of 3, the held note is re-attacked on beat 4, a new root-fifth enters on the 'and' of 4 and the new note is held through the 'a' of 4.

```pattern
style: doom-metal
card: Metal/Voices/doom-metal
genre: Metal
subgenre: doom-metal
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
progression: | Em | C | G | D | Em | C | D | Em |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..64
voices[open5] : | R+5 ~ ~ ~ ' . . . . ' R+5 ~ ~ ~ ' . . . . | R+5 ~ ~ ~ ' . . . . ' R+5 ~ ~ ~ ' . . . . | R+5 ~ ~ ~ ' . . . . ' R+5 ~ ~ ~ ' . . R+5 ~ | R+5 ~ ~ ~ ' . . . . ' R+5 ~ ~ ~ ' R+5 ~ R+5 ~ | R+5 ~ ~ ~ ' . . . . ' R+5 ~ ~ ~ ' . . . . | R+5 ~ ~ ~ ' . . . . ' R+5 ~ ~ ~ ' . . . . | R+5 ~ ~ ~ ' . . . . ' R+5 ~ ~ ~ ' . . R+5 ~ | R+5 ~ ~ ~ ' . . . . ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ |
voicesVel : | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . 7 . | 7 . . . ' . . . . ' 7 . . . ' 7 . 6 . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . 7 . | 7 . . . ' . . . . ' 7 . 7 . ' 6 . 8 . |```
The chorus lifts: each vowel is held longer and sung louder. Bar 3: a new root-fifth enters on the 'and' of 4 and the new note is held through the 'a' of 4; bar 4: a new root-fifth enters on beat 4, the new note is held through the 'e' of 4, a new root-fifth enters on the 'and' of 4 and the new note is held through the 'a' of 4; bar 7 repeats bar 3; bar 8: the held note is re-attacked on the 'and' of 3, a new root-fifth enters on beat 4, the new note is held through the 'e' of 4, a new root-fifth enters on the 'and' of 4 and the new note is held through the 'a' of 4.

## 2. sludge

```pattern
style: sludge
card: Metal/Voices/sludge
genre: Metal
subgenre: sludge
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-86
register: MIDI 36..60
voices[open5] : | R+5 ~ . . ' R+5 ~ . . ' R+5 ~ . . ' R+5 ~ . . |
voicesVel : | 7 . . . ' 7 . . . ' 7 . . . ' 7 . . . |
```
A dirty unison shout on the root-fifth at the start of each beat, with a two-16th breath after it; the vowel is wide and the cut-off is hard, so the shout sits with the guitar chug rather than over it.

```pattern
style: sludge
card: Metal/Voices/sludge
genre: Metal
subgenre: sludge
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-86
register: MIDI 36..60
voices[open5] : | R+5 ~ . . ' R+5 ~ . . ' R+5 ~ . . ' R+5 ~ R+5 . |
voicesVel : | 7 . . . ' 7 . . . ' 7 . . . ' 7 . 6 . |
```
Varies verseCell1 in 1 place: a new root-fifth enters on the 'and' of 4.

```pattern
style: sludge
card: Metal/Voices/sludge
genre: Metal
subgenre: sludge
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-86
register: MIDI 36..60
voices[open5] : | R+5 ~ . . ' R+5 ~ . . ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ |
voicesVel : | 7 . . . ' 7 . . . ' 7 . 7 . ' 7 . 7 . |
```
One bar: the first two beats keep the anchor. In the rest of the bar, a new root-fifth enters on the 'and' of 3, the new note is held through the 'a' of 3, a new root-fifth enters on the 'and' of 4 and the new note is held through the 'a' of 4.

## 3. thrash

```pattern
style: thrash
card: Metal/Voices/thrash
genre: Metal
subgenre: thrash
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-210
register: MIDI 41..69
voices[mono] : | R . . . ' R . . . ' R . . . ' R . . . |
voicesVel : | 9 . . . ' 9 . . . ' 9 . . . ' 9 . . . |
```
A gang shout on the root, one per beat, with the rest of the beat left silent; every voice hits the same consonant and the cut-off is hard so the shout reads as a drum hit.

```pattern
style: thrash
card: Metal/Voices/thrash
genre: Metal
subgenre: thrash
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-210
register: MIDI 41..69
voices[mono] : | R . . . ' R . . . ' R . . . ' R . R . |
voicesVel : | 9 . . . ' 9 . . . ' 9 . . . ' 9 . 8 . |
```
Varies verseCell1 in 1 place: a new root enters on the 'and' of 4.

```pattern
style: thrash
card: Metal/Voices/thrash
genre: Metal
subgenre: thrash
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-210
register: MIDI 41..69
voices[mono] : | R . . . ' R . . . ' R ~ R ~ ' R ~ R ~ |
voicesVel : | 9 . . . ' 9 . . . ' 8 . 8 . ' 8 . 8 . |
```
One bar: the first two beats keep the anchor. In the rest of the bar, the new note is held through the 'e' of 3, a new root enters on the 'and' of 3, the new note is held through the 'a' of 3, the new note is held through the 'e' of 4, a new root enters on the 'and' of 4 and the new note is held through the 'a' of 4.

## 4. death-metal

```pattern
style: death-metal
card: Metal/Voices/death-metal
genre: Metal
subgenre: death-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 190-244
register: MIDI 36..57
voices[mono] : | R ~ . . ' R ~ . . ' R ~ . . ' R ~ . . |
voicesVel : | 9 . . . ' 9 . . . ' 9 . . . ' 9 . . . |
```
A low guttural growl on the root, two 16ths long, at the start of every beat; the vowel is dark and the cut-off is abrupt, leaving the beat empty so the blast and the bass carry the low end.

```pattern
style: death-metal
card: Metal/Voices/death-metal
genre: Metal
subgenre: death-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 190-244
register: MIDI 36..57
voices[mono] : | R ~ . . ' R ~ . . ' R ~ . . ' R ~ R . |
voicesVel : | 9 . . . ' 9 . . . ' 9 . . . ' 9 . 8 . |
```
Varies verseCell1 in 1 place: a new root enters on the 'and' of 4.

```pattern
style: death-metal
card: Metal/Voices/death-metal
genre: Metal
subgenre: death-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 190-244
register: MIDI 36..57
voices[mono] : | R ~ . . ' R ~ . . ' R ~ ~ ~ ' R ~ ~ ~ |
voicesVel : | 9 . . . ' 9 . . . ' 9 . . . ' 9 . . . |
```
One bar: the first two beats keep the anchor. In the rest of the bar, the new note is held through the 'and' of 3, the new note is held through the 'a' of 3, the new note is held through the 'and' of 4 and the new note is held through the 'a' of 4.

## 5. black-metal

```pattern
style: black-metal
card: Metal/Voices/black-metal
genre: Metal
subgenre: black-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-212
register: MIDI 48..77
voices[mono] : | 5 ~ ~ ~ ' ~ ~ . . ' 5 ~ ~ ~ ' ~ ~ . . |
voicesVel : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
A high shriek on the fifth, sung in a thin head voice with a wide vowel; it enters on beat 1, holds six 16ths, breathes on beat 2 and re-enters on beat 3. The cut-off is left to the room.

```pattern
style: black-metal
card: Metal/Voices/black-metal
genre: Metal
subgenre: black-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-212
register: MIDI 48..77
voices[mono] : | 5 ~ ~ ~ ' ~ ~ . . ' 5 ~ ~ ~ ' 5 ~ ~ ~ |
voicesVel : | 6 . . . ' . . . . ' 5 . . . ' 6 . . . |
```
Varies verseCell1 in 3 places: the held note is re-attacked on beat 4, the new note is held through the 'and' of 4 and the new note is held through the 'a' of 4.

```pattern
style: black-metal
card: Metal/Voices/black-metal
genre: Metal
subgenre: black-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-212
register: MIDI 48..77
voices[mono] : | 5 ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ ~ ~ |
voicesVel : | 6 . . . ' . . . . ' 5 . . . ' 6 . . . |
```
One bar: the first two beats keep the anchor. In the rest of the bar, the held note is re-attacked on beat 4, the new note is held through the 'and' of 4 and the new note is held through the 'a' of 4.

## 6. power-metal

```pattern
style: power-metal
card: Metal/Voices/power-metal
genre: Metal
subgenre: power-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-188
register: MIDI 52..79
voices[triad] : | R+b3+5 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' . . . . |
voicesVel : | 6 . . . ' . . . . ' . . . . ' . . . . |
```
A bright choir triad on the tonic, held for half the bar; the sopranos take the third, the tenors the root and the altos the fifth. The entry is on the beat and the cut-off is clean, so the chord blooms over the gallop.

```pattern
style: power-metal
card: Metal/Voices/power-metal
genre: Metal
subgenre: power-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-188
register: MIDI 52..79
voices[triad] : | R+b3+5 ~ ~ ~ ' ~ ~ R+b3+5 ~ ' ~ ~ . . ' . . . . |
voicesVel : | 6 . . . ' . . 5 . ' . . . . ' . . . . |
```
Varies verseCell1 in 3 places: the held note is re-attacked on the 'and' of 2, the new note is held through beat 3 and the new note is held through the 'e' of 3.

```pattern
style: power-metal
card: Metal/Voices/power-metal
genre: Metal
subgenre: power-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-188
register: MIDI 52..79
voices[triad] : | R+b3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+b3+5 ~ ~ ~ ' R+b3+5 ~ ~ ~ |
voicesVel : | 6 . . . ' . . . . ' 5 . . . ' 6 . . . |
```
One bar: the first two beats keep the anchor. In the rest of the bar, a new R+b3+5 enters on beat 3, the new note is held through the 'e' of 3, the new note is held through the 'and' of 3, the new note is held through the 'a' of 3, a new R+b3+5 enters on beat 4, the new note is held through the 'e' of 4, the new note is held through the 'and' of 4 and the new note is held through the 'a' of 4.

## 7. metalcore

```pattern
style: metalcore
card: Metal/Voices/metalcore
genre: Metal
subgenre: metalcore
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-190
register: MIDI 41..72
voices[mono] : | R . R . ' R . R . ' R . R . ' R . R . |
voicesVel : | 9 . 8 . ' 9 . 8 . ' 9 . 8 . ' 9 . 8 . |
```
A shouted root on the beat and the 'and' of every beat, with the vowel flattened into a hard 'ah'; the cut-off is immediate and the throat is not cleaned up, so the shout sits in the chug.

```pattern
style: metalcore
card: Metal/Voices/metalcore
genre: Metal
subgenre: metalcore
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-190
register: MIDI 41..72
voices[mono] : | R . R . ' R . R . ' R . R x ' R . R x |
voicesVel : | 9 . 8 . ' 9 . 8 . ' 9 . 8 5 ' 9 . 8 5 |
```
Varies verseCell1 in 2 places: a new dead note enters on the 'a' of 3 and a new dead note enters on the 'a' of 4.

```pattern
style: metalcore
card: Metal/Voices/metalcore
genre: Metal
subgenre: metalcore
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-190
register: MIDI 41..72
voices[mono] : | R . R . ' R . R . ' R ~ R ~ ' R ~ R ~ |
voicesVel : | 9 . 8 . ' 9 . 8 . ' 8 . 8 . ' 8 . 8 . |
```
One bar: the first two beats keep the anchor. In the rest of the bar, the new note is held through the 'e' of 3, the new note is held through the 'a' of 3, the new note is held through the 'e' of 4 and the new note is held through the 'a' of 4.

## 8. djent

```pattern
style: djent
card: Metal/Voices/djent
genre: Metal
subgenre: djent
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-150
register: MIDI 45..72
voices[mono] : | R ~ ~ ~ ' ~ ~ . . ' 5 ~ ~ ~ ' . . . . |
voicesVel : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
A mid-register dry vocal on the root, six 16ths long, then the fifth for four 16ths; the vowel is narrow and the entry is late enough to leave the first 16th of each group to the guitar.

```pattern
style: djent
card: Metal/Voices/djent
genre: Metal
subgenre: djent
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-150
register: MIDI 45..72
voices[mono] : | R ~ ~ ~ ' ~ ~ . . ' 5 ~ 4 ~ ' . . . . |
voicesVel : | 6 . . . ' . . . . ' 6 . 5 . ' . . . . |
```
Varies verseCell1 in 1 place: the held note is re-attacked on the 'and' of 3.

```pattern
style: djent
card: Metal/Voices/djent
genre: Metal
subgenre: djent
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-150
register: MIDI 45..72
voices[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' 4 ~ ~ ~ |
voicesVel : | 6 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
One bar: the first two beats keep the anchor. In the rest of the bar, a new fourth enters on beat 4, the new note is held through the 'e' of 4, the new note is held through the 'and' of 4 and the new note is held through the 'a' of 4.

## 9. nu-metal

```pattern
style: nu-metal
card: Metal/Voices/nu-metal
genre: Metal
subgenre: nu-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-106
register: MIDI 41..69
voices[mono] : | R . R . ' . 5 . R ' . 5 . . ' . R . . |
voicesVel : | 7 . 7 . ' . 6 . 7 ' . 6 . . ' . 7 . . |
```
A rhythmic midrange vocal on the root, with the fifth as the answer; the phrases are short and the gaps are left open so the DJ and the guitar can answer between them.

```pattern
style: nu-metal
card: Metal/Voices/nu-metal
genre: Metal
subgenre: nu-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-106
register: MIDI 41..69
voices[mono] : | R . R . ' . 5 . x ' . 5 . . ' . x . . |
voicesVel : | 7 . 7 . ' . 6 . 5 ' . 6 . . ' . 5 . . |
```
Varies verseCell1 in 2 places: the root on the 'a' of 2 becomes a dead note and the root on the 'e' of 4 becomes a dead note.

```pattern
style: nu-metal
card: Metal/Voices/nu-metal
genre: Metal
subgenre: nu-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-106
register: MIDI 41..69
voices[mono] : | R . R . ' . 5 . R ' R ~ . 5 ' ~ . R ~ |
voicesVel : | 7 . 7 . ' . 6 . 7 ' 7 . . 6 ' . . 7 . |
```
One bar: the first two beats keep the anchor. In the rest of the bar, a new root enters on beat 3, the fifth on the 'e' of 3 is absorbed into the hold, a new fifth enters on the 'a' of 3, the new note is held through beat 4, the root on the 'e' of 4 is cut, a new root enters on the 'and' of 4 and the new note is held through the 'a' of 4.

## 10. prog-metal-7-8

```pattern
style: prog-metal-7-8
card: Metal/Voices/prog-metal-7-8
genre: Metal
subgenre: prog-metal-7-8
part: verseCell1
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 104-142
register: MIDI 48..76
voices[open5] : | R+5 ~ ~ ~ ' ~ . . R+5 ' ~ ~ ~ ~ . . |
voicesVel : | 6 . . . ' . . . 5 ' . . . . . . |
```
A choir on root and fifth that follows the 4+4+6 grouping: a long vowel from the first 16th of the first 4-group, a breath, then a second long vowel that begins on the last 16th of the second 4-group and carries into the 6-group.

```pattern
style: prog-metal-7-8
card: Metal/Voices/prog-metal-7-8
genre: Metal
subgenre: prog-metal-7-8
part: verseCell2
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 104-142
register: MIDI 48..76
voices[open5] : | R+5 ~ ~ ~ ' ~ . . R+5 ' ~ ~ R+5 ~ . . |
voicesVel : | 6 . . . ' . . . 5 ' . . 6 . . . |
```
Varies verseCell1 in 1 place: the held note is re-attacked on the third 16th of the closing 6-group.

```pattern
style: prog-metal-7-8
card: Metal/Voices/prog-metal-7-8
genre: Metal
subgenre: prog-metal-7-8
part: turnaround
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 104-142
register: MIDI 48..76
voices[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ R+5 ' ~ ~ ~ R+5 ~ ~ |
voicesVel : | 6 . . . ' . . . 5 ' . . . 5 . . |
```
One bar: the opening two groups keep the anchor. In the rest of the bar, the held note is re-attacked on the fourth 16th of the closing 6-group, the new note is held through the fifth 16th of the closing 6-group and the new note is held through the last 16th of the closing 6-group.

## 11. prog-metal-11-8

```pattern
style: prog-metal-11-8
card: Metal/Voices/prog-metal-11-8
genre: Metal
subgenre: prog-metal-11-8
part: verseCell1
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 92-136
register: MIDI 48..76
voices[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ . ' R+5 ~ ~ ~ ~ ~ ' ~ . R+5 ~ ' ~ . . . |
voicesVel : | 6 . . . ' . . . . ' 5 . . . . . ' . . 6 . ' . . . . |
```
A choir that breathes with the 4+4+6+4+4 bar: a long vowel through the first two 4-groups, a second long vowel through the 6-group and the fourth 4-group, then a short vowel at the end of the fourth group and into the closing group.

```pattern
style: prog-metal-11-8
card: Metal/Voices/prog-metal-11-8
genre: Metal
subgenre: prog-metal-11-8
part: verseCell2
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 92-136
register: MIDI 48..76
voices[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ . ' R+5 ~ ~ ~ ~ ~ ' ~ x R+5 ~ ' ~ . . x |
voicesVel : | 6 . . . ' . . . . ' 5 . . . . . ' . 5 6 . ' . . . 5 |
```
Varies verseCell1 in 2 places: a new dead note enters on the second 16th of the fourth 4-group and a new dead note enters on the last 16th of the closing 4-group.

```pattern
style: prog-metal-11-8
card: Metal/Voices/prog-metal-11-8
genre: Metal
subgenre: prog-metal-11-8
part: turnaround
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 92-136
register: MIDI 48..76
voices[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ R+5 ' ~ ~ ~ ~ ~ ~ ' R+5 ~ ~ R+5 ' ~ ~ ~ ~ |
voicesVel : | 6 . . . ' . . . 5 ' . . . . . . ' 6 . . 5 ' . . . . |
```
One bar: the opening two groups keep the anchor. In the rest of the bar, the root-fifth on the first 16th of the third 6-group is absorbed into the hold, the held note is re-attacked on the first 16th of the fourth 4-group, the new note is held through the second 16th of the fourth 4-group, the root-fifth on the third 16th of the fourth 4-group is absorbed into the hold, the held note is re-attacked on the last 16th of the fourth 4-group, the new note is held through the second 16th of the closing 4-group, the new note is held through the third 16th of the closing 4-group and the new note is held through the last 16th of the closing 4-group.

## 12. prog-metal-13-8

```pattern
style: prog-metal-13-8
card: Metal/Voices/prog-metal-13-8
genre: Metal
subgenre: prog-metal-13-8
part: verseCell1
meter: 13/8
grouping: 6+6+6+8
grid: 16th
tempo: 92-136
register: MIDI 48..76
voices[open5] : | R+5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' . R+5 ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ~ . |
voicesVel : | 6 . . . . . ' . . . . . . ' . 5 . . . . ' . . . . . . . . |
```
A choir on root and fifth that follows the three 3s and the final 4: a long vowel through the first two 6-groups, then a second long vowel from the third 6-group into the closing 8-group.

```pattern
style: prog-metal-13-8
card: Metal/Voices/prog-metal-13-8
genre: Metal
subgenre: prog-metal-13-8
part: verseCell2
meter: 13/8
grouping: 6+6+6+8
grid: 16th
tempo: 92-136
register: MIDI 48..76
voices[open5] : | R+5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' . R+5 ~ ~ ~ ~ ' ~ ~ R+5 ~ ~ ~ . . |
voicesVel : | 6 . . . . . ' . . . . . . ' . 5 . . . . ' . . 6 . . . . . |
```
Varies verseCell1 in 2 places: the held note is re-attacked on the third 16th of the closing 8-group and the hold on the seventh 16th of the closing 8-group is cut.

```pattern
style: prog-metal-13-8
card: Metal/Voices/prog-metal-13-8
genre: Metal
subgenre: prog-metal-13-8
part: turnaround
meter: 13/8
grouping: 6+6+6+8
grid: 16th
tempo: 92-136
register: MIDI 48..76
voices[open5] : | R+5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' ~ ~ R+5 ~ ~ ~ ' ~ ~ R+5 ~ ~ ~ ~ ~ |
voicesVel : | 6 . . . . . ' . . . . . . ' . . 5 . . . ' . . 5 . . . . . |
```
One bar: the opening two groups keep the anchor. In the rest of the bar, the new note is held through the first 16th of the third 6-group, the root-fifth on the second 16th of the third 6-group is absorbed into the hold, the held note is re-attacked on the third 16th of the third 6-group, the held note is re-attacked on the third 16th of the closing 8-group and the new note is held through the last 16th of the closing 8-group.
