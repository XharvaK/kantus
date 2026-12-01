# Gospel / Guitar: Pattern Figures

Structure-only idiomatic guitar figures for all six Gospel styles. No open dataset covers gospel guitar (see `sources.md`); timing and velocity feel must come from recordings. Pitched lanes use one token per step: `.` rest, `~` hold, a degree or `+` stack on an attack, `x` dead note. Every `guitar` lane has a `guitarVel` lane; groups are separated by `'` and bars by `|`. Held chords always use `~` so Kantus knows the note length.

```pattern
style: traditional-gospel
card: Gospel/Guitar/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-84
register: MIDI 45..72
guitar[cluster]: | R+5+9 ~ ~ ~' . . . .' R+5+9 ~ ~ ~' . . 4+6+9 . |
guitarVel      : | 5 . . .' . . . .' 4 . . .' . . 4 . |
```
Clean gospel comp: a three-note add9 chord on beat 1 held for a beat, beat 2 left silent, the same chord on beat 3, and an 11-13-9 answer on the 'and' of 4.

```pattern
style: traditional-gospel
card: Gospel/Guitar/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-84
register: MIDI 45..72
guitar[cluster]: | R+5+9 ~ ~ ~' . . . .' R+3+5+9 ~ ~ ~' . . 4+6+9 4+6+9 |
guitarVel      : | 5 . . .' . . . .' 5 . . .' . . 4 4 |
```
Varies verseCell1 in 2 steps: the beat-3 chord opens to a four-note major add9 and the answer is repeated on the 'a' of 4, so the bar leans into the next line.

```pattern
style: traditional-gospel
card: Gospel/Guitar/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-84
register: MIDI 45..72
guitar[cluster]: | R+5+9 ~ ~ ~' . . . .' 3+5+9 ~ ~ ~' 4+6+9 ~ ~ ~ |
guitarVel      : | 5 . . .' . . . .' 4 . . .' 4 . . . |
```
Keeps the beat-1 chord, moves to a 3-5-9 shape on beat 3 and resolves to an 11-13-9 stack on beat 4, holding it through the bar line into the next section.

```pattern
style: traditional-gospel
card: Gospel/Guitar/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
progression: | Eb | Cm7 | Fm7 | Bb7 | Eb | Ab | Eb | Bb7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..72
guitar[cluster]: | R+5+9 ~ ~ ~' . . . .' R+5+9 ~ ~ ~' . . 4+6+9 . | R+5+9 ~ ~ ~' . . . .' R+5+9 ~ ~ ~' . . 4+6+9 . | R+5+9 ~ ~ ~' . . . .' R+b3+5+9 ~ ~ ~' . . 4+6+9 4+6+9 | R+5+9 ~ ~ ~' . . . .' R+5+9 ~ ~ ~' . . 4+6+9 4+6+9 | R+5+9 ~ ~ ~' . . . .' R+5+9 ~ ~ ~' . . 4+6+9 . | R+5+9 ~ ~ ~' . . . .' R+5+9 ~ ~ ~' . . 4+6+9 . | R+5+9 ~ ~ ~' . . . .' R+3+5+9 ~ ~ ~' . . 4+6+9 . | R+5+9 ~ ~ ~' . . . .' R+5+b7+9 ~ ~ ~' . . 6+9+3 4+6+9 |
guitarVel      : | 5 . . .' . . . .' 4 . . .' . . 4 . | 5 . . .' . . . .' 4 . . .' . . 4 . | 5 . . .' . . . .' 4 . . .' . . 4 4 | 5 . . .' . . . .' 4 . . .' . . 4 4 | 5 . . .' . . . .' 4 . . .' . . 4 . | 5 . . .' . . . .' 4 . . .' . . 4 . | 5 . . .' . . . .' 5 . . .' . . 4 . | 5 . . .' . . . .' 5 . . .' . . 5 4 |```
Verse8 over | Eb | Cm7 | Fm7 | Bb7 | Eb | Ab | Eb | Bb7 |. Bars 1, 2, 5 and 6 are the same comp. Bar 3 opens the beat-3 chord to a minor add9 on Fm7 and repeats the 11-13-9 answer (2 steps). Bar 4 answers once on the 'a' of 4 (1 step, last group). Bar 7 returns to the major add9 on Eb (1 step). Bar 8 moves beat 3 to a dominant stack on Bb7 and answers twice through the last beat (3 steps), so the organ walk-up starts over a moving guitar.

