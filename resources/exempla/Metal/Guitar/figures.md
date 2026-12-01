# Metal / Guitar: Pattern Figures

Structure-only idiomatic rhythm-guitar figures for all twelve Metal styles. Metal rhythm guitar is a riff instrument: the figures show what the fretting hand holds, where the right hand mutes or lets a chord ring, and how the power chord moves under the vocal. Timing and velocity come from recordings (see `_datasets/`); the only dataset covering Metal/Guitar is EGDB, and the figures here are structure, never feel.

## 1. doom-metal

```pattern
style: doom-metal
card: Metal/Guitar/doom-metal
genre: Metal
subgenre: doom-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
register: MIDI 40..64
guitar[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ . ' R+5 ~ ~ ~ ' ~ ~ ~ . |
guitarVel : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
```
Root-fifth on beat 1 rings through beat 2, is restruck on beat 3 and left to ring into the last 16th of the bar; the right hand never subdivides the 16ths.

```pattern
style: doom-metal
card: Metal/Guitar/doom-metal
genre: Metal
subgenre: doom-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
register: MIDI 40..64
guitar[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ . ' R+5 ~ ~ . ' R+5 ~ ~ . |
guitarVel : | 7 . . . ' . . . . ' 7 . . . ' 6 . . . |
```
Varies verseCell1 in 2 places: the hold on the 'a' of 3 is cut and the held note is re-attacked on beat 4.

```pattern
style: doom-metal
card: Metal/Guitar/doom-metal
genre: Metal
subgenre: doom-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
register: MIDI 40..64
guitar[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
guitarVel : | 7 . . . ' . . . . ' 6 . . . ' 6 . . . |
```
One bar: the first two beats keep the anchor. In the rest of the bar, the held note is re-attacked on beat 4 and the new note is held through the 'a' of 4.

```pattern
style: doom-metal
card: Metal/Guitar/doom-metal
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
guitar[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ . ' R+5 ~ ~ ~ ' ~ ~ ~ . | R+5 ~ ~ ~ ' ~ ~ ~ . ' R+5 ~ ~ ~ ' ~ ~ ~ . | R+5 ~ ~ ~ ' ~ ~ ~ . ' R+5 ~ ~ ~ ' ~ ~ R+5 ~ | R+5 ~ ~ ~ ' ~ ~ ~ . ' R+5 ~ ~ ~ ' R+5 ~ R+5 ~ | R+5 ~ ~ ~ ' ~ ~ ~ . ' R+5 ~ ~ ~ ' ~ ~ ~ . | R+5 ~ ~ ~ ' ~ ~ ~ . ' R+5 ~ ~ ~ ' ~ ~ ~ . | R+5 ~ ~ ~ ' ~ ~ ~ . ' R+5 ~ ~ ~ ' ~ ~ R+5 ~ | R+5 ~ ~ ~ ' ~ ~ ~ . ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ |
guitarVel : | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . 7 . | 7 . . . ' . . . . ' 7 . . . ' 7 . 6 . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' . . 7 . | 7 . . . ' . . . . ' 7 . 7 . ' 6 . 8 . |```
Bars 1, 2, 5 and 6 keep the anchor. Bar 3: the held note is re-attacked on the 'and' of 4 and the new note is held through the 'a' of 4; bar 4: the held note is re-attacked on beat 4, the held note is re-attacked on the 'and' of 4 and the new note is held through the 'a' of 4; bar 7 repeats bar 3; bar 8: the held note is re-attacked on the 'and' of 3, the held note is re-attacked on beat 4, the held note is re-attacked on the 'and' of 4 and the new note is held through the 'a' of 4.

```pattern
style: doom-metal
card: Metal/Guitar/doom-metal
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
guitar[open5] : | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ R+5 ~ | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ R+5 ~ | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ R+5 ~ | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ |
guitarVel : | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 7 . 8 . | 8 . . . ' 7 . . . ' 8 . . . ' 8 . 7 . | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 7 . 8 . | 8 . . . ' 7 . . . ' 8 . 7 . ' 8 . 9 . |```
The chorus lifts: the chord is restruck on every beat at a higher velocity. Bar 3: the held note is re-attacked on the 'and' of 4; bar 4: the held note is re-attacked on the 'and' of 4; bar 7 repeats bar 3; bar 8: the held note is re-attacked on the 'and' of 3 and the held note is re-attacked on the 'and' of 4.

## 2. sludge

