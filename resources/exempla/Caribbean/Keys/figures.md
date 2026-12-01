# Caribbean / Keys: Pattern Figures

Structure-only idiomatic keyboard figures for all ten Caribbean styles. Real timing and velocity curves are measured separately from real-player performances (see `_datasets/`). The skank sits in the upper-mid register above the bass and below the lead vocal; the bubble sits below it.

## 1. ska

```pattern
style: ska
card: Caribbean/Keys/ska
genre: Caribbean
subgenre: ska
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
register: MIDI 48..79
keysLH[open5] : | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . |
keysLHVel     : | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . |
keysRH[triad] : | . . R+5+8 . ' . . 5+8+R . ' . . R+5+8 . ' . . 5+8+R . |
keysRHVel     : | . . 7 . ' . . 6 . ' . . 7 . ' . . 6 . |
```
Ska anchor: the skank lands on the offbeat 8ths (steps 3, 7, 11 and 15) in both hands, LH as a root-fifth in the low-mid and RH as a three-note root-fifth-octave stack an octave above. Short, dry, and above the bass.

```pattern
style: ska
card: Caribbean/Keys/ska
genre: Caribbean
subgenre: ska
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
register: MIDI 48..79
keysLH[open5] : | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . |
keysLHVel     : | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . |
keysRH[triad] : | . . R+5+8 . ' . . R+5+9 . ' . . 5+8+9 . ' . . 5+8+R . |
keysRHVel     : | . . 7 . ' . . 6 . ' . . 7 . ' . . 6 . |
```
Varies verseCell1 in 2 steps: the second skank gains a 9 and the third moves to a 5-8-9 top, which is the shout the organ adds on the repeat.

```pattern
style: ska
card: Caribbean/Keys/ska
genre: Caribbean
subgenre: ska
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
register: MIDI 48..79
keysLH[open5] : | . . R+5 . ' . . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . |
keysLHVel     : | . . 6 . ' . . 5 . ' 6 . 6 . ' 6 . 7 . |
keysRH[triad] : | . . R+5+8 . ' . . 5+8+R . ' R+5+9 . 5+8+9 . ' R+5+6 . R+5+8 . |
keysRHVel     : | . . 7 . ' . . 6 . ' 7 . 6 . ' 7 . 8 . |
```
Keeps the offbeat skank in beats 1 and 2, then turns around with four stabs on the beats and a 9-6 colour in the last beat before the new section.

```pattern
style: ska
card: Caribbean/Keys/ska
genre: Caribbean
subgenre: ska
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-165
progression: | Am | G | F | E7 | Am | G | F | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..79
keysLH[open5] : | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . | . . R+5 . ' . . R+5 . ' R+5 . 5+R . ' R+5 . R+5 . |
keysLHVel     : | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . | . . 6 . ' . . 5 . ' 6 . 5 . ' 6 . 7 . |
keysRH[triad] : | . . R+5+8 . ' . . 5+8+R . ' . . R+5+8 . ' . . 5+8+R . | . . R+5+8 . ' . . 5+8+R . ' . . R+5+8 . ' . . 5+8+R . | . . R+5+8 . ' . . R+5+9 . ' . . 5+8+9 . ' . . R+5+8 . | . . R+5+8 . ' . . 5+8+R . ' . . R+5+8 . ' R+5+9 . 5+8+9 . | . . R+5+8 . ' . . 5+8+R . ' . . R+5+8 . ' . . 5+8+R . | . . R+5+8 . ' . . 5+8+R . ' . . R+5+8 . ' . . 5+8+R . | . . R+5+8 . ' . . 5+8+R . ' . . R+5+6 . ' . . R+5+8 . | . . R+5+8 . ' R+5+9 . 5+8+9 . ' R+5+6 . 5+8+9 . ' R+5+8 . . . |
keysRHVel     : | . . 7 . ' . . 6 . ' . . 7 . ' . . 6 . | . . 7 . ' . . 6 . ' . . 7 . ' . . 6 . | . . 7 . ' . . 6 . ' . . 7 . ' . . 6 . | . . 7 . ' . . 6 . ' . . 7 . ' 7 . 6 . | . . 7 . ' . . 6 . ' . . 7 . ' . . 6 . | . . 7 . ' . . 6 . ' . . 7 . ' . . 6 . | . . 7 . ' . . 6 . ' . . 7 . ' . . 6 . | . . 7 . ' 7 . 6 . ' 7 . 6 . ' 7 . . . |```
Bars 1, 2, 5 and 6 state the offbeat skank; bar 3 adds a 9 and a 5-8-9 top on two skanks (3 steps); bar 4 fills its last beat with 9-5-8-9; bar 7 takes a 6 and an octave on the last two skanks (2 steps); bar 8 plays a two-beat run across 8-9-6-8 into the chorus.

