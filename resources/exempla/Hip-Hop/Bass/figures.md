# Hip-Hop / Bass: Pattern Figures

Structure-only idiomatic bass figures for all eight Hip-Hop styles. Real timing, glide shape and velocity feel come from recorded performances and production practice (see `_datasets/`). Boom-bap uses the 16th-triplet grid at 24 steps per bar; every other style uses the 16th grid at 16 steps. Pitches are written as slide targets where the style glides; the glide itself is a performance gesture.

## 1. boom-bap (first style, 24 steps, swung 16ths)
```pattern
style: boom-bap
card: Hip-Hop/Bass/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
register: MIDI 28..52
bass    : | R ~ ~ . . .'. . . R ~ ~'R ~ . . . .'5 ~ . . . . |
bassVel : | 8 . . . . .'. . . 6 . .'7 . . . . .'6 . . . . . |
```
Main boom-bap bass cell: root on 1 held through the first half of beat 1, a second root on the '&' of 2, a short root on beat 3, and the fifth on beat 4.

```pattern
style: boom-bap
card: Hip-Hop/Bass/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
register: MIDI 28..52
bass    : | R ~ ~ . . .'. . . R ~ ~'R ~ . . . .'5 ~ . b7 ~ . |
bassVel : | 8 . . . . .'. . . 6 . .'7 . . . . .'6 . . 5 . . |
```
Varies verseCell1 in 2 steps: adds a b7 pickup and a hold on the last group, leaning into the next bar.

```pattern
style: boom-bap
card: Hip-Hop/Bass/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
register: MIDI 28..52
bass    : | R ~ ~ . . .'. . . R ~ ~'5 ~ . . . .'b7 ~ A ~ . . |
bassVel : | 8 . . . . .'. . . 6 . .'7 . . . . .'5 . 6 . . . |
```
Holds the groove in beats 1 and 2, then walks 5, b7 and a chromatic approach to the next root across the last two beats.

```pattern
style: boom-bap
card: Hip-Hop/Bass/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: verse8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
progression: | Am7 | Am7 | Fmaj7 | Fmaj7 | Dm7 | Dm7 | E7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..52
bass    : | R ~ ~ . . .'. . . R ~ ~'R ~ . . . .'5 ~ . . . . | R ~ ~ . . .'. . . R ~ ~'R ~ . . . .'5 ~ . . . . | R ~ ~ . . .'. . . R ~ ~'8 ~ . . . .'5 ~ . . . . | R ~ ~ . . .'. . . R ~ ~'R ~ . . . .'5 ~ . A ~ . | R ~ ~ . . .'. . . R ~ ~'R ~ . . . .'5 ~ . . . . | R ~ ~ . . .'. . . R ~ ~'R ~ . . . .'5 ~ . . . . | R ~ ~ . . .'. . . R ~ ~'R ~ . . . .'5 ~ . b7 ~ . | R ~ ~ . . .'. . . R ~ ~'5 ~ 6 ~ b7 ~'A ~ . . . . |
bassVel : | 8 . . . . .'. . . 6 . .'7 . . . . .'6 . . . . . | 8 . . . . .'. . . 6 . .'7 . . . . .'6 . . . . . | 8 . . . . .'. . . 6 . .'8 . . . . .'6 . . . . . | 8 . . . . .'. . . 6 . .'7 . . . . .'6 . . 5 . . | 8 . . . . .'. . . 6 . .'7 . . . . .'6 . . . . . | 8 . . . . .'. . . 6 . .'7 . . . . .'6 . . . . . | 8 . . . . .'. . . 6 . .'7 . . . . .'6 . . 5 . . | 8 . . . . .'. . . 6 . .'6 . 6 . 5 .'7 . . . . . |```
Bars 1, 2, 5, 6 hold the kick-locked root cell; bar 3 lifts to the octave on beat 3 (1 step); bar 4 adds a chromatic approach inside its last group; bar 7 adds the b7 pickup (2 steps); bar 8 walks 5-6-b7-A into the hook.