```pattern
style: sludge
card: Metal/Guitar/sludge
genre: Metal
subgenre: sludge
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-86
register: MIDI 40..67
guitar[open5] : | R+5 ~ x . ' R+5 ~ x . ' R+5 ~ x . ' R+5 ~ x . |
guitarVel : | 7 . 4 . ' 7 . 4 . ' 7 . 4 . ' 7 . 4 . |
```
A ringing root-fifth on the beat for an 8th, a dead-note scrape on the 'and', repeated on every beat; the fretting hand keeps the shape and the right hand does the talking.

```pattern
style: sludge
card: Metal/Guitar/sludge
genre: Metal
subgenre: sludge
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-86
register: MIDI 40..67
guitar[open5] : | R+5 ~ x . ' R+5 ~ x . ' R+5 ~ x . ' R+5 ~ R+5 ~ |
guitarVel : | 7 . 4 . ' 7 . 4 . ' 7 . 4 . ' 7 . 7 . |
```
Varies verseCell1 in 2 places: the dead note on the 'and' of 4 becomes a root-fifth and the new note is held through the 'a' of 4.

```pattern
style: sludge
card: Metal/Guitar/sludge
genre: Metal
subgenre: sludge
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-86
register: MIDI 40..67
guitar[open5] : | R+5 ~ x . ' R+5 ~ x . ' R+5 ~ . x ' R+5 ~ ~ . |
guitarVel : | 7 . 4 . ' 7 . 4 . ' 7 . . 5 ' 6 . . . |
```
One bar: the first two beats keep the anchor. In the rest of the bar, the dead note on the 'and' of 3 is cut, a new dead note enters on the 'a' of 3 and the dead note on the 'and' of 4 is left to sustain.

## 3. thrash

```pattern
style: thrash
card: Metal/Guitar/thrash
genre: Metal
subgenre: thrash
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-210
register: MIDI 40..76
guitar[open5] : | R+5 ~ R+5 R+5 ' R+5 ~ R+5 R+5 ' R+5 ~ R+5 R+5 ' R+5 ~ R+5 R+5 |
guitarVel : | 6 . 5 7 ' 6 . 5 7 ' 6 . 5 7 ' 6 . 5 7 |
```
The classic gallop: an 8th on the beat, then two 16ths on the 'and' and 'a', repeated on all four beats; the left hand holds the power chord and the right hand keeps the downstroke on the beat.

```pattern
style: thrash
card: Metal/Guitar/thrash
genre: Metal
subgenre: thrash
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-210
register: MIDI 40..76
guitar[open5] : | R+5 ~ R+5 R+5 ' R+5 ~ R+5 R+5 ' R+5 ~ x R+5 ' R+5 ~ x R+5 |
guitarVel : | 6 . 5 7 ' 6 . 5 7 ' 6 . 4 7 ' 6 . 4 7 |
```
Varies verseCell1 in 2 places: the root-fifth on the 'and' of 3 becomes a dead note and the root-fifth on the 'and' of 4 becomes a dead note.

```pattern
style: thrash
card: Metal/Guitar/thrash
genre: Metal
subgenre: thrash
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-210
register: MIDI 40..76
guitar[open5] : | R+5 . R+5 R+5 ' R+5 . R+5 R+5 ' R+5 . R+5 R+5 ' R+5 . x R+5 |
guitarVel : | 8 . 6 5 ' 8 . 6 5 ' 8 . 7 6 ' 8 . 4 8 |
```
One bar: the first two beats keep the anchor. In the rest of the bar, the hold on the 'e' of 3 is cut, the hold on the 'e' of 4 is cut and the root-fifth on the 'and' of 4 becomes a dead note.

## 4. death-metal

```pattern
style: death-metal
card: Metal/Guitar/death-metal
genre: Metal
subgenre: death-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 190-244
register: MIDI 40..76
guitar[open5] : | R+5 R+5 R+5 R+5 ' R+5 R+5 R+5 R+5 ' R+5 R+5 R+5 R+5 ' R+5 R+5 R+5 R+5 |
guitarVel : | 8 5 6 5 ' 5 6 5 5 ' 6 5 5 6 ' 5 5 6 5 |
```
Continuous tremolo-picked 16ths on the root-fifth at an even attack, with the accent only on the first 16th of each beat; the left hand holds the shape while the right hand alternates without stopping.

