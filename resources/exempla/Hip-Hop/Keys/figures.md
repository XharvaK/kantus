# Hip-Hop / Keys: Pattern Figures

Structure-only idiomatic keyboard figures for all eight Hip-Hop styles. Real timing and velocity feel come from recorded performances and sampled records where available (see `_datasets/`). Boom-bap uses the 16th-triplet grid at 24 steps per bar; every other style uses the 16th grid at 16 steps. Hip-hop keys are often sampled chords rather than played comping, so the figures describe the chop or sustain that a player would reproduce.

## 1. boom-bap (first style, 24 steps, swung 16ths)
```pattern
style: boom-bap
card: Hip-Hop/Keys/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ . . .'. . . R+5 ~ ~'R+5 ~ ~ . . .'. . . . . . |
keysLHVel     : | 6 . . . . .'. . . 5 . .'6 . . . . .'. . . . . . |
keysRH[triad] : | R+b3+5 ~ ~ . . .'. . . R+b3+5 ~ ~'R+b3+5 ~ ~ . . .'. . . . . . |
keysRHVel     : | 6 . . . . .'. . . 5 . .'6 . . . . .'. . . . . . |
```
Main boom-bap keyboard chop: left-hand root and fifth on 1, the '&' of 2, and beat 3; right-hand minor triad on the same hits; everything else is space for the vocal.

```pattern
style: boom-bap
card: Hip-Hop/Keys/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ . . .'. . . R+5 ~ ~'R+5 ~ ~ . . .'. . . . . . |
keysLHVel     : | 6 . . . . .'. . . 5 . .'6 . . . . .'. . . . . . |
keysRH[triad] : | R+b3+5 ~ ~ . . .'. . . R+b3+5 ~ ~'b3+5+9 ~ ~ . . .'. . . . . . |
keysRHVel     : | 6 . . . . .'. . . 5 . .'6 . . . . .'. . . . . . |
```
Varies verseCell1 in 1 step: the third right-hand chop opens to an add9 triad (b3+5+9) while the left hand holds.

```pattern
style: boom-bap
card: Hip-Hop/Keys/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ . . .'. . . R+5 ~ ~'R+5 ~ ~ . . .'R+5 ~ ~ . . . |
keysLHVel     : | 6 . . . . .'. . . 5 . .'6 . . . . .'7 . . . . . |
keysRH[triad] : | R+b3+5 ~ ~ . . .'. . . R+b3+5 ~ ~'b3+5+9 ~ ~ . . .'R+b3+5 ~ ~ . . . |
keysRHVel     : | 6 . . . . .'. . . 5 . .'7 . . . . .'6 . . . . . |
```
Holds the chop in beats 1 and 2, then climbs through an add9 triad and back to the minor triad across the last two beats.