```pattern
style: boom-bap
card: Hip-Hop/Bass/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: chorus8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
progression: | Am7 | Fmaj7 | Cmaj7 | G | Am7 | Fmaj7 | Dm7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..52
bass: R ~ 8 . . .'. . R ~ . .'5 ~ . 8 ~ .'. 3 ~ A ~ . | R ~ 8 . . .'. . R ~ . .'5 ~ . 8 ~ .'. 3 ~ A ~ . | R ~ 7 . . .'. . R ~ . .'5 ~ . 8 ~ .'. 6 ~ A ~ . | R ~ 8 . . .'. . R ~ . .'5 ~ . 8 ~ .'. b7 ~ A ~ 8 | R ~ 8 . . .'. . R ~ . .'5 ~ . 8 ~ .'. 3 ~ A ~ . | R ~ 8 . . .'. . R ~ . .'5 ~ . 8 ~ .'. 3 ~ A ~ . | R ~ 8 . . .'. . 5 ~ . .'5 ~ . b7 ~ .'. b7 ~ A ~ . | R ~ 8 . . .'. . R ~ . .'5 ~ 6 ~ b7 ~'A ~ 8 ~ . . |
bassVel: 9 . 7 . . .'. . 8 . . .'7 . . 8 . .'. 7 . 8 . . | 9 . 7 . . .'. . 8 . . .'7 . . 8 . .'. 7 . 8 . . | 9 . 8 . . .'. . 8 . . .'7 . . 8 . .'. 7 . 8 . . | 9 . 7 . . .'. . 8 . . .'7 . . 8 . .'. 7 . 8 . 9 | 9 . 7 . . .'. . 8 . . .'7 . . 8 . .'. 7 . 8 . . | 9 . 7 . . .'. . 8 . . .'7 . . 8 . .'. 7 . 8 . . | 9 . 7 . . .'. . 8 . . .'7 . . 7 . .'. 7 . 8 . . | 9 . 7 . . .'. . 8 . . .'7 . 6 . 7 .'8 . 9 . . . |```
Lifts over verse8 with octave pops on beat 1, a higher second root, and louder velocities; bar 3 swaps the 8 for b7 and the b7 for 6 (2 steps); bar 4 adds an octave at the end of its last group (2 steps); bar 7 moves the second root to 5 and the octave to b7 (2 steps); bar 8 walks up into the next section.

## 2. g-funk
```pattern
style: g-funk
card: Hip-Hop/Bass/g-funk
genre: Hip-Hop
subgenre: g-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-98
register: MIDI 28..45
degrees: key
bass    : | R ~ ~ ~ ' ~ ~ b3 . ' 4 ~ 5 ~ ' . . . . | R ~ ~ ~ ' ~ ~ b3 . ' 4 ~ 5 ~ ' b7 5 b3 A |
bassVel : | 8 . . . ' . . 6 . ' 6 . 7 . ' . . . . | 8 . . . ' . . 6 . ' 6 . 7 . ' 7 6 6 5 |
```
A melodic G-funk 808 line rather than a held root: the root lands on beat 1 and holds, the line walks up through b3, 4 and 5, and a 16th-note b7-5-b3-A pickup at the end of bar 2 leads into the next chord. The written pitches are slide targets; the portamento between them is what makes the line sing.

```pattern
style: g-funk
card: Hip-Hop/Bass/g-funk
genre: Hip-Hop
subgenre: g-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-98
register: MIDI 28..45
degrees: key
bass    : | R ~ ~ ~ ' ~ ~ b3 . ' 4 ~ 8 ~ ' . . A . | R ~ ~ ~ ' ~ ~ b3 . ' 4 ~ 5 ~ ' b7 5 b3 A |
bassVel : | 8 . . . ' . . 6 . ' 6 . 7 . ' . . 5 . | 8 . . . ' . . 6 . ' 6 . 7 . ' 7 6 6 5 |
```
Varies verseCell1 in 2 steps: the fifth moves to the octave and a chromatic approach fills the last beat of bar 1, the turn G-funk uses at the end of a phrase.

```pattern
style: g-funk
card: Hip-Hop/Bass/g-funk
genre: Hip-Hop
subgenre: g-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-98
register: MIDI 28..45
degrees: key
bass    : | R ~ ~ ~'~ ~ ~ ~'5 ~ ~ ~'b7 ~ A ~ |
bassVel : | 8 . . .'. . . .'6 . . .'6 . 6 . |
```
Holds the 808 root through beats 1 and 2, then slides to 5, b7 and a chromatic approach across the last two beats.

