# Germanic / Horns: Pattern Figures

Structure-only idiomatic brass-section figures for the five Germanic styles. The section is a Bavarian or Bohemian dance-band brass group: trumpet or flugelhorn on top, tenor horn in the middle, trombone on the root; the tuba is the bass player, not part of this folder. Pitched lanes use one token per step, `'` between groups and `|` between bars; every held note is written as `~`, and every attack has a velocity token. Voicings are chord-relative: `[triad]` is a three-note block, and `[cluster]` (in the chorus) is a four-note block. The 3/4 styles run on 12 steps, the 2/4 styles on 8, and the zwiefacher on the combined 20-step 3/4+2/4 cycle.

```pattern
style: waltz
card: Germanic/Horns/waltz
genre: Germanic
subgenre: waltz
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 138-168
register: MIDI 46..79
horns[triad]  : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ |
hornsVel      : | 6 . . . ' . . . . ' 5 . . . |
```
The section enters on beat 1, holds through beat 2, and re-articulates the chord on beat 3 at a lower level; the trombone takes the root and the trumpet the top voice, so the pad sits under the melody and leaves the afterbeat to the accordion. Written over the tonic chord.

```pattern
style: waltz
card: Germanic/Horns/waltz
genre: Germanic
subgenre: waltz
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 138-168
register: MIDI 46..79
horns[triad]  : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ |
hornsVel      : | 6 . . . ' . . . . ' 5 . . . |
```
Varies verseCell1 in one step: the beat-3 chord turns to the first inversion, so the top voice steps up instead of repeating while the trombone keeps the root.

```pattern
style: waltz
card: Germanic/Horns/waltz
genre: Germanic
subgenre: waltz
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 138-168
register: MIDI 46..79
horns[triad]  : | R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ ' R+3+5 ~ ~ ~ |
hornsVel      : | 6 . . . ' 5 . . . ' 6 . . . |
```
Keeps the beat-1 chord as the groove, then turns in beats 2 and 3 with a first-inversion chord and a return to the root; the second tenor horn leads the turn and the trombone holds the pedal.

```pattern
style: waltz
card: Germanic/Horns/waltz
genre: Germanic
subgenre: waltz
part: verse8
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 138-158
progression: | G | C | D | G | Em | C | D | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 46..79
horns[triad]  : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ 3+5+8 ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ ' 3+5+8 ~ R+3+5 ~ | R+3+5 ~ ~ ~ ' 3+5+8 ~ R+3+5 ~ ' 3+5+8 ~ R+3+5 ~ |
hornsVel      : | 6 . . . ' . . . . ' 5 . . . | 6 . . . ' . . . . ' 5 . . . | 6 . . . ' . . . . ' 5 . . . | 6 . . . ' . . . . ' 5 . 5 . | 6 . . . ' . . . . ' 5 . . . | 6 . . . ' . . . . ' 5 . . . | 6 . . . ' 5 . . . ' 6 . 5 . | 6 . . . ' 5 . 5 . ' 6 . 5 . |
```
Bars 1, 2, 5 and 6 are the held pad with the beat-3 re-attack. Bar 3 turns the beat-3 chord to the first inversion (step 9). Bar 4 adds a first inversion inside the last beat, on the 'and' of 3 (step 11). Bar 7 puts the inversion on beat 2 (step 5) and again on beat 3 with a root chord on the 'and' (steps 9 and 11). Bar 8 alternates the inversion and the root through beats 2 and 3 (steps 5, 7, 9 and 11).

