# Electronic / Bass: Pattern Figures

Structure-only idiomatic bass figures for all nineteen Electronic styles. Degrees are chord-relative to the bar's chord in the genre test charts (`Electronic/genre.md`, A minor); real timing and velocity curves are measured separately from recorded performances (see `_datasets/`).

## 1. classic-house (Kantus id: `pump`)

```pattern
style: pump
card: Electronic/Bass/classic-house
genre: Electronic
subgenre: classic-house
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
register: MIDI 28..50
bass   : | . . R . ' . . R . ' . . 8 . ' . . R . |
bassVel: | . . 7 . ' . . 6 . ' . . 7 . ' . . 6 . |
```
Offbeat eighth-note pump: root on the and of 1 and 2, octave on the and of 3, root on the and of 4, with rests on every kick.

```pattern
style: pump
card: Electronic/Bass/classic-house
genre: Electronic
subgenre: classic-house
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
register: MIDI 28..50
bass   : | . . R . ' . . 8 . ' . . 8 . ' . . 5 . |
bassVel: | . . 7 . ' . . 6 . ' . . 7 . ' . . 5 . |
```
Varies verseCell1 in 2 steps: pops to the octave on the and of 2 and drops to the fifth on the last offbeat.

```pattern
style: pump
card: Electronic/Bass/classic-house
genre: Electronic
subgenre: classic-house
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
register: MIDI 28..50
bass   : | . . R . ' . . R . ' . . 5 . ' b7 . A . |
bassVel: | . . 7 . ' . . 6 . ' . . 6 . ' 6 . 7 . |
```
Pumps the root through beats 1 and 2, then walks 5, b7 and a chromatic approach through the last two beats.

```pattern
style: pump
card: Electronic/Bass/classic-house
genre: Electronic
subgenre: classic-house
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
progression: | Am | F | C | G | Am | F | C | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..50
bass   : | . . R . ' . . R . ' . . 8 . ' . . R . | . . R . ' . . R . ' . . 8 . ' . . R . | . . R . ' . . R . ' . . 8 . ' . . 8 . | . . R . ' . . R . ' . . 8 . ' b7 . 5 . | . . R . ' . . R . ' . . 8 . ' . . R . | . . R . ' . . R . ' . . 8 . ' . . R . | . . R . ' . . R . ' . . 5 . ' . . R . | . . R . ' . . R . ' 5 . b7 . ' 8 . A . |
bassVel: | . . 7 . ' . . 6 . ' . . 7 . ' . . 6 . | . . 7 . ' . . 6 . ' . . 7 . ' . . 6 . | . . 7 . ' . . 6 . ' . . 7 . ' . . 6 . | . . 7 . ' . . 6 . ' . . 7 . ' 6 . 6 . | . . 7 . ' . . 6 . ' . . 7 . ' . . 6 . | . . 7 . ' . . 6 . ' . . 7 . ' . . 6 . | . . 7 . ' . . 6 . ' . . 7 . ' . . 6 . | . . 7 . ' . . 6 . ' 6 . 6 . ' 6 . 8 . |```
Bars 1, 2, 5 and 6 keep the offbeat pump; bar 3 pops to the octave on the last offbeat; bar 4 plays b7 then 5 in its last group; bar 7 drops the beat-3 offbeat to the fifth; bar 8 walks 5, b7, 8 and a chromatic approach into the chorus.

```pattern
style: pump
card: Electronic/Bass/classic-house
genre: Electronic
subgenre: classic-house
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
progression: | F | C | G | Am | F | C | G | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..50
bass   : | . . R . ' . . R . ' . . 8 . ' . . R . | . . R . ' . . R . ' . . 8 . ' . . R . | . . R . ' . . R . ' . . 8 . ' . . 8 . | . . R . ' . . R . ' . . 8 . ' b7 . 5 . | . . R . ' . . R . ' . . 8 . ' . . R . | . . R . ' . . R . ' . . 8 . ' . . R . | . . R . ' . . R . ' . . 5 . ' . . R . | . . R . ' . . R . ' 5 . b7 . ' 8 . A . |
bassVel: | . . 9 . ' . . 8 . ' . . 9 . ' . . 8 . | . . 9 . ' . . 8 . ' . . 9 . ' . . 8 . | . . 9 . ' . . 8 . ' . . 9 . ' . . 8 . | . . 9 . ' . . 8 . ' . . 9 . ' 8 . 8 . | . . 9 . ' . . 8 . ' . . 9 . ' . . 8 . | . . 9 . ' . . 8 . ' . . 9 . ' . . 8 . | . . 9 . ' . . 8 . ' . . 9 . ' . . 8 . | . . 9 . ' . . 8 . ' 8 . 8 . ' 8 . 9 . |```
Chorus8 lifts with harder velocities and an octave on the and of 3; bar 3 pops to the octave; bar 4 plays b7 then 5; bar 7 drops to the fifth; bar 8 walks 5, b7, 8 and A into the next section.