## 3. southern-bounce
```pattern
style: southern-bounce
card: Hip-Hop/Bass/southern-bounce
genre: Hip-Hop
subgenre: southern-bounce
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-102
register: MIDI 28..48
bass    : | R ~ . 8'. . R ~'R ~ . .'5 ~ . . |
bassVel : | 9 . . 7'. . 8 .'8 . . .'6 . . . |
```
Main bounce 808 cell: root on 1, octave on the 'a' of 1, root on the '&' of 2, root on beat 3, fifth on beat 4.

```pattern
style: southern-bounce
card: Hip-Hop/Bass/southern-bounce
genre: Hip-Hop
subgenre: southern-bounce
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-102
register: MIDI 28..48
bass    : | R ~ . 8'. . R ~'R ~ . .'5 ~ b7 ~ |
bassVel : | 9 . . 7'. . 8 .'8 . . .'6 . 5 . |
```
Varies verseCell1 in 2 steps: adds a b7 and a hold on the last two 16ths of beat 4.

```pattern
style: southern-bounce
card: Hip-Hop/Bass/southern-bounce
genre: Hip-Hop
subgenre: southern-bounce
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-102
register: MIDI 28..48
bass    : | R ~ . 8'. . R ~'R ~ 5 ~'b7 ~ A ~ |
bassVel : | 9 . . 7'. . 8 .'8 . 7 .'6 . 7 . |
```
Holds the bounce in beats 1 and 2, then climbs root, 5, b7 and a chromatic approach across the last two beats.

## 4. trap (Kantus id: `synth808`)
```pattern
style: synth808
card: Hip-Hop/Bass/trap
genre: Hip-Hop
subgenre: trap
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 28..45
bass    : | R ~ ~ ~'~ ~ ~ ~'b3 ~ ~ ~'~ ~ 5 ~ |
bassVel : | 9 . . .'. . . .'7 . . .'. . 6 . |
```
Main trap 808 cell: root on 1 held through beat 2, a slide target b3 on beat 3, then the fifth on the '&' of 4; the glide is a production gesture between these pitches.

```pattern
style: synth808
card: Hip-Hop/Bass/trap
genre: Hip-Hop
subgenre: trap
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 28..45
bass    : | R ~ ~ ~'~ ~ ~ ~'b3 ~ ~ ~'~ 5 ~ 8 |
bassVel : | 9 . . .'. . . .'7 . . .'. 6 . 5 |
```
Varies verseCell1 in 3 steps: moves the fifth to the 'a' of 3 and adds an octave on the last 16th.

```pattern
style: synth808
card: Hip-Hop/Bass/trap
genre: Hip-Hop
subgenre: trap
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 28..45
bass    : | R ~ ~ ~'~ ~ ~ ~'b7 ~ 4 ~'~ A ~ . |
bassVel : | 9 . . .'. . . .'7 . 6 .'. 7 . . |
```
Holds the 808 root through beats 1 and 2, then slides b7, 4 and a chromatic approach across the last two beats.

```pattern
style: synth808
card: Hip-Hop/Bass/trap
genre: Hip-Hop
subgenre: trap
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
progression: | Am7 | Am7 | Fmaj7 | Fmaj7 | Dm7 | Dm7 | E7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..45
bass: R ~ ~ ~'~ ~ ~ ~'b3 ~ ~ ~'~ ~ 5 ~ | R ~ ~ ~'~ ~ ~ ~'b3 ~ ~ ~'~ ~ 5 ~ | R ~ ~ ~'~ ~ ~ ~'4 ~ ~ ~'~ ~ 7 ~ | R ~ ~ ~'~ ~ ~ ~'b3 ~ ~ ~'~ 7 ~ 8 | R ~ ~ ~'~ ~ ~ ~'b3 ~ ~ ~'~ ~ 5 ~ | R ~ ~ ~'~ ~ ~ ~'b3 ~ ~ ~'~ ~ 5 ~ | R ~ ~ ~'~ ~ ~ ~'b7 ~ ~ ~'~ ~ b3 ~ | R ~ ~ ~'~ ~ ~ 8'b3 ~ 4 ~'~ b7 ~ A |
bassVel : | 9 . . .'. . . .'7 . . .'. . 6 . | 9 . . .'. . . .'7 . . .'. . 6 . | 9 . . .'. . . .'7 . . .'. . 6 . | 9 . . .'. . . .'7 . . .'. 6 . 9 | 9 . . .'. . . .'7 . . .'. . 6 . | 9 . . .'. . . .'7 . . .'. . 6 . | 9 . . .'. . . .'7 . . .'. . 6 . | 9 . . .'. . . 8'7 . 6 .'. 7 . 8 |```
Bars 1, 2, 5, 6 hold the root-and-slide cell; bar 3 slides to 4 and b7 (2 steps); bar 4 adds a b7 pickup and octave inside its last group (3 steps); bar 7 slides to b7 and b3 (2 steps); bar 8 adds an octave and a full 5-6-b7-A walk into the hook. The b3 is a deliberate blue note against the major or dominant chord.