```pattern
style: traditional-gospel
card: Gospel/Guitar/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
progression: | Ab | Bb | Eb | Cm7 | Fm7 | Bb7 | Eb | Bb7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..72
guitar[cluster]: | R+5+9 . R+5+9 .' 4+6+9 . R+5+9 .' R+5+9 . R+5+9 .' 4+6+9 . R+5+9 . | R+5+9 . R+5+9 .' 4+6+9 . R+5+9 .' R+5+9 . R+5+9 .' 4+6+9 . R+5+9 . | R+5+9 . R+5+9 .' 4+6+9 . R+5+9 .' R+3+5+9 . R+5+9 .' 4+6+9 6+9+3 R+5+9 . | R+5+9 . R+5+9 .' 4+6+9 . R+5+9 .' R+5+9 . R+5+9 .' 4+6+9 . R+5+9 4+6+9 | R+5+9 . R+5+9 .' 4+6+9 . R+5+9 .' R+5+9 . R+5+9 .' 4+6+9 . R+5+9 . | R+5+9 . R+5+9 .' 4+6+9 . R+5+9 .' R+5+9 . R+5+9 .' 4+6+9 . R+5+9 . | R+5+9 . R+5+9 .' 4+6+9 . R+5+9 .' R+5+9 . R+3+5+9 .' 4+6+9 . R+5+9 . | R+5+9 . R+5+9 .' 4+6+9 . R+5+9 .' R+5+b7+9 . R+5+9 .' 6+9+3 . R+5+9 4+6+9 |
guitarVel      : | 7 . 5 .' 5 . 6 .' 7 . 5 .' 5 . 6 . | 7 . 5 .' 5 . 6 .' 7 . 5 .' 5 . 6 . | 7 . 5 .' 5 . 6 .' 6 . 5 .' 5 4 6 . | 7 . 5 .' 5 . 6 .' 7 . 5 .' 5 . 6 5 | 7 . 5 .' 5 . 6 .' 7 . 5 .' 5 . 6 . | 7 . 5 .' 5 . 6 .' 7 . 5 .' 5 . 6 . | 7 . 5 .' 5 . 6 .' 7 . 6 .' 5 . 6 . | 7 . 5 .' 5 . 6 .' 6 . 5 .' 5 . 6 5 |```
Chorus8 over | Ab | Bb | Eb | Cm7 | Fm7 | Bb7 | Eb | Bb7 |. The comp doubles to 8th-note pushes and sits 2 levels louder than the verse. Bars 1, 2, 5 and 6 are identical. Bar 3 opens beat 3 to the major add9 on Eb and adds a higher answer on the 'e' of 4 (2 steps). Bar 4 adds one answer on the 'a' of 4 (1 step, last group). Bar 7 opens the 'and' of 3 to the major add9 (1 step). Bar 8 moves to the dominant stack and answers twice through beat 4 (3 steps).

```pattern
style: quartet
card: Gospel/Guitar/quartet
genre: Gospel
subgenre: quartet
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-112
register: MIDI 45..76
guitar[triad]  : | . . . .' R+5+b7 ~ ~ ~' . . . .' R+5+b7 ~ ~ ~ |
guitarVel      : | . . . .' 6 . . .' . . . .' 5 . . . |
```
Two short three-note chops on beats 2 and 4, each held for a beat and cut; beats 1 and 3 are silent so the bass and the four voices own the downbeat.

