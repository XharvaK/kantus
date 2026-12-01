# Ballad-Songwriter / Bass: Pattern Figures

Structure-only idiomatic bass figures for all six Ballad-Songwriter styles. The line sustains and moves by step; real timing and velocity come from recordings.

## 1. piano-ballad

```pattern
style: piano-ballad
card: Ballad-Songwriter/Bass/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
register: MIDI 28..50
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ 2 ~ |
bassVel : | 7 . . . ' . . . . ' 6 . . . ' . . 5 . |
```
Sustains the root on beat 1 and beat 3 and steps up to the 2nd on the last 16th, pointing at the next bar.

```pattern
style: piano-ballad
card: Ballad-Songwriter/Bass/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
register: MIDI 28..50
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' 4 ~ 2 ~ |
bassVel : | 7 . . . ' . . . . ' 6 . . . ' 5 . 4 . |
```
Varies verseCell1 in 1 step: adds a passing 4th on beat 4 before the 2nd, so the line walks by step into the cadence.

```pattern
style: piano-ballad
card: Ballad-Songwriter/Bass/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
register: MIDI 28..50
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 2 ~ 3 ~ ' 4 ~ A ~ |
bassVel : | 7 . . . ' . . . . ' 5 . 5 . ' 6 . 5 . |
```
Holds the root through beats 1 and 2, then walks 2-3-4 and a chromatic approach across beats 3 and 4.

```pattern
style: piano-ballad
card: Ballad-Songwriter/Bass/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-72
progression: | Am | F | C | G | Am | F | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..50
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ 2 ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ 2 ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ A ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' 5 ~ 6 ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ 2 ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ 2 ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ 2 ~ ' ~ ~ 2 ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ 6 ~ ' b7 ~ A ~ |
bassVel : | 7 . . . ' . . . . ' 6 . . . ' . . 5 . | 7 . . . ' . . . . ' 6 . . . ' . . 5 . | 7 . . . ' . . . . ' 6 . . . ' . . 5 . | 7 . . . ' . . . . ' 6 . . . ' 5 . 5 . | 7 . . . ' . . . . ' 6 . . . ' . . 5 . | 7 . . . ' . . . . ' 6 . . . ' . . 5 . | 7 . . . ' . . . . ' 6 . 5 . ' . . 5 . | 7 . . . ' . . . . ' 5 . 5 . ' 5 . 6 . |```
Bars 1, 2, 5 and 6 hold the root-and-step anchor; bar 3 changes only the last 16th to a chromatic approach (1 step); bar 4 walks 5-6 inside its last beat; bar 7 adds a step on the 'and' of 3 (1 step); bar 8 walks 5-6-b7-A into the chorus.

```pattern
style: piano-ballad
card: Ballad-Songwriter/Bass/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-72
progression: | C | G | Am | F | C | G | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..55
bass    : | R ~ ~ ~ ' 8 ~ ~ ~ ' R ~ ~ ~ ' ~ ~ 2 ~ | R ~ ~ ~ ' 8 ~ ~ ~ ' R ~ ~ ~ ' ~ ~ 2 ~ | R ~ ~ ~ ' 8 ~ ~ ~ ' R ~ ~ ~ ' ~ ~ 3 ~ | R ~ ~ ~ ' 8 ~ ~ ~ ' R ~ ~ ~ ' 5 ~ 6 ~ | R ~ ~ ~ ' 8 ~ ~ ~ ' R ~ ~ ~ ' ~ ~ 2 ~ | R ~ ~ ~ ' 8 ~ ~ ~ ' R ~ ~ ~ ' ~ ~ 2 ~ | R ~ ~ ~ ' 8 ~ ~ ~ ' R ~ 4 ~ ' 5 ~ 2 ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ 6 ~ ' b7 ~ A ~ |
bassVel : | 8 . . . ' 7 . . . ' 8 . . . ' . . 6 . | 8 . . . ' 7 . . . ' 8 . . . ' . . 6 . | 8 . . . ' 7 . . . ' 8 . . . ' . . 6 . | 8 . . . ' 7 . . . ' 8 . . . ' 6 . 6 . | 8 . . . ' 7 . . . ' 8 . . . ' . . 6 . | 8 . . . ' 7 . . . ' 8 . . . ' . . 6 . | 8 . . . ' 7 . . . ' 8 . 5 . ' 5 . 6 . | 8 . . . ' . . . . ' 7 . 7 . ' 7 . 8 . |```
Chorus lifts over verse8 with a louder root, an octave on beat 2 of each bar and a step at the cadence; bar 3 changes the last step to the 3rd (1 step); bar 4 walks 5-6 in its last beat; bar 7 adds a 4-5 step pair (2 steps); bar 8 climbs 5-6-b7-A.

## 2. acoustic-ballad

```pattern
style: acoustic-ballad
card: Ballad-Songwriter/Bass/acoustic-ballad
genre: Ballad-Songwriter
subgenre: acoustic-ballad
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-84
register: MIDI 28..50
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ 2 ~ |
bassVel : | 7 . . . ' . . . . ' . . . . ' . . 5 . |
```
One sustained root per bar with a step to the 2nd on the last 16th, the whole bar ringing under the arpeggio.

