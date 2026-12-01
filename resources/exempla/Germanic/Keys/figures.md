# Germanic / Keys: Pattern Figures

Structure-only idiomatic keyboard figures for the five Germanic styles. Real timing and velocity curves are measured separately from real-player recordings (see `_datasets/`; no dataset covers Germanic yet). Voice is stated in each section: piano accordion, piano, or a brass-band block-chord reduction.

```pattern
style: waltz
card: Germanic/Keys/waltz
genre: Germanic
subgenre: waltz
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 138-168
register: MIDI 40..79
keysLH[mono]    : | R ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ ~ ~ |
keysLHVel       : | 7 . . . ' 5 . . . ' 5 . . . |
keysRH[triad]   : | . . . . ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ |
keysRHVel       : | . . . . ' 6 . . . ' 5 . . . |
```
Waltz comp for piano or piano accordion: left hand plays the root on beat 1 and the fifth on beats 2 and 3, right hand plays the triad on beats 2 and 3. The left hand is the bass button side and the right hand is the chord side, so the written split is a keyboard reduction of the accordion's oom-pah-pah.

```pattern
style: waltz
card: Germanic/Keys/waltz
genre: Germanic
subgenre: waltz
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 138-168
register: MIDI 40..79
keysLH[mono]    : | R ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ ~ ~ |
keysLHVel       : | 7 . . . ' 5 . . . ' 5 . . . |
keysRH[triad]   : | . . . . ' R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ |
keysRHVel       : | . . . . ' 6 . . . ' 5 . . . |
```
Varies verseCell1 in 1 step: the beat-3 chord turns to the first inversion, which lifts the top voice without changing the left hand.

```pattern
style: waltz
card: Germanic/Keys/waltz
genre: Germanic
subgenre: waltz
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 138-168
register: MIDI 40..79
keysLH[mono]    : | R ~ ~ ~ ' 5 ~ ~ ~ ' 6 ~ A ~ |
keysLHVel       : | 7 . . . ' 6 . . . ' 5 . 6 . |
keysRH[triad]   : | . . . . ' R+3+5 ~ ~ ~ ' 3+5+8 ~ 5+8+9 ~ |
keysRHVel       : | . . . . ' 6 . . . ' 5 . 6 . |
```
Keeps the root on beat 1, then turns in beats 2 and 3 with a fifth, a sixth and a chromatic approach in the left hand and two rising triads in the right.

```pattern
style: waltz
card: Germanic/Keys/waltz
genre: Germanic
subgenre: waltz
part: verse8
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 138-158
progression: | G | C | D | G | Em | C | D | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..79
keysLH[mono]    : | R ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ ~ ~ | R ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ ~ ~ | R ~ ~ ~ ' 5 ~ ~ ~ ' 6 ~ ~ ~ | R ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ A ~ | R ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ ~ ~ | R ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ ~ ~ | R ~ ~ ~ ' 5 ~ ~ ~ ' 6 ~ ~ ~ | R ~ ~ ~ ' 5 ~ 6 ~ ' b7 ~ A ~ |
keysLHVel       : | 7 . . . ' 5 . . . ' 5 . . . | 7 . . . ' 5 . . . ' 5 . . . | 7 . . . ' 5 . . . ' 5 . . . | 7 . . . ' 5 . . . ' 5 . 6 . | 7 . . . ' 5 . . . ' 5 . . . | 7 . . . ' 5 . . . ' 5 . . . | 7 . . . ' 5 . . . ' 5 . . . | 7 . . . ' 5 . 5 . ' 5 . 6 . |
keysRH[triad]   : | . . . . ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ | . . . . ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ | . . . . ' R+3+5 ~ ~ ~ ' R+3+5 ~ R+3+5 ~ | . . . . ' R+3+5 ~ ~ ~ ' R+3+5 ~ 5+8+9 ~ | . . . . ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ | . . . . ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ | . . . . ' R+3+5 ~ ~ ~ ' 3+5+8 ~ R+3+5 ~ | . . . . ' R+3+5 ~ 3+5+8 ~ ' 5+8+9 ~ R+3+5 ~ |
keysRHVel       : | . . . . ' 6 . . . ' 5 . . . | . . . . ' 6 . . . ' 5 . . . | . . . . ' 6 . . . ' 5 . 5 . | . . . . ' 6 . . . ' 5 . 6 . | . . . . ' 6 . . . ' 5 . . . | . . . . ' 6 . . . ' 5 . . . | . . . . ' 6 . . . ' 5 . 5 . | . . . . ' 6 . 5 . ' 5 . 6 . |```
Bars 1, 2, 5 and 6 hold the oom-pah-pah; bar 3 moves the left hand to the sixth and adds a right-hand chord on the 'and' of 3 (2 steps); bar 4 puts a chromatic approach and an add9 chord in its last beat (1 step); bar 7 repeats the sixth and the added chord (2 steps); bar 8 walks 6, b7, A in the left hand under three rising triads (3 steps).

