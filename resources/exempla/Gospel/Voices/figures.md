# Gospel / Voices: Pattern Figures

Structure-only idiomatic vocal figures for all six Gospel styles. No open dataset covers gospel voices (see `sources.md`); timing and velocity feel must come from recordings. Pitched lanes use one token per step: `.` rest, `~` hold, a degree or `+` stack on an attack. Every `voices` lane has a `voicesVel` lane; groups are separated by `'` and bars by `|`. Sustains always use `~`.

```pattern
style: traditional-gospel
card: Gospel/Voices/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-84
register: MIDI 40..82
voices[cluster]: | R+5+8+9 ~ ~ ~' ~ ~ ~ ~' . . . .' . . . . |
voicesVel      : | 4 . . .' . . . .' . . . .' . . . . |
```
SATB choir enters on beat 1 with a four-note 'ooh' chord held through beat 2, breathes on beat 3 and leaves the last beat silent for the lead voice.

```pattern
style: traditional-gospel
card: Gospel/Voices/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-84
register: MIDI 40..82
voices[cluster]: | R+5+8+9 ~ ~ ~' ~ ~ ~ ~' 3+5+8 . . .' . . . . |
voicesVel      : | 4 . . .' . . . .' 3 . . .' . . . . |
```
Varies verseCell1 in 1 step: the choir adds a short third-and-fifth answer on beat 3, so the second half of the bar answers the lead instead of resting.

```pattern
style: traditional-gospel
card: Gospel/Voices/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-84
register: MIDI 40..82
voices[cluster]: | R+5+8+9 ~ ~ ~' ~ ~ ~ ~' 3+5+8 ~ ~ ~' 4+6+8 ~ ~ ~ |
voicesVel      : | 4 . . .' . . . .' 3 . . .' 3 . . . |
```
Keeps the 'ooh' chord through beat 2, moves beat 3 to a third-and-fifth answer and beat 4 to a fourth-and-sixth answer, holding into the amen cadence.

```pattern
style: traditional-gospel
card: Gospel/Voices/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
progression: | Eb | Cm7 | Fm7 | Bb7 | Eb | Ab | Eb | Bb7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..82
voices[cluster]: | R+5+8+9 ~ ~ ~' ~ ~ ~ ~' . . . .' . . . . | R+5+8+9 ~ ~ ~' ~ ~ ~ ~' . . . .' . . . . | R+b3+5+8 ~ ~ ~' ~ ~ ~ ~' . . . .' . . . . | R+5+8+9 ~ ~ ~' ~ ~ ~ ~' . . . .' . . . R+5+8 | R+5+8+9 ~ ~ ~' ~ ~ ~ ~' . . . .' . . . . | R+5+8+9 ~ ~ ~' ~ ~ ~ ~' . . . .' . . . . | R+3+5+8 ~ ~ ~' ~ ~ ~ ~' . . . .' . . . . | R+5+b7+8 ~ ~ ~' ~ ~ ~ ~' 3+5+8 . . .' . . . 4+6+8 |
voicesVel      : | 4 . . .' . . . .' . . . .' . . . . | 4 . . .' . . . .' . . . .' . . . . | 3 . . .' . . . .' . . . .' . . . . | 4 . . .' . . . .' . . . .' . . . 3 | 4 . . .' . . . .' . . . .' . . . . | 4 . . .' . . . .' . . . .' . . . . | 4 . . .' . . . .' . . . .' . . . . | 4 . . .' . . . .' 3 . . .' . . . 3 |```
Verse8 over | Eb | Cm7 | Fm7 | Bb7 | Eb | Ab | Eb | Bb7 |. Bars 1, 2, 5 and 6 are the same held 'ooh' chord. Bar 3 moves the chord to a minor stack on Fm7 (1 step). Bar 4 adds a short fifth-octave-ninth answer on the 'a' of 4 (1 step, last group). Bar 7 opens the chord to a major stack on Eb (1 step). Bar 8 moves to a dominant stack on Bb7 and answers on beat 3 and the 'a' of 4 (3 steps), so the choir lifts into the chorus.

