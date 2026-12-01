# Caribbean / Lead: Pattern Figures

Structure-only idiomatic lead figures for all ten Caribbean styles, in 4/4 with 16th-note steps and 4+4+4+4 grouping. Every bar carries its group separators. Every block declares `degrees: key`; degrees are read against A, the verse tonic, and the chorus lives on the relative major. The lane is a single line, never a chord stack. Real timing, bends and slides are measured separately from recorded performances (see `_datasets/`).

## 1. ska

```pattern
style: ska
card: Caribbean/Lead/ska
genre: Caribbean
subgenre: ska
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
register: MIDI 55..84
degrees: key
lead : | R ~ . 5 ' . 4 . 2 ' R ~ . 5 ' . 4 . 2 |
leadVel : | 7 . . 6 ' . 5 . 5 ' 7 . . 6 ' . 5 . 5 |
```
Ska anchor: an eight-note phrase in A minor. R on beat 1 held, 5 on the 'a' of 1, 4 on the 'e' of 2, 2 on the 'a' of 2, then the same shape again in the second half of the bar. Rests between phrases.

```pattern
style: ska
card: Caribbean/Lead/ska
genre: Caribbean
subgenre: ska
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
register: MIDI 55..84
degrees: key
lead : | R ~ . b3 ' . 4 . 2 ' R ~ . 5 ' . 4 . 4 |
leadVel : | 7 . . 6 ' . 5 . 5 ' 7 . . 6 ' . 5 . 5 |
```
Varies verseCell1 in 2 steps: the phrase lands on b3 on the 'a' of 1 and closes on 4 on the 'a' of 4.

```pattern
style: ska
card: Caribbean/Lead/ska
genre: Caribbean
subgenre: ska
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
register: MIDI 55..84
degrees: key
lead : | R ~ . 5 ' . 4 . 2 ' 5 . 4 . ' b7 . R ~ |
leadVel : | 7 . . 6 ' . 5 . 5 ' 8 . 7 . ' 8 . 7 . |
```
Keeps the opening phrase in beats 1 and 2, then climbs 5-4-b7-R in the last two beats and holds the tonic.

```pattern
style: ska
card: Caribbean/Lead/ska
genre: Caribbean
subgenre: ska
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-165
progression: | Am | G | F | E7 | Am | G | F | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..84
degrees: key
lead : | R ~ . 5 ' . 4 . 2 ' R ~ . 5 ' . 4 . 2 | R ~ . 5 ' . 4 . 2 ' R ~ . 5 ' . 4 . 2 | R ~ . R ' . 4 . 2 ' R ~ . 5 ' . 4 . b3 | R ~ . 5 ' . 4 . 2 ' R ~ . 5 ' 5 7 2 7 | R ~ . 5 ' . 4 . 2 ' R ~ . 5 ' . 4 . 2 | R ~ . 5 ' . 4 . 2 ' R ~ . 5 ' . 4 . 2 | R ~ . R ' . 4 . 2 ' R ~ . 5 ' . 4 . b3 | R ~ . 5 ' . 4 . 2 ' b3 4 5 b3 ' R 4 5 R |
leadVel : | 7 . . 6 ' . 5 . 5 ' 7 . . 6 ' . 5 . 5 | 7 . . 6 ' . 5 . 5 ' 7 . . 6 ' . 5 . 5 | 7 . . 6 ' . 5 . 5 ' 7 . . 6 ' . 5 . 5 | 7 . . 6 ' . 5 . 5 ' 7 . . 6 ' 8 7 8 8 | 7 . . 6 ' . 5 . 5 ' 7 . . 6 ' . 5 . 5 | 7 . . 6 ' . 5 . 5 ' 7 . . 6 ' . 5 . 5 | 7 . . 6 ' . 5 . 5 ' 7 . . 6 ' . 5 . 5 | 7 . . 6 ' . 5 . 5 ' 8 7 8 7 ' 8 7 8 9 |
```
Bars 1, 2, 5 and 6 are the same phrase. Bar 3 moves the phrase to R on the 'a' of 1 and closes on b3 on the 'a' of 4, the third and fifth of the F chord (2 steps). Bar 4 fills the last beat with 5-7-2-7 over E7 (4 steps). Bar 7 repeats the F shape (2 steps). Bar 8 runs b3-4-5-b3-R-4-5-R across beats 3 and 4 and lands on the tonic.