```pattern
style: boom-bap
card: Hip-Hop/Keys/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: verse8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
progression: | Am7 | Am7 | Fmaj7 | Fmaj7 | Dm7 | Dm7 | E7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ . . .'. . . R+5 ~ ~'R+5 ~ ~ . . .'. . . . . . | R+5 ~ ~ . . .'. . . R+5 ~ ~'R+5 ~ ~ . . .'. . . . . . | R+5 ~ ~ . . .'. . . R+5 ~ ~'R+5 ~ ~ . . .'. . . . . . | R+5 ~ ~ . . .'. . . R+5 ~ ~'R+5 ~ ~ . . .'. . . R+5 . . | R+5 ~ ~ . . .'. . . R+5 ~ ~'R+5 ~ ~ . . .'. . . . . . | R+5 ~ ~ . . .'. . . R+5 ~ ~'R+5 ~ ~ . . .'. . . . . . | R+5 ~ ~ . . .'. . . R+5 ~ ~'R+5 ~ ~ . . .'. . R+5 . . . | R+5 ~ ~ . . .'. . . R+5 ~ ~'R+5 ~ ~ R+5 . .'R+5 . R+5 . . . |
keysLHVel     : | 6 . . . . .'. . . 5 . .'6 . . . . .'. . . . . . | 6 . . . . .'. . . 5 . .'6 . . . . .'. . . . . . | 6 . . . . .'. . . 5 . .'6 . . . . .'. . . . . . | 6 . . . . .'. . . 5 . .'6 . . . . .'. . . 6 . . | 6 . . . . .'. . . 5 . .'6 . . . . .'. . . . . . | 6 . . . . .'. . . 5 . .'6 . . . . .'. . . . . . | 6 . . . . .'. . . 5 . .'6 . . . . .'. . 6 . . . | 6 . . . . .'. . . 5 . .'6 . . 6 . .'6 . 6 . . . |
keysRH[triad] : | R+b3+5 ~ ~ . . .'. . . R+b3+5 ~ ~'R+b3+5 ~ ~ . . .'. . . . . . | R+b3+5 ~ ~ . . .'. . . R+b3+5 ~ ~'R+b3+5 ~ ~ . . .'. . . . . . | R+b3+5 ~ ~ . . .'. . . R+b3+5 ~ ~'R+b3+5 ~ ~ b3+5+9 . .'. . . . . . | R+b3+5 ~ ~ . . .'. . . R+b3+5 ~ ~'R+b3+5 ~ ~ . . .'. . . b3+5+9 . . | R+b3+5 ~ ~ . . .'. . . R+b3+5 ~ ~'R+b3+5 ~ ~ . . .'. . . . . . | R+b3+5 ~ ~ . . .'. . . R+b3+5 ~ ~'R+b3+5 ~ ~ . . .'. . . . . . | R+b3+5 ~ ~ . . .'. . . b3+5+9 ~ ~'R+b3+5 ~ ~ . . .'. . . . . . | R+b3+5 ~ ~ . . .'. . . R+b3+5 ~ ~'R+b3+5 ~ ~ b3+5+9 . .'R+b3+5 . b3+5+9 . . . |
keysRHVel     : | 6 . . . . .'. . . 5 . .'6 . . . . .'. . . . . . | 6 . . . . .'. . . 5 . .'6 . . . . .'. . . . . . | 6 . . . . .'. . . 5 . .'6 . . 5 . .'. . . . . . | 6 . . . . .'. . . 5 . .'6 . . . . .'. . . 5 . . | 6 . . . . .'. . . 5 . .'6 . . . . .'. . . . . . | 6 . . . . .'. . . 5 . .'6 . . . . .'. . . . . . | 6 . . . . .'. . . 5 . .'6 . . . . .'. . . . . . | 6 . . . . .'. . . 5 . .'6 . . 6 . .'6 . 6 . . . |```
Bars 1, 2, 5, 6 hold the sampled chop; bar 3 adds an add9 right-hand answer on the 'a' of 3 (1 step); bar 4 adds a right-hand and left-hand chop inside its last group (2 steps); bar 7 moves the second right-hand chop to add9 and adds a left-hand push (2 steps); bar 8 doubles the chop into the hook. The b3 is a deliberate blue note against the major or dominant chord.