```pattern
style: synth808
card: Hip-Hop/Bass/trap
genre: Hip-Hop
subgenre: trap
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
progression: | Am7 | Fmaj7 | Cmaj7 | G | Am7 | Fmaj7 | Dm7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..45
bass: R ~ 8 ~'~ ~ ~ ~'b3 ~ ~ 5'~ ~ 8 ~ | R ~ 8 ~'~ ~ ~ ~'b3 ~ ~ 5'~ ~ 8 ~ | R ~ 7 ~'~ ~ ~ ~'b3 ~ ~ 4'~ ~ 8 ~ | R ~ 8 ~'~ ~ ~ ~'b3 ~ ~ 5'~ 8 ~ A | R ~ 8 ~'~ ~ ~ ~'b3 ~ ~ 5'~ ~ 8 ~ | R ~ 8 ~'~ ~ ~ ~'b3 ~ ~ 5'~ ~ 8 ~ | R ~ 8 ~'~ ~ R ~'b3 ~ 4 ~'~ ~ 8 ~ | R ~ b7 ~'~ ~ 5 ~'b3 ~ 4 ~'~ A ~ . |
bassVel : | 9 . 8 .'. . . .'8 . . 7'. . 8 . | 9 . 8 .'. . . .'8 . . 7'. . 8 . | 9 . 8 .'. . . .'8 . . 7'. . 8 . | 9 . 8 .'. . . .'8 . . 7'. 8 . 9 | 9 . 8 .'. . . .'8 . . 7'. . 8 . | 9 . 8 .'. . . .'8 . . 7'. . 8 . | 9 . 8 .'. . 7 .'8 . 7 .'. . 8 . | 9 . 7 .'. . 6 .'8 . 6 .'. 7 . . |```
Lifts over verse8 with an octave on beat 1, a fifth on beat 3, and louder velocities; bar 3 swaps the octave for b7 and the fifth for 4 (2 steps); bar 4 turns its last group into a 8-A lift (3 steps); bar 7 adds a root on beat 2 and a 4 on beat 3 (2 steps); bar 8 walks down to the next section. The b3 is a deliberate blue note against the major or dominant chord.

## 5. drill
```pattern
style: drill
card: Hip-Hop/Bass/drill
genre: Hip-Hop
subgenre: drill
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 28..45
bass    : | R ~ ~ ~'~ ~ ~ ~'b7 ~ ~ ~'~ ~ R ~ |
bassVel : | 9 . . .'. . . .'7 . . .'. . 6 . |
```
Main drill 808 cell: root on 1 held through beat 2, a downward slide target b7 on beat 3, and back to the root on the '&' of 4; the slide is the point, not the note change.

```pattern
style: drill
card: Hip-Hop/Bass/drill
genre: Hip-Hop
subgenre: drill
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 28..45
bass    : | R ~ ~ ~'~ ~ ~ ~'4 ~ ~ ~'~ ~ b3 ~ |
bassVel : | 9 . . .'. . . .'7 . . .'. . 6 . |
```
Varies verseCell1 in 2 steps: slides up to 4 on beat 3 and back to b3 on the '&' of 4.

```pattern
style: drill
card: Hip-Hop/Bass/drill
genre: Hip-Hop
subgenre: drill
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 28..45
bass    : | R ~ ~ ~'~ ~ ~ ~'b7 ~ A ~'~ ~ R ~ |
bassVel : | 9 . . .'. . . .'7 . 6 .'. . 7 . |
```
Holds the root through beats 1 and 2, then slides b7, a chromatic approach, and back to the root across the last two beats.