```pattern
style: ska
card: Caribbean/Keys/ska
genre: Caribbean
subgenre: ska
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-165
progression: | C | Am | F | G | C | Am | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..84
keysLH[open5] : | R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . | R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . | R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . | R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . | R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . | R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . | R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . | R+5 . R+5 . ' R+5 . R+5 . ' R+5 . 5+R . ' R+5 . R+5 . |
keysLHVel     : | 6 . 6 . ' 6 . 6 . ' 6 . 6 . ' 6 . 7 . | 6 . 6 . ' 6 . 6 . ' 6 . 6 . ' 6 . 7 . | 6 . 6 . ' 6 . 6 . ' 6 . 6 . ' 6 . 7 . | 6 . 6 . ' 6 . 6 . ' 6 . 6 . ' 6 . 7 . | 6 . 6 . ' 6 . 6 . ' 6 . 6 . ' 6 . 7 . | 6 . 6 . ' 6 . 6 . ' 6 . 6 . ' 6 . 7 . | 6 . 6 . ' 6 . 6 . ' 6 . 6 . ' 6 . 7 . | 6 . 6 . ' 6 . 6 . ' 6 . 5 . ' 6 . 7 . |
keysRH[triad] : | . . R+5+8 . ' . . R+5+9 . ' . . R+5+8 . ' . . 5+8+9 . | . . R+5+8 . ' . . R+5+9 . ' . . R+5+8 . ' . . 5+8+9 . | . . R+5+8 . ' . . 5+8+9 . ' . . R+5+9 . ' . . 5+8+9 . | . . R+5+8 . ' . . R+5+9 . ' . . R+5+8 . ' R+5+6 . R+5+b7 . | . . R+5+8 . ' . . R+5+9 . ' . . R+5+8 . ' . . 5+8+9 . | . . R+5+8 . ' . . R+5+9 . ' . . R+5+8 . ' . . 5+8+9 . | . . R+5+8 . ' . . R+5+9 . ' . . R+5+9 . ' . . R+5+6 . | . . R+5+8 . ' R+5+9 . R+5+8 . ' 5+8+9 . R+5+6 . ' R+5+b7 . . . |
keysRHVel     : | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . | . . 8 . ' . . 8 . ' . . 8 . ' 8 . 8 . | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . | . . 8 . ' 8 . 8 . ' 8 . 8 . ' 8 . . . |```
Chorus lifts over verse8 with 8th-note left-hand chords on every beat, octave-up right-hand stacks and a fuller last beat; bar 3 moves the second and third skanks to a 5-8-9 and a 9 (2 steps); bar 4 adds 6 and b7 stabs in its last beat; bar 7 moves the third skank to a 9 and the fourth to a 6 (2 steps); bar 8 runs 8-9-8-9-6-b7 into the next section.

## 2. rocksteady

