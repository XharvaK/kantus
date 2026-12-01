# Electronic / Lead: Pattern Figures

Structure-only lead figures for all nineteen Electronic styles. Every block is a single melodic line; `degrees: key` makes the tokens relative to the tonic A of the genre test charts, and the vocabulary stays in A minor pentatonic (R 2 4 5 b7 8) so the line never puts a minor third over a major chord. Real bends, slides and vibrato are measured separately from recordings (see `_datasets/`).

## 1. classic-house

```pattern
style: classic-house
card: Electronic/Lead/classic-house
genre: Electronic
subgenre: classic-house
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
register: MIDI 52..84
degrees: key
lead      : | R ~ 2 ~ ' 4 . 5 . ' R ~ 2 . ' 4 . 5 . |
leadVel   : | 7 . 6 . ' 6 . 6 . ' 7 . 6 . ' 6 . 6 . |
```
An eight-note piano-style call: root held over beat 1, second over the 'and' of 1, fourth and fifth short in beat 2, then the same call with a shorter second.

```pattern
style: classic-house
card: Electronic/Lead/classic-house
genre: Electronic
subgenre: classic-house
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
register: MIDI 52..84
degrees: key
lead      : | R ~ 2 ~ ' 4 . 5 . ' R ~ 2 . ' R . 2 . |
leadVel   : | 7 . 6 . ' 6 . 6 . ' 7 . 6 . ' 6 . 6 . |
```
The last two notes fall back to root and second instead of fourth and fifth, so the phrase turns down at the end.

```pattern
style: classic-house
card: Electronic/Lead/classic-house
genre: Electronic
subgenre: classic-house
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
register: MIDI 52..84
degrees: key
lead      : | R ~ 2 ~ ' 4 . 5 . ' R ~ ~ 2 ' 5 . R . |
leadVel   : | 7 . 6 . ' 6 . 6 . ' 7 . . 6 ' 7 . 6 . |
```
The first half keeps the call; the last two beats answer with a held root, a second, a fifth and a low root.

```pattern
style: classic-house
card: Electronic/Lead/classic-house
genre: Electronic
subgenre: classic-house
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
progression: | Am | F | C | G | Am | F | C | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..84
degrees: key
lead      : | R ~ 2 ~ ' 4 . 5 . ' R ~ 2 . ' 4 . 5 . | R ~ 2 ~ ' 4 . 5 . ' R ~ 2 . ' 4 . 5 . | R ~ 2 ~ ' 4 . 5 . ' R ~ R . ' 4 . 5 . | R ~ 2 ~ ' 4 . 5 . ' R ~ 2 . ' 5 2 R . | R ~ 2 ~ ' 4 . 5 . ' R ~ 2 . ' 4 . 5 . | R ~ 2 ~ ' 4 . 5 . ' R ~ 2 . ' 4 . 5 . | R ~ 2 ~ ' 4 . 5 . ' R ~ 5 . ' 4 . 5 . | R ~ 2 ~ ' 4 . 5 . ' R ~ 2 . ' R 2 4 5 |
leadVel   : | 7 . 6 . ' 6 . 6 . ' 7 . 6 . ' 6 . 6 . | 7 . 6 . ' 6 . 6 . ' 7 . 6 . ' 6 . 6 . | 7 . 6 . ' 6 . 6 . ' 7 . 6 . ' 6 . 6 . | 7 . 6 . ' 6 . 6 . ' 7 . 6 . ' 7 6 7 . | 7 . 6 . ' 6 . 6 . ' 7 . 6 . ' 6 . 6 . | 7 . 6 . ' 6 . 6 . ' 7 . 6 . ' 6 . 6 . | 7 . 6 . ' 6 . 6 . ' 7 . 6 . ' 6 . 6 . | 7 . 6 . ' 6 . 6 . ' 7 . 6 . ' 7 7 8 8 |
```
Bars 1, 2, 5 and 6 hold the call; bar 3 repeats the root on the 'and' of 3; bar 4 turns beat 4 into a fifth, a second and a root; bar 7 lifts the 'and' of 3 to the fifth; bar 8 climbs root, second, fourth, fifth through beat 4.

