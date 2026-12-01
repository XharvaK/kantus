# South-Asian / Keys: Pattern Figures

Structure-only idiomatic keyboard figures for all six South-Asian styles. Keys here covers the harmonium, the tumbi-like plucked comp, and the piano or Rhodes that stands in for them. The voice is stated on each card. Real timing and velocity feel come from recorded performances (see `_datasets/`).

## 1. bhangra

```pattern
style: bhangra
card: South-Asian/Keys/bhangra
genre: South-Asian
subgenre: bhangra
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 142-165
register: MIDI 40..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . R+3+5 ~ ' R+3+5 ~ . . ' . . R+3+5 . |
keysRHVel     : | 6 . . . ' . . 6 . ' 5 . . . ' . . 6 . |
```
Harmonium comp over a tumbi-style drone: left-hand open fifth on 1 and 3, right-hand triads on the chaal at 1, the 'and' of 2, 3 and the 'and' of 4.

```pattern
style: bhangra
card: South-Asian/Keys/bhangra
genre: South-Asian
subgenre: bhangra
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 142-165
register: MIDI 40..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . R+3+5 ~ ' R+3+5 ~ . R+3+5 ' . . R+3+5 . |
keysRHVel     : | 6 . . . ' . . 6 . ' 5 . . 6 ' . . 6 . |
```
Varies verseCell1 in 1 step: adds a right-hand chord on the 'a' of 3, the push before the next bar.

```pattern
style: bhangra
card: South-Asian/Keys/bhangra
genre: South-Asian
subgenre: bhangra
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 142-165
register: MIDI 40..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' 6 . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . R+3+5 ~ ' 3+5+8 ~ . . ' . R+3+5 3+5+8 . |
keysRHVel     : | 6 . . . ' . . 6 . ' 6 . . . ' . 6 6 . |
```
Holds the chaal through beats 1 and 2, then turns with a first-inversion triad and a push in beats 3 and 4.

```pattern
style: bhangra
card: South-Asian/Keys/bhangra
genre: South-Asian
subgenre: bhangra
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-162
progression: | Dm | Dm | Bb | C | Dm | Dm | Gm | A7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . R+3+5 ~ ' R+3+5 ~ . . ' . . R+3+5 . | R+3+5 ~ . . ' . . R+3+5 ~ ' R+3+5 ~ . . ' . . R+3+5 . | R+3+5 ~ . . ' . . R+3+5 ~ ' R+3+5 ~ . R+3+5 ' . 3+5+8 R+3+5 . | R+3+5 ~ . . ' . . R+3+5 ~ ' R+3+5 ~ . . ' 3+5+8 5+8+9 3+5+8 . | R+3+5 ~ . . ' . . R+3+5 ~ ' R+3+5 ~ . . ' . . R+3+5 . | R+3+5 ~ . . ' . . R+3+5 ~ ' R+3+5 ~ . . ' . . R+3+5 . | R+3+5 ~ . . ' . . R+3+5 ~ ' R+3+5 ~ . 3+5+8 ' . 3+5+8 R+3+5 . | R+3+5 ~ . . ' . . R+3+5 ~ ' 3+5+8 ~ 3+5+8 . ' 5+8+9 3+5+9 R+3+5 3+5+8 |
keysRHVel     : | 6 . . . ' . . 6 . ' 5 . . . ' . . 6 . | 6 . . . ' . . 6 . ' 5 . . . ' . . 6 . | 6 . . . ' . . 6 . ' 5 . . 6 ' . 6 6 . | 6 . . . ' . . 6 . ' 5 . . . ' 6 7 6 . | 6 . . . ' . . 6 . ' 5 . . . ' . . 6 . | 6 . . . ' . . 6 . ' 5 . . . ' . . 6 . | 6 . . . ' . . 6 . ' 5 . . 6 ' . 6 6 . | 6 . . . ' . . 6 . ' 7 . 6 . ' 7 7 6 7 |```
Bars 1, 2, 5 and 6 anchor the chaal; bar 3 adds a push on the 'a' of 3 and a first-inversion colour on the 'e' of 4 (2 steps); bar 4 climbs 3-5-8 through the last group; bar 7 adds the same push and an inversion answer on the 'e' of 4 (2 steps); bar 8 opens the voicing upward from beat 3 and runs a four-chord fill into the chorus.