```pattern
style: rocksteady
card: Caribbean/Keys/rocksteady
genre: Caribbean
subgenre: rocksteady
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
register: MIDI 48..79
keysLH[open5] : | . . . . ' R+5 ~ ~ ~ ' . . . . ' R+5 ~ ~ ~ |
keysLHVel     : | . . . . ' 6 . . . ' . . . . ' 6 . . . |
keysRH[triad] : | . . . . ' R+5+9 ~ . . ' . . . . ' 5+8+9 ~ . . |
keysRHVel     : | . . . . ' 6 . . . ' . . . . ' 6 . . . |
```
Rocksteady anchor: the skank sits on beats 2 and 4 (steps 5 and 13) as a warm root-fifth in the left hand with a 9 on top, held for two steps. Nothing on the offbeat 8ths, which is what separates rocksteady from ska.

```pattern
style: rocksteady
card: Caribbean/Keys/rocksteady
genre: Caribbean
subgenre: rocksteady
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
register: MIDI 48..79
keysLH[open5] : | . . . . ' R+5 ~ ~ ~ ' . . . . ' R+5 ~ ~ ~ |
keysLHVel     : | . . . . ' 6 . . . ' . . . . ' 6 . . . |
keysRH[triad] : | . . . . ' R+5+8 ~ . . ' . . . . ' R+5+6 ~ . . |
keysRHVel     : | . . . . ' 6 . . . ' . . . . ' 6 . . . |
```
Varies verseCell1 in 2 steps: the first skank drops the 9 to an octave and the second takes a 6, which is the softer colour the soul sides use.

```pattern
style: rocksteady
card: Caribbean/Keys/rocksteady
genre: Caribbean
subgenre: rocksteady
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
register: MIDI 48..79
keysLH[open5] : | . . . . ' R+5 ~ ~ ~ ' R+5 ~ . . ' R+5 ~ ~ ~ |
keysLHVel     : | . . . . ' 6 . . . ' 6 . . . ' 6 . . . |
keysRH[triad] : | . . . . ' R+5+8 ~ . . ' R+5+9 ~ . . ' R+5+b7 ~ . . |
keysRHVel     : | . . . . ' 6 . . . ' 7 . . . ' 7 . . . |
```
Holds the skank on beats 2 and 4, adds a third stab on beat 3 and lands the last beat on a b7 colour that leans into the next chord.

## 3. reggae-one-drop (Kantus id: `reggaeSkank`)

```pattern
style: reggaeSkank
card: Caribbean/Keys/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 48..79
keysLH[open5] : | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . |
keysLHVel     : | . . 5 . ' . . 4 . ' . . 5 . ' . . 4 . |
keysRH[triad] : | . . . . ' R+5+8 ~ . . ' . . . . ' R+5+8 ~ . . |
keysRHVel     : | . . . . ' 7 . . . ' . . . . ' 7 . . . |
```
One-drop anchor: the right hand plays the skank on beats 2 and 4 in the upper-mid register, short and dry, while the left hand plays the organ bubble on the offbeat 8ths below it. Beat 3 is left to the kick and the bass.

```pattern
style: reggaeSkank
card: Caribbean/Keys/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 48..79
keysLH[open5] : | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . |
keysLHVel     : | . . 5 . ' . . 4 . ' . . 5 . ' . . 4 . |
keysRH[triad] : | . . . . ' R+5+9 ~ . . ' . . . . ' 5+8+9 ~ . . |
keysRHVel     : | . . . . ' 7 . . . ' . . . . ' 7 . . . |
```
Varies verseCell1 in 2 steps: the beat-2 skank gains a 9 and the beat-4 skank moves to a 5-8-9 top, the small lift an organ player adds on the repeat.

```pattern
style: reggaeSkank
card: Caribbean/Keys/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 48..79
keysLH[open5] : | . . R+5 . ' . . R+5 . ' R+5 . 5+R . ' R+5 . 5+R . |
keysLHVel     : | . . 5 . ' . . 4 . ' 5 . 4 . ' 5 . 4 . |
keysRH[triad] : | . . . . ' R+5+8 ~ . . ' R+5+9 . 5+8+9 . ' R+5+b7 ~ . . |
keysRHVel     : | . . . . ' 7 . . . ' 7 . 7 . ' 7 . . . |
```
Keeps the bubble in beats 1 and 2, then answers with two upper stabs and a b7 on the last beat that pulls back to the root.