```pattern
style: ska
card: Caribbean/Lead/ska
genre: Caribbean
subgenre: ska
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-165
progression: | C | Am | F | G | C | Am | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..84
degrees: key
lead : | R ~ . 5 ' . 4 . 2 ' R ~ . 5 ' . 4 . 2 | R ~ . 5 ' . 4 . 2 ' R ~ . 5 ' . 4 . 2 | R ~ . R ' . 4 . 2 ' R ~ . 5 ' . 4 . b3 | R ~ . 5 ' . 4 . 2 ' R ~ . 5 ' 2 5 R 5 | R ~ . 5 ' . 4 . 2 ' R ~ . 5 ' . 4 . 2 | R ~ . 5 ' . 4 . 2 ' R ~ . 5 ' . 4 . 2 | R ~ . R ' . 4 . 2 ' R ~ . 5 ' . 4 . b3 | R ~ . 5 ' . 4 . 2 ' 2 4 5 2 ' R 4 5 R |
leadVel : | 8 . . 7 ' . 6 . 6 ' 8 . . 7 ' . 6 . 6 | 8 . . 7 ' . 6 . 6 ' 8 . . 7 ' . 6 . 6 | 8 . . 7 ' . 6 . 6 ' 8 . . 7 ' . 6 . 6 | 8 . . 7 ' . 6 . 6 ' 8 . . 7 ' 9 8 9 9 | 8 . . 7 ' . 6 . 6 ' 8 . . 7 ' . 6 . 6 | 8 . . 7 ' . 6 . 6 ' 8 . . 7 ' . 6 . 6 | 8 . . 7 ' . 6 . 6 ' 8 . . 7 ' . 6 . 6 | 8 . . 7 ' . 6 . 6 ' 9 8 9 8 ' 9 8 9 9 |
```
The chorus lifts with 8 on the tonic and 7 on the answers. Bars 1, 2, 5 and 6 are identical. Bar 3 moves the phrase to R on the 'a' of 1 and closes on b3 on the 'a' of 4 (2 steps). Bar 4 fills the last beat with 2-5-R-5 over G (4 steps). Bar 7 repeats the F shape (2 steps). Bar 8 runs 2-4-5-2-R-4-5-R across beats 3 and 4 and lands on the tonic.

## 2. rocksteady

```pattern
style: rocksteady
card: Caribbean/Lead/rocksteady
genre: Caribbean
subgenre: rocksteady
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
register: MIDI 52..79
degrees: key
lead : | R ~ ~ . ' . b3 ~ . ' 5 ~ . 4 ' . R ~ ~ |
leadVel : | 6 . . . ' . 6 . . ' 6 . . 5 ' . 6 . . |
```
Rocksteady anchor: a long-note phrase in A minor. R held three steps, b3 on the 'e' of 2, 5 on beat 3, 4 on the 'a' of 3, R on the 'e' of 4 held. The phrase breathes between entries.

```pattern
style: rocksteady
card: Caribbean/Lead/rocksteady
genre: Caribbean
subgenre: rocksteady
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
register: MIDI 52..79
degrees: key
lead : | R ~ ~ . ' . 2 ~ . ' 5 ~ . b7 ' . R ~ ~ |
leadVel : | 6 . . . ' . 6 . . ' 6 . . 5 ' . 6 . . |
```
Varies verseCell1 in 2 steps: b3 falls to 2 on the 'e' of 2 and the 4 rises to b7 on the 'a' of 3.

```pattern
style: rocksteady
card: Caribbean/Lead/rocksteady
genre: Caribbean
subgenre: rocksteady
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
register: MIDI 52..79
degrees: key
lead : | R ~ ~ . ' . b3 ~ . ' 5 ~ . b7 ' . R ~ ~ |
leadVel : | 6 . . . ' . 6 . . ' 7 . . 6 ' . 6 . . |
```
Keeps the opening phrase, then rises to 5 on beat 3 and holds a b7 into the tonic on beat 4.