## 2. deep-house (no Kantus id)

```pattern
style: deep-house
card: Electronic/Bass/deep-house
genre: Electronic
subgenre: deep-house
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-125
register: MIDI 28..50
bass   : | R ~ ~ 5 ' . . R ~ ' ~ . 8 ~ ' . . 5 ~ |
bassVel: | 7 . . 4 ' . . 6 . ' . . 4 . ' . . 5 . |
```
Warm sub: root held from beat 1, a short fifth on the e of 1, root again on the and of 2, then an octave and fifth late in the bar.

```pattern
style: deep-house
card: Electronic/Bass/deep-house
genre: Electronic
subgenre: deep-house
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-125
register: MIDI 28..50
bass   : | R ~ ~ 5 ' . . R ~ ' ~ . b7 ~ ' . . R ~ |
bassVel: | 7 . . 4 ' . . 6 . ' . . 4 . ' . . 5 . |
```
Varies verseCell1 in 2 steps: turns the late octave into a flat seventh and returns to the root on the last beat.

```pattern
style: deep-house
card: Electronic/Bass/deep-house
genre: Electronic
subgenre: deep-house
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-125
register: MIDI 28..50
bass   : | R ~ ~ 5 ' . . . . ' R ~ b7 ~ ' 5 ~ A ~ |
bassVel: | 7 . . 4 ' . . . . ' 5 . 5 . ' 5 . 6 . |
```
Holds the root through beats 1 and 2, then moves to b7, 5 and a chromatic approach in the last two beats.

## 3. tech-house (no Kantus id)

```pattern
style: tech-house
card: Electronic/Bass/tech-house
genre: Electronic
subgenre: tech-house
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-128
register: MIDI 28..50
bass   : | R R R R ' R R R R ' R R R R ' R R R R |
bassVel: | 7 4 6 4 ' 7 4 6 4 ' 7 4 6 4 ' 7 4 6 4 |
```
Rolling 16ths on the root with an accent on every eighth; the line never rests, so it fills the gaps between kicks.

```pattern
style: tech-house
card: Electronic/Bass/tech-house
genre: Electronic
subgenre: tech-house
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-128
register: MIDI 28..50
bass   : | R R R R ' R R R 5 ' R R R 8 ' R R R R |
bassVel: | 7 4 6 4 ' 7 4 6 6 ' 7 4 6 6 ' 7 4 6 4 |
```
Varies verseCell1 in 2 steps: a fifth on the a of 2 and an octave on the a of 3.

```pattern
style: tech-house
card: Electronic/Bass/tech-house
genre: Electronic
subgenre: tech-house
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-128
register: MIDI 28..50
bass   : | R R R R ' R R R R ' 5 ~ b7 ~ ' 8 ~ A R |
bassVel: | 7 4 6 4 ' 7 4 6 4 ' 6 . 6 . ' 6 . 7 7 |
```
Rolls the root through beats 1 and 2, then runs 5, b7, 8 and a chromatic approach through the last two beats.

## 4. techno (no Kantus id)

```pattern
style: techno
card: Electronic/Bass/techno
genre: Electronic
subgenre: techno
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 28..50
bass   : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ R ~ ' . . b7 ~ |
bassVel: | 8 . . . ' . . . . ' . . 6 . ' . . 5 . |
```
Long root from beat 1, a short re-attack on the and of 3 and a flat seventh on the last beat: a drone with one move.

```pattern
style: techno
card: Electronic/Bass/techno
genre: Electronic
subgenre: techno
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 28..50
bass   : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ 8 ~ ' . . b7 ~ |
bassVel: | 8 . . . ' . . . . ' . . 6 . ' . . 5 . |
```
Varies verseCell1 in 1 step: the re-attack on the and of 3 jumps to the octave.

```pattern
style: techno
card: Electronic/Bass/techno
genre: Electronic
subgenre: techno
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 28..50
bass   : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ 5 ~ ' b7 ~ A ~ |
bassVel: | 8 . . . ' . . . . ' 6 . 6 . ' 5 . 7 . |
```
Holds the root through beats 1 and 2, then moves 5, b7 and a chromatic approach in the last two beats.

## 5. minimal (no Kantus id)

```pattern
style: minimal
card: Electronic/Bass/minimal
genre: Electronic
subgenre: minimal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-130
register: MIDI 28..50
bass   : | R ~ ~ ~ ' ~ ~ . . ' . . 5 ~ ' . . . . |
bassVel: | 5 . . . ' . . . . ' . . 4 . ' . . . . |
```
One root held for six steps and one fifth on the and of 3; four steps of silence after each note.