```pattern
style: waltz
card: Germanic/Horns/waltz
genre: Germanic
subgenre: waltz
part: chorus8
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 140-160
progression: | C | G | D | Em | C | G | D | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..81
horns[cluster]: | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8+9 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ 3+5+8+9 ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' R+3+5+8 ~ 3+5+8+9 ~ | R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ R+3+5+8 ~ ' 3+5+8+9 ~ R+3+5+8 ~ |
hornsVel      : | 8 . . . ' . . . . ' 7 . . . | 8 . . . ' . . . . ' 7 . . . | 8 . . . ' . . . . ' 7 . . . | 8 . . . ' . . . . ' 7 . 7 . | 8 . . . ' . . . . ' 7 . . . | 8 . . . ' . . . . ' 7 . . . | 8 . . . ' 7 . . . ' 7 . 7 . | 8 . . . ' 8 . 7 . ' 8 . 7 . |
```
The chorus lifts with a four-note voicing (root, third, fifth and octave), a harder attack and a second tenor horn above the trombone. Bars 1, 2, 5 and 6 hold the fuller pad. Bar 3 moves the beat-3 chord to the add9 voicing (step 9). Bar 4 adds the add9 inside the last beat, on the 'and' of 3 (step 11). Bar 7 puts the add9 on beat 2 (step 5) and on the 'and' of 3 (step 11). Bar 8 alternates the add9 and the full chord through beats 2 and 3 (steps 5, 7, 9 and 11), and is louder in every bar than the verse.

```pattern
style: landler
card: Germanic/Horns/landler
genre: Germanic
subgenre: landler
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 76-104
register: MIDI 46..77
horns[triad]  : | R+3+5 ~ ~ ~ ' R+3+5 . . . ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 . . . ' 3+5+8 ~ ~ ~ |
hornsVel      : | 6 . . . ' 4 . . . ' 5 . . . | 6 . . . ' 4 . . . ' 5 . . . |
```
The two-bar phrase. Bar 1: chord on beat 1 held, the same chord clipped to one 16th on beat 2, chord on beat 3 held. Bar 2 repeats the frame and turns the beat-3 chord to the first inversion as the answer. Written over the tonic chord.

```pattern
style: landler
card: Germanic/Horns/landler
genre: Germanic
subgenre: landler
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 76-104
register: MIDI 46..77
horns[triad]  : | R+3+5 ~ ~ ~ ' R+3+5 . . . ' 3+5+8 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 . . . ' 3+5+8 ~ ~ ~ |
hornsVel      : | 6 . . . ' 4 . . . ' 5 . . . | 6 . . . ' 4 . . . ' 5 . . . |
```
Varies verseCell1 in one step: the first bar already takes the first inversion on beat 3 (step 9), so the phrase states the lift in both bars and closes harder.

```pattern
style: landler
card: Germanic/Horns/landler
genre: Germanic
subgenre: landler
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 76-104
register: MIDI 46..77
horns[triad]  : | R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ ' R+3+5 ~ ~ ~ |
hornsVel      : | 6 . . . ' 5 . . . ' 6 . . . |
```
Keeps the beat-1 chord and the clipped beat-2 chord, then turns on beat 3 with a first inversion and a root chord; the clip is a tongue stop, not a softer note.

```pattern
style: polka
card: Germanic/Horns/polka
genre: Germanic
subgenre: polka
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-152
register: MIDI 46..79
horns[triad]  : | . . . . ' R+3+5 . R+3+5 . |
hornsVel      : | . . . . ' 6 . 5 . |
```
Leaves beat 1 to bass and tuba, then answers with a short chord on beat 2 and a lighter one on the 'and' of 2; both are cut after one 16th. Written over the tonic chord.

```pattern
style: polka
card: Germanic/Horns/polka
genre: Germanic
subgenre: polka
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-152
register: MIDI 46..79
horns[triad]  : | . . . . ' R+3+5 . 3+5+8 . |
hornsVel      : | . . . . ' 6 . 5 . |
```
Varies verseCell1 in one step: the second answer on the 'and' of 2 moves to the first inversion, which is the push into the next bar.