## 3. reggae-one-drop

```pattern
style: reggae-one-drop
card: Caribbean/Lead/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 52..79
degrees: key
lead : | R ~ ~ ~ ' . . . . ' 5 ~ . b3 ' ~ ~ ~ ~ |
leadVel : | 5 . . . ' . . . . ' 5 . . 4 ' . . . . |
```
One-drop anchor: a long R on beat 1, held four steps, then 5 on beat 3 held two, and a single b3 on the 'a' of 3. The phrase is one bar and then rests.

```pattern
style: reggae-one-drop
card: Caribbean/Lead/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 52..79
degrees: key
lead : | R ~ ~ ~ ' . . . . ' 4 ~ . 2 ' ~ ~ ~ ~ |
leadVel : | 5 . . . ' . . . . ' 5 . . 4 ' . . . . |
```
Varies verseCell1 in 2 steps: the 5 moves to 4 and the b3 falls to 2.

```pattern
style: reggae-one-drop
card: Caribbean/Lead/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 52..79
degrees: key
lead : | R ~ ~ ~ ' . . . . ' 5 ~ ~ . ' b7 ~ R ~ |
leadVel : | 5 . . . ' . . . . ' 6 . . . ' 5 . 5 . |
```
Keeps the long tonic, then moves to 5 on beat 3, b7 on the 'and' of 3 and R on the 'and' of 4, which the delay carries.

## 4. rockers

```pattern
style: rockers
card: Caribbean/Lead/rockers
genre: Caribbean
subgenre: rockers
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
register: MIDI 55..84
degrees: key
lead : | R . 2 . ' b3 . 4 . ' 5 . b3 . ' 4 . 2 . |
leadVel : | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . |
```
Rockers anchor: an eight-note run in A minor, R-2-b3-4-5-b3-4-2, one note every other 16th. The line climbs and falls inside one bar; the turnaround holds the tonic.

```pattern
style: rockers
card: Caribbean/Lead/rockers
genre: Caribbean
subgenre: rockers
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
register: MIDI 55..84
degrees: key
lead : | R . b7 . ' b3 . 4 . ' 5 . b3 . ' 4 . b7 . |
leadVel : | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . |
```
Varies verseCell1 in 2 steps: the first 2 rises to b7 and the last 2 falls to b7.

```pattern
style: rockers
card: Caribbean/Lead/rockers
genre: Caribbean
subgenre: rockers
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
register: MIDI 55..84
degrees: key
lead : | R . 2 . ' b3 . 4 . ' 5 . 4 . ' b7 . R ~ |
leadVel : | 7 . 5 . ' 6 . 5 . ' 8 . 6 . ' 8 . 8 . |
```
Keeps the opening run, then climbs 5-4-b7-R in the last two beats and holds the tonic.

## 5. steppers

```pattern
style: steppers
card: Caribbean/Lead/steppers
genre: Caribbean
subgenre: steppers
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
register: MIDI 52..79
degrees: key
lead : | R . 5 . ' R . 4 . ' b3 . 5 . ' 4 . 2 . |
leadVel : | 8 . 6 . ' 8 . 6 . ' 8 . 6 . ' 8 . 6 . |
```
Steppers anchor: a short rhythmic phrase on the beats and the 'and's. R-5-R-4-b3-5-4-2, one step each, with no long notes in the cell; the turnaround holds the tonic.

```pattern
style: steppers
card: Caribbean/Lead/steppers
genre: Caribbean
subgenre: steppers
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
register: MIDI 52..79
degrees: key
lead : | R . 5 . ' R . b7 . ' b3 . 5 . ' 4 . b3 . |
leadVel : | 8 . 6 . ' 8 . 6 . ' 8 . 6 . ' 8 . 6 . |
```
Varies verseCell1 in 2 steps: the 4 on the 'and' of 2 rises to b7 and the last 2 falls to b3.

