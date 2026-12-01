# African / Bass: Pattern Figures

Structure-only idiomatic bass figures for all nine African styles. Real timing and velocity feel come from recorded performances (see `_datasets/`); no open real-player dataset covers African bass, so these blocks carry structure only. The two 6/8 styles use a 12-step grid with a 6+6 grouping.

## 1. afrobeat (Kantus id: `afrobeat`)

```pattern
style: afrobeat
card: African/Bass/afrobeat
genre: African
subgenre: afrobeat
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 28..52
bass    : | R . . R ' . . 5 . ' R . . b7 ' . 5 . . |
bassVel : | 8 . . 6 ' . . 7 . ' 7 . . 6 ' . 7 . . |
```
A conversational 1-bar cell: root on the One and again on the 'a' of 1, fifth on the 'and' of 2, root on beat 3, flat seventh on the 'a' of 3 and fifth on the 'e' of 4. The gaps are as important as the notes; the line talks back to the drums.

```pattern
style: afrobeat
card: African/Bass/afrobeat
genre: African
subgenre: afrobeat
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 28..52
bass    : | R . . R ' . . 8 . ' R . . b7 ' . 4 . . |
bassVel : | 8 . . 6 ' . . 7 . ' 7 . . 6 ' . 7 . . |
```
Varies verseCell1 in 2 steps: the fifth on the 'and' of 2 jumps to the octave, and the last note becomes a fourth, so the phrase leans back into the One instead of closing.

```pattern
style: afrobeat
card: African/Bass/afrobeat
genre: African
subgenre: afrobeat
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 28..52
bass    : | R . . R ' . . 5 . ' 4 . 5 . ' b7 . A . |
bassVel : | 8 . . 6 ' . . 7 . ' 6 . 7 . ' 6 . 7 . |
```
Keeps the conversation in beats 1 and 2, then turns in the last two beats with fourth, fifth, flat seventh and a chromatic approach into the next chord.

```pattern
style: afrobeat
card: African/Bass/afrobeat
genre: African
subgenre: afrobeat
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-114
progression: | Cm | Cm | Fm | Fm | Cm | Cm | Ab | Bb |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..52
bass    : | R . . R ' . . 5 . ' R . . b7 ' . 5 . . | R . . R ' . . 5 . ' R . . b7 ' . 5 . . | R . . R ' . . 5 . ' R . . 4 ' . 8 . . | R . . R ' . . 5 . ' R . . b7 ' . 5 6 4 | R . . R ' . . 5 . ' R . . b7 ' . 5 . . | R . . R ' . . 5 . ' R . . b7 ' . 5 . . | R . . R ' . . 8 . ' R . . b7 ' . 5 . A | R . . R ' . . 5 . ' R . 5 . ' 6 . b7 A |
bassVel : | 8 . . 6 ' . . 7 . ' 7 . . 6 ' . 7 . . | 8 . . 6 ' . . 7 . ' 7 . . 6 ' . 7 . . | 8 . . 6 ' . . 7 . ' 7 . . 6 ' . 7 . . | 8 . . 6 ' . . 7 . ' 7 . . 6 ' . 7 6 5 | 8 . . 6 ' . . 7 . ' 7 . . 6 ' . 7 . . | 8 . . 6 ' . . 7 . ' 7 . . 6 ' . 7 . . | 8 . . 6 ' . . 7 . ' 7 . . 6 ' . 7 . 7 | 8 . . 6 ' . . 7 . ' 7 . 6 . ' 7 . 6 7 |```
Bars 1, 2, 5 and 6 hold the anchor; bar 3 turns the 'a' of 3 to a fourth and lifts the last note to the octave (2 steps); bar 4 answers with 5-6-4 in the last beat (2 steps); bar 7 lifts the '&' of 2 to the octave and adds an approach on the 'a' of 4 (2 steps); bar 8 adds a fifth on the '&' of 3 and walks 6-b7-A into the chorus.