```pattern
style: waltz
card: Germanic/Keys/waltz
genre: Germanic
subgenre: waltz
part: chorus8
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 140-160
progression: | C | G | D | Em | C | G | D | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..84
keysLH[open5]   : | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ R+5 ~ | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ | R+5 ~ ~ ~ ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ |
keysLHVel       : | 7 . . . ' 6 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 6 . 6 . | 7 . . . ' 6 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 6 . . . | 7 . . . ' 6 . 6 . ' 6 . 6 . |
keysRH[triad]   : | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ R+3+5 ~ ' R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ R+3+5 5+8+9 | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ 3+5+8 ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ 3+5+8 ~ ' 5+8+9 ~ R+3+5 5+8+9 |
keysRHVel       : | 7 . . . ' 6 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 6 . . . | 7 . 6 . ' 6 . . . ' 5 . . . | 7 . . . ' 6 . . . ' 6 . 6 6 | 7 . . . ' 6 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 6 . . . | 7 . . . ' 6 . 5 . ' 6 . . . | 7 . . . ' 6 . 5 . ' 6 . 6 6 |```
Chorus8 lifts over verse8 with open-fifth left hand on every beat, triads on every beat, wider register and harder velocities; bar 3 adds a right-hand push on the 'and' of 1 and turns the beat-3 chord (2 steps); bar 4 adds a right-hand and left-hand push in its last beat (2 steps); bar 7 adds a first-inversion chord on the 'and' of 2 (1 step); bar 8 runs four chord changes through beats 2 and 3 (4 steps).

```pattern
style: landler
card: Germanic/Keys/landler
genre: Germanic
subgenre: landler
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 76-104
register: MIDI 40..79
keysLH[mono]    : | R ~ ~ ~ ' 5 . . . ' 6 ~ ~ ~ | R ~ ~ ~ ' 5 . . . ' 6 ~ A ~ |
keysLHVel       : | 7 . . . ' 5 . . . ' 5 . . . | 7 . . . ' 5 . . . ' 5 . 5 . |
keysRH[triad]   : | . . . . ' R+3+5 . . . ' R+3+5 ~ ~ ~ | . . . . ' R+3+5 . . . ' 3+5+8 ~ ~ ~ |
keysRHVel       : | . . . . ' 6 . . . ' 5 . . . | . . . . ' 6 . . . ' 5 . . . |
```
Two-bar Landler comp: left hand root on beat 1 held, a clipped fifth on beat 2, sixth on beat 3; right hand chord on beat 2 (short) and beat 3 (held). The second bar turns beat 3 toward the next phrase. Voice: piano or accordion, with the left hand as the bass side.