```pattern
style: steppers
card: Caribbean/Lead/steppers
genre: Caribbean
subgenre: steppers
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
register: MIDI 52..79
degrees: key
lead : | R . 5 . ' R . 4 . ' 5 . 4 . ' b7 . R ~ |
leadVel : | 8 . 6 . ' 8 . 6 . ' 8 . 6 . ' 8 . 8 . |
```
Keeps the rhythmic phrase, then climbs 5-4-b7-R in the last two beats and holds the tonic.

## 6. dub

```pattern
style: dub
card: Caribbean/Lead/dub
genre: Caribbean
subgenre: dub
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 48..76
degrees: key
lead : | R ~ ~ ~ ' . . . . ' . . . . ' 5 ~ ~ ~ |
leadVel : | 5 . . . ' . . . . ' . . . . ' 4 . . . |
```
Dub anchor: one long R on beat 1, held four steps, then 5 on beat 4 held four. No second phrase; the delay tail is the event.

```pattern
style: dub
card: Caribbean/Lead/dub
genre: Caribbean
subgenre: dub
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 48..76
degrees: key
lead : | R ~ ~ ~ ' . . . . ' b7 ~ . . ' 4 ~ ~ ~ |
leadVel : | 5 . . . ' . . . . ' 4 . . . ' 4 . . . |
```
Varies verseCell1 in 2 steps: a b7 is added on beat 3 and the 5 moves to 4 on beat 4.