## 6. lo-fi
```pattern
style: lo-fi
card: Hip-Hop/Bass/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-84
register: MIDI 28..50
bass    : | R ~ ~ .'. . R ~'~ . 5 .'. . ~ . |
bassVel : | 6 . . .'. . 5 .'. . 4 .'. . . . |
```
Main lo-fi bass cell: soft root on 1, a second root on the '&' of 2, a fifth on the '&' of 3, and a held tail; notes are short and slightly late.

```pattern
style: lo-fi
card: Hip-Hop/Bass/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-84
register: MIDI 28..50
bass    : | R ~ ~ .'. . R ~'~ . 5 .'. . b7 ~ |
bassVel : | 6 . . .'. . 5 .'. . 4 .'. . 5 . |
```
Varies verseCell1 in 2 steps: adds a b7 and a held tail on the last two 16ths.

```pattern
style: lo-fi
card: Hip-Hop/Bass/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-84
register: MIDI 28..50
bass    : | R ~ ~ .'. . R ~'5 ~ b7 ~'A ~ . . |
bassVel : | 6 . . .'. . 5 .'5 . 4 .'6 . . . |
```
Holds the lazy groove in beats 1 and 2, then walks 5, b7 and a chromatic approach across the last two beats.

## 7. jazz-rap
```pattern
style: jazz-rap
card: Hip-Hop/Bass/jazz-rap
genre: Hip-Hop
subgenre: jazz-rap
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-102
register: MIDI 28..52
bass    : | R ~ . 5'. R ~ .'3 . 5 .'b7 ~ A ~ |
bassVel : | 7 . . 6'. 5 . .'4 . 5 .'6 . 7 . |
```
Main jazz-rap bass cell: root on 1, fifth on the 'a' of 1, root on the 'e' of 2, third on beat 3, fifth on the '&' of 3, then b7 and a chromatic approach in beat 4.

```pattern
style: jazz-rap
card: Hip-Hop/Bass/jazz-rap
genre: Hip-Hop
subgenre: jazz-rap
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-102
register: MIDI 28..52
bass    : | R ~ . 5'. R ~ .'b3 . 5 .'b7 ~ 6 ~ |
bassVel : | 7 . . 6'. 5 . .'4 . 5 .'6 . 6 . |
```
Varies verseCell1 in 2 steps: flattens the third on beat 3 and answers with 6 instead of the chromatic approach.

```pattern
style: jazz-rap
card: Hip-Hop/Bass/jazz-rap
genre: Hip-Hop
subgenre: jazz-rap
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-102
register: MIDI 28..52
bass    : | R ~ . 5'. R ~ .'5 ~ b7 ~'A ~ . . |
bassVel : | 7 . . 6'. 5 . .'5 . 6 .'7 . . . |
```
Holds the walking cell in beats 1 and 2, then climbs 5, b7 and a chromatic approach across the last two beats.

## 8. phonk
```pattern
style: phonk
card: Hip-Hop/Bass/phonk
genre: Hip-Hop
subgenre: phonk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 28..45
bass    : | R ~ ~ ~'~ ~ ~ ~'R ~ ~ ~'b7 ~ ~ ~ |
bassVel : | 9 . . .'. . . .'8 . . .'7 . . . |
```
Main phonk 808 cell: distorted root on 1 held through beat 2, a second root on beat 3, and a b7 slide target on beat 4.

```pattern
style: phonk
card: Hip-Hop/Bass/phonk
genre: Hip-Hop
subgenre: phonk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 28..45
bass    : | R ~ ~ ~'~ ~ ~ ~'b3 ~ ~ ~'b7 ~ 5 ~ |
bassVel : | 9 . . .'. . . .'8 . . .'7 . 6 . |
```
Varies verseCell1 in 2 steps: slides to b3 on beat 3 and adds a fifth inside beat 4.

```pattern
style: phonk
card: Hip-Hop/Bass/phonk
genre: Hip-Hop
subgenre: phonk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 28..45
bass    : | R ~ ~ ~'~ ~ ~ ~'5 ~ b7 ~'~ ~ R ~ |
bassVel : | 9 . . .'. . . .'7 . 6 .'. . 8 . |
```
Holds the distorted root through beats 1 and 2, then slides 5, b7 and back to the root across the last two beats.
