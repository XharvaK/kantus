# Gospel / Horns: Pattern Figures

Structure-only idiomatic horn-section figures for all six Gospel styles. No open dataset covers gospel horns (see `sources.md`); timing and velocity feel must come from recordings. Pitched lanes use one token per step: `.` rest, `~` hold, a degree or `+` stack on an attack. Every `horns` lane has a `hornsVel` lane; groups are separated by `'` and bars by `|`. Pads and sustained notes always use `~`.

```pattern
style: traditional-gospel
card: Gospel/Horns/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-84
register: MIDI 38..80
horns[triad]   : | R+5+8 ~ ~ ~' ~ ~ ~ ~' . . . .' . . 4+6+9 . |
hornsVel       : | 4 . . .' . . . .' . . . .' . . 3 . |
```
Three horns hold a written triad from beat 1 through beat 2, breathe on beat 3, and answer with an 11-13-9 stack on the 'and' of 4, cut short before the choir enters.

```pattern
style: traditional-gospel
card: Gospel/Horns/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-84
register: MIDI 38..80
horns[triad]   : | R+5+8 ~ ~ ~' ~ ~ ~ ~' . . . .' . . 3+5+9 4+6+9 |
hornsVel       : | 4 . . .' . . . .' . . . .' . . 4 3 |
```
Varies verseCell1 in 2 steps: the answer begins a 16th earlier on the 'and' of 4 with a 3-5-9 shape and resolves on the 'a' with the 11-13-9 stack.

```pattern
style: traditional-gospel
card: Gospel/Horns/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-84
register: MIDI 38..80
horns[triad]   : | R+5+8 ~ ~ ~' ~ ~ ~ ~' 3+5+9 ~ ~ ~' 4+6+9 ~ ~ ~ |
hornsVel       : | 4 . . .' . . . .' 4 . . .' 3 . . . |
```
Keeps the written pad through beat 2, moves beat 3 to a 3-5-9 shape and beat 4 to an 11-13-9 stack, holding through the bar line into the chorus.

```pattern
style: traditional-gospel
card: Gospel/Horns/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
progression: | Eb | Cm7 | Fm7 | Bb7 | Eb | Ab | Eb | Bb7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 38..80
horns[triad]   : | R+5+8 ~ ~ ~' ~ ~ ~ ~' . . . .' . . 4+6+9 . | R+5+8 ~ ~ ~' ~ ~ ~ ~' . . . .' . . 4+6+9 . | R+5+8 ~ ~ ~' ~ ~ ~ ~' R+b3+5 . . .' . . b3+5+b7 . | R+5+8 ~ ~ ~' ~ ~ ~ ~' . . . .' . . 4+6+9 4+6+9 | R+5+8 ~ ~ ~' ~ ~ ~ ~' . . . .' . . 4+6+9 . | R+5+8 ~ ~ ~' ~ ~ ~ ~' . . . .' . . 4+6+9 . | R+5+8 ~ ~ ~' ~ ~ ~ ~' R+3+5 . . .' . . 4+6+9 . | R+5+8 ~ ~ ~' ~ ~ ~ ~' R+3+b7 . . .' . . 6+9+3 4+6+9 |
hornsVel       : | 4 . . .' . . . .' . . . .' . . 3 . | 4 . . .' . . . .' . . . .' . . 3 . | 4 . . .' . . . .' 4 . . .' . . 3 . | 4 . . .' . . . .' . . . .' . . 3 3 | 4 . . .' . . . .' . . . .' . . 3 . | 4 . . .' . . . .' . . . .' . . 3 . | 4 . . .' . . . .' 4 . . .' . . 3 . | 4 . . .' . . . .' 4 . . .' . . 4 3 |```
Verse8 over | Eb | Cm7 | Fm7 | Bb7 | Eb | Ab | Eb | Bb7 |. Bars 1, 2, 5 and 6 are the same held triad. Bar 3 moves the pad to a minor triad on Fm7 and the answer to a minor stack (2 steps). Bar 4 adds a second answer on the 'a' of 4 (1 step, last group). Bar 7 opens the pad to a major triad on Eb (1 step). Bar 8 moves to a dominant triad on Bb7 and answers twice through the last beat (3 steps), so the section swells into the chorus.