```pattern
style: minimal
card: Electronic/Bass/minimal
genre: Electronic
subgenre: minimal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-130
register: MIDI 28..50
bass   : | R ~ ~ ~ ' ~ ~ . . ' . . 5 ~ ' ~ ~ . . |
bassVel: | 5 . . . ' . . . . ' . . 4 . ' . . . . |
```
Varies verseCell1 in 2 steps: the fifth holds two steps longer into beat 4.

```pattern
style: minimal
card: Electronic/Bass/minimal
genre: Electronic
subgenre: minimal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-130
register: MIDI 28..50
bass   : | R ~ ~ ~ ' R ~ . . ' 5 ~ . . ' b7 ~ A ~ |
bassVel: | 5 . . . ' 4 . . . ' 4 . . . ' 3 . 4 . |
```
Two short roots in beats 1 and 2, then 5, b7 and a chromatic approach in the last two beats.

## 6. acid (no Kantus id)

```pattern
style: acid
card: Electronic/Bass/acid
genre: Electronic
subgenre: acid
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-135
register: MIDI 28..50
bass   : | R R b3 5 ' R . 8 b7 ' R . b3 5 ' 8 . b7 R |
bassVel: | 8 7 6 7 ' 8 . 6 7 ' 8 . 6 7 ' 6 . 7 8 |
```
303 line: root, root, flat third, fifth on beat 1, octave and flat seventh on beat 2, then the same shape up an octave in the second half.

```pattern
style: acid
card: Electronic/Bass/acid
genre: Electronic
subgenre: acid
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-135
register: MIDI 28..50
bass   : | R R b3 5 ' R . 8 b7 ' R b3 b3 5 ' 8 5 b7 R |
bassVel: | 8 7 6 7 ' 8 . 6 7 ' 8 6 6 7 ' 6 6 7 8 |
```
Varies verseCell1 in 2 steps: a flat third on the e of 3 and a fifth on the e of 4.

```pattern
style: acid
card: Electronic/Bass/acid
genre: Electronic
subgenre: acid
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-135
register: MIDI 28..50
bass   : | R R b3 5 ' R . 8 b7 ' 5 b7 R . ' b3 5 A R |
bassVel: | 8 7 6 7 ' 8 . 6 7 ' 7 7 6 . ' 6 6 8 8 |
```
Plays the first-half 303 shape, then turns the last two beats into 5, b7, root, b3, 5 and a chromatic approach.

## 7. electro (Kantus id: `sequenced`)

```pattern
style: sequenced
card: Electronic/Bass/electro
genre: Electronic
subgenre: electro
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-130
register: MIDI 28..50
bass   : | R 8 R 8 ' R . 5 . ' R 8 R b7 ' R . 8 R |
bassVel: | 8 6 8 5 ' 7 . 6 . ' 8 6 7 5 ' 7 . 5 6 |
```
Sequenced 16ths that alternate root and octave, with a fifth on the and of 2, a flat seventh on the a of 3 and an octave pickup.

```pattern
style: sequenced
card: Electronic/Bass/electro
genre: Electronic
subgenre: electro
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-130
register: MIDI 28..50
bass   : | R 8 R 8 ' R . 5 . ' R 8 R 5 ' R . 5 R |
bassVel: | 8 6 8 5 ' 7 . 6 . ' 8 6 7 5 ' 7 . 5 6 |
```
Varies verseCell1 in 2 steps: the a of 3 drops to the fifth and the last octave becomes a fifth.

```pattern
style: sequenced
card: Electronic/Bass/electro
genre: Electronic
subgenre: electro
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-130
register: MIDI 28..50
bass   : | R 8 R 8 ' R . 5 . ' R ~ b7 . ' 5 8 A R |
bassVel: | 8 6 8 5 ' 7 . 6 . ' 7 . 6 . ' 6 6 7 8 |
```
Keeps the octave sequence through beats 1 and 2, then moves b7, 5, 8 and a chromatic approach in the last two beats.

