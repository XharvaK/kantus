# Blues / Horns: Pattern Figures

Structure-only idiomatic horn-section figures for all six Blues styles. The shuffles use the 24-step triplet grid, the slow blues the 12-step 12/8 eighth grid, and blues-rock and soul-blues straight 16ths. The bracket label gives the written voicing size and every lane carries its own velocity lane. Sustained pads and held notes use ~ throughout.

## 1. chicago-shuffle (no Kantus id)

```pattern
style: chicago-shuffle
card: Blues/Horns/chicago-shuffle
genre: Blues
subgenre: chicago-shuffle
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 90-130
register: MIDI 46..79
horns[mono]   : | . . . . . . ' . . . . 5 ~ ' . . . . b7 ~ ' . . . . R ~ |
hornsVel      : | . . . . . . ' . . . . 6 . ' . . . . 6 . ' . . . . 7 . |
```
A unison pickup: fifth on the swung eighth of beat 2, flat seventh on the swung eighth of beat 3, root on the swung eighth of beat 4. Beat 1 stays empty for the voice and every note is cut short.

```pattern
style: chicago-shuffle
card: Blues/Horns/chicago-shuffle
genre: Blues
subgenre: chicago-shuffle
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 90-130
register: MIDI 46..79
horns[mono]   : | . . . . . . ' . . . . 5 ~ ' . . . . 9 ~ ' . . . . R ~ |
hornsVel      : | . . . . . . ' . . . . 6 . ' . . . . 6 . ' . . . . 7 . |
```
Varies verseCell1 in one step: raises the middle note of the pickup from the flat seventh to the ninth.

```pattern
style: chicago-shuffle
card: Blues/Horns/chicago-shuffle
genre: Blues
subgenre: chicago-shuffle
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 90-130
register: MIDI 46..79
horns[mono]   : | . . . . . . ' . . . . 5 ~ ' b7 ~ 5 ~ 4 ~ ' 5 ~ A ~ . . |
hornsVel      : | . . . . . . ' . . . . 6 . ' 7 . 6 . 6 . ' 7 . 6 . . . |
```
Keeps the first half of the bar as the pickup, then descends flat seventh, fifth and fourth across beat 3, plays the fifth on beat 4 and approaches the next chord on the middle triplet of beat 4.

```pattern
style: chicago-shuffle
card: Blues/Horns/chicago-shuffle
genre: Blues
subgenre: chicago-shuffle
part: verse8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 90-130
progression: | A7 | A7 | D7 | D7 | A7 | A7 | E7 | D7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 46..79
horns[mono]   : | . . . . . . ' . . . . 5 ~ ' . . . . b7 ~ ' . . . . R ~ | . . . . . . ' . . . . 5 ~ ' . . . . b7 ~ ' . . . . R ~ | . . . . . . ' . . . . 5 ~ ' . . . . 9 ~ ' . . . . R ~ | . . . . . . ' . . . . 5 ~ ' . . . . b7 ~ ' . . 5 ~ R ~ | . . . . . . ' . . . . 5 ~ ' . . . . b7 ~ ' . . . . R ~ | . . . . . . ' . . . . 5 ~ ' . . . . b7 ~ ' . . . . R ~ | . . . . . . ' . . . . 6 ~ ' . . . . b7 ~ ' . . . . R ~ | . . . . . . ' . . . . 5 ~ ' 5 ~ b7 ~ 9 ~ ' R ~ 5 ~ b7 ~ |
hornsVel      : | . . . . . . ' . . . . 6 . ' . . . . 6 . ' . . . . 7 . | . . . . . . ' . . . . 6 . ' . . . . 6 . ' . . . . 7 . | . . . . . . ' . . . . 6 . ' . . . . 6 . ' . . . . 7 . | . . . . . . ' . . . . 6 . ' . . . . 6 . ' . . 7 . 7 . | . . . . . . ' . . . . 6 . ' . . . . 6 . ' . . . . 7 . | . . . . . . ' . . . . 6 . ' . . . . 6 . ' . . . . 7 . | . . . . . . ' . . . . 7 . ' . . . . 6 . ' . . . . 7 . | . . . . . . ' . . . . 6 . ' 7 . 7 . 8 . ' 8 . 7 . 7 . |```
Bars 1, 2, 5 and 6 play the pickup as written. Bar 3 raises the middle note to the ninth on the swung eighth of beat 3 (1 step). Bar 4 adds a fifth on the middle triplet of beat 4 before the root on the swung eighth (2 steps, last group only). Bar 7 moves the swung-eighth pickup of beat 2 to the sixth (1 step). Bar 8 climbs through beats 3 and 4 with six stabs into the turnaround.