```pattern
style: boom-bap
card: Hip-Hop/Keys/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: chorus8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
progression: | Am7 | Fmaj7 | Cmaj7 | G | Am7 | Fmaj7 | Dm7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
keysLH[open5]: R+5 ~ ~ . . .'. . . R+5 ~ ~'R+5 ~ ~ . . .'R+5 ~ ~ . . . | R+5 ~ ~ . . .'. . . R+5 ~ ~'R+5 ~ ~ . . .'R+5 ~ ~ . . . | R+5 ~ ~ . . .'. . . R+5 ~ ~'R+5 ~ ~ . . .'R+5 ~ ~ R+5 . . | R+5 ~ ~ . . .'. . . R+5 ~ ~'R+5 ~ ~ . . .'R+5 ~ ~ R+5 . . | R+5 ~ ~ . . .'. . . R+5 ~ ~'R+5 ~ ~ . . .'R+5 ~ ~ . . . | R+5 ~ ~ . . .'. . . R+5 ~ ~'R+5 ~ ~ . . .'R+5 ~ ~ . . . | R+5 ~ ~ R+5 . .'. . . R+5 ~ ~'R+5 ~ ~ . . .'R+5 ~ ~ . . . | R+5 ~ ~ . . .'. . . R+5 ~ ~'R+5 ~ ~ R+5 . .'R+5 ~ ~ R+5 . . |
keysLHVel: 8 . . . . .'. . . 7 . .'8 . . . . .'6 . . . . . | 8 . . . . .'. . . 7 . .'8 . . . . .'6 . . . . . | 8 . . . . .'. . . 7 . .'8 . . . . .'8 . . 7 . . | 8 . . . . .'. . . 7 . .'8 . . . . .'8 . . 8 . . | 8 . . . . .'. . . 7 . .'8 . . . . .'6 . . . . . | 8 . . . . .'. . . 7 . .'8 . . . . .'6 . . . . . | 8 . . 8 . .'. . . 7 . .'8 . . . . .'6 . . . . . | 9 . . . . .'. . . 7 . .'8 . . 8 . .'8 . . 8 . . |
keysRH[triad]: R+3+5 ~ ~ . . .'. . . 3+5+9 ~ ~'R+3+5 ~ ~ . . .'b3+5+9 ~ ~ . . . | R+3+5 ~ ~ . . .'. . . 3+5+9 ~ ~'R+3+5 ~ ~ . . .'b3+5+9 ~ ~ . . . | R+3+5 ~ ~ . . .'. . . R+3+5 ~ ~'R+3+5 ~ ~ . . .'b3+5+9 ~ ~ . . . | R+3+5 ~ ~ . . .'. . . 3+5+9 ~ ~'R+3+5 ~ ~ . . .'b3+5+9 ~ ~ 3+5+9 . . | R+3+5 ~ ~ . . .'. . . 3+5+9 ~ ~'R+3+5 ~ ~ . . .'b3+5+9 ~ ~ . . . | R+3+5 ~ ~ . . .'. . . 3+5+9 ~ ~'R+3+5 ~ ~ . . .'b3+5+9 ~ ~ . . . | R+3+5 ~ ~ . . .'. . . 3+5+9 ~ ~'R+3+5 ~ ~ . . .'b3+5+9 ~ ~ . . . | R+3+5 ~ ~ . . .'. . . R+3+5 ~ ~'R+3+5 ~ ~ 3+5+9 . .'R+3+5 . 3+5+9 . . . |
keysRHVel: 7 . . . . .'. . . 6 . .'7 . . . . .'6 . . . . . | 7 . . . . .'. . . 6 . .'7 . . . . .'6 . . . . . | 7 . . . . .'. . . 7 . .'7 . . . . .'7 . . . . . | 7 . . . . .'. . . 6 . .'7 . . . . .'7 . . 7 . . | 7 . . . . .'. . . 6 . .'7 . . . . .'6 . . . . . | 7 . . . . .'. . . 6 . .'7 . . . . .'6 . . . . . | 7 . . . . .'. . . 6 . .'7 . . . . .'6 . . . . . | 8 . . . . .'. . . 7 . .'8 . . 7 . .'8 . 7 . . . |```
Lifts over verse8 with a fourth chop per bar, wider right-hand add9 voicings and louder velocities; bar 3 swaps the add9 for the plain triad and adds a left-hand push (2 steps); bar 4 adds a chop inside its last group (2 steps); bar 7 adds a right-hand and left-hand hit on the 'a' of 3 (2 steps); bar 8 doubles the chop into the next section. The b3 is a deliberate blue note against the major or dominant chord.

## 2. g-funk
```pattern
style: g-funk
card: Hip-Hop/Keys/g-funk
genre: Hip-Hop
subgenre: g-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-98
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ~'. . . .'R+5 ~ ~ ~'. . . . |
keysLHVel     : | 7 . . .'. . . .'6 . . .'. . . . |
keysRH[triad] : | R+b3+5 ~ ~ ~'. . . .'b3+5+b7 ~ ~ ~'. . . . |
keysRHVel     : | 6 . . .'. . . .'5 . . .'. . . . |
```
Main G-funk Rhodes cell: left-hand root and fifth on 1 and 3; right-hand minor triad on 1 and a minor seventh triad on 3; long sustains with no busy comping.

```pattern
style: g-funk
card: Hip-Hop/Keys/g-funk
genre: Hip-Hop
subgenre: g-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-98
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ~'. . . .'R+5 ~ ~ ~'. . R+5 . |
keysLHVel     : | 7 . . .'. . . .'6 . . .'. . 5 . |
keysRH[triad] : | R+b3+5 ~ ~ ~'. . . .'b3+5+b7 ~ ~ ~'. . b3+5+9 . |
keysRHVel     : | 6 . . .'. . . .'5 . . .'. . 5 . |
```
Varies verseCell1 in 2 steps: adds an add9 right-hand answer on the 'a' of 4 and a left-hand fifth under it.

```pattern
style: g-funk
card: Hip-Hop/Keys/g-funk
genre: Hip-Hop
subgenre: g-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-98
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ~'. . . .'R+5 ~ ~ ~'R+5 ~ ~ ~ |
keysLHVel     : | 7 . . .'. . . .'6 . . .'6 . . . |
keysRH[triad] : | R+b3+5 ~ ~ ~'. . . .'b3+5+9 ~ ~ ~'R+b3+5 ~ ~ ~ |
keysRHVel     : | 6 . . .'. . . .'6 . . .'6 . . . |
```
Holds the Rhodes in beats 1 and 2, then moves to an add9 and back to the minor triad across the last two beats.