```pattern
style: afrobeat
card: African/Bass/afrobeat
genre: African
subgenre: afrobeat
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-114
progression: | Fm | Fm | Cm | Cm | Ab | Bb | Cm | Cm |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..55
bass    : | R 8 . R ' . 5 8 . ' R . b7 5 ' . 8 . . | R 8 . R ' . 5 8 . ' R . b7 5 ' . 8 . . | R 8 . R ' . 5 8 . ' R . b7 4 ' . 9 . . | R 8 . R ' . 5 8 . ' R . b7 5 ' . 8 6 5 | R 8 . R ' . 5 8 . ' R . b7 5 ' . 8 . . | R 8 . R ' . 5 8 . ' R . b7 5 ' . 8 . . | R 8 . R ' . 5 8 . ' R . 6 5 ' . 8 . . | R 8 . R ' 5 . 8 . ' 6 . b7 A ' 8 . . . |
bassVel : | 9 6 . 7 ' . 7 6 . ' 8 . 6 7 ' . 8 . . | 9 6 . 7 ' . 7 6 . ' 8 . 6 7 ' . 8 . . | 9 6 . 7 ' . 7 6 . ' 8 . 6 7 ' . 8 . . | 9 6 . 7 ' . 7 6 . ' 8 . 6 7 ' . 8 7 6 | 9 6 . 7 ' . 7 6 . ' 8 . 6 7 ' . 8 . . | 9 6 . 7 ' . 7 6 . ' 8 . 6 7 ' . 8 . . | 9 6 . 7 ' . 7 6 . ' 8 . 7 6 ' . 8 . . | 9 6 . 7 ' 7 . 6 . ' 7 . 6 7 ' 8 . . . |```
Chorus lifts over verse8 with a busier cell, an octave on the second 16th, higher velocities and a fifth added on beat 2; bar 3 lowers the last note to a fourth and lifts the octave to a ninth (2 steps), bar 4 adds a 6-5 tail (2 steps), bar 7 turns the flat seventh into a sixth on the 'a' of 3 (1 step), and bar 8 adds a fifth before beat 2 and climbs 6-b7-A to the octave.

## 2. afrobeats

```pattern
style: afrobeats
card: African/Bass/afrobeats
genre: African
subgenre: afrobeats
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 28..52
bass    : | R ~ . . ' . . 5 . ' R ~ . 8 ' . . . . |
bassVel : | 9 . . . ' . . 6 . ' 8 . . 6 ' . . . . |
```
Round, sub-heavy and mostly still: root held from the One, one fifth on the '&' of 2, root again on beat 3 and an octave on the 'a' of 3. The bass does not move while the kick cell does.

```pattern
style: afrobeats
card: African/Bass/afrobeats
genre: African
subgenre: afrobeats
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 28..52
bass    : | R ~ . . ' . . b7 . ' R ~ . 5 ' . . . . |
bassVel : | 9 . . . ' . . 6 . ' 8 . . 6 ' . . . . |
```
Varies verseCell1 in 2 steps: the pickup on the '&' of 2 drops to the flat seventh and the octave on the 'a' of 3 becomes a fifth, a softer close for the loop.

```pattern
style: afrobeats
card: African/Bass/afrobeats
genre: African
subgenre: afrobeats
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 28..52
bass    : | R ~ . . ' . . 5 . ' 4 . 5 . ' b7 . A . |
bassVel : | 9 . . . ' . . 6 . ' 6 . 7 . ' 6 . 7 . |
```
Holds the root through beats 1 and 2, then walks fourth, fifth, flat seventh and a chromatic approach across beats 3 and 4 into the next section.

## 3. highlife

```pattern
style: highlife
card: African/Bass/highlife
genre: African
subgenre: highlife
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 28..52
bass    : | R . 5 . ' R . 5 . ' R . 5 . ' 6 . 5 . |
bassVel : | 8 . 5 . ' 7 . 5 . ' 8 . 5 . ' 6 . 6 . |
```
The highlife box: root and fifth in 8ths under the guitar mainline, with a sixth on beat 4 that walks back to the fifth. Even, unflashy and always on the beat.

```pattern
style: highlife
card: African/Bass/highlife
genre: African
subgenre: highlife
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 28..52
bass    : | 8 . 5 . ' R . 5 . ' R . 5 . ' 6 . 3 . |
bassVel : | 7 . 6 . ' 7 . 5 . ' 8 . 5 . ' 6 . 6 . |
```
Varies verseCell1 in 2 steps: starts on the octave and closes on the third, the small turn that marks the end of a 4-bar guitar phrase.

```pattern
style: highlife
card: African/Bass/highlife
genre: African
subgenre: highlife
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 28..52
bass    : | R . 5 . ' R . 5 . ' 5 . 6 . ' b7 . A . |
bassVel : | 8 . 5 . ' 7 . 5 . ' 7 . 6 . ' 6 . 7 . |
```
Keeps the box in beats 1 and 2, then climbs fifth, sixth, flat seventh and a chromatic approach in beats 3 and 4.

## 4. juju