```pattern
style: polka
card: Germanic/Horns/polka
genre: Germanic
subgenre: polka
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-152
register: MIDI 46..79
horns[triad]  : | R+3+5 . . . ' 3+5+8 . R+3+5 . |
hornsVel      : | 6 . . . ' 5 . 5 . |
```
States the root chord on beat 1 for once, then turns inside beat 2 with a first inversion and a root chord on the 'and'; the section hands the phrase back to the melody.

```pattern
style: zwiefacher
card: Germanic/Horns/zwiefacher
genre: Germanic
subgenre: zwiefacher
part: verseCell1
meter: 3/4+2/4
grouping: 4+4+4+4+4
grid: 16th
tempo: 116-144
register: MIDI 46..79
horns[triad]  : | . . . . ' R+3+5 . . . ' R+3+5 . . . ' . . . . ' R+3+5 . . . |
hornsVel      : | . . . . ' 5 . . . ' 6 . . . ' . . . . ' 6 . . . |
```
One 20-step cycle, a 3/4 bar and a 2/4 bar. The section stays off both downbeats: short chord on the 3/4 beat 2 and beat 3, short chord on the 2/4 beat 2. Written over the tonic chord.

```pattern
style: zwiefacher
card: Germanic/Horns/zwiefacher
genre: Germanic
subgenre: zwiefacher
part: verseCell2
meter: 3/4+2/4
grouping: 4+4+4+4+4
grid: 16th
tempo: 116-144
register: MIDI 46..79
horns[triad]  : | . . . . ' R+3+5 . . . ' 3+5+8 . . . ' . . . . ' R+3+5 . . . |
hornsVel      : | . . . . ' 5 . . . ' 6 . . . ' . . . . ' 6 . . . |
```
Varies verseCell1 in one step: the 3/4 beat-3 chord turns to the first inversion (step 9 in the cycle), so the second bar of the pair answers the first.

```pattern
style: zwiefacher
card: Germanic/Horns/zwiefacher
genre: Germanic
subgenre: zwiefacher
part: turnaround
meter: 3/4+2/4
grouping: 4+4+4+4+4
grid: 16th
tempo: 116-144
register: MIDI 46..79
horns[triad]  : | . . . . ' R+3+5 . . . ' R+3+5 . . . ' 3+5+8 ~ ~ ~ ' R+3+5 . . . |
hornsVel      : | . . . . ' 5 . . . ' 6 . . . ' 6 . . . ' 5 . . . |
```
Keeps the 3/4 bar as the groove, then uses the whole 2/4 bar as the turnaround: a first-inversion chord held on the 2/4 downbeat (step 13) and a short root chord on its beat 2 (step 17). The pair stays one cycle.

```pattern
style: marsch
card: Germanic/Horns/marsch
genre: Germanic
subgenre: marsch
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-120
register: MIDI 46..79
horns[triad]  : | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ |
hornsVel      : | 7 . . . ' 6 . . . |
```
A block chord on each of the two beats, even weight, no offbeat; the trombone doubles the tuba on the root and the trumpet holds the top voice. Written over the tonic chord.

```pattern
style: marsch
card: Germanic/Horns/marsch
genre: Germanic
subgenre: marsch
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-120
register: MIDI 46..79
horns[triad]  : | R+3+5 ~ R+3+5 ~ ' R+3+5 ~ ~ ~ |
hornsVel      : | 7 . 5 . ' 6 . . . |
```
Varies verseCell1 in one step: the chord is re-attacked on the 'and' of 1 (step 3), the march's small lift; beat 2 stays even.

```pattern
style: marsch
card: Germanic/Horns/marsch
genre: Germanic
subgenre: marsch
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-120
register: MIDI 46..79
horns[triad]  : | R+3+5 ~ ~ ~ ' 3+5+8 ~ R+3+5 ~ |
hornsVel      : | 7 . . . ' 5 . 6 . |
```
Keeps the beat-1 block chord, then turns inside beat 2 with a first inversion on the beat and a root chord on the 'and'; the snare roll takes the decoration above it.