```pattern
style: reggaeSkank
card: Caribbean/Keys/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-76
progression: | Am | G | F | E7 | Am | G | F | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..79
keysLH[open5] : | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . | . . R+5 . ' R+5 . R+5 . ' 5+R . 5+R . ' R+5 . R+5 . |
keysLHVel     : | . . 5 . ' . . 4 . ' . . 5 . ' . . 4 . | . . 5 . ' . . 4 . ' . . 5 . ' . . 4 . | . . 5 . ' . . 4 . ' . . 5 . ' . . 4 . | . . 5 . ' . . 4 . ' . . 5 . ' . . 4 . | . . 5 . ' . . 4 . ' . . 5 . ' . . 4 . | . . 5 . ' . . 4 . ' . . 5 . ' . . 4 . | . . 5 . ' . . 4 . ' . . 5 . ' . . 4 . | . . 5 . ' 5 . 5 . ' 4 . 4 . ' 5 . 5 . |
keysRH[triad] : | . . . . ' R+5+8 ~ . . ' . . . . ' R+5+8 ~ . . | . . . . ' R+5+8 ~ . . ' . . . . ' R+5+8 ~ . . | . . . . ' R+5+9 ~ . . ' . . . . ' 5+8+9 ~ . . | . . . . ' R+5+8 ~ . . ' . . . . ' R+5+8 ~ R+5+6 . | . . . . ' R+5+8 ~ . . ' . . . . ' R+5+8 ~ . . | . . . . ' R+5+8 ~ . . ' . . . . ' R+5+8 ~ . . | . . . . ' R+5+8 ~ . . ' . . . . ' R+5+9 ~ 5+8+9 . | . . . . ' R+5+9 ~ . . ' R+5+8 . 5+8+9 . ' R+5+b7 ~ . . |
keysRHVel     : | . . . . ' 7 . . . ' . . . . ' 7 . . . | . . . . ' 7 . . . ' . . . . ' 7 . . . | . . . . ' 7 . . . ' . . . . ' 7 . . . | . . . . ' 7 . . . ' . . . . ' 7 . 7 . | . . . . ' 7 . . . ' . . . . ' 7 . . . | . . . . ' 7 . . . ' . . . . ' 7 . . . | . . . . ' 7 . . . ' . . . . ' 7 . 7 . | . . . . ' 8 . . . ' 8 . 7 . ' 8 . . . |```
Bars 1, 2, 5 and 6 hold the bubble below and the skank on 2 and 4 above; bar 3 adds a 9 and a 5-8-9 top on the two skanks (2 steps); bar 4 adds a 6 stab in its last beat; bar 7 moves the beat-4 skank to a 9 and adds a 5-8-9 (2 steps); bar 8 doubles the bubble into 8ths and runs 9-8-5-b7 into the chorus.

