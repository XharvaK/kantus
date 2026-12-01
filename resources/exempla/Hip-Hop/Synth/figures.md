# Hip-Hop / Synth: Pattern Figures

Structure-only idiomatic synth figures for all eight Hip-Hop styles. Real timing, glide shape and velocity feel come from recordings and production practice (see `_datasets/`). Boom-bap uses the 16th-triplet grid at 24 steps per bar; every other style uses the 16th grid at 16 steps. Mono lanes are single-line leads or cowbell riffs; triad lanes are pad or stab layers whose attacks are exactly three notes.

## 1. boom-bap (first style, 24 steps, swung 16ths)
```pattern
style: boom-bap
card: Hip-Hop/Synth/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
register: MIDI 52..79
synth[triad] : | R+b3+5 ~ ~ ~ ~ ~'~ ~ ~ ~ ~ ~'. . . . . .'. . . . . . |
synthVel     : | 5 . . . . .'. . . . . .'. . . . . .'. . . . . . |
```
Main boom-bap synth layer: one filtered minor triad on beat 1, held across the first half of the bar, doubling a sampled string or piano chop; nothing else sounds.

```pattern
style: boom-bap
card: Hip-Hop/Synth/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
register: MIDI 52..79
synth[triad] : | R+b3+5 ~ ~ ~ ~ ~'~ ~ ~ ~ ~ ~'b3+5+b7 . . . . .'. . . . . . |
synthVel     : | 5 . . . . .'. . . . . .'5 . . . . .'. . . . . . |
```
Varies verseCell1 in 1 step: adds a seventh triad on beat 3, short and filtered, then rests.

```pattern
style: boom-bap
card: Hip-Hop/Synth/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
register: MIDI 52..79
synth[triad] : | R+b3+5 ~ ~ ~ ~ ~'~ ~ ~ ~ ~ ~'R+b3+5 ~ ~ ~ ~ ~'b3+5+b7 . . . . . |
synthVel     : | 5 . . . . .'. . . . . .'5 . . . . .'5 . . . . . |
```
Holds the pad in beats 1 and 2, then re-attacks on beat 3 and adds a seventh triad in the last beat, opening into the next section.

```pattern
style: boom-bap
card: Hip-Hop/Synth/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: verse8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
progression: | Am7 | Am7 | Fmaj7 | Fmaj7 | Dm7 | Dm7 | E7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..79
synth[triad]: R+b3+5 ~ ~ ~ ~ ~'~ ~ ~ ~ ~ ~'. . . . . .'. . . . . . | R+b3+5 ~ ~ ~ ~ ~'~ ~ ~ ~ ~ ~'. . . . . .'. . . . . . | R+b3+5 ~ ~ ~ ~ ~'~ ~ ~ ~ ~ ~'R+b3+5 . . b3+5+7 . .'. . . . . . | R+b3+5 ~ ~ ~ ~ ~'~ ~ ~ ~ ~ ~'. . . . . .'. . . b3+5+7 . . | R+b3+5 ~ ~ ~ ~ ~'~ ~ ~ ~ ~ ~'. . . . . .'. . . . . . | R+b3+5 ~ ~ ~ ~ ~'~ ~ ~ ~ ~ ~'. . . . . .'. . . . . . | R+b3+5 ~ ~ ~ ~ ~'. . b3+5+b7 ~ ~ ~'. . . . . .'. . . . . . | R+b3+5 ~ ~ ~ ~ ~'~ ~ ~ ~ ~ ~'R+b3+5 . b3+5+b7 . . .'b3+5+b7 . R+b3+5 . . . |
synthVel     : | 5 . . . . .'. . . . . .'. . . . . .'. . . . . . | 5 . . . . .'. . . . . .'. . . . . .'. . . . . . | 5 . . . . .'. . . . . .'5 . . 5 . .'. . . . . . | 5 . . . . .'. . . . . .'. . . . . .'. . . 5 . . | 5 . . . . .'. . . . . .'. . . . . .'. . . . . . | 5 . . . . .'. . . . . .'. . . . . .'. . . . . . | 5 . . . . .'. . 5 . . .'. . . . . .'. . . . . . | 5 . . . . .'. . . . . .'5 . 6 . . .'6 . 5 . . . |```
Bars 1, 2, 5, 6 hold the single filtered pad; bar 3 adds a short pad on beat 3 and a seventh on the 'a' of 3 (2 steps); bar 4 adds a short seventh triad inside its last group (1 step); bar 7 adds a seventh answer on the '&' of 2 (1 step); bar 8 doubles the pad and seventh into the hook. The b3 is a deliberate blue note against the major or dominant chord.