```pattern
style: juju
card: African/Bass/juju
genre: African
subgenre: juju
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 28..52
bass    : | R . . 5 ' . . R . ' . 5 . . ' R . . . |
bassVel : | 8 . . 6 ' . . 7 . ' . 6 . . ' 7 . . . |
```
A sparse root-fifth line that leaves the middle of the bar to the talking drum: root on the One, fifth on the 'a' of 1, root on the '&' of 2, fifth on the 'e' of 3 and root on beat 4.

```pattern
style: juju
card: African/Bass/juju
genre: African
subgenre: juju
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 28..52
bass    : | R . . 8 ' . . R . ' . 4 . . ' R . . . |
bassVel : | 8 . . 6 ' . . 7 . ' . 6 . . ' 7 . . . |
```
Varies verseCell1 in 2 steps: the first fifth becomes an octave and the second becomes a fourth, so the line answers the guitar interlock instead of repeating it.

```pattern
style: juju
card: African/Bass/juju
genre: African
subgenre: juju
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 28..52
bass    : | R . . 5 ' . . R . ' 5 . 6 . ' b7 . A . |
bassVel : | 8 . . 6 ' . . 7 . ' 7 . 6 . ' 6 . 7 . |
```
Keeps the sparse frame in beats 1 and 2, then walks fifth, sixth, flat seventh and a chromatic approach in beats 3 and 4.

## 5. soukous

```pattern
style: soukous
card: African/Bass/soukous
genre: African
subgenre: soukous
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-138
register: MIDI 28..52
bass    : | R . R 5 ' . R . 5 ' R . b7 . ' 5 . R . |
bassVel : | 8 . 6 7 ' . 7 . 6 ' 8 . 7 . ' 7 . 8 . |
```
The sebene engine: a repeating cell with root on the One, a second root on the '&' of 1, a fifth on the 'a' of 1, root on the 'e' of 2, fifth on the 'a' of 2, root on beat 3, flat seventh on the '&' of 3, fifth on beat 4 and root on the '&' of 4. It repeats, it does not solo.

```pattern
style: soukous
card: African/Bass/soukous
genre: African
subgenre: soukous
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-138
register: MIDI 28..52
bass    : | R . R 8 ' . R . 5 ' R . 6 . ' 5 . R . |
bassVel : | 8 . 6 7 ' . 7 . 6 ' 8 . 7 . ' 7 . 8 . |
```
Varies verseCell1 in 2 steps: lifts the first answer to the octave and turns the flat seventh into a sixth, the two changes a Congolese bassist makes to push the guitar along.

```pattern
style: soukous
card: African/Bass/soukous
genre: African
subgenre: soukous
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-138
register: MIDI 28..52
bass    : | R . R 5 ' . R . 5 ' 4 . 5 . ' b7 . A . |
bassVel : | 8 . 6 7 ' . 7 . 6 ' 6 . 7 . ' 6 . 7 . |
```
Keeps the sebene cell in beats 1 and 2, then turns with fourth, fifth, flat seventh and a chromatic approach in beats 3 and 4.

## 6. mbalax

```pattern
style: mbalax
card: African/Bass/mbalax
genre: African
subgenre: mbalax
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 28..52
bass    : | R R . 5 ' . R . 5 ' R . b7 . ' 5 . 4 . |
bassVel : | 8 6 . 6 ' . 7 . 6 ' 8 . 7 . ' 7 . 6 . |
```
A busy, melodic line derived from sabar phrasing: root on 1 and the 'e' of 1, fifth on the 'a' of 1, root on the 'e' of 2, fifth on the 'a' of 2, root on 3, b7 on the '&' of 3, fifth on 4 and a fourth on the '&' of 4. The bass is a percussion voice here, not just a root.

```pattern
style: mbalax
card: African/Bass/mbalax
genre: African
subgenre: mbalax
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 28..52
bass    : | R 8 . 5 ' . R . 5 ' R . b7 . ' 3 . 4 . |
bassVel : | 8 6 . 6 ' . 7 . 6 ' 8 . 7 . ' 7 . 6 . |
```
Varies verseCell1 in 2 steps: the second root jumps to the octave and the last fifth becomes a third, so the cell turns toward the relative major.

```pattern
style: mbalax
card: African/Bass/mbalax
genre: African
subgenre: mbalax
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 28..52
bass    : | R R . 5 ' . R . 5 ' 5 . 6 . ' b7 . A . |
bassVel : | 8 6 . 6 ' . 7 . 6 ' 7 . 6 . ' 6 . 7 . |
```
Keeps the busy cell in beats 1 and 2, then turns fifth, sixth, flat seventh and a chromatic approach in beats 3 and 4.