```pattern
style: acoustic-ballad
card: Ballad-Songwriter/Bass/acoustic-ballad
genre: Ballad-Songwriter
subgenre: acoustic-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-84
register: MIDI 28..50
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' 4 ~ 3 ~ |
bassVel : | 7 . . . ' . . . . ' . . . . ' 5 . 5 . |
```
Varies verseCell1 in 2 steps: a 4th and 3rd pair in the last beat, walking down to the next root by step.

```pattern
style: acoustic-ballad
card: Ballad-Songwriter/Bass/acoustic-ballad
genre: Ballad-Songwriter
subgenre: acoustic-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-84
register: MIDI 28..50
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 2 ~ 3 ~ ' 4 ~ A ~ |
bassVel : | 7 . . . ' . . . . ' 5 . 5 . ' 5 . 5 . |
```
Holds the root through beats 1 and 2, then climbs 2-3-4 and a chromatic approach in beats 3 and 4.

## 3. ballad-6-8 (Kantus id: `balladSustain`)

```pattern
style: balladSustain
card: Ballad-Songwriter/Bass/ballad-6-8
genre: Ballad-Songwriter
subgenre: ballad-6-8
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 60-80
register: MIDI 28..50
bass    : | R ~ ~ ~ ~ ~ ' R ~ ~ ~ 2 ~ |
bassVel : | 7 . . . . . ' 6 . . . 5 . |
```
Two dotted-quarter roots per 6/8 bar with a step to the 2nd on the 6th eighth, so each bar breathes as 3+3.

```pattern
style: balladSustain
card: Ballad-Songwriter/Bass/ballad-6-8
genre: Ballad-Songwriter
subgenre: ballad-6-8
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 60-80
register: MIDI 28..50
bass    : | R ~ ~ ~ ~ ~ ' R ~ 2 ~ A ~ |
bassVel : | 7 . . . . . ' 6 . 5 . 5 . |
```
Varies verseCell1 in 2 steps: a 2nd on the 5th eighth and a chromatic approach on the 6th.

```pattern
style: balladSustain
card: Ballad-Songwriter/Bass/ballad-6-8
genre: Ballad-Songwriter
subgenre: ballad-6-8
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 60-80
register: MIDI 28..50
bass    : | R ~ ~ ~ ~ ~ ' 2 ~ 4 ~ A ~ |
bassVel : | 7 . . . . . ' 5 . 5 . 6 . |
```
Holds the root through the first 3+3 group, then walks 2-4 and a chromatic approach across the second group.

```pattern
style: balladSustain
card: Ballad-Songwriter/Bass/ballad-6-8
genre: Ballad-Songwriter
subgenre: ballad-6-8
part: verse8
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 62-74
progression: | Am | F | C | G | Am | F | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..52
bass    : | R ~ ~ ~ ~ ~ ' R ~ ~ ~ 2 ~ | R ~ ~ ~ ~ ~ ' R ~ ~ ~ 2 ~ | R ~ ~ ~ ~ ~ ' R ~ 2 ~ 2 ~ | R ~ ~ ~ ~ ~ ' R ~ 2 ~ 3 ~ | R ~ ~ ~ ~ ~ ' R ~ ~ ~ 2 ~ | R ~ ~ ~ ~ ~ ' R ~ ~ ~ 2 ~ | R ~ ~ ~ ~ ~ ' 3 ~ ~ ~ A ~ | R ~ ~ ~ ~ ~ ' 2 ~ 4 ~ A ~ |
bassVel : | 7 . . . . . ' 6 . . . 5 . | 7 . . . . . ' 6 . . . 5 . | 7 . . . . . ' 6 . 5 . 5 . | 7 . . . . . ' 6 . 5 . 5 . | 7 . . . . . ' 6 . . . 5 . | 7 . . . . . ' 6 . . . 5 . | 7 . . . . . ' 5 . . . 5 . | 7 . . . . . ' 5 . 6 . 6 . |```
Bars 1, 2, 5 and 6 hold the two-root 6/8 anchor; bar 3 adds a 2nd on the 5th eighth (1 step); bar 4 turns 2-3 inside its last group; bar 7 moves to 3 and a chromatic approach (2 steps); bar 8 walks 2-4-A into the chorus.