## 3. southern-bounce
```pattern
style: southern-bounce
card: Hip-Hop/Keys/southern-bounce
genre: Hip-Hop
subgenre: southern-bounce
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-102
register: MIDI 40..84
keysLH[open5] : | R+5 . . .'. . R+5 .'R+5 . . .'. . R+5 . |
keysLHVel     : | 7 . . .'. . 6 .'7 . . .'. . 6 . |
keysRH[triad] : | R+3+5 . . .'. . R+3+5 .'R+3+5 . . .'. . R+3+5 . |
keysRHVel     : | 7 . . .'. . 6 .'7 . . .'. . 6 . |
```
Main bounce piano cell: left-hand root and fifth on 1 and the '&' of 2, repeated on 3 and the '&' of 4; right-hand major triad answers on the same offbeats.

```pattern
style: southern-bounce
card: Hip-Hop/Keys/southern-bounce
genre: Hip-Hop
subgenre: southern-bounce
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-102
register: MIDI 40..84
keysLH[open5] : | R+5 . . .'. . R+5 .'R+5 . . .'. . R+5 R+5 |
keysLHVel     : | 7 . . .'. . 6 .'7 . . .'. . 6 6 |
keysRH[triad] : | R+3+5 . . .'. . R+3+5 .'R+3+5 . . .'. R+3+5 . R+3+5 |
keysRHVel     : | 7 . . .'. . 6 .'7 . . .'. 6 . 6 |
```
Varies verseCell1 in 2 steps: adds a right-hand triad on the 'e' of 4 and a left-hand fifth on the last 16th.

```pattern
style: southern-bounce
card: Hip-Hop/Keys/southern-bounce
genre: Hip-Hop
subgenre: southern-bounce
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-102
register: MIDI 40..84
keysLH[open5] : | R+5 . . .'. . R+5 .'R+5 . R+5 .'. . R+5 . |
keysLHVel     : | 7 . . .'. . 6 .'7 . 7 .'. . 6 . |
keysRH[triad] : | R+3+5 . . .'. . R+3+5 .'R+3+5 . 3+5+8 .'. . R+3+5 . |
keysRHVel     : | 7 . . .'. . 6 .'7 . 6 .'. . 5 . |
```
Holds the bounce in beats 1 and 2, then repeats the triad on beat 3 and lifts to a 3+5+8 inversion in the last two beats.

## 4. trap
```pattern
style: trap
card: Hip-Hop/Keys/trap
genre: Hip-Hop
subgenre: trap
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 40..84
keysLH[open5] : | R+5 ~ ~ ~'~ ~ ~ ~'. . . .'. . . . |
keysLHVel     : | 6 . . .'. . . .'. . . .'. . . . |
keysRH[triad] : | R+b3+5 ~ ~ ~'~ ~ ~ ~'b3+5+b7 ~ ~ ~'~ ~ ~ ~ |
keysRHVel     : | 6 . . .'. . . .'5 . . .'. . . . |
```
Main trap keyboard cell: left-hand root and fifth on 1 held through beat 2; right-hand minor triad on 1 and a minor seventh triad on 3; everything else is space for the vocal.

```pattern
style: trap
card: Hip-Hop/Keys/trap
genre: Hip-Hop
subgenre: trap
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 40..84
keysLH[open5] : | R+5 ~ ~ ~'~ ~ ~ ~'. . . .'R+5 . . . |
keysLHVel     : | 6 . . .'. . . .'. . . .'8 . . . |
keysRH[triad] : | R+b3+5 ~ ~ ~'~ ~ ~ ~'b3+5+b7 ~ ~ ~'~ ~ b3+5+b7 . |
keysRHVel     : | 6 . . .'. . . .'5 . . .'. . 6 . |
```
Varies verseCell1 in 2 steps: adds a left-hand fifth on beat 4 and a right-hand seventh triad on the '&' of 4.