```pattern
style: classic-house
card: Electronic/Lead/classic-house
genre: Electronic
subgenre: classic-house
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
progression: | F | C | G | Am | F | C | G | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..84
degrees: key
lead      : | 8 ~ 2 ~ ' 4 . 5 . ' 8 ~ 2 . ' 4 . 5 . | 8 ~ 2 ~ ' 4 . 5 . ' 8 ~ 2 . ' 4 . 5 . | 8 ~ 2 ~ ' 4 . 5 . ' 8 ~ 8 . ' 4 . 5 . | 8 ~ 2 ~ ' 4 . 5 . ' 8 ~ 2 . ' 5 2 8 . | 8 ~ 2 ~ ' 4 . 5 . ' 8 ~ 2 . ' 4 . 5 . | 8 ~ 2 ~ ' 4 . 5 . ' 8 ~ 2 . ' 4 . 5 . | 8 ~ 2 ~ ' 4 . 8 . ' 8 ~ 2 . ' 4 . 5 . | 8 ~ 2 ~ ' 4 . 5 . ' 8 ~ 2 . ' 8 2 4 5 |
leadVel   : | 8 . 7 . ' 7 . 7 . ' 8 . 7 . ' 7 . 7 . | 8 . 7 . ' 7 . 7 . ' 8 . 7 . ' 7 . 7 . | 8 . 7 . ' 7 . 7 . ' 8 . 7 . ' 7 . 7 . | 8 . 7 . ' 7 . 7 . ' 8 . 7 . ' 8 7 8 . | 8 . 7 . ' 7 . 7 . ' 8 . 7 . ' 7 . 7 . | 8 . 7 . ' 7 . 7 . ' 8 . 7 . ' 7 . 7 . | 8 . 7 . ' 7 . 7 . ' 8 . 7 . ' 7 . 7 . | 8 . 7 . ' 7 . 7 . ' 8 . 7 . ' 8 8 8 8 |
```
The chorus plays the same call an octave higher with harder velocities; bar 3 repeats the octave on the 'and' of 3; bar 4 turns beat 4 into a fifth, a second and an octave; bar 7 lifts the 'and' of 2 to the octave; bar 8 climbs octave, second, fourth, fifth through beat 4.

## 2. deep-house

```pattern
style: deep-house
card: Electronic/Lead/deep-house
genre: Electronic
subgenre: deep-house
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-125
register: MIDI 50..80
degrees: key
lead      : | . . R ~ ' ~ ~ . . ' 4 ~ ~ ~ ' 5 ~ ~ ~ |
leadVel   : | . . 5 . ' . . . . ' 4 . . . ' 4 . . . |
```
Three long Rhodes notes, entering late on the 'and' of 1, then a fourth on beat 3 and a fifth on beat 4, each held for a beat.

```pattern
style: deep-house
card: Electronic/Lead/deep-house
genre: Electronic
subgenre: deep-house
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-125
register: MIDI 50..80
degrees: key
lead      : | . . R ~ ' ~ ~ . . ' 5 ~ ~ ~ ' 4 ~ ~ ~ |
leadVel   : | . . 5 . ' . . . . ' 4 . . . ' 4 . . . |
```
The second and third notes swap fourth and fifth, a small melodic turn inside the same three entries.

```pattern
style: deep-house
card: Electronic/Lead/deep-house
genre: Electronic
subgenre: deep-house
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-125
register: MIDI 50..80
degrees: key
lead      : | . . R ~ ' ~ ~ . . ' 2 ~ 4 ~ ' ~ ~ 5 ~ |
leadVel   : | . . 5 . ' . . . . ' 4 . 4 . ' . . 4 . |
```
The first note stays late; the second half answers on beat 3 with a second and a fourth, then the fifth on the 'and' of 4.

## 3. tech-house