```pattern
style: sequenced
card: Electronic/Bass/electro
genre: Electronic
subgenre: electro
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-130
progression: | Am | F | C | G | Am | F | C | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..50
bass   : | R 8 R 8 ' R . 5 . ' R 8 R b7 ' R . 8 R | R 8 R 8 ' R . 5 . ' R 8 R b7 ' R . 8 R | R 8 R 8 ' R . 5 . ' R 8 R 5 ' R . 8 R | R 8 R 8 ' R . 5 . ' R 8 R b7 ' R . 5 8 | R 8 R 8 ' R . 5 . ' R 8 R b7 ' R . 8 R | R 8 R 8 ' R . 5 . ' R 8 R b7 ' R . 8 R | R 8 R 8 ' R . b7 . ' R 8 R b7 ' R . 8 R | R 8 R 8 ' R . 5 . ' 5 8 b7 ~ ' 8 ~ A ~ |
bassVel: | 8 6 8 5 ' 7 . 6 . ' 8 6 7 5 ' 7 . 5 6 | 8 6 8 5 ' 7 . 6 . ' 8 6 7 5 ' 7 . 5 6 | 8 6 8 5 ' 7 . 6 . ' 8 6 7 5 ' 7 . 5 6 | 8 6 8 5 ' 7 . 6 . ' 8 6 7 5 ' 7 . 5 6 | 8 6 8 5 ' 7 . 6 . ' 8 6 7 5 ' 7 . 5 6 | 8 6 8 5 ' 7 . 6 . ' 8 6 7 5 ' 7 . 5 6 | 8 6 8 5 ' 7 . 6 . ' 8 6 7 5 ' 7 . 5 6 | 8 6 8 5 ' 7 . 6 . ' 6 6 6 . ' 6 . 8 . |```
Bars 1, 2, 5 and 6 keep the octave sequence; bar 3 drops the a of 3 to the fifth; bar 4 plays 5 then 8 in its last group; bar 7 puts b7 on the and of 2; bar 8 moves 5, b7, 8 and A into the chorus.

```pattern
style: sequenced
card: Electronic/Bass/electro
genre: Electronic
subgenre: electro
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-130
progression: | F | C | G | Am | F | C | G | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..50
bass   : | R 8 R 8 ' R . 5 . ' R 8 R b7 ' R . 8 R | R 8 R 8 ' R . 5 . ' R 8 R b7 ' R . 8 R | R 8 R 8 ' R . 5 . ' R 8 R 5 ' R . 8 R | R 8 R 8 ' R . 5 . ' R 8 R b7 ' R . 5 8 | R 8 R 8 ' R . 5 . ' R 8 R b7 ' R . 8 R | R 8 R 8 ' R . 5 . ' R 8 R b7 ' R . 8 R | R 8 R 8 ' R . b7 . ' R 8 R b7 ' R . 8 R | R 8 R 8 ' R . 5 . ' 5 8 b7 ~ ' 8 ~ A ~ |
bassVel: | 9 7 9 6 ' 8 . 7 . ' 9 7 8 6 ' 8 . 6 7 | 9 7 9 6 ' 8 . 7 . ' 9 7 8 6 ' 8 . 6 7 | 9 7 9 6 ' 8 . 7 . ' 9 7 8 6 ' 8 . 6 7 | 9 7 9 6 ' 8 . 7 . ' 9 7 8 6 ' 8 . 6 7 | 9 7 9 6 ' 8 . 7 . ' 9 7 8 6 ' 8 . 6 7 | 9 7 9 6 ' 8 . 7 . ' 9 7 8 6 ' 8 . 6 7 | 9 7 9 6 ' 8 . 7 . ' 9 7 8 6 ' 8 . 6 7 | 9 7 9 6 ' 8 . 7 . ' 7 7 7 . ' 7 . 9 . |```
Chorus8 lifts with harder velocities and a little more movement; bar 3 drops to the fifth; bar 4 plays 5 then 8; bar 7 puts b7 on the and of 2; bar 8 walks 5, b7, 8 and A into the next section.

## 8. breakbeat (no Kantus id)

```pattern
style: breakbeat
card: Electronic/Bass/breakbeat
genre: Electronic
subgenre: breakbeat
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 28..50
bass   : | R ~ ~ x ' . . R ~ ' b7 . 5 ~ ' R ~ ~ A |
bassVel: | 8 . . 4 ' . . 7 . ' 6 . 5 . ' 7 . . 6 |
```
Funk bass: root held on beat 1 with a dead-note ghost on the e, root on the and of 2, b7 and 5 across beat 3, root again on beat 4 and a chromatic pickup.

```pattern
style: breakbeat
card: Electronic/Bass/breakbeat
genre: Electronic
subgenre: breakbeat
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 28..50
bass   : | R ~ ~ x ' . . R ~ ' b7 . 8 ~ ' R ~ ~ 5 |
bassVel: | 8 . . 4 ' . . 7 . ' 6 . 5 . ' 7 . . 6 |
```
Varies verseCell1 in 2 steps: the beat-3 fifth becomes an octave and the last pickup drops to the fifth.

```pattern
style: breakbeat
card: Electronic/Bass/breakbeat
genre: Electronic
subgenre: breakbeat
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 28..50
bass   : | R ~ ~ x ' . . R ~ ' b7 ~ 5 ~ ' 8 ~ A ~ |
bassVel: | 8 . . 4 ' . . 7 . ' 6 . 5 . ' 6 . 7 . |
```
Keeps the root and dead note through beats 1 and 2, then plays b7, 5, 8 and a chromatic approach in the last two beats.