```pattern
style: landler
card: Germanic/Keys/landler
genre: Germanic
subgenre: landler
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 76-104
register: MIDI 40..79
keysLH[mono]    : | R ~ ~ ~ ' 5 . . . ' 6 ~ ~ ~ | R ~ ~ ~ ' 5 . . . ' 6 ~ A ~ |
keysLHVel       : | 7 . . . ' 5 . . . ' 5 . . . | 7 . . . ' 5 . . . ' 5 . 5 . |
keysRH[triad]   : | . . . . ' R+3+5 . . . ' 3+5+8 ~ ~ ~ | . . . . ' R+3+5 . . . ' 3+5+8 ~ ~ ~ |
keysRHVel       : | . . . . ' 6 . . . ' 5 . . . | . . . . ' 6 . . . ' 5 . . . |
```
Varies verseCell1 in 1 step: the first bar already takes the first-inversion chord on beat 3, so the answer is stated twice and the phrase closes harder.

```pattern
style: landler
card: Germanic/Keys/landler
genre: Germanic
subgenre: landler
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 76-104
register: MIDI 40..79
keysLH[mono]    : | R ~ ~ ~ ' 5 . . . ' 6 ~ A ~ |
keysLHVel       : | 7 . . . ' 5 . . . ' 5 . 6 . |
keysRH[triad]   : | . . . . ' R+3+5 . . . ' 3+5+8 ~ 5+8+9 ~ |
keysRHVel       : | . . . . ' 6 . . . ' 5 . 6 . |
```
Keeps the root on beat 1 and the short fifth on beat 2, then turns across beat 3 with a sixth, a chromatic approach and two rising triads.

```pattern
style: polka
card: Germanic/Keys/polka
genre: Germanic
subgenre: polka
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-152
register: MIDI 40..79
keysLH[mono]    : | R ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 8 . . . ' . . . . |
keysRH[triad]   : | . . . . ' R+3+5 ~ ~ ~ |
keysRHVel       : | . . . . ' 7 . . . |
```
Polka oom-pah for piano or accordion: left hand holds the root through beat 1, right hand answers with the triad on beat 2. Voice: piano accordion or piano, the left hand standing for the bass buttons and the right for the chord buttons.

```pattern
style: polka
card: Germanic/Keys/polka
genre: Germanic
subgenre: polka
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-152
register: MIDI 40..79
keysLH[mono]    : | R ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 8 . . . ' . . . . |
keysRH[triad]   : | . . . . ' R+3+5 . R+3+5 ~ |
keysRHVel       : | . . . . ' 7 . 5 . |
```
Varies verseCell1 in 1 step: adds a second chord on the 'and' of 2, the small push into the next bar.

```pattern
style: polka
card: Germanic/Keys/polka
genre: Germanic
subgenre: polka
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-152
register: MIDI 40..79
keysLH[mono]    : | R ~ ~ ~ ' 5 ~ 6 A |
keysLHVel       : | 8 . . . ' 6 . 5 6 |
keysRH[triad]   : | . . . . ' 3+5+8 ~ 5+8+9 ~ |
keysRHVel       : | . . . . ' 6 . 5 . |
```
Keeps the root on beat 1, then turns inside beat 2 with 5, 6 and a chromatic approach under two rising triads.

```pattern
style: marsch
card: Germanic/Keys/marsch
genre: Germanic
subgenre: marsch
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-120
register: MIDI 40..79
keysLH[mono]    : | R ~ ~ ~ ' R ~ ~ ~ |
keysLHVel       : | 7 . . . ' 6 . . . |
keysRH[triad]   : | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ |
keysRHVel       : | 7 . . . ' 6 . . . |
```
March comp in brass-band style: left hand root on both beats, right hand a block triad on both beats, even and unsyncopated. Voice: piano or accordion playing the tenor-horn and tuba reduction of a brass band.

```pattern
style: marsch
card: Germanic/Keys/marsch
genre: Germanic
subgenre: marsch
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-120
register: MIDI 40..79
keysLH[mono]    : | R ~ ~ ~ ' 5 ~ ~ ~ |
keysLHVel       : | 7 . . . ' 6 . . . |
keysRH[triad]   : | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ |
keysRHVel       : | 7 . . . ' 6 . . . |
```
Varies verseCell1 in 1 step: the second bass note becomes the fifth, so the pair opens out instead of repeating the root.