```pattern
style: tech-house
card: Electronic/Lead/tech-house
genre: Electronic
subgenre: tech-house
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-128
register: MIDI 55..86
degrees: key
lead      : | . 5 . . ' . R . . ' . 2 . . ' . 4 . . |
leadVel   : | . 6 . . ' . 5 . . ' . 6 . . ' . 5 . . |
```
Four clipped single notes on the 'e' of each beat, a fifth, root, second and fourth, each cut before the next kick.

```pattern
style: tech-house
card: Electronic/Lead/tech-house
genre: Electronic
subgenre: tech-house
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-128
register: MIDI 55..86
degrees: key
lead      : | . 5 . . ' . R . . ' . 5 . . ' . R . . |
leadVel   : | . 6 . . ' . 5 . . ' . 6 . . ' . 5 . . |
```
The last two notes return to the fifth and root, which makes the loop tighter and more monotone.

```pattern
style: tech-house
card: Electronic/Lead/tech-house
genre: Electronic
subgenre: tech-house
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-128
register: MIDI 55..86
degrees: key
lead      : | . 5 . . ' . R . . ' 5 R 5 . ' 2 . R . |
leadVel   : | . 6 . . ' . 5 . . ' 6 5 6 . ' 5 . 6 . |
```
The first two beats keep the chops; the last two beats answer with five notes on beat 3, the 'e' and 'and' of 3, beat 4 and the 'and' of 4.

## 4. techno

```pattern
style: techno
card: Electronic/Lead/techno
genre: Electronic
subgenre: techno
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 48..78
degrees: key
lead      : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
leadVel   : | 6 . . . ' . . . . ' . . . . ' . . . . |
```
One root note held for the whole bar, a machine bleep rather than a melody, dead level.