## 9. drum-and-bass (no Kantus id)

```pattern
style: drum-and-bass
card: Electronic/Bass/drum-and-bass
genre: Electronic
subgenre: drum-and-bass
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 165-178
register: MIDI 28..50
bass   : | R ~ ~ ~ ' ~ ~ 5 ~ ' R ~ ~ ~ ' b7 ~ 5 ~ |
bassVel: | 9 . . . ' . . 5 . ' 8 . . . ' 5 . 6 . |
```
Long sub: root held across beat 1 and the and of 2, a fifth pickup, root on beat 3, then b7 and 5 in the last beat.

```pattern
style: drum-and-bass
card: Electronic/Bass/drum-and-bass
genre: Electronic
subgenre: drum-and-bass
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 165-178
register: MIDI 28..50
bass   : | R ~ ~ ~ ' ~ ~ 5 ~ ' 8 ~ ~ ~ ' 5 ~ 5 ~ |
bassVel: | 9 . . . ' . . 5 . ' 8 . . . ' 5 . 6 . |
```
Varies verseCell1 in 2 steps: the beat-3 root jumps to the octave and the b7 drops to the fifth.

```pattern
style: drum-and-bass
card: Electronic/Bass/drum-and-bass
genre: Electronic
subgenre: drum-and-bass
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 165-178
register: MIDI 28..50
bass   : | R ~ ~ ~ ' R ~ . . ' 5 ~ b7 ~ ' 8 ~ A ~ |
bassVel: | 9 . . . ' 7 . . . ' 6 . 5 . ' 6 . 8 . |
```
Holds the root through beats 1 and 2, then plays 5, b7, 8 and a chromatic approach in the last two beats.

## 10. jungle (no Kantus id)

```pattern
style: jungle
card: Electronic/Bass/jungle
genre: Electronic
subgenre: jungle
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 160-175
register: MIDI 28..50
bass   : | R ~ ~ ~ ' x . 5 ~ ' R ~ b7 ~ ' . . R ~ |
bassVel: | 9 . . . ' 4 . 6 . ' 7 . 5 . ' . . 8 . |
```
Dub sub: root held over beat 1, a dead-note ghost on the e of 2, fifth on the and of 2, root on beat 3, b7 through the and of 3 and root on the last beat.

```pattern
style: jungle
card: Electronic/Bass/jungle
genre: Electronic
subgenre: jungle
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 160-175
register: MIDI 28..50
bass   : | R ~ ~ ~ ' x . 5 ~ ' 8 ~ b7 ~ ' . . 5 ~ |
bassVel: | 9 . . . ' 4 . 6 . ' 7 . 5 . ' . . 8 . |
```
Varies verseCell1 in 2 steps: the beat-3 root becomes an octave and the last root drops to the fifth.

```pattern
style: jungle
card: Electronic/Bass/jungle
genre: Electronic
subgenre: jungle
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 160-175
register: MIDI 28..50
bass   : | R ~ ~ ~ ' x . 5 ~ ' b7 ~ 5 ~ ' 8 ~ A ~ |
bassVel: | 9 . . . ' 4 . 6 . ' 6 . 5 . ' 6 . 8 . |
```
Holds the root and ghost through beats 1 and 2, then plays b7, 5, 8 and a chromatic approach in the last two beats.

## 11. uk-garage (no Kantus id)

```pattern
style: uk-garage
card: Electronic/Bass/uk-garage
genre: Electronic
subgenre: uk-garage
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-136
register: MIDI 28..50
bass   : | R ~ ~ ~ . . ' 5 ~ ~ . . . ' R ~ ~ ~ . . ' b7 ~ ~ 5 ~ ~ |
bassVel: | 8 . . . . . ' 6 . . . . . ' 7 . . . . . ' 5 . . 6 . . |
```
Swung sub: root held through beat 1, fifth on the second triplet of beat 2, root through beat 3, b7 and fifth across beat 4.

```pattern
style: uk-garage
card: Electronic/Bass/uk-garage
genre: Electronic
subgenre: uk-garage
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-136
register: MIDI 28..50
bass   : | R ~ ~ ~ . . ' 8 ~ ~ . . . ' R ~ ~ ~ . . ' 5 ~ ~ 5 ~ ~ |
bassVel: | 8 . . . . . ' 6 . . . . . ' 7 . . . . . ' 5 . . 6 . . |
```
Varies verseCell1 in 2 steps: the beat-2 fifth jumps to the octave and the beat-4 b7 drops to the fifth.