```pattern
style: bhangra
card: South-Asian/Keys/bhangra
genre: South-Asian
subgenre: bhangra
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-162
progression: | Bb | C | Dm | Dm | Bb | C | A7 | Dm |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
keysLH[unison+12] : | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel         : | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad]     : | 3+5+8 ~ . . ' . . 3+5+8 ~ ' 3+5+8 ~ . . ' . . 3+5+8 . | 3+5+8 ~ . . ' . . 3+5+8 ~ ' 3+5+8 ~ . . ' . . 3+5+8 . | 3+5+8 ~ . . ' . . 3+5+8 ~ ' 3+5+8 ~ . 3+5+9 ' . 3+5+8 3+5+8 . | 3+5+8 ~ . . ' . . 3+5+8 ~ ' 3+5+8 ~ . . ' 3+5+9 5+8+9 5+8+9 3+5+8 | 3+5+8 ~ . . ' . . 3+5+8 ~ ' 3+5+8 ~ . . ' . . 3+5+8 . | 3+5+8 ~ . . ' . . 3+5+8 ~ ' 3+5+8 ~ . . ' . . 3+5+8 . | 3+5+8 ~ . . ' . . 3+5+8 ~ ' 3+5+8 ~ . 3+5+9 ' . 3+5+8 3+5+8 . | 3+5+8 ~ . . ' . . 3+5+8 ~ ' 3+5+8 ~ 5+8+9 . ' 3+5+9 5+8+9 3+5+9 5+8+9 |
keysRHVel         : | 8 . . . ' . . 7 . ' 8 . . . ' . . 8 . | 8 . . . ' . . 7 . ' 8 . . . ' . . 8 . | 8 . . . ' . . 7 . ' 8 . . 7 ' . 7 8 . | 8 . . . ' . . 7 . ' 8 . . . ' 7 7 7 8 | 8 . . . ' . . 7 . ' 8 . . . ' . . 8 . | 8 . . . ' . . 7 . ' 8 . . . ' . . 8 . | 8 . . . ' . . 7 . ' 8 . . 7 ' . 7 8 . | 8 . . . ' . . 7 . ' 8 . 7 . ' 8 8 8 9 |```
Chorus8 lifts over verse8 with an octave left hand, higher right-hand inversions and louder velocities; bar 3 adds an inversion push on the 'a' of 3 and an answer on the 'e' of 4 (2 steps); bar 4 runs 3-5-9 and 5-8-9 through the last group; bar 7 repeats the push and answer; bar 8 climbs through the top inversions into the next section.

## 2. bollywood-pop

```pattern
style: bollywood-pop
card: South-Asian/Keys/bollywood-pop
genre: South-Asian
subgenre: bollywood-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-122
register: MIDI 40..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . R+3+5 ~ ' . . R+3+5 ~ ' R+3+5 ~ . . |
keysRHVel     : | 6 . . . ' . . 6 . ' . . 6 . ' 5 . . . |
```
Film-pop harmonium or piano comp: left-hand open fifth on 1 and 3; right-hand triads on 1, the 'and' of 2, the 'and' of 3 and 4, answering the dholak.

```pattern
style: bollywood-pop
card: South-Asian/Keys/bollywood-pop
genre: South-Asian
subgenre: bollywood-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-122
register: MIDI 40..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . R+3+5 ~ ' . . R+3+5 ~ ' 3+5+8 ~ R+3+5 . |
keysRHVel     : | 6 . . . ' . . 6 . ' . . 6 . ' 6 . 5 . |
```
Varies verseCell1 in 2 steps: the beat-4 chord becomes a first inversion and a chord lands on the 'and' of 4, a small lift into the next bar.