```pattern
style: dub
card: Caribbean/Lead/dub
genre: Caribbean
subgenre: dub
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 48..76
degrees: key
lead : | R ~ ~ ~ ' . . . . ' b7 ~ ~ . ' R ~ ~ ~ |
leadVel : | 5 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
Keeps the long tonic, then adds a b7 on beat 3 and a tonic on the 'and' of 4, which the delay carries.

## 7. dancehall

```pattern
style: dancehall
card: Caribbean/Lead/dancehall
genre: Caribbean
subgenre: dancehall
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
register: MIDI 55..84
degrees: key
lead : | R . . 5 ' . . R . ' b3 . . 5 ' . . 4 . |
leadVel : | 8 . . 7 ' . . 8 . ' 8 . . 7 ' . . 7 . |
```
Dancehall anchor: a short digital motif, R on beat 1, 5 on the 'a' of 1, R on the 'and' of 2, b3 on beat 3, 5 on the 'a' of 3, 4 on the 'and' of 4. One event per riddim.

```pattern
style: dancehall
card: Caribbean/Lead/dancehall
genre: Caribbean
subgenre: dancehall
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
register: MIDI 55..84
degrees: key
lead : | R . . 5 ' . . R . ' b3 . . b7 ' . . . 2 |
leadVel : | 8 . . 7 ' . . 8 . ' 8 . . 7 ' . . . 7 |
```
Varies verseCell1 in 2 steps: the 5 on the 'a' of 3 drops to b7 and the 4 on the 'and' of 4 moves to a 2 on the 'a' of 4.

```pattern
style: dancehall
card: Caribbean/Lead/dancehall
genre: Caribbean
subgenre: dancehall
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
register: MIDI 55..84
degrees: key
lead : | R . . 5 ' . . R . ' b3 . . b7 ' R . 5 . |
leadVel : | 8 . . 7 ' . . 8 . ' 8 . . 7 ' 8 . 8 . |
```
Keeps the opening motif, then adds a b7 on the 'a' of 3, a tonic on beat 4 and a 5 on the 'and' of 4.

## 8. soca

```pattern
style: soca
card: Caribbean/Lead/soca
genre: Caribbean
subgenre: soca
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
register: MIDI 55..84
degrees: key
lead : | R . 5 R ' . 4 . 5 ' b3 . 5 . ' 4 . . 2 |
leadVel : | 8 . 7 7 ' . 7 . 7 ' 8 . 7 . ' 8 . . 7 |
```
Soca anchor: a fast syncopated phrase, R on beat 1, 5 on the 'and' of 1, R on the 'a' of 1, 4 on the 'e' of 2, 5 on the 'a' of 2, b3 on beat 3, 5 on the 'and' of 3, 4 on beat 4, 2 on the 'a' of 4.

```pattern
style: soca
card: Caribbean/Lead/soca
genre: Caribbean
subgenre: soca
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
register: MIDI 55..84
degrees: key
lead : | R . 5 R ' . 4 . b7 ' b3 . 5 . ' 4 . . b3 |
leadVel : | 8 . 7 7 ' . 7 . 7 ' 8 . 7 . ' 8 . . 7 |
```
Varies verseCell1 in 2 steps: the 5 on the 'a' of 2 rises to b7 and the last 2 falls to b3.

```pattern
style: soca
card: Caribbean/Lead/soca
genre: Caribbean
subgenre: soca
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
register: MIDI 55..84
degrees: key
lead : | R . 5 R ' . 4 . 5 ' b3 . 5 . ' b7 . R ~ |
leadVel : | 8 . 7 7 ' . 7 . 7 ' 8 . 7 . ' 8 . 8 . |
```
Keeps the syncopated phrase, then climbs b3-5-b7-R in the last two beats and holds the tonic.

## 9. calypso

```pattern
style: calypso
card: Caribbean/Lead/calypso
genre: Caribbean
subgenre: calypso
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 52..79
degrees: key
lead : | R ~ ~ 5 ' . 4 ~ . ' 5 ~ . b3 ' . 2 ~ ~ |
leadVel : | 6 . . 6 ' . 5 . . ' 6 . . 5 ' . 5 . . |
```
Calypso anchor: a lyrical phrase, R held three steps, 5 on the 'a' of 1, 4 on the 'e' of 2 held two, 5 on beat 3, b3 on the 'a' of 3, 2 on the 'e' of 4 held two.

```pattern
style: calypso
card: Caribbean/Lead/calypso
genre: Caribbean
subgenre: calypso
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 52..79
degrees: key
lead : | R ~ ~ b3 ' . 4 ~ . ' 5 ~ . b3 ' . b7 ~ ~ |
leadVel : | 6 . . 6 ' . 5 . . ' 6 . . 5 ' . 5 . . |
```
Varies verseCell1 in 2 steps: the 5 on the 'a' of 1 falls to b3 and the 2 on the 'e' of 4 rises to b7.

```pattern
style: calypso
card: Caribbean/Lead/calypso
genre: Caribbean
subgenre: calypso
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 52..79
degrees: key
lead : | R ~ ~ 5 ' . 4 ~ . ' 5 . 4 . ' b7 . R ~ |
leadVel : | 6 . . 6 ' . 5 . . ' 7 . 6 . ' 7 . 7 . |
```
Keeps the opening phrase, then climbs 5-4-b7-R in the last two beats and holds the tonic.

## 10. zouk

```pattern
style: zouk
card: Caribbean/Lead/zouk
genre: Caribbean
subgenre: zouk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
register: MIDI 55..88
degrees: key
lead : | R . 5 . ' 8 . 5 . ' b3 . 5 . ' 8 . 4 . |
leadVel : | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . |
```
Zouk anchor: a fast 16th run, R-5-8-5-b3-5-8-4, with the octave pop on the 8. The run is the signature.

```pattern
style: zouk
card: Caribbean/Lead/zouk
genre: Caribbean
subgenre: zouk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
register: MIDI 55..88
degrees: key
lead : | R . 5 . ' 8 . 9 . ' b3 . 5 . ' 8 . 2 . |
leadVel : | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . |
```
Varies verseCell1 in 2 steps: the second 8 gains a 9 and the last 4 falls to 2.

```pattern
style: zouk
card: Caribbean/Lead/zouk
genre: Caribbean
subgenre: zouk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
register: MIDI 55..88
degrees: key
lead : | R . 5 . ' 8 . 5 . ' b3 . 5 . ' b7 . R ~ |
leadVel : | 7 . 6 . ' 7 . 6 . ' 8 . 7 . ' 8 . 8 . |
```
Keeps the run through beat 3, then climbs b3-5-b7-R and holds the tonic.