```pattern
style: uk-garage
card: Electronic/Bass/uk-garage
genre: Electronic
subgenre: uk-garage
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-136
register: MIDI 28..50
bass   : | R ~ ~ ~ . . ' 5 ~ ~ . . . ' R ~ ~ b7 ~ ~ ' 5 ~ ~ A ~ ~ |
bassVel: | 8 . . . . . ' 6 . . . . . ' 7 . . 6 . . ' 6 . . 8 . . |
```
Holds the root through beats 1 and 2, then moves b7, 5 and a chromatic approach through the last two beats.

## 12. dubstep (Kantus id: `synth808`)

```pattern
style: synth808
card: Electronic/Bass/dubstep
genre: Electronic
subgenre: dubstep
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 138-142
register: MIDI 28..50
bass   : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ b7 ' ~ ~ ~ ~ |
bassVel: | 9 . . . ' . . . . ' 7 . . 6 ' . . . . |
```
808 sub: root held for half the bar, a short re-attack on beat 3 and a long flat seventh across the last beat and a half.

```pattern
style: synth808
card: Electronic/Bass/dubstep
genre: Electronic
subgenre: dubstep
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 138-142
register: MIDI 28..50
bass   : | R ~ ~ ~ ' ~ ~ ~ ~ ' 8 ~ ~ 5 ' ~ ~ ~ ~ |
bassVel: | 9 . . . ' . . . . ' 7 . . 6 ' . . . . |
```
Varies verseCell1 in 2 steps: the beat-3 re-attack jumps to the octave and the long b7 drops to the fifth.

```pattern
style: synth808
card: Electronic/Bass/dubstep
genre: Electronic
subgenre: dubstep
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 138-142
register: MIDI 28..50
bass   : | R ~ ~ ~ ' ~ ~ R ~ ' b7 ~ ~ 5 ' ~ ~ A ~ |
bassVel: | 9 . . . ' . . 7 . ' 7 . . 6 ' . . 8 . |
```
Holds the root through beats 1 and 2, then moves b7, 5 and a chromatic approach in the last two beats.

```pattern
style: synth808
card: Electronic/Bass/dubstep
genre: Electronic
subgenre: dubstep
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 138-142
progression: | Am | F | C | G | Am | F | C | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..50
bass   : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ b7 ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ b7 ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' 8 ~ ~ b7 ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ b7 ' ~ ~ A ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ b7 ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ b7 ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ 5 ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' 8 ~ b7 ~ ' 5 ~ A ~ |
bassVel: | 9 . . . ' . . . . ' 7 . . 6 ' . . . . | 9 . . . ' . . . . ' 7 . . 6 ' . . . . | 9 . . . ' . . . . ' 7 . . 6 ' . . . . | 9 . . . ' . . . . ' 7 . . 6 ' . . 8 . | 9 . . . ' . . . . ' 7 . . 6 ' . . . . | 9 . . . ' . . . . ' 7 . . 6 ' . . . . | 9 . . . ' . . . . ' 7 . . 6 ' . . . . | 9 . . . ' . . . . ' 7 . 7 . ' 7 . 9 . |```
Bars 1, 2, 5 and 6 keep the long sub; bar 3 jumps the beat-3 re-attack to the octave; bar 4 puts a chromatic approach on the last beat; bar 7 drops the long b7 to the fifth; bar 8 climbs 8, b7, 5 and A into the chorus.

```pattern
style: synth808
card: Electronic/Bass/dubstep
genre: Electronic
subgenre: dubstep
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 138-142
progression: | F | C | G | Am | F | C | G | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..50
bass   : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ b7 ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ b7 ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' 8 ~ ~ b7 ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ b7 ' ~ ~ A ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ b7 ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ b7 ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ 5 ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' 8 ~ b7 ~ ' 5 ~ A ~ |
bassVel: | 9 . . . ' . . . . ' 8 . . 8 ' . . . . | 9 . . . ' . . . . ' 8 . . 8 ' . . . . | 9 . . . ' . . . . ' 8 . . 8 ' . . . . | 9 . . . ' . . . . ' 8 . . 8 ' . . 9 . | 9 . . . ' . . . . ' 8 . . 8 ' . . . . | 9 . . . ' . . . . ' 8 . . 8 ' . . . . | 9 . . . ' . . . . ' 8 . . 8 ' . . . . | 9 . . . ' . . . . ' 8 . 8 . ' 8 . 9 . |```
Chorus8 lifts with harder velocities and shorter re-attacks; bar 3 jumps to the octave; bar 4 puts A on the last beat; bar 7 drops to the fifth; bar 8 climbs 8, b7, 5 and A.

## 13. trance (no Kantus id)

```pattern
style: trance
card: Electronic/Bass/trance
genre: Electronic
subgenre: trance
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-140
register: MIDI 28..50
bass   : | . R R R ' . R R R ' . R R R ' . R R R |
bassVel: | . 4 5 4 ' . 4 5 4 ' . 4 5 4 ' . 4 5 4 |
```
Rolling 16ths on the root in the three steps after every kick, with an accent on the offbeat and silence on the kick itself.