```pattern
style: balladSustain
card: Ballad-Songwriter/Bass/ballad-6-8
genre: Ballad-Songwriter
subgenre: ballad-6-8
part: chorus8
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 62-74
progression: | C | G | Am | F | C | G | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..55
bass    : | R ~ ~ ~ 8 ~ ' R ~ ~ ~ 2 ~ | R ~ ~ ~ 8 ~ ' R ~ ~ ~ 2 ~ | R ~ ~ ~ 8 ~ ' R ~ 3 ~ 2 ~ | R ~ ~ ~ 8 ~ ' R ~ 4 ~ 5 ~ | R ~ ~ ~ 8 ~ ' R ~ ~ ~ 2 ~ | R ~ ~ ~ 8 ~ ' R ~ ~ ~ 2 ~ | R ~ ~ ~ 8 ~ ' 2 ~ ~ ~ 3 ~ | R ~ ~ ~ 8 ~ ' 2 ~ 4 ~ A ~ |
bassVel : | 8 . . . 7 . ' 7 . . . 6 . | 8 . . . 7 . ' 7 . . . 6 . | 8 . . . 7 . ' 7 . 6 . 6 . | 8 . . . 7 . ' 7 . 6 . 6 . | 8 . . . 7 . ' 7 . . . 6 . | 8 . . . 7 . ' 7 . . . 6 . | 8 . . . 7 . ' 6 . . . 6 . | 8 . . . 7 . ' 6 . 6 . 7 . |```
Chorus lifts over verse8 with an octave on the 3rd eighth and a louder root; bar 3 adds a 3rd on the 5th eighth (1 step); bar 4 walks 4-5 in the second group; bar 7 moves to 2-3 (2 steps); bar 8 climbs 2-4-A.

## 4. waltz-3-4

```pattern
style: waltz-3-4
card: Ballad-Songwriter/Bass/waltz-3-4
genre: Ballad-Songwriter
subgenre: waltz-3-4
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 72-90
register: MIDI 28..50
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ 2 ~ |
bassVel : | 7 . . . ' . . . . ' . . 5 . |
```
One root on beat 1 held through the waltz bar, with a step to the 2nd on the last 16th.

```pattern
style: waltz-3-4
card: Ballad-Songwriter/Bass/waltz-3-4
genre: Ballad-Songwriter
subgenre: waltz-3-4
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 72-90
register: MIDI 28..50
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 4 ~ 2 ~ |
bassVel : | 7 . . . ' . . . . ' 5 . 5 . |
```
Varies verseCell1 in 2 steps: a 4th on beat 3 and the 2nd on the last 16th, a stepwise fall into the next bar.

```pattern
style: waltz-3-4
card: Ballad-Songwriter/Bass/waltz-3-4
genre: Ballad-Songwriter
subgenre: waltz-3-4
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 72-90
register: MIDI 28..50
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 2 ~ A ~ |
bassVel : | 7 . . . ' . . . . ' 5 . 5 . |
```
Holds the root through beats 1 and 2, then a 2nd and a chromatic approach across beat 3.

## 5. folk-singer-songwriter

```pattern
style: folk-singer-songwriter
card: Ballad-Songwriter/Bass/folk-singer-songwriter
genre: Ballad-Songwriter
subgenre: folk-singer-songwriter
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-90
register: MIDI 28..50
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ |
bassVel : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
```
Half-note roots on 1 and 3, nothing between, so the guitar pattern stays the busiest thing in the bar.

```pattern
style: folk-singer-songwriter
card: Ballad-Songwriter/Bass/folk-singer-songwriter
genre: Ballad-Songwriter
subgenre: folk-singer-songwriter
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-90
register: MIDI 28..50
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' 4 ~ 2 ~ |
bassVel : | 7 . . . ' . . . . ' 6 . . . ' 5 . 5 . |
```
Varies verseCell1 in 2 steps: a 4th and 2nd in the last beat walking into the next chord.

```pattern
style: folk-singer-songwriter
card: Ballad-Songwriter/Bass/folk-singer-songwriter
genre: Ballad-Songwriter
subgenre: folk-singer-songwriter
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-90
register: MIDI 28..50
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 2 ~ 3 ~ ' 4 ~ A ~ |
bassVel : | 7 . . . ' . . . . ' 5 . 5 . ' 5 . 5 . |
```
Holds the root through beats 1 and 2, then walks 2-3-4 and a chromatic approach into the new section.

## 6. chamber-pop

```pattern
style: chamber-pop
card: Ballad-Songwriter/Bass/chamber-pop
genre: Ballad-Songwriter
subgenre: chamber-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 65-88
register: MIDI 28..50
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 2 ~ ~ ~ ' ~ ~ 3 ~ |
bassVel : | 7 . . . ' . . . . ' 5 . . . ' . . 5 . |
```
A cello-like line: root on 1, a step to the 2nd on beat 3, a 3rd on the last 16th, all by step and none by leap.

```pattern
style: chamber-pop
card: Ballad-Songwriter/Bass/chamber-pop
genre: Ballad-Songwriter
subgenre: chamber-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 65-88
register: MIDI 28..50
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 2 ~ ~ ~ ' 4 ~ 3 ~ |
bassVel : | 7 . . . ' . . . . ' 5 . . . ' 5 . 5 . |
```
Varies verseCell1 in 1 step: adds a passing 4th on beat 4, so the line falls 4-3 into the cadence.

```pattern
style: chamber-pop
card: Ballad-Songwriter/Bass/chamber-pop
genre: Ballad-Songwriter
subgenre: chamber-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 65-88
register: MIDI 28..50
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 4 ~ 3 ~ ' 2 ~ A ~ |
bassVel : | 7 . . . ' . . . . ' 5 . 5 . ' 5 . 5 . |
```
Holds the root through beats 1 and 2, then a written descent 4-3-2 and a chromatic approach across beats 3 and 4.