```pattern
style: bollywood-pop
card: South-Asian/Keys/bollywood-pop
genre: South-Asian
subgenre: bollywood-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-122
register: MIDI 40..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' 6 . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . R+3+5 ~ ' 3+5+8 ~ . . ' . R+3+5 3+5+8 . |
keysRHVel     : | 6 . . . ' . . 6 . ' 6 . . . ' . 6 6 . |
```
Holds the comp through beats 1 and 2, then turns with an inversion and a push across beats 3 and 4.

## 3. filmi-classic

```pattern
style: filmi-classic
card: South-Asian/Keys/filmi-classic
genre: South-Asian
subgenre: filmi-classic
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 36..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[mono]  : | R ~ . . ' . . b3 ~ ' 5 ~ . . ' . b3 R . |
keysRHVel     : | 6 . . . ' . . 5 . ' 6 . . . ' . 5 6 . |
```
Harmonium two-part texture: left-hand open fifth as the drone, right-hand single-note melody that doubles the voice, with a turn to the flat third.

```pattern
style: filmi-classic
card: South-Asian/Keys/filmi-classic
genre: South-Asian
subgenre: filmi-classic
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 36..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[mono]  : | R ~ . . ' . . b3 ~ ' 5 ~ . . ' . 4 b3 . |
keysRHVel     : | 6 . . . ' . . 5 . ' 6 . . . ' . 5 5 . |
```
Varies verseCell1 in 2 steps: the phrase turns through the fourth and settles on the flat third instead of returning to the root.

```pattern
style: filmi-classic
card: South-Asian/Keys/filmi-classic
genre: South-Asian
subgenre: filmi-classic
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 36..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' 6 . . . |
keysRH[mono]  : | R ~ . . ' . . b3 ~ ' 5 ~ . . ' . 2 R ~ |
keysRHVel     : | 6 . . . ' . . 5 . ' 6 . . . ' . 5 6 . |
```
Holds the two-part texture through beats 1 and 2, then turns through the second degree back to the root across beats 3 and 4.

## 4. qawwali

```pattern
style: qawwali
card: South-Asian/Keys/qawwali
genre: South-Asian
subgenre: qawwali
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-120
register: MIDI 36..79
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ R+5 ~ ' ~ ~ ~ ~ |
keysLHVel     : | 5 . . . ' . . . . ' . . 4 . ' . . . . |
keysRH[mono]  : | R ~ ~ ~ ' . b3 ~ ~ ' 5 ~ ~ ~ ' . b3 R . |
keysRHVel     : | 5 . . . ' . 4 . . ' 5 . . . ' . 4 4 . |
```
Harmonium frame: left-hand open fifth as the drone with a bellows re-attack at the 'and' of 3; right hand shadows the voice in long notes, answering at the end of the phrase.

```pattern
style: qawwali
card: South-Asian/Keys/qawwali
genre: South-Asian
subgenre: qawwali
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-120
register: MIDI 36..79
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ R+5 ~ ' ~ ~ ~ ~ |
keysLHVel     : | 5 . . . ' . . . . ' . . 4 . ' . . . . |
keysRH[mono]  : | R ~ ~ ~ ' . b3 ~ ~ ' 5 ~ ~ ~ ' . 4 b3 . |
keysRHVel     : | 5 . . . ' . 4 . . ' 5 . . . ' . 4 4 . |
```
Varies verseCell1 in 2 steps: the answer turns through the fourth and settles on the flat third, the harmonium's usual reply when the voice holds the tonic.

```pattern
style: qawwali
card: South-Asian/Keys/qawwali
genre: South-Asian
subgenre: qawwali
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-120
register: MIDI 36..79
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ R+5 ~ ' R+5 ~ ~ ~ |
keysLHVel     : | 5 . . . ' . . . . ' . . 4 . ' 5 . . . |
keysRH[mono]  : | R ~ ~ ~ ' . b3 ~ ~ ' 5 ~ ~ ~ ' 2 R ~ ~ |
keysRHVel     : | 5 . . . ' . 4 . . ' 5 . . . ' 4 5 . . |
```
Holds the frame through beats 1 and 2, then turns through the second degree to the root and lets the drone ring across beats 3 and 4.

## 5. indian-fusion