```pattern
style: reggaeSkank
card: Caribbean/Keys/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-76
progression: | C | Am | F | G | C | Am | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..84
keysLH[open5] : | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . | . . R+5 . ' R+5 . R+5 . ' 5+R . 5+R . ' R+5 . R+5 . |
keysLHVel     : | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . | . . 6 . ' 6 . 6 . ' 5 . 5 . ' 6 . 6 . |
keysRH[triad] : | . . . . ' R+5+9 ~ . . ' . . . . ' 5+8+9 ~ . . | . . . . ' R+5+9 ~ . . ' . . . . ' 5+8+9 ~ . . | . . . . ' R+5+8 ~ . . ' . . . . ' R+5+9 ~ . . | . . . . ' R+5+9 ~ . . ' . . . . ' 5+8+9 ~ R+5+6 . | . . . . ' R+5+9 ~ . . ' . . . . ' 5+8+9 ~ . . | . . . . ' R+5+9 ~ . . ' . . . . ' 5+8+9 ~ . . | . . . . ' R+5+9 ~ . . ' . . . . ' R+5+6 ~ R+5+8 . | . . . . ' R+5+b7 ~ . . ' 5+8+9 . R+5+8 . ' R+5+b7 ~ . . |
keysRHVel     : | . . . . ' 8 . . . ' . . . . ' 8 . . . | . . . . ' 8 . . . ' . . . . ' 8 . . . | . . . . ' 8 . . . ' . . . . ' 8 . . . | . . . . ' 8 . . . ' . . . . ' 8 . 9 . | . . . . ' 8 . . . ' . . . . ' 8 . . . | . . . . ' 8 . . . ' . . . . ' 8 . . . | . . . . ' 8 . . . ' . . . . ' 8 . 8 . | . . . . ' 8 . . . ' 8 . 8 . ' 9 . . . |```
Chorus lifts over verse8 with a 9 on every skank, a louder bubble and a wider last beat; bar 3 turns the two skanks to an 8 and a 9 (2 steps); bar 4 adds a 6 and a 5-8-9 in the last beat; bar 7 takes a 6 and an 8 (2 steps); bar 8 doubles the bubble and ends on b7 into the next section.

## 4. rockers

```pattern
style: rockers
card: Caribbean/Keys/rockers
genre: Caribbean
subgenre: rockers
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
register: MIDI 48..79
keysLH[open5] : | R+5 . R+5 . ' . . R+5 . ' R+5 . R+5 . ' . . R+5 . |
keysLHVel     : | 6 . 5 . ' . . 5 . ' 6 . 5 . ' . . 5 . |
keysRH[triad] : | . . . . ' R+5+8 ~ . . ' . . . . ' R+5+9 ~ . . |
keysRHVel     : | . . . . ' 7 . . . ' . . . . ' 7 . . . |
```
Rockers anchor: the organ bubble runs on the beat and the 'and' of 1, the 'and' of 2 and beat 3, while the right hand skanks on 2 and 4 with an octave then a 9. Denser than a one-drop, and the top note pushes.

```pattern
style: rockers
card: Caribbean/Keys/rockers
genre: Caribbean
subgenre: rockers
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
register: MIDI 48..79
keysLH[open5] : | R+5 . R+5 . ' . . R+5 . ' 5+R . R+5 . ' . . R+5 . |
keysLHVel     : | 6 . 5 . ' . . 5 . ' 5 . 5 . ' . . 5 . |
keysRH[triad] : | . . . . ' R+5+8 ~ . . ' . . . . ' R+5+6 ~ . . |
keysRHVel     : | . . . . ' 7 . . . ' . . . . ' 7 . . . |
```
Varies verseCell1 in 2 steps: the left hand turns the third bubble over to a 5-R and the beat-4 skank takes a 6.

```pattern
style: rockers
card: Caribbean/Keys/rockers
genre: Caribbean
subgenre: rockers
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
register: MIDI 48..79
keysLH[open5] : | R+5 . R+5 . ' . . R+5 . ' R+5 . 5+R . ' R+5 . 5+R . |
keysLHVel     : | 6 . 5 . ' . . 5 . ' 6 . 5 . ' 6 . 5 . |
keysRH[triad] : | . . . . ' R+5+8 ~ . . ' R+5+9 . 5+8+9 . ' R+5+b7 ~ . . |
keysRHVel     : | . . . . ' 7 . . . ' 7 . 7 . ' 7 . . . |
```
Keeps the bubble in beats 1 and 2, then adds two upper stabs and a b7 in the last beat to turn the phrase.

## 5. steppers

```pattern
style: steppers
card: Caribbean/Keys/steppers
genre: Caribbean
subgenre: steppers
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
register: MIDI 48..79
keysLH[open5] : | R+5 ~ . . ' R+5 ~ . . ' R+5 ~ . . ' R+5 ~ . . |
keysLHVel     : | 6 . . . ' 6 . . . ' 6 . . . ' 6 . . . |
keysRH[triad] : | . . . . ' R+5+9 ~ . . ' . . . . ' 5+8+9 ~ . . |
keysRHVel     : | . . . . ' 7 . . . ' . . . . ' 7 . . . |
```
Steppers anchor: the left hand puts a root-fifth on every beat with the four-on-the-floor kick and holds it, while the right hand skanks on 2 and 4. The held left hand is what keeps the style from sounding like organ stabs.