```pattern
style: chicago-shuffle
card: Blues/Horns/chicago-shuffle
genre: Blues
subgenre: chicago-shuffle
part: chorus8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 90-130
progression: | D7 | D7 | A7 | A7 | E7 | D7 | A7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..81
horns[mono]   : | . . . . . . ' . . 5 ~ b7 ~ ' . . . . 5 ~ ' . . R ~ 5 ~ | . . . . . . ' . . 5 ~ b7 ~ ' . . . . 5 ~ ' . . R ~ 5 ~ | . . . . . . ' . . 5 ~ b7 ~ ' . . . . 9 ~ ' . . R ~ 5 ~ | . . . . . . ' . . 5 ~ b7 ~ ' . . . . 5 ~ ' . . b7 ~ 9 . | . . . . . . ' . . 5 ~ b7 ~ ' . . . . 5 ~ ' . . R ~ 5 ~ | . . . . . . ' . . 5 ~ b7 ~ ' . . . . 5 ~ ' . . R ~ 5 ~ | . . . . . . ' . . 5 ~ b7 ~ ' . . . . 5 ~ ' . . b7 ~ 5 ~ | . . . . . . ' . . 5 ~ b7 ~ ' 5 ~ b7 ~ 9 ~ ' R ~ 5 ~ b7 ~ |
hornsVel      : | . . . . . . ' . . 6 . 7 . ' . . . . 7 . ' . . 7 . 8 . | . . . . . . ' . . 6 . 7 . ' . . . . 7 . ' . . 7 . 8 . | . . . . . . ' . . 6 . 7 . ' . . . . 7 . ' . . 7 . 8 . | . . . . . . ' . . 6 . 7 . ' . . . . 7 . ' . . 7 . 8 . | . . . . . . ' . . 6 . 7 . ' . . . . 7 . ' . . 7 . 8 . | . . . . . . ' . . 6 . 7 . ' . . . . 7 . ' . . 7 . 8 . | . . . . . . ' . . 6 . 7 . ' . . . . 7 . ' . . 6 . 7 . | . . . . . . ' . . 6 . 7 . ' 7 . 7 . 8 . ' 8 . 7 . 7 . |```
Chorus lifts with five attacks against three and brighter velocities. Bar 3 raises the note on the swung eighth of beat 3 to the ninth (1 step). Bar 4 answers with a flat seventh on the middle triplet of beat 4 and a ninth on the swung eighth (3 steps, last group only). Bar 7 drops the middle-triplet note of beat 4 to the flat seventh (1 step). Bar 8 climbs through beats 3 and 4 with six stabs.

## 2. texas-shuffle (no Kantus id)

```pattern
style: texas-shuffle
card: Blues/Horns/texas-shuffle
genre: Blues
subgenre: texas-shuffle
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-140
register: MIDI 48..77
horns[triad]  : | . . . . . . ' . . . . R+3+b7 ~ ' . . . . . . ' . . . . R+3+b7 ~ |
hornsVel      : | . . . . . . ' . . . . 6 . ' . . . . . . ' . . . . 6 . |
```
Two light section stabs on the swung eighth of beats 2 and 4, voiced in thirds and cut short; the middle of the bar belongs to the guitar.