```pattern
style: quartet
card: Gospel/Guitar/quartet
genre: Gospel
subgenre: quartet
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-112
register: MIDI 45..76
guitar[triad]  : | . . . .' R+3+6 ~ ~ ~' . . . .' R+5+b7 ~ ~ 4+6+9 |
guitarVel      : | . . . .' 6 . . .' . . . .' 5 . . 4 |
```
Varies verseCell1 in 2 steps: the beat-2 chop adds the sixth and the 'a' of 4 answers with an 11-13-9 stack, the classic quartet turnaround into the next line.

```pattern
style: quartet
card: Gospel/Guitar/quartet
genre: Gospel
subgenre: quartet
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-112
register: MIDI 45..76
guitar[triad]  : | . . . .' R+3+5 ~ ~ ~' 3+5+9 ~ ~ ~' 4+6+9 ~ ~ ~ |
guitarVel      : | . . . .' 6 . . .' 4 . . .' 4 . . . |
```
Keeps the beat-2 chop, then moves beat 3 to a 3-5-9 shape and beat 4 to an 11-13-9 stack, so the guitar signals the tag while the group holds the last line.

```pattern
style: contemporary-gospel
card: Gospel/Guitar/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 50..79
guitar[cluster]: | R+5+9+8 ~ ~ ~' . . . .' R+5+9 ~ ~ ~' . . 4+6+9 . |
guitarVel      : | 6 . . .' . . . .' 5 . . .' . . 4 . |
```
Contemporary comp: a four-note add9 on beat 1 held for a beat, the same harmony thinned to three notes on beat 3, and an 11-13-9 answer on the 'and' of 4 while the delay fills the gaps.

```pattern
style: contemporary-gospel
card: Gospel/Guitar/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 50..79
guitar[cluster]: | R+5+9+8 ~ ~ ~' . . . .' R+5+6+9 ~ ~ ~' . 4+6+9 4+6+9 . |
guitarVel      : | 6 . . .' . . . .' 5 . . .' . 4 4 . |
```
Varies verseCell1 in 2 steps: the beat-3 chord adds the sixth and the answer arrives one 16th earlier on the 'e' of 4, which is where the delayed repeat lands.

```pattern
style: contemporary-gospel
card: Gospel/Guitar/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 50..79
guitar[cluster]: | R+5+9+8 ~ ~ ~' . . 4+6+9 .' R+5+9 ~ ~ ~' 3+5+9 ~ ~ ~ |
guitarVel      : | 6 . . .' . . 4 .' 5 . . .' 4 . . . |
```
Keeps the beat-1 chord, answers early on the 'and' of 2, then moves beat 3 to a 3-5-9 shape and holds it into the chorus over the delay tail.

```pattern
style: praise-break
card: Gospel/Guitar/praise-break
genre: Gospel
subgenre: praise-break
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-156
register: MIDI 48..84
guitar[shell]  : | R+5 . R+5 .' R+5 . R+5 .' R+5 . R+5 .' R+5 . R+5 4+6 |
guitarVel      : | 8 . 6 .' 5 . 8 .' 8 . 6 .' 5 . 8 4 |
```
8th-note muted scratches with accents on 1, the 'and' of 2, 3 and the 'and' of 4, and a two-note 11-13 answer on the 'a' of 4; the right hand cuts every scratch.

```pattern
style: praise-break
card: Gospel/Guitar/praise-break
genre: Gospel
subgenre: praise-break
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-152
register: MIDI 48..84
guitar[shell]  : | R+5 . 3+5 .' R+5 . R+5 .' R+5 . R+5 .' R+5 . R+5 5+b7 |
guitarVel      : | 8 . 6 .' 5 . 8 .' 8 . 6 .' 5 . 8 4 |
```
Varies verseCell1 in 2 steps: the 'and' of 1 moves to a major-third double stop and the 'a' of 4 answers with a flat-seventh double stop, the organ's cue to repeat the lick.