```pattern
style: steppers
card: Caribbean/Keys/steppers
genre: Caribbean
subgenre: steppers
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
register: MIDI 48..79
keysLH[open5] : | R+5 ~ . . ' R+5 ~ . . ' 5+R ~ . . ' R+5 ~ . . |
keysLHVel     : | 6 . . . ' 6 . . . ' 5 . . . ' 6 . . . |
keysRH[triad] : | . . . . ' R+5+8 ~ . . ' . . . . ' R+5+6 ~ . . |
keysRHVel     : | . . . . ' 7 . . . ' . . . . ' 7 . . . |
```
Varies verseCell1 in 2 steps: the third left-hand chord turns to a 5-R and the beat-4 skank takes a 6.

```pattern
style: steppers
card: Caribbean/Keys/steppers
genre: Caribbean
subgenre: steppers
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
register: MIDI 48..79
keysLH[open5] : | R+5 ~ . . ' R+5 ~ . . ' R+5 . 5+R . ' R+5 ~ . . |
keysLHVel     : | 6 . . . ' 6 . . . ' 6 . 5 . ' 6 . . . |
keysRH[triad] : | . . . . ' R+5+9 ~ . . ' R+5+8 . 5+8+9 . ' R+5+b7 ~ . . |
keysRHVel     : | . . . . ' 7 . . . ' 7 . 7 . ' 7 . . . |
```
Holds the beat chords in beats 1 and 2, then breaks the hold for two upper stabs and a b7 in the last beat.

## 6. dub

```pattern
style: dub
card: Caribbean/Keys/dub
genre: Caribbean
subgenre: dub
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 40..72
keysLH[open5] : | R+5 ~ ~ ~ ' . . . . ' 5+R ~ ~ ~ ' . . . . |
keysLHVel     : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | . . . . ' R+5+8 ~ ~ ~ ' . . . . ' 9+5+R ~ ~ ~ |
keysRHVel     : | . . . . ' 5 . . . ' . . . . ' 5 . . . |
```
Dub anchor: one left-hand chord on beat 1 held for four steps, one right-hand chord on beat 2 held for four, and nothing else. The long decay and the gap after each chord are what the mix echoes.

```pattern
style: dub
card: Caribbean/Keys/dub
genre: Caribbean
subgenre: dub
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 40..72
keysLH[open5] : | R+5 ~ ~ ~ ' . . . . ' 5+R ~ ~ ~ ' . . 4+R . |
keysLHVel     : | 6 . . . ' . . . . ' 6 . . . ' . . 5 . |
keysRH[triad] : | . . . . ' R+5+8 ~ ~ ~ ' . . . . ' 9+5+R ~ ~ ~ |
keysRHVel     : | . . . . ' 5 . . . ' . . . . ' 5 . . . |
```
Varies verseCell1 in 2 steps: a short 4-R chord answers on the 'a' of 4 and the second left-hand chord moves to a 5-R inversion.

```pattern
style: dub
card: Caribbean/Keys/dub
genre: Caribbean
subgenre: dub
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 40..72
keysLH[open5] : | R+5 ~ ~ ~ ' . . . . ' 5+R ~ ~ ~ ' . . 4+R ~ |
keysLHVel     : | 6 . . . ' . . . . ' 6 . . . ' . . 5 . |
keysRH[triad] : | . . . . ' R+5+8 ~ ~ ~ ' . . . . ' R+5+b7 ~ ~ ~ |
keysRHVel     : | . . . . ' 5 . . . ' . . . . ' 6 . . . |
```
Keeps the two long chords in beats 1 and 2, then adds a 4-R on the 'a' of 4 and a b7 chord that hangs into the next section.