```pattern
style: texas-shuffle
card: Blues/Horns/texas-shuffle
genre: Blues
subgenre: texas-shuffle
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-140
register: MIDI 48..77
horns[triad]  : | . . . . . . ' . . . . R+3+b7 ~ ' . . . . . . ' . . . . 5+b7+9 ~ |
hornsVel      : | . . . . . . ' . . . . 6 . ' . . . . . . ' . . . . 6 . |
```
Varies verseCell1 in one step: opens the swung-eighth stab of beat 4 from a third-and-flat-seventh shell to a fifth-flat-seventh-ninth voicing.

```pattern
style: texas-shuffle
card: Blues/Horns/texas-shuffle
genre: Blues
subgenre: texas-shuffle
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-140
register: MIDI 48..77
horns[triad]  : | . . . . . . ' . . . . R+3+b7 ~ ' R+3+b7 ~ 5+b7+9 ~ . . ' b7+9+3 ~ 9+3+5 ~ . . |
hornsVel      : | . . . . . . ' . . . . 6 . ' 6 . 6 . . . ' 7 . 7 . . . |
```
Holds the two stabs through beat 2, then climbs through four voiced inversions across beats 3 and 4, the small-group Texas turnaround.

## 3. slow-blues (no Kantus id)

```pattern
style: slow-blues
card: Blues/Horns/slow-blues
genre: Blues
subgenre: slow-blues
part: verseCell1
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 50-70
register: MIDI 46..77
horns[triad]  : | R+3+b7 ~ ~ ' ~ ~ ~ ' 5+b7+9 ~ ~ ' . . . |
hornsVel      : | 5 . . ' . . . ' 6 . . ' . . . |
```
One sustained three-note pad over beats 1 and 2, then a fifth-flat-seventh-ninth voicing on beat 3. Beat 4 is empty and the pad is released only when the voice enters.

```pattern
style: slow-blues
card: Blues/Horns/slow-blues
genre: Blues
subgenre: slow-blues
part: verseCell2
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 50-70
register: MIDI 46..77
horns[triad]  : | R+3+b7 ~ ~ ' ~ ~ ~ ' 6+9+3 ~ ~ ' . . . |
hornsVel      : | 5 . . ' . . . ' 5 . . ' . . . |
```
Varies verseCell1 in one step: the beat 3 answer moves from the fifth-flat-seventh-ninth voicing to a sixth-ninth-third voicing, a softer color under a slow vocal.

```pattern
style: slow-blues
card: Blues/Horns/slow-blues
genre: Blues
subgenre: slow-blues
part: turnaround
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 50-70
register: MIDI 46..77
horns[triad]  : | R+3+b7 ~ ~ ' ~ ~ ~ ' 5+b7+9 ~ ~ ' b7+9+3 ~ R+3+b7 |
hornsVel      : | 5 . . ' . . . ' 6 . . ' 7 . 8 |
```
Keeps the pad for two beats, opens to a ninth voicing on beat 3, and resolves through the top inversion to the tonic on beat 4, the slow-blues cadence.

## 4. jump-blues (no Kantus id)

```pattern
style: jump-blues
card: Blues/Horns/jump-blues
genre: Blues
subgenre: jump-blues
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-180
register: MIDI 45..79
horns[mono]   : | R ~ R ~ 3 ~ ' . . . . . . ' 5 ~ 3 ~ b7 ~ ' . . . . . . |
hornsVel      : | 8 . 7 . 7 . ' . . . . . . ' 8 . 6 . 6 . ' . . . . . . |
```
The jump riff: root, root and third in beat 1, then a fifth-third-flat-seventh descent in beat 3, all in unison and cut short. Beat 4 stays empty for the vocal shout.

```pattern
style: jump-blues
card: Blues/Horns/jump-blues
genre: Blues
subgenre: jump-blues
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-180
register: MIDI 45..79
horns[mono]   : | R ~ R ~ 5 ~ ' . . . . . . ' 5 ~ 3 ~ 9 ~ ' . . . . . . |
hornsVel      : | 8 . 7 . 7 . ' . . . . . . ' 8 . 6 . 6 . ' . . . . . . |
```
Varies verseCell1 in two steps: lifts the top of the beat 1 figure to the fifth and the end of the beat 3 descent to the ninth.