```pattern
style: indian-fusion
card: South-Asian/Keys/indian-fusion
genre: South-Asian
subgenre: indian-fusion
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-114
register: MIDI 40..88
keysLH[shell]   : | R+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[cluster] : | R+4+b7+9 ~ . . ' . . 3+5+9 . ' R+4+b7+9 ~ . . ' . . 5+8+9 . |
keysRHVel       : | 7 . . . ' . . 6 . ' 7 . . . ' . . 6 . |
```
Rhodes or piano in quartal voicings: a two-note shell with the flat seventh in the left hand and a four-note quartal stack in the right, answering on the offbeats. No thirds in the voicing.

```pattern
style: indian-fusion
card: South-Asian/Keys/indian-fusion
genre: South-Asian
subgenre: indian-fusion
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-114
register: MIDI 40..88
keysLH[shell]   : | R+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[cluster] : | R+4+b7+9 ~ . . ' . . 4+7+9 . ' R+4+b7+9 ~ . R+4+b7+9 ' . . 5+8+9 . |
keysRHVel       : | 7 . . . ' . . 6 . ' 7 . . 6 ' . . 6 . |
```
Varies verseCell1 in 2 steps: the offbeat answer moves up a step and a second quartal stack lands on the 'a' of 3.

```pattern
style: indian-fusion
card: South-Asian/Keys/indian-fusion
genre: South-Asian
subgenre: indian-fusion
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-114
register: MIDI 40..88
keysLH[shell]   : | R+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7 ~ ~ ~ ' R+b7 ~ ~ ~ |
keysLHVel       : | 7 . . . ' . . . . ' 6 . . . ' 6 . . . |
keysRH[cluster] : | R+4+b7+9 ~ . . ' . . 3+5+9 . ' 5+8+9 ~ . . ' . 4+b7+9 R+4+b7+9 . |
keysRHVel       : | 7 . . . ' . . 6 . ' 6 . . . ' . 6 7 . |
```
Holds the vamp through beats 1 and 2, then climbs through quartal stacks across beats 3 and 4 and lands on the home voicing.

## 6. desi-hip-hop

```pattern
style: desi-hip-hop
card: South-Asian/Keys/desi-hip-hop
genre: South-Asian
subgenre: desi-hip-hop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 86-94
register: MIDI 36..84
keysLH[shell] : | R+b3 ~ ~ ~ ' ~ ~ ~ ~ ' R+b3 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | R+b3+5 ~ . . ' . . . . ' R+b3+5 ~ . . ' . . . . |
keysRHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
Dark two-bar loop: a left-hand root and flat third as the shell, a minor triad stab on 1 and 3 only. The rest is left to the vocal and the sample.

```pattern
style: desi-hip-hop
card: South-Asian/Keys/desi-hip-hop
genre: South-Asian
subgenre: desi-hip-hop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 86-94
register: MIDI 36..84
keysLH[shell] : | R+b3 ~ ~ ~ ' ~ ~ ~ ~ ' R+b3 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | R+b3+5 ~ . . ' . . R+b3+5 . ' R+b3+5 ~ . . ' . . R+b3+5 . |
keysRHVel     : | 6 . . . ' . . 5 . ' 5 . . . ' . . 6 . |
```
Varies verseCell1 in 2 steps: adds stabs on the 'and' of 2 and the 'and' of 4, the hook figure.

```pattern
style: desi-hip-hop
card: South-Asian/Keys/desi-hip-hop
genre: South-Asian
subgenre: desi-hip-hop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 86-94
register: MIDI 36..84
keysLH[shell] : | R+b3 ~ ~ ~ ' ~ ~ ~ ~ ' R+b3 ~ ~ ~ ' R+b3 ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' 6 . . . |
keysRH[triad] : | R+b3+5 ~ . . ' . . R+b3+5 . ' R+b3+5 ~ . . ' . 3+5+8 R+b3+5 . |
keysRHVel     : | 6 . . . ' . . 5 . ' 5 . . . ' . 5 6 . |
```
Holds the loop through beats 1 and 2, then turns with a first-inversion stab and a push across beats 3 and 4, the pre-hook move.