```pattern
style: marsch
card: Germanic/Keys/marsch
genre: Germanic
subgenre: marsch
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-120
register: MIDI 40..79
keysLH[mono]    : | R ~ ~ ~ ' 5 ~ b7 A |
keysLHVel       : | 7 . . . ' 6 . 5 6 |
keysRH[triad]   : | R+3+5 ~ ~ ~ ' 3+5+8 ~ 5+8+9 ~ |
keysRHVel       : | 7 . . . ' 6 . 6 . |
```
Keeps the beat-1 block chord, then turns inside beat 2 with a fifth, b7 and a chromatic approach under two rising triads.

```pattern
style: zwiefacher
card: Germanic/Keys/zwiefacher
genre: Germanic
subgenre: zwiefacher
part: verseCell1
meter: 3/4+2/4
grouping: 4+4+4+4+4
grid: 16th
tempo: 116-144
register: MIDI 40..79
keysLH[mono]    : | R ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ ~ ~ ' R ~ ~ ~ ' 5 ~ ~ ~ |
keysLHVel       : | 7 . . . ' 5 . . . ' 5 . . . ' 7 . . . ' 5 . . . |
keysRH[triad]   : | . . . . ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' . . . . ' R+3+5 ~ ~ ~ |
keysRHVel       : | . . . . ' 6 . . . ' 5 . . . ' . . . . ' 7 . . . |
```
One 20-step cycle: the left hand plays the 3/4 oom-pah-pah and the 2/4 oom-pah, the right hand chords on beats 2 and 3 of the 3/4 bar and beat 2 of the 2/4 bar. Voice: piano or piano accordion. Each pattern bar is one 3/4+2/4 pair, and the dance alternates them.

```pattern
style: zwiefacher
card: Germanic/Keys/zwiefacher
genre: Germanic
subgenre: zwiefacher
part: verseCell2
meter: 3/4+2/4
grouping: 4+4+4+4+4
grid: 16th
tempo: 116-144
register: MIDI 40..79
keysLH[mono]    : | R ~ ~ ~ ' 5 ~ ~ ~ ' 6 ~ ~ ~ ' R ~ ~ ~ ' 5 ~ ~ ~ |
keysLHVel       : | 7 . . . ' 5 . . . ' 5 . . . ' 7 . . . ' 5 . . . |
keysRH[triad]   : | . . . . ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' . . . . ' R+3+5 ~ R+3+5 ~ |
keysRHVel       : | . . . . ' 6 . . . ' 5 . . . ' . . . . ' 7 . 5 . |
```
Varies verseCell1 in 2 steps: the 3/4 bar takes a sixth on beat 3 and the 2/4 bar adds a chord on the 'and' of 2. Each pattern bar is one 3/4+2/4 pair, and the dance alternates them.

```pattern
style: zwiefacher
card: Germanic/Keys/zwiefacher
genre: Germanic
subgenre: zwiefacher
part: turnaround
meter: 3/4+2/4
grouping: 4+4+4+4+4
grid: 16th
tempo: 116-144
register: MIDI 40..79
keysLH[mono]    : | R ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ ~ ~ ' R ~ 5 ~ ' 6 ~ A ~ |
keysLHVel       : | 7 . . . ' 5 . . . ' 5 . . . ' 7 . 5 . ' 5 . 6 . |
keysRH[triad]   : | . . . . ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' . . 3+5+8 ~ ' 5+8+9 ~ ~ ~ |
keysRHVel       : | . . . . ' 6 . . . ' 5 . . . ' . . 6 . ' 6 . . . |
```
Keeps the 3/4 oom-pah-pah as the groove, then uses the whole 2/4 bar as the turnaround with a fifth, sixth and chromatic approach in the left hand and two rising triads. Each pattern bar is one 3/4+2/4 pair, and the dance alternates them.