```pattern
style: traditional-gospel
card: Gospel/Voices/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
progression: | Ab | Bb | Eb | Cm7 | Fm7 | Bb7 | Eb | Bb7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..82
voices[cluster]: | R+5+8+9 ~ ~ ~' . . 5+8+9 .' R+5+8+9 ~ ~ ~' . . 5+8+9 . | R+5+8+9 ~ ~ ~' . . 5+8+9 .' R+5+8+9 ~ ~ ~' . . 5+8+9 . | R+5+8+9 ~ ~ ~' . . 5+8+9 .' R+3+5+8 ~ ~ ~' . . 3+6+9 . | R+5+8+9 ~ ~ ~' . . 5+8+9 .' R+5+8+9 ~ ~ ~' . . 5+8+9 R+b3+5 | R+5+8+9 ~ ~ ~' . . 5+8+9 .' R+5+8+9 ~ ~ ~' . . 5+8+9 . | R+5+8+9 ~ ~ ~' . . 5+8+9 .' R+5+8+9 ~ ~ ~' . . 5+8+9 . | R+5+8+9 ~ ~ ~' . . 5+8+9 .' R+3+5+8 ~ ~ ~' . . 5+8+9 . | R+5+b7+8 ~ ~ ~' . . 5+8+9 .' 3+5+8 ~ ~ ~' . . 5+8+9 5+8+9 |
voicesVel      : | 6 . . .' . . 4 .' 6 . . .' . . 4 . | 6 . . .' . . 4 .' 6 . . .' . . 4 . | 6 . . .' . . 4 .' 6 . . .' . . 4 . | 6 . . .' . . 4 .' 6 . . .' . . 4 4 | 6 . . .' . . 4 .' 6 . . .' . . 4 . | 6 . . .' . . 4 .' 6 . . .' . . 4 . | 6 . . .' . . 4 .' 6 . . .' . . 4 . | 6 . . .' . . 4 .' 5 . . .' . . 4 4 |```
Chorus8 over | Ab | Bb | Eb | Cm7 | Fm7 | Bb7 | Eb | Bb7 |. The choir moves to rhythmic 'ooh' answers and gains 2 levels of velocity. Bars 1, 2, 5 and 6 are identical. Bar 3 opens the beat-3 chord to a major stack on Eb and lifts the answer (2 steps). Bar 4 closes with a minor stack on Cm7 (1 step). Bar 7 opens the major stack (1 step). Bar 8 moves to the dominant stack and answers on beat 3 and the 'a' of 4 (3 steps).

```pattern
style: quartet
card: Gospel/Voices/quartet
genre: Gospel
subgenre: quartet
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-112
register: MIDI 40..82
voices[triad]  : | . . . .' . . R+5+8 ~' . . . .' . . R+5+8 ~ |
voicesVel      : | . . . .' . . 5 .' . . . .' . . 4 . |
```
Three backing voices answer with a short 'yeah' triad on the 'and' of 2 and the 'and' of 4, each held for an 8th; the downbeats belong to the lead voice.

```pattern
style: quartet
card: Gospel/Voices/quartet
genre: Gospel
subgenre: quartet
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-112
register: MIDI 40..82
voices[triad]  : | . . . .' . . 3+5+8 ~' . . . .' . . 4+6+8 ~ |
voicesVel      : | . . . .' . . 5 .' . . . .' . . 4 . |
```
Varies verseCell1 in 2 steps: the first answer adds the third and the second moves to a fourth-and-sixth stack, the close-harmony turnaround the group uses at a tag.

```pattern
style: quartet
card: Gospel/Voices/quartet
genre: Gospel
subgenre: quartet
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-112
register: MIDI 40..82
voices[triad]  : | . . . .' . . R+5+8 ~' 3+5+8 ~ ~ ~' 4+6+8 ~ ~ ~ |
voicesVel      : | . . . .' . . 5 .' 4 . . .' 4 . . . |
```
Keeps the beat-2 answer, then moves beat 3 to a third-and-fifth stack and beat 4 to a fourth-and-sixth stack, holding the last chord into the group's final line.

```pattern
style: contemporary-gospel
card: Gospel/Voices/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 40..82
voices[cluster]: | R+5+8+9 ~ ~ ~' . . 5+8+9+11 .' R+5+8+9 ~ ~ ~' . . 5+8+9+11 . |
voicesVel      : | 6 . . .' . . 4 .' 6 . . .' . . 4 . |
```
Praise-team stack: a four-note 'ooh' chord on beat 1 held through the beat, a short 5-8-9-11 answer on the 'and' of 2, the chord again on beat 3 and the answer on the 'and' of 4.

```pattern
style: contemporary-gospel
card: Gospel/Voices/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 40..82
voices[cluster]: | R+5+8+9 ~ ~ ~' . . 6+9+8+3 .' R+5+8+9 ~ ~ ~' . . 3+5+8+9 . |
voicesVel      : | 6 . . .' . . 4 .' 6 . . .' . . 4 . |
```
Varies verseCell1 in 2 steps: the first answer opens to a 6-9-3 stack and the second thins to a 3-5-9 stack, so the team answers the vocal with two colours.

```pattern
style: contemporary-gospel
card: Gospel/Voices/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 40..82
voices[cluster]: | R+5+8+9 ~ ~ ~' 3+5+8+9 ~ ~ ~' 4+6+8+9 ~ ~ ~' ~ ~ ~ ~ |
voicesVel      : | 6 . . .' 4 . . .' 4 . . .' . . . . |
```
Keeps the beat-1 chord, moves beat 2 to a 3-5-8-9 stack and beat 3 to a 4-6-8-9 stack, holding the last chord through the chorus entry.