```pattern
style: boom-bap
card: Hip-Hop/Synth/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: chorus8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
progression: | Am7 | Fmaj7 | Cmaj7 | G | Am7 | Fmaj7 | Dm7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..84
synth[triad]: R+3+5 ~ ~ . . .'. . . R+3+5 ~ ~'. . . . . .'. . . . . . | R+3+5 ~ ~ . . .'. . . R+3+5 ~ ~'. . . . . .'. . . . . . | R+3+5 ~ ~ . . .'. . . R+3+5 ~ ~'R+3+5 . . . . .'b3+5+7 . . . . . | R+3+5 ~ ~ . . .'. . . R+3+5 ~ ~'. . . . . .'. . . 3+5+b7 . . | R+3+5 ~ ~ . . .'. . . R+3+5 ~ ~'. . . . . .'. . . . . . | R+3+5 ~ ~ . . .'. . . R+3+5 ~ ~'. . . . . .'. . . . . . | R+3+5 ~ ~ R+3+5 . .'. . . R+3+5 ~ ~'. . . . . .'. . . . . . | R+3+5 ~ ~ . . .'. . . R+3+5 ~ ~'R+3+5 . 3+5+b7 . . .'b3+5+b7 . R+3+5 . . . |
synthVel: 7 . . . . .'. . . 6 . .'. . . . . .'. . . . . . | 7 . . . . .'. . . 6 . .'. . . . . .'. . . . . . | 7 . . . . .'. . . 6 . .'6 . . . . .'6 . . . . . | 7 . . . . .'. . . 6 . .'. . . . . .'. . . 6 . . | 7 . . . . .'. . . 6 . .'. . . . . .'. . . . . . | 7 . . . . .'. . . 6 . .'. . . . . .'. . . . . . | 7 . . 7 . .'. . . 6 . .'. . . . . .'. . . . . . | 7 . . . . .'. . . 6 . .'6 . 7 . . .'7 . 6 . . . |```
Lifts over verse8 with a second pad attack on the 'a' of 2 and louder velocities; bar 3 adds a pad and seventh at the end of beat 3 (2 steps); bar 4 adds a seventh in its last group (1 step); bar 7 adds a pad on beat 3 and a seventh on the 'a' of 3 (2 steps); bar 8 doubles the pad into the next section. The b3 is a deliberate blue note against the major or dominant chord.

## 2. g-funk (whiny portamento lead)
```pattern
style: g-funk
card: Hip-Hop/Synth/g-funk
genre: Hip-Hop
subgenre: g-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-98
register: MIDI 64..84
synth[mono] : | R ~ ~ ~'~ ~ ~ ~'b3 ~ ~ ~'~ ~ ~ ~ |
synthVel    : | 7 . . .'. . . .'6 . . .'. . . . |
```
Main G-funk lead cell: root on beat 1 held through beat 2, then a portamento slide up to b3 on beat 3 and a long hold; the written pitches are the ends of the glide, not separate attacks.

```pattern
style: g-funk
card: Hip-Hop/Synth/g-funk
genre: Hip-Hop
subgenre: g-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-98
register: MIDI 64..84
synth[mono] : | R ~ ~ ~'~ ~ ~ 4'b3 ~ ~ ~'~ ~ 5 ~ |
synthVel    : | 7 . . .'. . . 5'6 . . .'. . 6 . |
```
Varies verseCell1 in 2 steps: adds a 4 on the 'a' of 2 and a 5 on the '&' of 4, both reached by glide.

```pattern
style: g-funk
card: Hip-Hop/Synth/g-funk
genre: Hip-Hop
subgenre: g-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-98
register: MIDI 64..84
synth[mono] : | R ~ ~ ~'~ ~ ~ ~'b3 ~ 5 ~'~ ~ R ~ |
synthVel    : | 7 . . .'. . . .'6 . 6 .'. . 6 . |
```
Holds the root through beats 1 and 2, then glides b3, 5 and back to the root across the last two beats.