```pattern
style: death-metal
card: Metal/Guitar/death-metal
genre: Metal
subgenre: death-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 190-244
register: MIDI 40..76
guitar[open5] : | R+5 R+5 R+5 R+5 ' R+5 R+5 R+5 R+5 ' R+5 R+5 R+5 R+5 ' R+5 x R+5 x |
guitarVel : | 8 5 6 5 ' 5 6 5 5 ' 6 5 5 6 ' 5 4 6 4 |
```
Varies verseCell1 in 2 places: the root-fifth on the 'e' of 4 becomes a dead note and the root-fifth on the 'a' of 4 becomes a dead note.

```pattern
style: death-metal
card: Metal/Guitar/death-metal
genre: Metal
subgenre: death-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 190-244
register: MIDI 40..76
guitar[open5] : | R+5 R+5 R+5 R+5 ' R+5 R+5 R+5 R+5 ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ |
guitarVel : | 8 8 8 8 ' 8 8 8 8 ' 8 . 7 . ' 8 . 6 . |
```
One bar: the first two beats keep the anchor. In the rest of the bar, the root-fifth on the 'e' of 3 is absorbed into the hold, the root-fifth on the 'a' of 3 is absorbed into the hold, the root-fifth on the 'e' of 4 is absorbed into the hold and the root-fifth on the 'a' of 4 is absorbed into the hold.

## 5. black-metal