```pattern
style: jump-blues
card: Blues/Horns/jump-blues
genre: Blues
subgenre: jump-blues
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-180
register: MIDI 45..79
horns[mono]   : | R ~ R ~ 3 ~ ' . . . . . . ' 5 ~ b7 ~ 9 ~ ' R ~ . . A ~ |
hornsVel      : | 8 . 7 . 7 . ' . . . . . . ' 8 . 6 . 7 . ' 8 . . . 6 . |
```
Keeps the opening riff, then climbs fifth, flat seventh and ninth in beat 3 and lands on the root with a chromatic approach in beat 4, the shout-chorus handshake.

## 5. blues-rock (no Kantus id)

```pattern
style: blues-rock
card: Blues/Horns/blues-rock
genre: Blues
subgenre: blues-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-140
register: MIDI 46..77
horns[mono]   : | . . . . ' . . . . ' 5 ~ ~ ~ ' . . . . |
hornsVel      : | . . . . ' . . . . ' 6 . . . ' . . . . |
```
One held fifth on beat 3, left to ring under the guitar riff. Nothing on beats 1, 2 and 4; the horns are a guest colour, not a section.

```pattern
style: blues-rock
card: Blues/Horns/blues-rock
genre: Blues
subgenre: blues-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-140
register: MIDI 46..77
horns[mono]   : | . . . . ' . . . . ' 6 ~ ~ ~ ' . . . . |
hornsVel      : | . . . . ' . . . . ' 6 . . . ' . . . . |
```
Varies verseCell1 in one step: the held note moves from the fifth to the sixth, a brighter colour over the chorus.

```pattern
style: blues-rock
card: Blues/Horns/blues-rock
genre: Blues
subgenre: blues-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-140
register: MIDI 46..77
horns[mono]   : | . . . . ' . . . . ' 5 ~ 6 ~ ' R ~ . . |
hornsVel      : | . . . . ' . . . . ' 6 . 6 . ' 7 . . . |
```
Holds the fifth through the first half of beat 3, moves to the sixth on the 'and' of 3, and lands on the root on beat 4, a two-note answer under the guitar fill.

## 6. soul-blues (no Kantus id)

```pattern
style: soul-blues
card: Blues/Horns/soul-blues
genre: Blues
subgenre: soul-blues
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 46..79
horns[triad]  : | . . . . ' . . R+3+b7 ~ ' . . . . ' . . R+3+b7 ~ |
hornsVel      : | . . . . ' . . 6 . ' . . . . ' . . 6 . |
```
The written chart in its simplest form: a short stab on the 'and' of 2 and the 'and' of 4, with a pad implied under the voice between them. Every other step is empty.

```pattern
style: soul-blues
card: Blues/Horns/soul-blues
genre: Blues
subgenre: soul-blues
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 46..79
horns[triad]  : | . . . . ' . . R+3+b7 ~ ' . . . . ' . . 3+5+9 ~ |
hornsVel      : | . . . . ' . . 6 . ' . . . . ' . . 6 . |
```
Varies verseCell1 in one step: the 'and' of 4 opens to a ninth voicing, the standard lift before the chorus.

```pattern
style: soul-blues
card: Blues/Horns/soul-blues
genre: Blues
subgenre: soul-blues
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 46..79
horns[triad]  : | . . . . ' . . R+3+b7 ~ ' 3+5+b7 ~ b7+9+3 ~ ' R+3+5 ~ . . |
hornsVel      : | . . . . ' . . 6 . ' 6 . 7 . ' 7 . . . |
```
Keeps the first stab, then climbs through a third-fifth-flat-seventh voicing on beat 3, a flat-seventh-ninth-third voicing on the 'and' of 3, and the tonic triad on beat 4, resolving under the vocal cadence.