## 7. dancehall

```pattern
style: dancehall
card: Caribbean/Keys/dancehall
genre: Caribbean
subgenre: dancehall
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
register: MIDI 48..79
keysLH[open5] : | R+5 . . . ' . . . . ' R+5 . . . ' . . . . |
keysLHVel     : | 9 . . . ' . . . . ' 9 . . . ' . . . . |
keysRH[triad] : | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . |
keysRHVel     : | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . |
```
Dancehall anchor: a short digital stab on every offbeat 8th in the right hand, and a single sub-heavy root-fifth on 1 and 3 in the left. No bubble, no sustain; the stab is a percussion event.

```pattern
style: dancehall
card: Caribbean/Keys/dancehall
genre: Caribbean
subgenre: dancehall
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
register: MIDI 48..79
keysLH[open5] : | R+5 . . . ' . . . . ' R+5 . . . ' . . 5+R . |
keysLHVel     : | 9 . . . ' . . . . ' 9 . . . ' . . 7 . |
keysRH[triad] : | . . R+5+8 . ' . . R+5+9 . ' . . R+5+8 . ' . . 5+8+9 . |
keysRHVel     : | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . |
```
Varies verseCell1 in 2 steps: the second stab gains a 9 and the last moves to a 5-8-9 top, with a 5-R push on the 'a' of 4.

```pattern
style: dancehall
card: Caribbean/Keys/dancehall
genre: Caribbean
subgenre: dancehall
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
register: MIDI 48..79
keysLH[open5] : | R+5 . . . ' . . 5+R . ' R+5 . . . ' . . 5+R . |
keysLHVel     : | 9 . . . ' . . 7 . ' 9 . . . ' . . 7 . |
keysRH[triad] : | . . R+5+8 . ' . . R+5+9 . ' . . R+5+8 . ' . . R+5+b7 . |
keysRHVel     : | . . 8 . ' . . 8 . ' . . 8 . ' . . 7 . |
```
Keeps the offbeat stabs in beats 1 and 2, adds a 5-R push on the 'and' of 2 and a b7 stab on the last offbeat to turn into the next riddim.

## 8. soca

```pattern
style: soca
card: Caribbean/Keys/soca
genre: Caribbean
subgenre: soca
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
register: MIDI 48..79
keysLH[open5] : | R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . |
keysLHVel     : | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . |
keysRH[triad] : | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . |
keysRHVel     : | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . |
```
Soca anchor: left-hand root-fifths on every 8th lock to the four-on-the-floor kick, right-hand triads stab on every offbeat. Driven and bright; the stab is short so the horns and the iron keep the top end.

```pattern
style: soca
card: Caribbean/Keys/soca
genre: Caribbean
subgenre: soca
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
register: MIDI 48..79
keysLH[open5] : | R+5 . R+5 . ' R+5 . 5+R . ' R+5 . R+5 . ' R+5 . 5+R . |
keysLHVel     : | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . |
keysRH[triad] : | . . R+5+8 . ' . . R+5+9 . ' . . R+5+8 . ' . . 5+8+9 . |
keysRHVel     : | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . |
```
Varies verseCell1 in 2 steps: the second offbeat stab gains a 9 and the last takes a 5-8-9 top, while two left-hand chords turn over.

```pattern
style: soca
card: Caribbean/Keys/soca
genre: Caribbean
subgenre: soca
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
register: MIDI 48..79
keysLH[open5] : | R+5 . R+5 . ' R+5 . 5+R . ' R+5 . 5+R . ' R+5 . R+5 . |
keysLHVel     : | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 7 . 8 . |
keysRH[triad] : | . . R+5+8 . ' . . R+5+9 . ' . . 5+8+9 . ' . . R+5+b7 . |
keysRHVel     : | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . |
```
Keeps the offbeat stabs in beats 1 and 2, turns two of the left-hand chords over and lands the last offbeat on a b7.

## 9. calypso