```pattern
style: praise-break
card: Gospel/Voices/praise-break
genre: Gospel
subgenre: praise-break
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-156
register: MIDI 40..82
voices[cluster]: | R+5+8+9 . 5+8+9 .' . . . .' R+5+8+9 . 5+8+9 .' . . 4+6+8 . |
voicesVel      : | 8 . 6 .' . . . .' 8 . 6 .' . . 7 . |
```
Choir shout: short chords on 1, the 'and' of 1, 3 and the 'and' of 3, with a 4-6-8 answer on the 'a' of 4; every chord is cut together and the consonants do the accent.

```pattern
style: praise-break
card: Gospel/Voices/praise-break
genre: Gospel
subgenre: praise-break
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-152
register: MIDI 40..82
voices[cluster]: | R+5+8+9 . 3+5+8 .' . . . .' R+5+8+9 . 5+8+9 .' . . 4+6+8 5+8+9 |
voicesVel      : | 8 . 6 .' . . . .' 8 . 6 .' . . 7 6 |
```
Varies verseCell1 in 2 steps: the 'and' of 1 adds the third and the 'a' of 4 answers with a fifth-octave-ninth stack, the cue for the band to repeat.

```pattern
style: praise-break
card: Gospel/Voices/praise-break
genre: Gospel
subgenre: praise-break
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-156
register: MIDI 40..82
voices[cluster]: | R+5+8+9 . . 5+8+9' . . . .' 3+5+8 . 4+6+8 .' 5+8+9 . 6+9+8 . |
voicesVel      : | 8 . . 6' . . . .' 6 . 6 .' 5 . 5 . |
```
Keeps the first two beats, then climbs beat 3 with third-and-fifth and fourth-and-sixth chords and beat 4 with fifth-octave-ninth and sixth-ninth stacks into the next shout.

```pattern
style: gospel-shuffle
card: Gospel/Voices/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: verseCell1
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 84-112
register: MIDI 40..82
voices[triad]  : | R+5+8 ~ ~' ~ ~ ~' 5+8+9 ~ ~' ~ ~ ~ |
voicesVel      : | 4 . .' . . .' 3 . .' . . . |
```
12/8 choir pad: a triad on beat 1 held through the first half of the bar and a second triad on beat 3 held through the second half, with no attack on the third triplet.

```pattern
style: gospel-shuffle
card: Gospel/Voices/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: verseCell2
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 84-112
register: MIDI 40..82
voices[triad]  : | R+5+8 ~ 3+5+8' ~ ~ ~' 6+9+8 ~ ~' ~ ~ ~ |
voicesVel      : | 4 . 3' . . .' 3 . .' . . . |
```
Varies verseCell1 in 2 steps: the first chord adds the third on the third triplet and the second opens to a sixth-ninth stack on the beat, so the choir floats across the bar line.

```pattern
style: gospel-shuffle
card: Gospel/Voices/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: turnaround
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 84-112
register: MIDI 40..82
voices[triad]  : | R+5+8 ~ ~' 3+5+8 ~ ~' 4+6+8 ~ ~' 5+8+9 ~ ~ |
voicesVel      : | 4 . .' 3 . .' 3 . .' 3 . . |
```
Keeps the beat-1 triad, moves beat 2 to a third-and-fifth stack, beat 3 to a fourth-and-sixth stack and beat 4 to a fifth-octave-ninth stack, holding into the chorus.

```pattern
style: worship
card: Gospel/Voices/worship
genre: Gospel
subgenre: worship
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-72
register: MIDI 40..82
voices[unison+12]: | R+8 ~ ~ ~' ~ ~ ~ ~' ~ ~ ~ ~' ~ ~ ~ ~ |
voicesVel      : | 3 . . .' . . . .' . . . .' . . . . |
```
Two-part vocal team sings one octave on beat 1 and holds it for the whole bar; the sound opens with breath, not with a new attack, and stays under the congregation.

```pattern
style: worship
card: Gospel/Voices/worship
genre: Gospel
subgenre: worship
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-72
register: MIDI 40..82
voices[unison+12]: | R+8 ~ ~ ~' ~ ~ ~ ~' 5+8 ~ ~ ~' ~ ~ ~ ~ |
voicesVel      : | 3 . . .' . . . .' 3 . . .' . . . . |
```
Varies verseCell1 in 1 step: the second half moves to a fifth-and-octave on beat 3 and holds to the bar line, so the part changes colour without a crescendo.

```pattern
style: worship
card: Gospel/Voices/worship
genre: Gospel
subgenre: worship
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-72
register: MIDI 40..82
voices[unison+12]: | R+8 ~ ~ ~' ~ ~ ~ ~' 5+8 ~ ~ ~' 6+8 ~ ~ ~ |
voicesVel      : | 3 . . .' . . . .' 3 . . .' 3 . . . |
```
Holds the octave through beat 2, moves beat 3 to a fifth-and-octave and beat 4 to a sixth-and-octave, holding the last interval into the bridge.