```pattern
style: trap
card: Hip-Hop/Keys/trap
genre: Hip-Hop
subgenre: trap
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 40..84
keysLH[open5] : | R+5 ~ ~ ~'. . . .'R+5 ~ ~ ~'. . . . |
keysLHVel     : | 6 . . .'. . . .'6 . . .'. . . . |
keysRH[triad] : | R+b3+5 ~ ~ ~'. . . .'b3+5+b7 ~ ~ ~'. . . . |
keysRHVel     : | 6 . . .'. . . .'5 . . .'. . . . |
```
Holds the dark chord in beats 1 and 2, then re-attacks on beat 3 with a seventh triad before the drop.

## 5. drill
```pattern
style: drill
card: Hip-Hop/Keys/drill
genre: Hip-Hop
subgenre: drill
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 40..84
keysLH[open5] : | R+5 ~ ~ ~'. . . .'. . . .'. . . . |
keysLHVel     : | 5 . . .'. . . .'. . . .'. . . . |
keysRH[triad] : | R+b3+5 ~ ~ ~'. . . .'. . . .'. . . . |
keysRHVel     : | 5 . . .'. . . .'. . . .'. . . . |
```
Main drill keyboard cell: one cold root and fifth plus one minor triad on beat 1, held through the bar; no comping in the verse.

```pattern
style: drill
card: Hip-Hop/Keys/drill
genre: Hip-Hop
subgenre: drill
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 40..84
keysLH[open5] : | R+5 ~ ~ ~'. . . .'R+5 . . .'. . . . |
keysLHVel     : | 5 . . .'. . . .'5 . . .'. . . . |
keysRH[triad] : | R+b3+5 ~ ~ ~'. . . .'b3+5+b7 . . .'. . . . |
keysRHVel     : | 5 . . .'. . . .'5 . . .'. . . . |
```
Varies verseCell1 in 2 steps: adds a left-hand fifth and a right-hand seventh triad on beat 3.

```pattern
style: drill
card: Hip-Hop/Keys/drill
genre: Hip-Hop
subgenre: drill
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 40..84
keysLH[open5] : | R+5 ~ ~ ~'. . . .'R+5 ~ ~ ~'. . . . |
keysLHVel     : | 5 . . .'. . . .'5 . . .'. . . . |
keysRH[triad] : | R+b3+5 ~ ~ ~'. . . .'b3+5+b7 ~ ~ ~'. . . . |
keysRHVel     : | 5 . . .'. . . .'5 . . .'. . . . |
```
Holds the cold chord in beats 1 and 2, then adds a seventh triad on beat 3 as the only movement before the next section.

## 6. lo-fi
```pattern
style: lo-fi
card: Hip-Hop/Keys/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-84
register: MIDI 36..79
keysLH[shell]   : | R+b7 ~ ~ .'. . . .'R+b7 ~ ~ .'. . . . |
keysLHVel       : | 5 . . .'. . . .'5 . . .'. . . . |
keysRH[cluster] : | R+b3+5+b7 ~ ~ .'. . . .'R+b3+5+b7 ~ ~ .'. . . . |
keysRHVel       : | 5 . . .'. . . .'4 . . .'. . . . |
```
Main lo-fi Rhodes cell: left-hand root and b7 shell on 1 and 3; right-hand four-note minor seventh chord with a soft attack; long sustains and vinyl noise.

```pattern
style: lo-fi
card: Hip-Hop/Keys/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-84
register: MIDI 36..79
keysLH[shell]   : | R+b7 ~ ~ .'. . . .'R+b7 ~ ~ .'. . . . |
keysLHVel       : | 5 . . .'. . . .'5 . . .'. . . . |
keysRH[cluster] : | R+b3+5+b7 ~ ~ .'. . . .'b3+5+b7+9 ~ ~ .'. . . b3+5+b7+9 |
keysRHVel       : | 5 . . .'. . . .'4 . . .'. . . 4 |
```
Varies verseCell1 in 2 steps: the second chord opens to a ninth and the last 16th adds a soft re-attack.

```pattern
style: lo-fi
card: Hip-Hop/Keys/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-84
register: MIDI 36..79
keysLH[shell]   : | R+b7 ~ ~ .'. . . .'R+b7 ~ ~ .'. . . . |
keysLHVel       : | 5 . . .'. . . .'5 . . .'. . . . |
keysRH[cluster] : | R+b3+5+b7 ~ ~ .'. . . .'b3+5+b7+9 ~ ~ .'. . . . |
keysRHVel       : | 5 . . .'. . . .'4 . . .'. . . . |
```
Holds the dusty chord in beats 1 and 2, then re-attacks the ninth on beat 3 and lets it decay across beat 4.