```pattern
style: praise-break
card: Gospel/Guitar/praise-break
genre: Gospel
subgenre: praise-break
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-156
register: MIDI 48..84
guitar[shell]  : | R+5 . R+5 .' R+5 . R+5 .' 3+5 . 3+5 .' 4+6 . 5+b7 . |
guitarVel      : | 7 . 5 .' 6 . 7 .' 6 . 5 .' 5 . 4 . |
```
Keeps the scratches through beat 2, then climbs beat 3 with a third-and-fifth double stop and beat 4 with 4-6 and 5-b7 stops, landing on the band's next unison hit.

```pattern
style: gospel-shuffle
card: Gospel/Guitar/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: verseCell1
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 84-112
register: MIDI 45..74
guitar[triad]  : | . . .' R+5+b7 ~ ~' . . .' R+5+b7 ~ ~ |
guitarVel      : | . . .' 6 . .' . . .' 5 . . |
```
12/8 chop: beat 2 and beat 4 each take a three-note triad on the beat, held through the third triplet; beats 1 and 3 are silent and the right hand keeps a triplet pendulum.

```pattern
style: gospel-shuffle
card: Gospel/Guitar/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: verseCell2
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 84-112
register: MIDI 45..74
guitar[triad]  : | . . .' R+3+6 ~ ~' . . .' R+5+b7 ~ 4+6+9 |
guitarVel      : | . . .' 6 . .' . . .' 5 . 4 |
```
Varies verseCell1 in 2 steps: the beat-2 chord adds the sixth and the third triplet of beat 4 is re-articulated with an 11-13-9 answer.

```pattern
style: gospel-shuffle
card: Gospel/Guitar/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: turnaround
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 84-112
register: MIDI 45..74
guitar[triad]  : | . . .' R+3+5 ~ ~' 3+5+9 ~ ~' 4+6+9 . 6+9+3 |
guitarVel      : | . . .' 6 . .' 4 . .' 4 . 3 |
```
Keeps the beat-2 chop, moves beat 3 to a 3-5-9 shape and walks beat 4 through 11-13-9 and 13-9-3, so the triplet pickup carries into the next chorus.

```pattern
style: worship
card: Gospel/Guitar/worship
genre: Gospel
subgenre: worship
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-72
register: MIDI 50..76
guitar[cluster]: | R+5+9 ~ ~ ~' ~ ~ ~ ~' R+5+9+8 ~ ~ ~' ~ ~ ~ ~ |
guitarVel      : | 3 . . .' . . . .' 3 . . .' . . . . |
```
Worship swell: an add9 chord on beat 1 held for half the bar, a higher add9 on beat 3 held to the bar line, and no attack in between; the volume pedal does the movement.

```pattern
style: worship
card: Gospel/Guitar/worship
genre: Gospel
subgenre: worship
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-72
register: MIDI 50..76
guitar[cluster]: | R+5+9+8 ~ ~ ~' ~ ~ ~ ~' R+5+6+9 ~ ~ ~' ~ ~ ~ ~ |
guitarVel      : | 3 . . .' . . . .' 3 . . .' . . . . |
```
Varies verseCell1 in 2 steps: the first chord opens to a four-note add9 and the second adds the sixth, so the two halves of the bar change colour without a new attack.

```pattern
style: worship
card: Gospel/Guitar/worship
genre: Gospel
subgenre: worship
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-72
register: MIDI 50..76
guitar[cluster]: | R+5+9 ~ ~ ~' ~ ~ ~ ~' 3+5+9 ~ ~ ~' 4+6+9 ~ ~ ~ |
guitarVel      : | 3 . . .' . . . .' 3 . . .' 3 . . . |
```
Holds the first half of the bar, then moves beat 3 to a 3-5-9 shape and beat 4 to an 11-13-9 stack, both sustained across the bar line into the bridge.