## 3. southern-bounce
```pattern
style: southern-bounce
card: Hip-Hop/Synth/southern-bounce
genre: Hip-Hop
subgenre: southern-bounce
part: verseCell1
same_as: Disco-Dance/Synth/hi-nrg
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-102
register: MIDI 52..84
synth[triad] : | R+3+5 . . .'. . R+3+5 .'R+3+5 . . .'. . R+3+5 . |
synthVel     : | 7 . . .'. . 6 .'7 . . .'. . 6 . |```
Main bounce synth cell: short major triad stabs on 1 and the '&' of 2, repeated on 3 and the '&' of 4; brassy, dry, no sustain. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: southern-bounce
card: Hip-Hop/Synth/southern-bounce
genre: Hip-Hop
subgenre: southern-bounce
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-102
register: MIDI 52..84
synth[triad] : | R+3+5 . . .'. . R+3+5 .'R+3+5 . . .'. R+3+5 . 3+5+8 |
synthVel     : | 7 . . .'. . 6 .'7 . . .'. 6 . 7 |
```
Varies verseCell1 in 2 steps: adds a triad on the 'e' of 4 and lifts to a 3+5+8 inversion on the last 16th.

```pattern
style: southern-bounce
card: Hip-Hop/Synth/southern-bounce
genre: Hip-Hop
subgenre: southern-bounce
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-102
register: MIDI 52..84
synth[triad] : | R+3+5 . . .'. . R+3+5 .'R+3+5 . 3+5+8 .'. . R+3+5 . |
synthVel     : | 7 . . .'. . 6 .'7 . 6 .'. . 6 . |
```
Holds the stab pattern in beats 1 and 2, then adds a 3+5+8 inversion inside beat 3 and returns to the plain triad in beat 4.

## 4. trap
```pattern
style: trap
card: Hip-Hop/Synth/trap
genre: Hip-Hop
subgenre: trap
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 64..84
synth[mono] : | R ~ . .'. . b3 ~'. . R ~'. 5 . . |
synthVel    : | 6 . . .'. . 5 .'. . 5 .'. 5 . . |
```
Main trap bell cell: root on 1, b3 on the '&' of 2, root on the '&' of 3, fifth on the 'e' of 4; a dry bell or pluck with a short tail.

```pattern
style: trap
card: Hip-Hop/Synth/trap
genre: Hip-Hop
subgenre: trap
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 64..84
synth[mono] : | R ~ . .'. . 4 ~'. . R ~'. 5 . 8 |
synthVel    : | 6 . . .'. . 5 .'. . 5 .'. 5 . 6 |
```
Varies verseCell1 in 2 steps: opens b3 to 4 and adds an octave on the last 16th.

```pattern
style: trap
card: Hip-Hop/Synth/trap
genre: Hip-Hop
subgenre: trap
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 64..84
synth[mono] : | R ~ . .'. . b3 ~'b3 ~ R ~'. 5 . . |
synthVel    : | 6 . . .'. . 5 .'6 . 5 .'. 6 . . |
```
Holds the bell through beats 1 and 2, then answers b3, root and fifth across the last two beats.

## 5. drill
```pattern
style: drill
card: Hip-Hop/Synth/drill
genre: Hip-Hop
subgenre: drill
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 64..84
synth[mono] : | R ~ ~ .'. . . .'b3 ~ ~ .'. . . . |
synthVel    : | 5 . . .'. . . .'4 . . .'. . . . |
```
Main drill bell cell: one cold root on beat 1 held into beat 2, then a b3 on beat 3 held into beat 4; no more notes than that.

```pattern
style: drill
card: Hip-Hop/Synth/drill
genre: Hip-Hop
subgenre: drill
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 64..84
synth[mono] : | R ~ ~ .'. . . .'4 ~ ~ .'R ~ . . |
synthVel    : | 5 . . .'. . . .'4 . . .'4 . . . |
```
Varies verseCell1 in 2 steps: opens b3 to 4 and adds a root on beat 4.

```pattern
style: drill
card: Hip-Hop/Synth/drill
genre: Hip-Hop
subgenre: drill
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
register: MIDI 64..84
synth[mono] : | R ~ ~ .'. . . .'b3 ~ ~ .'. . R ~ |
synthVel    : | 5 . . .'. . . .'4 . . .'. . 4 . |
```
Holds the root through beats 1 and 2, then answers b3 and the root across the last two beats.

## 6. lo-fi
```pattern
style: lo-fi
card: Hip-Hop/Synth/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-84
register: MIDI 48..79
synth[triad] : | R+b3+5 ~ ~ ~'~ ~ ~ ~'. . . .'. . . . |
synthVel     : | 5 . . .'. . . .'. . . .'. . . . |
```
Main lo-fi synth cell: one warm detuned minor triad on beat 1, held through the first half of the bar, filtered and quiet under the Rhodes loop.

```pattern
style: lo-fi
card: Hip-Hop/Synth/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-84
register: MIDI 48..79
synth[triad] : | R+b3+5 ~ ~ ~'~ ~ ~ ~'b3+5+b7 . . .'. . . . |
synthVel     : | 5 . . .'. . . .'4 . . .'. . . . |
```
Varies verseCell1 in 2 steps: adds a seventh triad on beat 3 and a soft re-attack, both under the same filter.

```pattern
style: lo-fi
card: Hip-Hop/Synth/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-84
register: MIDI 48..79
synth[triad] : | R+b3+5 ~ ~ ~'~ ~ ~ ~'R+b3+5 ~ ~ ~'b3+5+b7 . . . |
synthVel     : | 5 . . .'. . . .'5 . . .'4 . . . |
```
Holds the pad through beats 1 and 2, then re-attacks on beat 3 and adds a seventh triad in beat 4 before the loop repeats.

## 7. jazz-rap
```pattern
style: jazz-rap
card: Hip-Hop/Synth/jazz-rap
genre: Hip-Hop
subgenre: jazz-rap
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-102
register: MIDI 60..84
synth[mono] : | R ~ . 5'. b3 ~ .'5 ~ . b7'~ A ~ . |
synthVel    : | 6 . . 5'. 4 . .'5 . . 4'. 5 . . |
```
Main jazz-rap vibes cell: root on 1, fifth on the 'a' of 1, b3 on the 'e' of 2, fifth on beat 3, b7 on the '&' of 3, then a chromatic approach in beat 4; a smooth, mallet-like line.

```pattern
style: jazz-rap
card: Hip-Hop/Synth/jazz-rap
genre: Hip-Hop
subgenre: jazz-rap
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-102
register: MIDI 60..84
synth[mono] : | R ~ . 5'. 3 ~ .'5 ~ . b7'~ A ~ 6 |
synthVel    : | 6 . . 5'. 4 . .'5 . . 4'. 5 . 4 |
```
Varies verseCell1 in 2 steps: raises b3 to 3 and adds a 6 at the end of beat 4.

```pattern
style: jazz-rap
card: Hip-Hop/Synth/jazz-rap
genre: Hip-Hop
subgenre: jazz-rap
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-102
register: MIDI 60..84
synth[mono] : | R ~ . 5'. b3 ~ .'5 ~ b7 ~'A ~ . . |
synthVel    : | 6 . . 5'. 4 . .'5 . 4 .'5 . . . |
```
Holds the line in beats 1 and 2, then climbs 5, b7 and a chromatic approach across the last two beats.

## 8. phonk (distorted cowbell)
```pattern
style: phonk
card: Hip-Hop/Synth/phonk
genre: Hip-Hop
subgenre: phonk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 60..84
synth[mono] : | R . R .'b3 . R .'R . b7 .'R . 5 . |
synthVel    : | 8 . 7 .'7 . 7 .'8 . 7 .'8 . 6 . |
```
Main phonk cowbell riff: root, root, b3, root, b7, root and fifth in a two-bar feel; a short distorted cowbell patch, hard attack, no decay tail.

```pattern
style: phonk
card: Hip-Hop/Synth/phonk
genre: Hip-Hop
subgenre: phonk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 60..84
synth[mono] : | R . R .'4 . R .'R . b7 .'R . b3 . |
synthVel    : | 8 . 7 .'7 . 7 .'8 . 7 .'8 . 6 . |
```
Varies verseCell1 in 2 steps: opens b3 to 4 and drops the final fifth to b3.

```pattern
style: phonk
card: Hip-Hop/Synth/phonk
genre: Hip-Hop
subgenre: phonk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
register: MIDI 60..84
synth[mono] : | R . R .'b3 . R .'R . b7 .'5 . R . |
synthVel    : | 8 . 7 .'7 . 7 .'8 . 7 .'7 . 8 . |
```
Holds the cowbell riff into beat 3, then turns around b7, 5 and root across the last two beats.