```pattern
style: traditional-gospel
card: Gospel/Horns/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
progression: | Ab | Bb | Eb | Cm7 | Fm7 | Bb7 | Eb | Bb7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 38..80
horns[triad]   : | R+5+8 ~ ~ ~' . . 4+6+9 .' R+5+8 ~ ~ ~' . 4+6+9 . . | R+5+8 ~ ~ ~' . . 4+6+9 .' R+5+8 ~ ~ ~' . 4+6+9 . . | R+5+8 ~ ~ ~' . . 4+6+9 .' R+3+5 ~ ~ ~' . 6+9+3 . . | R+5+8 ~ ~ ~' . . 4+6+9 .' R+5+8 ~ ~ ~' . 4+6+9 . b3+5+b7 | R+5+8 ~ ~ ~' . . 4+6+9 .' R+5+8 ~ ~ ~' . 4+6+9 . . | R+5+8 ~ ~ ~' . . 4+6+9 .' R+5+8 ~ ~ ~' . 4+6+9 . . | R+5+8 ~ ~ ~' . . 4+6+9 .' R+3+5 ~ ~ ~' . 4+6+9 . . | R+5+8 ~ ~ ~' . . 4+6+9 .' R+3+b7 ~ ~ ~' . 6+9+3 . 4+6+9 |
hornsVel       : | 6 . . .' . . 4 .' 6 . . .' . 4 . . | 6 . . .' . . 4 .' 6 . . .' . 4 . . | 6 . . .' . . 4 .' 6 . . .' . 5 . . | 6 . . .' . . 4 .' 6 . . .' . 4 . 4 | 6 . . .' . . 4 .' 6 . . .' . 4 . . | 6 . . .' . . 4 .' 6 . . .' . 4 . . | 6 . . .' . . 4 .' 6 . . .' . 4 . . | 6 . . .' . . 4 .' 6 . . .' . 5 . 4 |```
Chorus8 over | Ab | Bb | Eb | Cm7 | Fm7 | Bb7 | Eb | Bb7 |. The section answers twice a bar and gains 2 levels of velocity. Bars 1, 2, 5 and 6 are identical. Bar 3 opens the beat-3 pad to the major triad on Eb and lifts the answer (2 steps). Bar 4 closes the last group with a minor stack on Cm7 (1 step). Bar 7 opens the major triad again (1 step). Bar 8 moves to the dominant triad and a higher answer, then resolves on the 'a' of 4 (3 steps).

```pattern
style: quartet
card: Gospel/Horns/quartet
genre: Gospel
subgenre: quartet
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-112
register: MIDI 38..80
horns[shell]   : | . . . .' . . R+5 ~' . . . .' . . R+5 ~ |
hornsVel       : | . . . .' . . 4 .' . . . .' . . 3 . |
```
Two horns in open fifths answer on the 'and' of 2 and the 'and' of 4, each held for an 8th; the downbeats are left to the bass and the voices.

```pattern
style: quartet
card: Gospel/Horns/quartet
genre: Gospel
subgenre: quartet
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-112
register: MIDI 38..80
horns[shell]   : | . . . .' . . 3+5 ~' . . . .' . . 4+6 ~ |
hornsVel       : | . . . .' . . 4 .' . . . .' . . 3 . |
```
Varies verseCell1 in 2 steps: the first answer moves to a third-and-fifth double stop and the second to a fourth-and-sixth stop, so the pair answers the group's harmony.

```pattern
style: quartet
card: Gospel/Horns/quartet
genre: Gospel
subgenre: quartet
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-112
register: MIDI 38..80
horns[shell]   : | . . . .' . . R+5 ~' 3+5 ~ ~ ~' 4+6 ~ ~ ~ |
hornsVel       : | . . . .' . . 4 .' 4 . . .' 3 . . . |
```
Keeps the beat-2 answer, then moves beat 3 to a third-and-fifth stop and beat 4 to a fourth-and-sixth stop, holding into the chorus over the group's tag.

```pattern
style: contemporary-gospel
card: Gospel/Horns/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 38..80
horns[triad]   : | R+5+8 ~ ~ ~' . . 4+6+9 .' R+5+8 ~ ~ ~' . 4+6+9 . . |
hornsVel       : | 5 . . .' . . 4 .' 5 . . .' . 4 . . |
```
Four-piece section: a written triad on beat 1 held through the beat, a short 4-6-9 answer on the 'and' of 2, the triad again on beat 3 and the same answer on the 'and' of 4.

```pattern
style: contemporary-gospel
card: Gospel/Horns/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 38..80
horns[triad]   : | R+5+8 ~ ~ ~' . . 6+9+3 .' R+5+8 ~ ~ ~' . 3+5+9 . . |
hornsVel       : | 5 . . .' . . 4 .' 5 . . .' . 4 . . |
```
Varies verseCell1 in 2 steps: the first answer opens to a 6-9-3 stack and the second thins to a 3-5-9 shape, so the section answers the vocal with two different colours.

```pattern
style: contemporary-gospel
card: Gospel/Horns/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 38..80
horns[triad]   : | R+5+8 ~ ~ ~' 3+5+9 ~ ~ ~' 4+6+9 ~ ~ ~' ~ ~ ~ ~ |
hornsVel       : | 5 . . .' 4 . . .' 4 . . .' . . . . |
```
Keeps the beat-1 triad, moves the 'and' of 2 to a 3-5-9 shape and beat 3 to an 11-13-9 stack, holding the last chord through the chorus entry.