```pattern
style: calypso
card: Caribbean/Keys/calypso
genre: Caribbean
subgenre: calypso
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 48..79
keysLH[open5] : | R+5 ~ . . ' . . . . ' R+5 ~ . . ' . . . . |
keysLHVel     : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | . . . . ' R+5+8 ~ . . ' . . . . ' 5+8+9 ~ . . |
keysRHVel     : | . . . . ' 6 . . . ' . . . . ' 6 . . . |
```
Calypso anchor: a warm root-fifth on 1 and 3 in the left hand and a two-note-top skank on 2 and 4 in the right. Relaxed, not offbeat; the iron and shaker own the high end.

```pattern
style: calypso
card: Caribbean/Keys/calypso
genre: Caribbean
subgenre: calypso
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 48..79
keysLH[open5] : | R+5 ~ . . ' . . . . ' 5+R ~ . . ' . . . . |
keysLHVel     : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | . . . . ' R+5+9 ~ . . ' . . . . ' R+5+6 ~ . . |
keysRHVel     : | . . . . ' 6 . . . ' . . . . ' 6 . . . |
```
Varies verseCell1 in 2 steps: the beat-2 skank gains a 9 and the beat-4 skank takes a 6, which is the softer answer a calypso pianist adds.

```pattern
style: calypso
card: Caribbean/Keys/calypso
genre: Caribbean
subgenre: calypso
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 48..79
keysLH[open5] : | R+5 ~ . . ' . . . . ' R+5 . 5+R . ' R+5 ~ . . |
keysLHVel     : | 6 . . . ' . . . . ' 6 . 5 . ' 6 . . . |
keysRH[triad] : | . . . . ' R+5+8 ~ . . ' R+5+9 . 5+8+9 . ' R+5+b7 ~ . . |
keysRHVel     : | . . . . ' 6 . . . ' 7 . 6 . ' 7 . . . |
```
Holds the comp in beats 1 and 2, then adds two upper stabs and a b7 on the last beat to turn the phrase.

## 10. zouk

```pattern
style: zouk
card: Caribbean/Keys/zouk
genre: Caribbean
subgenre: zouk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
register: MIDI 48..79
keysLH[open5] : | R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . |
keysLHVel     : | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . |
keysRH[triad] : | . . . R+5+8 ' . . . 5+8+9 ' . . . R+5+8 ' . . . 5+8+9 |
keysRHVel     : | . . . 8 ' . . . 8 ' . . . 8 ' . . . 8 |
```
Zouk anchor: left-hand root-fifths on every 8th, and right-hand stabs on the 'a' of every beat (steps 4, 8, 12 and 16) that push into the next beat. That push is the keyboard version of the ti-bwa.

```pattern
style: zouk
card: Caribbean/Keys/zouk
genre: Caribbean
subgenre: zouk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
register: MIDI 48..79
keysLH[open5] : | R+5 . R+5 . ' R+5 . 5+R . ' R+5 . R+5 . ' R+5 . R+5 . |
keysLHVel     : | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . |
keysRH[triad] : | . . . R+5+8 ' . . . 5+8+9 ' . . . R+5+8 ' . . . R+5+6 |
keysRHVel     : | . . . 8 ' . . . 8 ' . . . 8 ' . . . 8 |
```
Varies verseCell1 in 2 steps: the last push takes a 6 and the second left-hand chord turns to a 5-R.

```pattern
style: zouk
card: Caribbean/Keys/zouk
genre: Caribbean
subgenre: zouk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
register: MIDI 48..79
keysLH[open5] : | R+5 . R+5 . ' R+5 . 5+R . ' R+5 . 5+R . ' R+5 . R+5 . |
keysLHVel     : | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . |
keysRH[triad] : | . . . R+5+8 ' . . . 5+8+9 ' . . . R+5+9 ' . . . R+5+b7 |
keysRHVel     : | . . . 8 ' . . . 8 ' . . . 8 ' . . . 8 |
```
Keeps the 8th-note chords in beats 1 and 2, turns two of them over and lands the last push on a b7 into the next section.