```pattern
style: trance
card: Electronic/Bass/trance
genre: Electronic
subgenre: trance
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-140
register: MIDI 28..50
bass   : | . R R R ' . R 5 R ' . R R R ' . R 5 R |
bassVel: | . 4 5 4 ' . 4 5 4 ' . 4 5 4 ' . 4 5 4 |
```
Varies verseCell1 in 2 steps: fifths on the and of 2 and the and of 4.

```pattern
style: trance
card: Electronic/Bass/trance
genre: Electronic
subgenre: trance
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-140
register: MIDI 28..50
bass   : | . R ~ . ' . R ~ . ' 5 ~ b7 ~ ' 8 ~ A ~ |
bassVel: | . 5 . . ' . 5 . . ' 6 . 5 . ' 6 . 7 . |
```
Rolls the root through beats 1 and 2, then runs 5, b7, 8 and a chromatic approach through the last two beats.

## 14. synthwave (no Kantus id)

```pattern
style: synthwave
card: Electronic/Bass/synthwave
genre: Electronic
subgenre: synthwave
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-118
register: MIDI 28..50
bass   : | R ~ 8 ~ ' R ~ 8 ~ ' R ~ 8 ~ ' R ~ 8 ~ |
bassVel: | 8 . 7 . ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . |
```
Octave pulse: root and octave alternating on eighth notes, the engine of the style.

```pattern
style: synthwave
card: Electronic/Bass/synthwave
genre: Electronic
subgenre: synthwave
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-118
register: MIDI 28..50
bass   : | R ~ 8 ~ ' R ~ 8 ~ ' R ~ R ~ ' R ~ 5 ~ |
bassVel: | 8 . 7 . ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . |
```
Varies verseCell1 in 2 steps: the second half drops the octave on beat 3 and ends on the fifth.

```pattern
style: synthwave
card: Electronic/Bass/synthwave
genre: Electronic
subgenre: synthwave
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-118
register: MIDI 28..50
bass   : | R ~ 8 ~ ' R ~ 8 ~ ' 5 ~ b7 ~ ' 8 ~ A ~ |
bassVel: | 8 . 7 . ' 7 . 6 . ' 6 . 5 . ' 6 . 7 . |
```
Pulses root and octave through beats 1 and 2, then moves 5, b7, 8 and a chromatic approach in the last two beats.

## 15. idm (no Kantus id)

```pattern
style: idm
card: Electronic/Bass/idm
genre: Electronic
subgenre: idm
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 28..50
bass   : | R ~ ~ x ' . 8 . b3 ' . . R ~ ' . 5 . A |
bassVel: | 7 . . 3 ' . 5 . 4 ' . . 5 . ' . 4 . 6 |
```
Fragmented motif: root held then a dead note, octave on the e of 2, flat third on the and of 2, root on the and of 3, fifth and a chromatic pickup.

```pattern
style: idm
card: Electronic/Bass/idm
genre: Electronic
subgenre: idm
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 28..50
bass   : | R ~ ~ x ' . 8 . 5 ' . . R ~ ' . b7 . A |
bassVel: | 7 . . 3 ' . 5 . 4 ' . . 5 . ' . 4 . 6 |
```
Varies verseCell1 in 2 steps: the and of 2 drops to the fifth and the late pickup becomes a flat seventh.

```pattern
style: idm
card: Electronic/Bass/idm
genre: Electronic
subgenre: idm
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 28..50
bass   : | R ~ ~ x ' . 8 . . ' b3 . 5 . ' R ~ A ~ |
bassVel: | 7 . . 3 ' . 5 . . ' 4 . 4 . ' 5 . 6 . |
```
Keeps the broken motif through beats 1 and 2, then plays b3, 5, root and a chromatic approach in the last two beats.

## 16. trip-hop (no Kantus id)

```pattern
style: trip-hop
card: Electronic/Bass/trip-hop
genre: Electronic
subgenre: trip-hop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 70-95
register: MIDI 28..50
bass   : | R ~ ~ ~ ' ~ ~ ~ ~ ' b7 ~ ~ ~ ' R ~ ~ ~ |
bassVel: | 8 . . . ' . . . . ' 6 . . . ' 7 . . . |
```
Heavy sub: root held for half the bar, a long flat seventh on beat 3 and root on beat 4, with a slight tail on each.

```pattern
style: trip-hop
card: Electronic/Bass/trip-hop
genre: Electronic
subgenre: trip-hop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 70-95
register: MIDI 28..50
bass   : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' 8 ~ ~ ~ |
bassVel: | 8 . . . ' . . . . ' 6 . . . ' 7 . . . |
```
Varies verseCell1 in 2 steps: the beat-3 b7 becomes a fifth and the last root jumps to the octave.