```pattern
style: praise-break
card: Gospel/Horns/praise-break
genre: Gospel
subgenre: praise-break
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-156
register: MIDI 38..80
horns[shell]   : | R+5 . . .' . . 5+8 .' R+5 . . .' . . 4+6 5+b7 |
hornsVel       : | 8 . . .' . . 6 .' 8 . . .' . . 7 6 |
```
Shout section: short root-and-fifth stabs on 1, the 'and' of 2, 3 and the 'and' of 4, with a flat-seventh answer on the 'a' of 4; every stab is cut short so the organ lick has room.

```pattern
style: praise-break
card: Gospel/Horns/praise-break
genre: Gospel
subgenre: praise-break
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-152
register: MIDI 38..80
horns[shell]   : | R+5 . . .' . . 3+6 .' R+5 . . .' . . 4+6 4+6 |
hornsVel       : | 8 . . .' . . 6 .' 8 . . .' . . 7 6 |
```
Varies verseCell1 in 2 steps: the 'and' of 2 adds a major third and the 'a' of 4 answers with a fourth-and-sixth stop, the cue for the organ to repeat.

```pattern
style: praise-break
card: Gospel/Horns/praise-break
genre: Gospel
subgenre: praise-break
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-156
register: MIDI 38..80
horns[shell]   : | R+5 . 3+5 .' . 4+6 . .' 3+5 . 4+6 .' 5+b7 . 6+9 . |
hornsVel       : | 8 . 6 .' . 7 . .' 6 . 6 .' 6 . 5 . |
```
Keeps the first two beats, then climbs beat 3 with third-and-fifth and fourth-and-sixth stops and beat 4 with a flat-seventh and a sixth-ninth stop into the band's next hit.

```pattern
style: gospel-shuffle
card: Gospel/Horns/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: verseCell1
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 84-112
register: MIDI 38..80
horns[triad]   : | R+5+8 ~ ~' . 4+6+9 .' R+5+8 ~ ~' . 4+6+9 . |
hornsVel       : | 4 . .' . 3 .' 4 . .' . 3 . |
```
12/8 pad and answer: the written triad lands on beat 1 and holds through the beat, a short 11-13-9 stack answers on the second triplet of beat 2, the same on beat 3 and the answer on the second triplet of beat 4.

```pattern
style: gospel-shuffle
card: Gospel/Horns/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: verseCell2
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 84-112
register: MIDI 38..80
horns[triad]   : | R+5+8 ~ ~' . 6+9+3 .' R+5+8 ~ ~' . 3+5+9 . |
hornsVel       : | 4 . .' . 4 .' 4 . .' . 4 . |
```
Varies verseCell1 in 2 steps: the beat-2 answer opens to a 6-9-3 stack and the beat-4 answer thins to a 3-5-9 shape, so the section floats across the bar line.

```pattern
style: gospel-shuffle
card: Gospel/Horns/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: turnaround
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 84-112
register: MIDI 38..80
horns[triad]   : | R+5+8 ~ ~' 3+5+9 ~ ~' 4+6+9 . 6+9+3' ~ ~ ~ |
hornsVel       : | 4 . .' 4 . .' 4 . 3' . . . |
```
Keeps the beat-1 pad, moves beat 2 to a 3-5-9 shape, beat 3 to an 11-13-9 stack and beat 4 through a 13-9-3 pickup, holding into the chorus.

```pattern
style: worship
card: Gospel/Horns/worship
genre: Gospel
subgenre: worship
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-72
register: MIDI 38..80
horns[mono]    : | 5 ~ ~ ~' ~ ~ ~ ~' ~ ~ ~ ~' ~ ~ ~ ~ |
hornsVel       : | 3 . . .' . . . .' . . . .' . . . . |
```
Solo trumpet or two horns in unison hold the fifth of the chord for the whole bar with one soft attack; the crescendo is made with air, not with a new note.

```pattern
style: worship
card: Gospel/Horns/worship
genre: Gospel
subgenre: worship
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-72
register: MIDI 38..80
horns[mono]    : | 5 ~ ~ ~' ~ ~ ~ ~' 3 ~ ~ ~' ~ ~ ~ ~ |
hornsVel       : | 3 . . .' . . . .' 3 . . .' . . . . |
```
Varies verseCell1 in 1 step: the line moves to the third at beat 3 and holds it to the bar line, so the pad changes colour without a second attack in the first half.

```pattern
style: worship
card: Gospel/Horns/worship
genre: Gospel
subgenre: worship
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-72
register: MIDI 38..80
horns[mono]    : | 5 ~ ~ ~' ~ ~ ~ ~' 3 ~ ~ ~' 6 ~ ~ ~ |
hornsVel       : | 3 . . .' . . . .' 3 . . .' 3 . . . |
```
Holds the fifth through beat 2, moves beat 3 to the third and beat 4 to the sixth, holding the last note across the bar line into the bridge.