## 7. amapiano

```pattern
style: amapiano
card: African/Bass/amapiano
genre: African
subgenre: amapiano
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
register: MIDI 28..43
bass    : | R . . R ' . . 5 . ' . R . . ' b7 . . . |
bassVel : | 9 . . 7 ' . . 8 . ' . 7 . . ' 7 . . . |
```
The log drum, written for bass: a deep root on the One, a second root on the 'a' of 1, a fifth on the '&' of 2, a root on the 'e' of 3 and a flat seventh on beat 4. Three pitches, one shape, repeated for the whole section.

```pattern
style: amapiano
card: African/Bass/amapiano
genre: African
subgenre: amapiano
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
register: MIDI 28..43
bass    : | R . . 8 ' . . 4 . ' . R . . ' b7 . . . |
bassVel : | 9 . . 7 ' . . 8 . ' . 7 . . ' 7 . . . |
```
Varies verseCell1 in 2 steps: the second root becomes an octave and the fifth becomes a fourth, the two swaps that keep a two-bar log-drum loop from sounding copied.

```pattern
style: amapiano
card: African/Bass/amapiano
genre: African
subgenre: amapiano
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
register: MIDI 28..43
bass    : | R . . R ' . . 5 . ' 5 . b7 . ' A . . . |
bassVel : | 9 . . 7 ' . . 8 . ' 7 . 7 . ' 7 . . . |
```
Keeps the log-drum shape in beats 1 and 2, then moves fifth, flat seventh and a chromatic approach in beats 3 and 4, the small slide that leads into the next chord.

## 8. ethio-jazz

```pattern
style: ethio-jazz
card: African/Bass/ethio-jazz
genre: African
subgenre: ethio-jazz
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 84-112
register: MIDI 28..52
bass    : | R . . 5 . . ' R . 4 . b7 . |
bassVel : | 8 . . 6 . . ' 7 . 5 . 6 . |
```
A modal 6/8 ostinato on a 12-step grid: root, fifth, then root, fourth and flat seventh. It outlines the tezeta colour without stating a full scale, and it repeats under the horn head.

```pattern
style: ethio-jazz
card: African/Bass/ethio-jazz
genre: African
subgenre: ethio-jazz
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 84-112
register: MIDI 28..52
bass    : | R . . 5 . . ' R . 3 . 5 . |
bassVel : | 8 . . 6 . . ' 7 . 5 . 6 . |
```
Varies verseCell1 in 2 steps: the fourth becomes a third and the flat seventh becomes a fifth, brightening the second group toward the relative major.

```pattern
style: ethio-jazz
card: African/Bass/ethio-jazz
genre: African
subgenre: ethio-jazz
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 84-112
register: MIDI 28..52
bass    : | R . . 5 . . ' 5 . b7 . A . |
bassVel : | 8 . . 6 . . ' 7 . 5 . 6 . |
```
Holds the modal cell through the first group, then turns in the second group with fifth, flat seventh and a chromatic approach into the next chord.

## 9. gnawa

```pattern
style: gnawa
card: African/Bass/gnawa
genre: African
subgenre: gnawa
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 92-128
register: MIDI 28..52
bass    : | R . R . 5 . ' R . b7 . 5 . |
bassVel : | 8 . 6 . 6 . ' 8 . 6 . 6 . |
```
The guembri pattern moved to electric bass: root on the One, root on the 3rd 16th, fifth on the 5th, then the same shape with a flat seventh in the second group. Hypnotic, low and unvaried.

```pattern
style: gnawa
card: African/Bass/gnawa
genre: African
subgenre: gnawa
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 92-128
register: MIDI 28..52
bass    : | R . R . 4 . ' R . b7 . 8 . |
bassVel : | 8 . 6 . 6 . ' 8 . 6 . 6 . |
```
Varies verseCell1 in 2 steps: the first fifth drops to a fourth and the second group closes on the octave instead of the fifth.

```pattern
style: gnawa
card: African/Bass/gnawa
genre: African
subgenre: gnawa
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 92-128
register: MIDI 28..52
bass    : | R . R . 5 . ' b7 . 5 . A . |
bassVel : | 8 . 6 . 6 . ' 7 . 6 . 6 . |
```
Keeps the guembri shape through the first group, then turns in the second group with flat seventh, fifth and a chromatic approach, the small lift that marks a new trance cycle.