```pattern
style: trip-hop
card: Electronic/Bass/trip-hop
genre: Electronic
subgenre: trip-hop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 70-95
register: MIDI 28..50
bass   : | R ~ ~ ~ ' ~ ~ R ~ ' b7 ~ 5 ~ ' 8 ~ A ~ |
bassVel: | 8 . . . ' . . 6 . ' 6 . 5 . ' 6 . 7 . |
```
Holds the root through beats 1 and 2, then moves b7, 5, 8 and a chromatic approach in the last two beats.

## 17. downtempo (no Kantus id)

```pattern
style: downtempo
card: Electronic/Bass/downtempo
genre: Electronic
subgenre: downtempo
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-110
register: MIDI 28..50
bass   : | R ~ ~ ~ ' . . 5 ~ ' R ~ ~ ~ ' . . b7 ~ |
bassVel: | 7 . . . ' . . 5 . ' 6 . . . ' . . 4 . |
```
Warm root-fifth: root on beat 1, fifth on the and of 2, root on beat 3 and a soft b7 on the last beat.

```pattern
style: downtempo
card: Electronic/Bass/downtempo
genre: Electronic
subgenre: downtempo
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-110
register: MIDI 28..50
bass   : | R ~ ~ ~ ' . . 8 ~ ' R ~ ~ ~ ' . . 5 ~ |
bassVel: | 7 . . . ' . . 5 . ' 6 . . . ' . . 4 . |
```
Varies verseCell1 in 2 steps: the fifth on the and of 2 jumps to the octave and the last b7 drops to the fifth.

```pattern
style: downtempo
card: Electronic/Bass/downtempo
genre: Electronic
subgenre: downtempo
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-110
register: MIDI 28..50
bass   : | R ~ ~ ~ ' R ~ . . ' 5 ~ b7 ~ ' 8 ~ A ~ |
bassVel: | 7 . . . ' 5 . . . ' 5 . 4 . ' 5 . 6 . |
```
Holds the root through beats 1 and 2, then moves 5, b7, 8 and a chromatic approach in the last two beats.

## 18. psychill (no Kantus id)

```pattern
style: psychill
card: Electronic/Bass/psychill
genre: Electronic
subgenre: psychill
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-110
register: MIDI 28..50
bass   : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' b7 ~ ~ ~ |
bassVel: | 6 . . . ' . . . . ' 5 . . . ' 4 . . . |
```
Dub sub: root held across half the bar, a fifth on beat 3 and a flat seventh on beat 4, each left to ring.

```pattern
style: psychill
card: Electronic/Bass/psychill
genre: Electronic
subgenre: psychill
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-110
register: MIDI 28..50
bass   : | R ~ ~ ~ ' ~ ~ ~ ~ ' 8 ~ ~ ~ ' 5 ~ ~ ~ |
bassVel: | 6 . . . ' . . . . ' 5 . . . ' 4 . . . |
```
Varies verseCell1 in 2 steps: the beat-3 fifth becomes an octave and the last b7 drops to the fifth.

```pattern
style: psychill
card: Electronic/Bass/psychill
genre: Electronic
subgenre: psychill
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-110
register: MIDI 28..50
bass   : | R ~ ~ ~ ' ~ ~ R ~ ' 5 ~ ~ b7 ' ~ ~ A ~ |
bassVel: | 6 . . . ' . . 5 . ' 4 . . 4 ' . . 5 . |
```
Holds the root through beats 1 and 2, then moves 5, b7 and a chromatic approach through the last two beats.

## 19. ambient (no Kantus id)

```pattern
style: ambient
card: Electronic/Bass/ambient
genre: Electronic
subgenre: ambient
part: verseCell1
same_as: Cinematic/Bass/ambient-score
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-90
register: MIDI 28..50
bass   : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
bassVel: | 4 . . . ' . . . . ' . . . . ' . . . . |```
One root held for the whole bar with no re-attack: a drone, not a bass line. Both styles share the same root-and-fifth scaffold; tempo, note length and the surrounding fills carry the style difference.

```pattern
style: ambient
card: Electronic/Bass/ambient
genre: Electronic
subgenre: ambient
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-90
register: MIDI 28..50
bass   : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ |
bassVel: | 4 . . . ' . . . . ' 3 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the drone moves to the fifth at the midpoint.

```pattern
style: ambient
card: Electronic/Bass/ambient
genre: Electronic
subgenre: ambient
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-90
register: MIDI 28..50
bass   : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ |
bassVel: | 4 . . . ' . . . . ' . . . . ' 3 . . . |
```
Holds the root through the first three beats, then moves to the fifth in the last beat.