```pattern
style: black-metal
card: Metal/Guitar/black-metal
genre: Metal
subgenre: black-metal
part: verseCell1
same_as: Metal/Guitar/death-metal
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-212
register: MIDI 45..79
guitar[open5] : | R+5 R+5 R+5 R+5 ' R+5 R+5 R+5 R+5 ' R+5 R+5 R+5 R+5 ' R+5 R+5 R+5 R+5 |
guitarVel : | 7 4 5 4 ' 7 4 5 4 ' 7 4 5 4 ' 7 4 5 4 |```
A thin, even tremolo on the root-fifth high on the neck, with the accent on the first 16th of each beat and the strings left to wash together. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: black-metal
card: Metal/Guitar/black-metal
genre: Metal
subgenre: black-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-212
register: MIDI 45..79
guitar[open5] : | R+5 R+5 R+5 R+5 ' R+5 R+5 R+5 R+5 ' R+5 x R+5 R+5 ' R+5 R+5 R+5 x |
guitarVel : | 7 4 5 4 ' 7 4 5 4 ' 7 3 5 4 ' 7 4 5 3 |
```
Varies verseCell1 in 2 places: the root-fifth on the 'e' of 3 becomes a dead note and the root-fifth on the 'a' of 4 becomes a dead note.

```pattern
style: black-metal
card: Metal/Guitar/black-metal
genre: Metal
subgenre: black-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-212
register: MIDI 45..79
guitar[open5] : | R+5 R+5 R+5 R+5 ' R+5 R+5 R+5 R+5 ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ |
guitarVel : | 7 7 7 7 ' 7 7 7 7 ' 7 . 6 . ' 7 . 5 . |
```
One bar: the first two beats keep the anchor. In the rest of the bar, the root-fifth on the 'e' of 3 is absorbed into the hold, the root-fifth on the 'a' of 3 is absorbed into the hold, the root-fifth on the 'e' of 4 is absorbed into the hold and the root-fifth on the 'a' of 4 is absorbed into the hold.

## 6. power-metal

```pattern
style: power-metal
card: Metal/Guitar/power-metal
genre: Metal
subgenre: power-metal
part: verseCell1
same_as: Metal/Guitar/thrash
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-188
register: MIDI 45..79
guitar[open5] : | R+5 ~ R+5 R+5 ' R+5 ~ R+5 R+5 ' R+5 ~ R+5 R+5 ' R+5 ~ R+5 R+5 |
guitarVel : | 8 . 6 5 ' 8 . 6 5 ' 8 . 6 5 ' 8 . 6 5 |```
The gallop is an 8th on the beat plus two 16ths, repeated on every beat; the left hand holds the power chord and the right hand keeps the alternate picking even. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: power-metal
card: Metal/Guitar/power-metal
genre: Metal
subgenre: power-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-188
register: MIDI 45..79
guitar[open5] : | R+5 ~ R+5 R+5 ' R+5 ~ R+5 x ' R+5 ~ R+5 R+5 ' R+5 ~ x R+5 |
guitarVel : | 8 . 6 5 ' 8 . 6 4 ' 8 . 6 5 ' 8 . 4 5 |
```
Varies verseCell1 in 2 places: the root-fifth on the 'a' of 2 becomes a dead note and the root-fifth on the 'and' of 4 becomes a dead note.

```pattern
style: power-metal
card: Metal/Guitar/power-metal
genre: Metal
subgenre: power-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-188
register: MIDI 45..79
guitar[open5] : | R+5 ~ R+5 R+5 ' R+5 ~ R+5 R+5 ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ |
guitarVel : | 8 . 6 5 ' 8 . 6 5 ' 8 . 7 . ' 8 . 9 . |
```
One bar: the first two beats keep the anchor. In the rest of the bar, the root-fifth on the 'a' of 3 is absorbed into the hold and the root-fifth on the 'a' of 4 is absorbed into the hold.

## 7. metalcore

```pattern
style: metalcore
card: Metal/Guitar/metalcore
genre: Metal
subgenre: metalcore
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-190
register: MIDI 40..72
guitar[open5] : | R+5 R+5 R+5 . ' R+5 R+5 R+5 . ' R+5 R+5 R+5 . ' R+5 R+5 R+5 . |
guitarVel : | 8 6 7 . ' 8 6 7 . ' 8 6 7 . ' 8 6 7 . |
```
Three palm-muted 16ths and a rest on every beat, all on the dropped root-fifth; the left hand keeps one shape and the right hand gates every note.

```pattern
style: metalcore
card: Metal/Guitar/metalcore
genre: Metal
subgenre: metalcore
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-190
register: MIDI 40..72
guitar[open5] : | R+5 R+5 R+5 x ' R+5 R+5 R+5 . ' R+5 R+5 R+5 x ' R+5 R+5 R+5 . |
guitarVel : | 8 6 7 4 ' 8 6 7 . ' 8 6 7 4 ' 8 6 7 . |
```
Varies verseCell1 in 2 places: a new dead note enters on the 'a' of 1 and a new dead note enters on the 'a' of 3.

```pattern
style: metalcore
card: Metal/Guitar/metalcore
genre: Metal
subgenre: metalcore
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-190
register: MIDI 40..72
guitar[open5] : | R+5 R+5 R+5 . ' R+5 R+5 R+5 . ' R+5 ~ x R+5 ' ~ x R+5 ~ |
guitarVel : | 8 6 7 . ' 8 6 7 . ' 8 . 5 7 ' . 5 6 . |
```
One bar: the first two beats keep the anchor. In the rest of the bar, the root-fifth on the 'e' of 3 is absorbed into the hold, the root-fifth on the 'and' of 3 becomes a dead note, a new root-fifth enters on the 'a' of 3, the root-fifth on beat 4 is absorbed into the hold, the root-fifth on the 'e' of 4 becomes a dead note and the new note is held through the 'a' of 4.

## 8. djent

```pattern
style: djent
card: Metal/Guitar/djent
genre: Metal
subgenre: djent
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-150
register: MIDI 40..72
guitar[open5] : | R+5 . . R+5 ' . . R+5 . ' . R+5 . . ' R+5 . . R+5 |
guitarVel : | 8 . . 7 ' . . 8 . ' . 7 . . ' 8 . . 7 |
```
A displaced 16th pattern: three accents with two-16th gaps, so the attacks land at 1, the 'a' of 1, the 'and' of 2, the 'e' of 3, beat 4 and the 'a' of 4, implying 3+3+3+3+4 against the bar.

```pattern
style: djent
card: Metal/Guitar/djent
genre: Metal
subgenre: djent
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-150
register: MIDI 40..72
guitar[open5] : | R+5 . . R+5 ' . . x . ' . R+5 . . ' x . . R+5 |
guitarVel : | 8 . . 7 ' . . 4 . ' . 7 . . ' 4 . . 7 |
```
Varies verseCell1 in 2 places: the root-fifth on the 'and' of 2 becomes a dead note and the root-fifth on beat 4 becomes a dead note.

```pattern
style: djent
card: Metal/Guitar/djent
genre: Metal
subgenre: djent
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-150
register: MIDI 40..72
guitar[open5] : | R+5 . . R+5 ' . . R+5 . ' R+5 ~ . R+5 ' ~ . R+5 ~ |
guitarVel : | 8 . . 7 ' . . 8 . ' 8 . . 7 ' . . 6 . |
```
One bar: the first two beats keep the anchor. In the rest of the bar, a new root-fifth enters on beat 3, the root-fifth on the 'e' of 3 is absorbed into the hold, a new root-fifth enters on the 'a' of 3, the root-fifth on beat 4 is absorbed into the hold, a new root-fifth enters on the 'and' of 4 and the root-fifth on the 'a' of 4 is absorbed into the hold.

## 9. nu-metal

```pattern
style: nu-metal
card: Metal/Guitar/nu-metal
genre: Metal
subgenre: nu-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-106
register: MIDI 40..69
guitar[open5] : | R+5 R+5 . R+5 ' . . R+5 R+5 ' . R+5 . R+5 ' . . R+5 . |
guitarVel : | 8 7 . 7 ' . . 8 7 ' . 7 . 8 ' . . 7 . |
```
A syncopated drop-tuned riff: two short chugs, a gap, a displaced chug, then the same shape twice more, leaving holes for the vocal and the scratch.

```pattern
style: nu-metal
card: Metal/Guitar/nu-metal
genre: Metal
subgenre: nu-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-106
register: MIDI 40..69
guitar[open5] : | R+5 R+5 . x ' . . R+5 R+5 ' . R+5 . R+5 ' . x R+5 . |
guitarVel : | 8 7 . 4 ' . . 8 7 ' . 7 . 8 ' . 4 7 . |
```
Varies verseCell1 in 2 places: the root-fifth on the 'a' of 1 becomes a dead note and a new dead note enters on the 'e' of 4.

```pattern
style: nu-metal
card: Metal/Guitar/nu-metal
genre: Metal
subgenre: nu-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-106
register: MIDI 40..69
guitar[open5] : | R+5 R+5 . R+5 ' . . R+5 R+5 ' R+5 ~ x R+5 ' ~ x R+5 ~ |
guitarVel : | 8 7 . 7 ' . . 8 7 ' 8 . 5 7 ' . 5 6 . |
```
One bar: the first two beats keep the anchor. In the rest of the bar, a new root-fifth enters on beat 3, the root-fifth on the 'e' of 3 is absorbed into the hold, a new dead note enters on the 'and' of 3, the new note is held through beat 4, a new dead note enters on the 'e' of 4 and the new note is held through the 'a' of 4.

## 10. prog-metal-7-8

```pattern
style: prog-metal-7-8
card: Metal/Guitar/prog-metal-7-8
genre: Metal
subgenre: prog-metal-7-8
part: verseCell1
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 104-142
register: MIDI 40..76
guitar[open5] : | R+5 ~ ~ . ' R+5 ~ ~ . ' R+5 . R+5 . R+5 . |
guitarVel : | 8 . . . ' 7 . . . ' 8 . 6 . 7 . |
```
The 7/8 bar groups as 4+4+6: a long root-fifth in each 4-group and a three-hit turn inside the 6-group, with the right hand accenting every group start.

```pattern
style: prog-metal-7-8
card: Metal/Guitar/prog-metal-7-8
genre: Metal
subgenre: prog-metal-7-8
part: verseCell2
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 104-142
register: MIDI 40..76
guitar[open5] : | R+5 ~ ~ . ' R+5 ~ ~ . ' R+5 x R+5 . R+5 x |
guitarVel : | 8 . . . ' 7 . . . ' 8 4 6 . 7 4 |
```
Varies verseCell1 in 2 places: a new dead note enters on the second 16th of the closing 6-group and a new dead note enters on the last 16th of the closing 6-group.

```pattern
style: prog-metal-7-8
card: Metal/Guitar/prog-metal-7-8
genre: Metal
subgenre: prog-metal-7-8
part: turnaround
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 104-142
register: MIDI 40..76
guitar[open5] : | R+5 ~ ~ . ' R+5 ~ ~ . ' R+5 ~ R+5 ~ R+5 ~ |
guitarVel : | 8 . . . ' 7 . . . ' 8 . 7 . 6 . |
```
One bar: the opening two groups keep the anchor. In the rest of the bar, the new note is held through the second 16th of the closing 6-group, the new note is held through the fourth 16th of the closing 6-group and the new note is held through the last 16th of the closing 6-group.

## 11. prog-metal-11-8

```pattern
style: prog-metal-11-8
card: Metal/Guitar/prog-metal-11-8
genre: Metal
subgenre: prog-metal-11-8
part: verseCell1
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 92-136
register: MIDI 40..76
guitar[open5] : | R+5 ~ ~ . ' R+5 ~ ~ . ' R+5 ~ R+5 ~ R+5 ~ ' R+5 ~ ~ . ' R+5 ~ ~ . |
guitarVel : | 8 . . . ' 7 . . . ' 8 . 7 . 8 . ' 8 . . . ' 7 . . . |
```
The 11/8 bar breathes as 4+4+6+4+4: a long root-fifth in each 4-group, a three-hit turn inside the 6-group, and the same long pair to close.

```pattern
style: prog-metal-11-8
card: Metal/Guitar/prog-metal-11-8
genre: Metal
subgenre: prog-metal-11-8
part: verseCell2
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 92-136
register: MIDI 40..76
guitar[open5] : | R+5 ~ ~ x ' R+5 ~ ~ . ' R+5 ~ R+5 ~ R+5 ~ ' R+5 ~ ~ . ' R+5 ~ x . |
guitarVel : | 8 . . 4 ' 7 . . . ' 8 . 7 . 8 . ' 8 . . . ' 7 . 4 . |
```
Varies verseCell1 in 2 places: a new dead note enters on the last 16th of the first 4-group and the held note is re-attacked on the third 16th of the closing 4-group.

```pattern
style: prog-metal-11-8
card: Metal/Guitar/prog-metal-11-8
genre: Metal
subgenre: prog-metal-11-8
part: turnaround
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 92-136
register: MIDI 40..76
guitar[open5] : | R+5 ~ ~ . ' R+5 ~ ~ . ' R+5 ~ R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ |
guitarVel : | 8 . . . ' 7 . . . ' 8 . 7 . 8 . ' 8 . 7 . ' 8 . 9 . |
```
One bar: the opening two groups keep the anchor. In the rest of the bar, the held note is re-attacked on the third 16th of the fourth 4-group, the new note is held through the last 16th of the fourth 4-group, the held note is re-attacked on the third 16th of the closing 4-group and the new note is held through the last 16th of the closing 4-group.

## 12. prog-metal-13-8

```pattern
style: prog-metal-13-8
card: Metal/Guitar/prog-metal-13-8
genre: Metal
subgenre: prog-metal-13-8
part: verseCell1
meter: 13/8
grouping: 6+6+6+8
grid: 16th
tempo: 92-136
register: MIDI 40..76
guitar[open5] : | R+5 ~ ~ ~ ~ . ' R+5 ~ ~ ~ ~ . ' R+5 ~ ~ ~ ~ . ' R+5 ~ ~ . R+5 ~ ~ . |
guitarVel : | 8 . . . . . ' 7 . . . . . ' 8 . . . . . ' 8 . . . 7 . . . |
```
The 13/8 bar is three even 3s and a long 4: a long root-fifth in each 6-group and two shorter chords inside the closing 8-group, with the last group carrying the release.

```pattern
style: prog-metal-13-8
card: Metal/Guitar/prog-metal-13-8
genre: Metal
subgenre: prog-metal-13-8
part: verseCell2
meter: 13/8
grouping: 6+6+6+8
grid: 16th
tempo: 92-136
register: MIDI 40..76
guitar[open5] : | R+5 ~ ~ ~ ~ x ' R+5 ~ ~ ~ ~ . ' R+5 ~ ~ ~ ~ x ' R+5 ~ ~ . R+5 ~ ~ . |
guitarVel : | 8 . . . . 4 ' 7 . . . . . ' 8 . . . . 4 ' 8 . . . 7 . . . |
```
Varies verseCell1 in 2 places: a new dead note enters on the last 16th of the first 6-group and a new dead note enters on the last 16th of the third 6-group.

```pattern
style: prog-metal-13-8
card: Metal/Guitar/prog-metal-13-8
genre: Metal
subgenre: prog-metal-13-8
part: turnaround
meter: 13/8
grouping: 6+6+6+8
grid: 16th
tempo: 92-136
register: MIDI 40..76
guitar[open5] : | R+5 ~ ~ ~ ~ . ' R+5 ~ ~ ~ ~ . ' R+5 ~ ~ R+5 ~ ~ ' R+5 ~ ~ R+5 ~ ~ R+5 ~ |
guitarVel : | 8 . . . . . ' 7 . . . . . ' 8 . . 7 . . ' 8 . . 7 . . 8 . |
```
One bar: the opening two groups keep the anchor. In the rest of the bar, the held note is re-attacked on the fourth 16th of the third 6-group, the new note is held through the last 16th of the third 6-group, a new root-fifth enters on the fourth 16th of the closing 8-group, the root-fifth on the fifth 16th of the closing 8-group is absorbed into the hold, the held note is re-attacked on the seventh 16th of the closing 8-group and the new note is held through the last 16th of the closing 8-group.