```pattern
style: techno
card: Electronic/Lead/techno
genre: Electronic
subgenre: techno
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 48..78
degrees: key
lead      : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ |
leadVel   : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
The root re-attacks at the midpoint and drops in level, so the bar has a seam but no new pitch.

```pattern
style: techno
card: Electronic/Lead/techno
genre: Electronic
subgenre: techno
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 48..78
degrees: key
lead      : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ |
leadVel   : | 6 . . . ' . . . . ' . . . . ' 5 . . . |
```
The root holds for three beats, then the fifth takes the last beat, the only interval change in the loop.

## 5. minimal

```pattern
style: minimal
card: Electronic/Lead/minimal
genre: Electronic
subgenre: minimal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-130
register: MIDI 60..84
degrees: key
lead      : | . . . . ' . R . . ' . . . . ' . . . . |
leadVel   : | . . . . ' . 4 . . ' . . . . ' . . . . |
```
One quiet root blip on the 'e' of 2, with the rest of the bar empty.

```pattern
style: minimal
card: Electronic/Lead/minimal
genre: Electronic
subgenre: minimal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-130
register: MIDI 60..84
degrees: key
lead      : | . . . . ' . 2 . . ' . . . . ' . . . . |
leadVel   : | . . . . ' . 4 . . ' . . . . ' . . . . |
```
The blip moves up to the second, the same single event at the same level.

```pattern
style: minimal
card: Electronic/Lead/minimal
genre: Electronic
subgenre: minimal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-130
register: MIDI 60..84
degrees: key
lead      : | . . . . ' . R . . ' . . . . ' . 5 . . |
leadVel   : | . . . . ' . 4 . . ' . . . . ' . 4 . . |
```
The root blip stays on the 'e' of 2 and a fifth answers on the 'e' of 4, two events in the whole bar.

## 6. acid

```pattern
style: acid
card: Electronic/Lead/acid
genre: Electronic
subgenre: acid
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-135
register: MIDI 48..84
degrees: key
lead      : | R R . 5 ' 2 . 4 R ' . R 2 5 ' 4 . 2 R |
leadVel   : | 8 6 . 7 ' 6 . 7 6 ' . 8 6 7 ' 6 . 7 6 |
```
A 16th 303 line in A minor pentatonic: root and root on the first two 16ths, fifth on the 'a' of 1, second on beat 2, fourth on the 'and' of 2, root on the 'a' of 2, then root, second, fifth, fourth, second and root across the second half.

```pattern
style: acid
card: Electronic/Lead/acid
genre: Electronic
subgenre: acid
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-135
register: MIDI 48..84
degrees: key
lead      : | R R . 5 ' 2 . R R ' . 5 2 5 ' 4 . 2 R |
leadVel   : | 8 6 . 7 ' 6 . 7 6 ' . 8 6 7 ' 6 . 7 6 |
```
The fourth note on the 'and' of 2 and the note on the 'e' of 3 swap fourth and root for root and fifth, which bends the phrase without changing its density.

```pattern
style: acid
card: Electronic/Lead/acid
genre: Electronic
subgenre: acid
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-135
register: MIDI 48..84
degrees: key
lead      : | R R . 5 ' 2 . . . ' R R 5 2 ' 4 5 2 R |
leadVel   : | 8 6 . 7 ' 6 . . . ' 8 6 7 6 ' 8 6 7 6 |
```
The first beat stays; the last two beats run eight 16ths in a rising and falling arc from root to fifth and back.

## 7. electro

```pattern
style: electro
card: Electronic/Lead/electro
genre: Electronic
subgenre: electro
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-130
register: MIDI 50..86
degrees: key
lead      : | R . . 5 ' . . 4 . ' . 2 . . ' R . . 5 |
leadVel   : | 7 . . 6 ' . . 7 . ' . 6 . . ' 7 . . 6 |
```
A syncopated vocoder line on the downbeat, the 'a' of 1, the 'and' of 2, the 'e' of 3, beat 4 and the 'a' of 4.

```pattern
style: electro
card: Electronic/Lead/electro
genre: Electronic
subgenre: electro
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-130
register: MIDI 50..86
degrees: key
lead      : | R . . 5 ' . . 2 . ' . 2 . . ' 5 . . 5 |
leadVel   : | 7 . . 6 ' . . 7 . ' . 6 . . ' 7 . . 6 |
```
The note on the 'and' of 2 turns down to the second and the beat-4 entry rises to the fifth, a robot-like question and answer.

```pattern
style: electro
card: Electronic/Lead/electro
genre: Electronic
subgenre: electro
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-130
register: MIDI 50..86
degrees: key
lead      : | R . . 5 ' . . . . ' R . 4 . ' 5 . 2 . |
leadVel   : | 7 . . 6 ' . . . . ' 7 . 6 . ' 7 . 6 . |
```
The first half keeps the call; the last two beats answer root, fourth, fifth, second, square and clipped.

## 8. breakbeat

```pattern
style: breakbeat
card: Electronic/Lead/breakbeat
genre: Electronic
subgenre: breakbeat
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 52..88
degrees: key
lead      : | R ~ 2 ~ ' 4 . 5 ~ ' ~ . R ~ ' 2 . 4 . |
leadVel   : | 8 . 7 . ' 7 . 8 . ' . . 7 . ' 6 . 6 . |
```
A big-beat hook: root and second held over beat 1, a fourth, a long fifth and a short answer on the last two beats.

```pattern
style: breakbeat
card: Electronic/Lead/breakbeat
genre: Electronic
subgenre: breakbeat
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 52..88
degrees: key
lead      : | R ~ 2 ~ ' 4 . 5 ~ ' ~ . R ~ ' R . 2 . |
leadVel   : | 8 . 7 . ' 7 . 8 . ' . . 7 . ' 6 . 6 . |
```
The answer falls to root and second instead of second and fourth, which makes the loop end lower.

```pattern
style: breakbeat
card: Electronic/Lead/breakbeat
genre: Electronic
subgenre: breakbeat
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 52..88
degrees: key
lead      : | R ~ 2 ~ ' . . . . ' R 2 4 . ' 5 ~ ~ R |
leadVel   : | 8 . 7 . ' . . . . ' 8 7 7 . ' 8 . . 6 |
```
The first half keeps the hook; the last two beats run root, second and fourth up to a held fifth and a final root.

## 9. drum-and-bass

```pattern
style: drum-and-bass
card: Electronic/Lead/drum-and-bass
genre: Electronic
subgenre: drum-and-bass
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 165-178
register: MIDI 55..88
degrees: key
lead      : | R ~ ~ ~ ' ~ ~ ~ ~ ' 4 ~ ~ ~ ' 5 ~ ~ ~ |
leadVel   : | 5 . . . ' . . . . ' 4 . . . ' 5 . . . |
```
A long root across the first half, then a fourth and a fifth in the second half, sitting above the two-step.

```pattern
style: drum-and-bass
card: Electronic/Lead/drum-and-bass
genre: Electronic
subgenre: drum-and-bass
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 165-178
register: MIDI 55..88
degrees: key
lead      : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' 4 ~ ~ ~ |
leadVel   : | 5 . . . ' . . . . ' 4 . . . ' 5 . . . |
```
The fourth and fifth swap halves, a small inversion that keeps the long-note shape.

```pattern
style: drum-and-bass
card: Electronic/Lead/drum-and-bass
genre: Electronic
subgenre: drum-and-bass
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 165-178
register: MIDI 55..88
degrees: key
lead      : | R ~ ~ ~ ' ~ ~ R ~ ' 2 ~ ~ ~ ' 4 ~ ~ ~ |
leadVel   : | 5 . . . ' . . 4 . ' 4 . . . ' 5 . . . |
```
The root releases on the 'and' of 2, re-enters there for two steps, then the second half moves second to fourth.

## 10. jungle

```pattern
style: jungle
card: Electronic/Lead/jungle
genre: Electronic
subgenre: jungle
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 160-175
register: MIDI 48..84
degrees: key
lead      : | R . . R ' . . 2 . ' . . R . ' 5 . R . |
leadVel   : | 7 . . 6 ' . . 7 . ' . . 8 . ' 6 . 7 . |
```
A shouted root call with a second and a fifth, on the downbeat, the 'a' of 1, the 'and' of 2, the 'and' of 3, beat 4 and the 'and' of 4.

```pattern
style: jungle
card: Electronic/Lead/jungle
genre: Electronic
subgenre: jungle
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 160-175
register: MIDI 48..84
degrees: key
lead      : | R . . 2 ' . . 2 . ' . . R . ' 5 . 5 . |
leadVel   : | 7 . . 6 ' . . 7 . ' . . 8 . ' 6 . 7 . |
```
The second shout moves to the second and the last to the fifth, a ragga answer to the first call.

```pattern
style: jungle
card: Electronic/Lead/jungle
genre: Electronic
subgenre: jungle
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 160-175
register: MIDI 48..84
degrees: key
lead      : | R . . R ' . . . . ' R 2 R . ' 5 . R . |
leadVel   : | 7 . . 6 ' . . . . ' 8 7 8 . ' 7 . 8 . |
```
The first half keeps the call; the last two beats crowd five shouts, root, second, root, fifth, root.

## 11. uk-garage

```pattern
style: uk-garage
card: Electronic/Lead/uk-garage
genre: Electronic
subgenre: uk-garage
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-136
register: MIDI 55..86
degrees: key
lead      : | R . . 2 . . ' 4 . . 5 . . ' R . . 2 . . ' 4 . . 5 . . |
leadVel   : | 7 . . 6 . . ' 7 . . 6 . . ' 7 . . 6 . . ' 7 . . 6 . . |
```
A two-step melody on the first and fourth triplet of each beat: root, second, fourth, fifth, then root, second, fourth, fifth again, the second pair sitting on the swung skip.

```pattern
style: uk-garage
card: Electronic/Lead/uk-garage
genre: Electronic
subgenre: uk-garage
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-136
register: MIDI 55..86
degrees: key
lead      : | R . . R . . ' 4 . . 5 . . ' R . . 4 . . ' 4 . . 5 . . |
leadVel   : | 7 . . 6 . . ' 7 . . 6 . . ' 7 . . 6 . . ' 7 . . 6 . . |
```
The second and sixth notes move to root and fourth, a small skip change that keeps the shuffled placement.

```pattern
style: uk-garage
card: Electronic/Lead/uk-garage
genre: Electronic
subgenre: uk-garage
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-136
register: MIDI 55..86
degrees: key
lead      : | R . . 2 . . ' 4 . . 5 . . ' R . 2 . 4 . ' 5 . R . 4 . |
leadVel   : | 7 . . 6 . . ' 7 . . 6 . . ' 7 . 6 . 7 . ' 6 . 7 . 6 . |
```
The first half keeps the skip; the last two beats answer with six notes, root, second, fourth, fifth, root, fourth.

## 12. dubstep

```pattern
style: dubstep
card: Electronic/Lead/dubstep
genre: Electronic
subgenre: dubstep
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 138-142
register: MIDI 45..80
degrees: key
lead      : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' 4 ~ ~ ~ |
leadVel   : | 5 . . . ' . . . . ' . . . . ' 5 . . . |
```
A long root across three beats and a fourth in the last beat, sparse enough to leave the sub alone.

```pattern
style: dubstep
card: Electronic/Lead/dubstep
genre: Electronic
subgenre: dubstep
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 138-142
register: MIDI 45..80
degrees: key
lead      : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ 2 ~ ' ~ ~ ~ ~ |
leadVel   : | 5 . . . ' . . . . ' . . 4 . ' . . . . |
```
The root releases two steps early and a quiet second fills the tail, a downward turn under the half-time snare.

```pattern
style: dubstep
card: Electronic/Lead/dubstep
genre: Electronic
subgenre: dubstep
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 138-142
register: MIDI 45..80
degrees: key
lead      : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' 4 ~ ~ ~ |
leadVel   : | 5 . . . ' . . . . ' 4 . . . ' 5 . . . |
```
The root holds for half the bar, restates shorter, then the fourth closes it.

## 13. trance

```pattern
style: trance
card: Electronic/Lead/trance
genre: Electronic
subgenre: trance
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-140
register: MIDI 60..93
degrees: key
lead      : | R ~ 2 . ' 5 ~ ~ ~ ' 8 ~ ~ ~ ' 5 ~ 4 ~ |
leadVel   : | 6 . 6 . ' 7 . . . ' 7 . . . ' 7 . 6 . |
```
A root held from beat 1 into the 'and' of 1, a second on the 'and' of 1, a held fifth across beat 2, an octave across beat 3, then a fifth-to-fourth close in beat 4.

```pattern
style: trance
card: Electronic/Lead/trance
genre: Electronic
subgenre: trance
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-140
register: MIDI 60..93
degrees: key
lead      : | R ~ 2 . ' 5 ~ ~ ~ ' 5 ~ ~ ~ ' 8 ~ 4 ~ |
leadVel   : | 6 . 6 . ' 7 . . . ' 7 . . . ' 7 . 6 . |
```
The octave moves from beat 3 to beat 4 and the fifth takes beat 3, so the peak arrives later in the bar.

```pattern
style: trance
card: Electronic/Lead/trance
genre: Electronic
subgenre: trance
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-140
register: MIDI 60..93
degrees: key
lead      : | R ~ 2 . ' 5 ~ ~ ~ ' 4 ~ 5 ~ ' 8 ~ ~ ~ |
leadVel   : | 6 . 6 . ' 7 . . . ' 7 . 7 . ' 8 . . . |
```
The first half keeps the pickup and the held fifth; the last two beats step fourth and fifth into a longer octave.

## 14. synthwave

```pattern
style: synthwave
card: Electronic/Lead/synthwave
genre: Electronic
subgenre: synthwave
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-118
register: MIDI 52..88
degrees: key
lead      : | R . 5 . ' 8 . 5 . ' 4 . 2 . ' R . 4 . |
leadVel   : | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . |
```
An analog lead hook on alternate 8ths, root, fifth, octave, fifth, fourth, second, root, fourth.

```pattern
style: synthwave
card: Electronic/Lead/synthwave
genre: Electronic
subgenre: synthwave
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-118
register: MIDI 52..88
degrees: key
lead      : | R . 5 . ' 4 . 5 . ' 4 . 2 . ' 5 . 4 . |
leadVel   : | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . |
```
The octave and the root swap for fourth and fifth, so the middle of the hook dips instead of peaking.

```pattern
style: synthwave
card: Electronic/Lead/synthwave
genre: Electronic
subgenre: synthwave
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-118
register: MIDI 52..88
degrees: key
lead      : | R . 5 . ' . . . . ' R ~ 5 . ' 8 ~ 4 . |
leadVel   : | 7 . 6 . ' . . . . ' 7 . 6 . ' 7 . 6 . |
```
The first half keeps the hook; the last two beats hold root, answer fifth, then hold the octave and fall to the fourth.

## 15. idm

```pattern
style: idm
card: Electronic/Lead/idm
genre: Electronic
subgenre: idm
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 48..90
degrees: key
lead      : | . 5 . . ' R . . . ' 4 . . 2 ' . . R . |
leadVel   : | . 5 . . ' 6 . . . ' 5 . . 6 ' . . 5 . |
```
Five isolated notes off the grid: the 'e' of 1, beat 2, beat 3, the 'a' of 3 and the 'and' of 4.

```pattern
style: idm
card: Electronic/Lead/idm
genre: Electronic
subgenre: idm
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 48..90
degrees: key
lead      : | . 5 . . ' 2 . . . ' 4 . . R ' . . R . |
leadVel   : | . 5 . . ' 6 . . . ' 5 . . 6 ' . . 5 . |
```
The second and fourth notes swap second and root, which makes the phrase lopsided in a different way.

```pattern
style: idm
card: Electronic/Lead/idm
genre: Electronic
subgenre: idm
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 48..90
degrees: key
lead      : | . 5 . . ' R . . . ' 5 . 4 . ' . R . 2 |
leadVel   : | . 5 . . ' 6 . . . ' 5 . 6 . ' . 5 . 7 |
```
The first half keeps two fragments; the last two beats scatter four more and end on a second at the last 16th.

## 16. trip-hop

```pattern
style: trip-hop
card: Electronic/Lead/trip-hop
genre: Electronic
subgenre: trip-hop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 70-95
register: MIDI 48..80
degrees: key
lead      : | R ~ ~ ~ ' . 2 ~ ~ ' . . 4 ~ ' ~ ~ 5 ~ |
leadVel   : | 5 . . . ' . 4 . . ' . . 4 . ' . . 4 . |
```
A smoky line: root held over beat 1, a second on the 'e' of 2, a fourth on the 'and' of 3 and a fifth on the 'and' of 4.

```pattern
style: trip-hop
card: Electronic/Lead/trip-hop
genre: Electronic
subgenre: trip-hop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 70-95
register: MIDI 48..80
degrees: key
lead      : | R ~ ~ ~ ' . 4 ~ ~ ' . . 5 ~ ' ~ ~ 5 ~ |
leadVel   : | 5 . . . ' . 4 . . ' . . 4 . ' . . 4 . |
```
The middle two notes move to the fourth and fifth, a darker answer inside the same lazy rhythm.

```pattern
style: trip-hop
card: Electronic/Lead/trip-hop
genre: Electronic
subgenre: trip-hop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 70-95
register: MIDI 48..80
degrees: key
lead      : | R ~ ~ ~ ' . 2 ~ . ' R ~ ~ ~ ' 4 ~ ~ ~ |
leadVel   : | 5 . . . ' . 4 . . ' 5 . . . ' 4 . . . |
```
The first note holds; the last two beats answer with a root on beat 3 and a fourth on beat 4.

## 17. downtempo

```pattern
style: downtempo
card: Electronic/Lead/downtempo
genre: Electronic
subgenre: downtempo
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-110
register: MIDI 50..82
degrees: key
lead      : | R ~ . 2 ' ~ . 4 ~ ' 5 ~ . 4 ' ~ . R ~ |
leadVel   : | 6 . . 5 ' . . 5 . ' 6 . . 5 ' . . 5 . |
```
A warm six-note line, root, second, fourth, fifth, fourth, root, each held for an eighth and spaced across the bar.

```pattern
style: downtempo
card: Electronic/Lead/downtempo
genre: Electronic
subgenre: downtempo
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-110
register: MIDI 50..82
degrees: key
lead      : | R ~ . 2 ' ~ . 5 ~ ' 5 ~ . 2 ' ~ . R ~ |
leadVel   : | 6 . . 5 ' . . 5 . ' 6 . . 5 ' . . 5 . |
```
The third and fifth notes change to fifth and second, a gentle arch rather than a rise and fall.

```pattern
style: downtempo
card: Electronic/Lead/downtempo
genre: Electronic
subgenre: downtempo
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-110
register: MIDI 50..82
degrees: key
lead      : | R ~ . 2 ' ~ . . . ' R ~ 4 ~ ' 5 ~ 4 ~ |
leadVel   : | 6 . . 5 ' . . . . ' 6 . 5 . ' 6 . 5 . |
```
The first half keeps root and second; the last two beats walk root, fourth, fifth, fourth.

## 18. psychill

```pattern
style: psychill
card: Electronic/Lead/psychill
genre: Electronic
subgenre: psychill
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-110
register: MIDI 48..84
degrees: key
lead      : | R ~ ~ ~ ' ~ ~ ~ ~ ' . . 4 ~ ' ~ ~ 5 ~ |
leadVel   : | 4 . . . ' . . . . ' . . 4 . ' . . 3 . |
```
A root held for half the bar, a fourth on the 'and' of 3 and a fifth on the 'and' of 4, floating over the delay.

```pattern
style: psychill
card: Electronic/Lead/psychill
genre: Electronic
subgenre: psychill
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-110
register: MIDI 48..84
degrees: key
lead      : | R ~ ~ ~ ' ~ ~ ~ ~ ' . . 5 ~ ' ~ ~ 4 ~ |
leadVel   : | 4 . . . ' . . . . ' . . 4 . ' . . 3 . |
```
The fourth and fifth swap places, a slow turn inside the same long shape.

```pattern
style: psychill
card: Electronic/Lead/psychill
genre: Electronic
subgenre: psychill
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-110
register: MIDI 48..84
degrees: key
lead      : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' 4 ~ ~ ~ |
leadVel   : | 4 . . . ' . . . . ' 4 . . . ' 4 . . . |
```
The root holds through beat 2, restates on beat 3 and the fourth closes the bar.

## 19. ambient

```pattern
style: ambient
card: Electronic/Lead/ambient
genre: Electronic
subgenre: ambient
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-90
register: MIDI 40..76
degrees: key
lead      : | . R ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
leadVel   : | . 3 . . ' . . . . ' . . . . ' . . . . |
```
One root tone entering just after the bar line and held to the end at a very low level, with no attack after the first.

```pattern
style: ambient
card: Electronic/Lead/ambient
genre: Electronic
subgenre: ambient
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-90
register: MIDI 40..76
degrees: key
lead      : | . R ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ |
leadVel   : | . 3 . . ' . . . . ' 2 . . . ' . . . . |
```
The root enters after the bar line, holds for half the bar and the fifth takes the second half, still slow and quiet.

```pattern
style: ambient
card: Electronic/Lead/ambient
genre: Electronic
subgenre: ambient
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-90
register: MIDI 40..76
degrees: key
lead      : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ |
leadVel   : | 3 . . . ' . . . . ' . . . . ' 2 . . . |
```
The root holds for three beats and the fifth enters for the last beat, the only movement in the bar.