## 7. jazz-rap
```pattern
style: jazz-rap
card: Hip-Hop/Keys/jazz-rap
genre: Hip-Hop
subgenre: jazz-rap
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-102
register: MIDI 40..84
keysLH[shell]   : | R+b7 . . .'. R+b7 . .'. . . .'R+b7 . . . |
keysLHVel       : | 6 . . .'. 5 . .'. . . .'6 . . . |
keysRH[cluster] : | R+b3+5+b7 . . .'. b3+5+b7 . .'. . . .'R+b3+5+b7 . . . |
keysRHVel       : | 5 . . .'. 4 . .'. . . .'5 . . . |
```
Main jazz-rap comp cell: left-hand root and b7 on 1, the 'e' of 2 and beat 4; right-hand four-note minor seventh chord on the same hits, with the second chord on the offbeat.

```pattern
style: jazz-rap
card: Hip-Hop/Keys/jazz-rap
genre: Hip-Hop
subgenre: jazz-rap
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-102
register: MIDI 40..84
keysLH[shell]   : | R+b7 . . .'. R+b7 . .'. . R+b7 .'R+b7 . . . |
keysLHVel       : | 6 . . .'. 5 . .'. . 5 .'6 . . . |
keysRH[cluster] : | R+b3+5+b7 . . .'. b3+5+b7 . .'. . . .'R+b3+5+b7 . b3+5+b7+9 . |
keysRHVel       : | 5 . . .'. 4 . .'. . . .'5 . 4 . |
```
Varies verseCell1 in 2 steps: adds a left-hand shell on the '&' of 3 and a ninth chord on the '&' of 4.

```pattern
style: jazz-rap
card: Hip-Hop/Keys/jazz-rap
genre: Hip-Hop
subgenre: jazz-rap
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-102
register: MIDI 40..84
keysLH[shell]   : | R+b7 . . .'. R+b7 . .'R+b7 . R+b7 .'. . . . |
keysLHVel       : | 6 . . .'. 5 . .'5 . 5 .'. . . . |
keysRH[cluster] : | R+b3+5+b7 . . .'. b3+5+b7 . .'R+b3+5+b7 . . .'. . b3+5+b7+9 . |
keysRHVel       : | 5 . . .'. 4 . .'5 . . .'. . 4 . |
```
Holds the comp in beats 1 and 2, then re-attacks on beat 3 and lands on a ninth chord on the '&' of 4.

## 8. phonk
```pattern
style: phonk
card: Hip-Hop/Keys/phonk
genre: Hip-Hop
subgenre: phonk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 40..84
keysLH[open5]   : | R+5 ~ ~ ~'~ ~ ~ ~'. . . .'. . . . |
keysLHVel       : | 5 . . .'. . . .'. . . .'. . . . |
keysRH[cluster] : | R+b3+5+b7 ~ ~ ~'~ ~ ~ ~'. . . .'. . . . |
keysRHVel       : | 5 . . .'. . . .'. . . .'. . . . |
```
Main phonk keyboard cell: one dark root and fifth plus a four-note minor seventh chord on beat 1, held through the bar under the cowbell.

```pattern
style: phonk
card: Hip-Hop/Keys/phonk
genre: Hip-Hop
subgenre: phonk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 40..84
keysLH[open5]   : | R+5 ~ ~ ~'~ ~ ~ ~'R+5 . . .'. . . . |
keysLHVel       : | 5 . . .'. . . .'5 . . .'. . . . |
keysRH[cluster] : | R+b3+5+b7 ~ ~ ~'~ ~ ~ ~'b3+5+b7 . . .'. . . . |
keysRHVel       : | 5 . . .'. . . .'4 . . .'. . . . |
```
Varies verseCell1 in 2 steps: adds a left-hand fifth and a right-hand seventh triad on beat 3.

```pattern
style: phonk
card: Hip-Hop/Keys/phonk
genre: Hip-Hop
subgenre: phonk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 40..84
keysLH[open5]   : | R+5 ~ ~ ~'~ ~ ~ ~'R+5 ~ ~ ~'. . . . |
keysLHVel       : | 5 . . .'. . . .'5 . . .'. . . . |
keysRH[cluster] : | R+b3+5+b7 ~ ~ ~'~ ~ ~ ~'b3+5+b7 ~ ~ ~'. . . . |
keysRHVel       : | 5 . . .'. . . .'4 . . .'. . . . |
```
Holds the dark chord in beats 1 and 2, then re-attacks the seventh triad on beat 3 before the tape stop.
