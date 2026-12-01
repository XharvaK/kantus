# Caribbean / Synth: Pattern Figures

Structure-only idiomatic synth figures for all ten Caribbean styles. Real timing and velocity curves are measured separately from real-player performances (see `_datasets/`). In this genre the synth is mostly a doubling and pad instrument: horns in ska, brass in soca, a melodica line in one drop and dub, a digital lead in dancehall, pads in rocksteady and zouk.

## 1. ska

```pattern
style: ska
card: Caribbean/Synth/ska
genre: Caribbean
subgenre: ska
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
register: MIDI 60..84
synth[triad]  : | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . |
synthVel      : | . . 8 . ' . . 7 . ' . . 8 . ' . . 7 . |
```
Ska anchor: the synth doubles the horn stabs on the offbeat 8ths (steps 3, 7, 11 and 15) with a short brass patch, three notes per stab, an octave above the keys skank. Nothing on the beat.

```pattern
style: ska
card: Caribbean/Synth/ska
genre: Caribbean
subgenre: ska
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
register: MIDI 60..84
synth[triad]  : | . . R+5+8 . ' . . 5+8+R . ' . . R+5+9 . ' . . 5+8+R . |
synthVel      : | . . 8 . ' . . 7 . ' . . 8 . ' . . 7 . |
```
Varies verseCell1 in 2 steps: the second stab turns over and the third gains a 9, which is the horn-section lift on the repeat.

```pattern
style: ska
card: Caribbean/Synth/ska
genre: Caribbean
subgenre: ska
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
register: MIDI 60..84
synth[triad]  : | . . R+5+8 . ' . . R+5+8 . ' R+5+8 . 5+8+9 . ' R+5+6 . R+5+b7 . |
synthVel      : | . . 8 . ' . . 7 . ' 8 . 7 . ' 7 . 8 . |
```
Keeps the offbeat stab in beats 1 and 2, then punches the beats in the last two beats and lands on a b7 that leans into the new section.

```pattern
style: ska
card: Caribbean/Synth/ska
genre: Caribbean
subgenre: ska
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-165
progression: | Am | G | F | E7 | Am | G | F | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 60..84
synth[triad]  : | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . | . . R+5+8 . ' . . 5+8+R . ' . . R+5+9 . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' R+5+9 . 5+8+9 . | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+8 . ' . . R+5+6 . ' . . 5+8+R . | . . R+5+8 . ' R+5+9 . 5+8+9 . ' R+5+6 . R+5+8 . ' R+5+b7 . . . |
synthVel      : | . . 8 . ' . . 7 . ' . . 8 . ' . . 7 . | . . 8 . ' . . 7 . ' . . 8 . ' . . 7 . | . . 8 . ' . . 7 . ' . . 8 . ' . . 7 . | . . 8 . ' . . 7 . ' . . 8 . ' 8 . 7 . | . . 8 . ' . . 7 . ' . . 8 . ' . . 7 . | . . 8 . ' . . 7 . ' . . 8 . ' . . 7 . | . . 8 . ' . . 7 . ' . . 8 . ' . . 7 . | . . 8 . ' 8 . 7 . ' 8 . 8 . ' 8 . . . |```
Bars 1, 2, 5 and 6 punch the offbeat; bar 3 turns the second stab over and adds a 9 on the third (2 steps); bar 4 fills its last beat with two stabs; bar 7 takes a 6 and an octave on the last two stabs (2 steps); bar 8 answers the horns with a two-beat run into the chorus.

```pattern
style: ska
card: Caribbean/Synth/ska
genre: Caribbean
subgenre: ska
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-165
progression: | C | Am | F | G | C | Am | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 60..84
synth[triad]  : | R+5+8 . R+5+8 . ' 5+8+R . R+5+8 . ' R+5+8 . 5+8+9 . ' R+5+8 . R+5+b7 . | R+5+8 . R+5+8 . ' 5+8+R . R+5+8 . ' R+5+8 . 5+8+9 . ' R+5+8 . R+5+b7 . | R+5+8 . R+5+8 . ' 5+8+R . R+5+9 . ' R+5+8 . 5+8+9 . ' R+5+8 . R+5+b7 . | R+5+8 . R+5+8 . ' 5+8+R . R+5+8 . ' R+5+8 . 5+8+9 . ' 5+8+9 . R+5+9 . | R+5+8 . R+5+8 . ' 5+8+R . R+5+8 . ' R+5+8 . 5+8+9 . ' R+5+8 . R+5+b7 . | R+5+8 . R+5+8 . ' 5+8+R . R+5+8 . ' R+5+8 . 5+8+9 . ' R+5+8 . R+5+b7 . | R+5+8 . R+5+8 . ' 5+8+R . R+5+9 . ' R+5+8 . 5+8+6 . ' R+5+8 . R+5+b7 . | R+5+8 . R+5+8 . ' 5+8+R . R+5+9 . ' 5+8+9 . R+5+8 . ' R+5+b7 . . . |
synthVel      : | 9 . 8 . ' 8 . 9 . ' 9 . 8 . ' 8 . 8 . | 9 . 8 . ' 8 . 9 . ' 9 . 8 . ' 8 . 8 . | 9 . 8 . ' 8 . 9 . ' 9 . 8 . ' 8 . 8 . | 9 . 8 . ' 8 . 9 . ' 9 . 8 . ' 8 . 8 . | 9 . 8 . ' 8 . 9 . ' 9 . 8 . ' 8 . 8 . | 9 . 8 . ' 8 . 9 . ' 9 . 8 . ' 8 . 8 . | 9 . 8 . ' 8 . 9 . ' 9 . 8 . ' 8 . 8 . | 9 . 8 . ' 8 . 9 . ' 9 . 8 . ' 9 . . . |```
Chorus lifts over verse8 with 8th-note horn punches on the beat and offbeat, higher velocity and a 9 on the top; bar 3 takes a 9 on the third stab (1 step); bar 4 fills the last beat with 9-5-8-9; bar 7 changes the third and fourth stabs (2 steps); bar 8 punches four 8ths and lands on b7.

## 2. rocksteady

```pattern
style: rocksteady
card: Caribbean/Synth/rocksteady
genre: Caribbean
subgenre: rocksteady
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
register: MIDI 52..76
synth[triad]  : | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
synthVel      : | 6 . . . ' . . . . ' . . . . ' . . . . |
```
Rocksteady anchor: one warm pad chord per bar, attacked on beat 1 and held for the whole bar, three notes with a 9 on top. The pad is the bed under the skank, not a rhythm part.

```pattern
style: rocksteady
card: Caribbean/Synth/rocksteady
genre: Caribbean
subgenre: rocksteady
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
register: MIDI 52..76
synth[triad]  : | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+6 ~ ~ ~ ' 9+5+R ~ ~ ~ |
synthVel      : | 6 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
Varies verseCell1 in 2 steps: the pad re-attacks on beat 3 with a 6 and again on beat 4 with a 9 on top, which is the small swell the soul sides use.

```pattern
style: rocksteady
card: Caribbean/Synth/rocksteady
genre: Caribbean
subgenre: rocksteady
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
register: MIDI 52..76
synth[triad]  : | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 . 5+8+9 . ' R+5+b7 ~ ~ ~ |
synthVel      : | 6 . . . ' . . . . ' 6 . 5 . ' 6 . . . |
```
Holds the pad through beat 2, then adds two stabs in beat 3 and a b7 pad in beat 4 that hangs into the next section.

## 3. reggae-one-drop

```pattern
style: reggae-one-drop
card: Caribbean/Synth/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 64..84
synth[mono]   : | . . . . ' . . 5 . ' 6 ~ 8 ~ ' 5 ~ . . |
synthVel      : | . . . . ' . . 6 . ' 7 . 7 . ' 6 . . . |
```
One-drop anchor: a melodica-like single line enters on the 'and' of 2, holds a 6 through beat 3, rises to the octave and falls back to the fifth. It answers the vocal and stays out of beat 1, where the bass hook lives.

```pattern
style: reggae-one-drop
card: Caribbean/Synth/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 64..84
synth[mono]   : | . . . . ' . . 6 . ' 6 ~ 8 ~ ' 5 ~ 6 . |
synthVel      : | . . . . ' . . 6 . ' 7 . 7 . ' 6 . 6 . |
```
Varies verseCell1 in 2 steps: the pickup rises to 6 and the phrase ends on a short 6 instead of holding the fifth, so it points into the next bar.

```pattern
style: reggae-one-drop
card: Caribbean/Synth/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 64..84
synth[mono]   : | . . . . ' . . 5 . ' 6 ~ 5 ~ ' 4 ~ A ~ |
synthVel      : | . . . . ' . . 6 . ' 6 . 6 . ' 5 . 6 . |
```
Keeps the same entry in beats 1 and 2, then walks 6-5-4-A in the last two beats to meet the next chord.

```pattern
style: reggae-one-drop
card: Caribbean/Synth/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-76
progression: | Am | G | F | E7 | Am | G | F | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 64..84
synth[mono]   : | . . . . ' . . 5 . ' 6 ~ 8 ~ ' 5 ~ . . | . . . . ' . . 5 . ' 6 ~ 8 ~ ' 5 ~ . . | . . . . ' . . 6 . ' 6 ~ 8 ~ ' 5 ~ 6 . | . . . . ' . . 5 . ' 6 ~ 8 ~ ' 6 ~ 5 . | . . . . ' . . 5 . ' 6 ~ 8 ~ ' 5 ~ . . | . . . . ' . . 5 . ' 6 ~ 8 ~ ' 5 ~ . . | . . . . ' . . 5 . ' 6 ~ 8 ~ ' 4 ~ . . | . . . . ' . . 6 8 ' 6 ~ 5 ~ ' 4 5 A ~ |
synthVel      : | . . . . ' . . 6 . ' 7 . 7 . ' 6 . . . | . . . . ' . . 6 . ' 7 . 7 . ' 6 . . . | . . . . ' . . 6 . ' 7 . 7 . ' 6 . 6 . | . . . . ' . . 6 . ' 7 . 7 . ' 6 . 6 . | . . . . ' . . 6 . ' 7 . 7 . ' 6 . . . | . . . . ' . . 6 . ' 7 . 7 . ' 6 . . . | . . . . ' . . 6 . ' 7 . 6 . ' 6 . . . | . . . . ' . . 7 8 ' 8 . 7 . ' 6 6 7 . |```
Bars 1, 2, 5 and 6 state the melodica phrase; bar 3 changes the pickup and the phrase end (2 steps); bar 4 turns the last beat into a 5-6 answer; bar 7 turns the phrase end down 8-4 (1 step); bar 8 climbs 6-8-5-4-5-A into the chorus.

```pattern
style: reggae-one-drop
card: Caribbean/Synth/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-76
progression: | C | Am | F | G | C | Am | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 64..86
synth[mono]   : | . . . . ' . . 8 7 ' 8 ~ 6 ~ ' 5 ~ . . | . . . . ' . . 8 7 ' 8 ~ 6 ~ ' 5 ~ . . | . . . . ' . . 8 7 ' 8 ~ 9 ~ ' 6 ~ 5 . | . . . . ' . . 8 7 ' 8 ~ 6 ~ ' 5 ~ 6 . | . . . . ' . . 8 7 ' 8 ~ 6 ~ ' 5 ~ . . | . . . . ' . . 8 7 ' 8 ~ 6 ~ ' 5 ~ . . | . . . . ' . . 8 7 ' 8 ~ 8 ~ ' 5 6 5 . | . . . . ' . . 8 7 ' 8 ~ 6 ~ ' 5 6 8 ~ |
synthVel      : | . . . . ' . . 8 7 ' 9 . 7 . ' 7 . . . | . . . . ' . . 8 7 ' 9 . 7 . ' 7 . . . | . . . . ' . . 8 7 ' 9 . 7 . ' 7 . 7 . | . . . . ' . . 8 7 ' 9 . 7 . ' 7 . 8 . | . . . . ' . . 8 7 ' 9 . 7 . ' 7 . . . | . . . . ' . . 8 7 ' 9 . 7 . ' 7 . . . | . . . . ' . . 8 7 ' 9 . 8 . ' 7 7 7 . | . . . . ' . . 8 7 ' 9 . 8 . ' 7 7 8 . |```
Chorus lifts over verse8 into the upper octave with a two-note pickup, a held 8 on beat 3, a 9 on the 'a' of 3 and a 6 or 5 on beat 4; bar 3 takes the 9 and a 6 (3 steps); bar 4 ends on 6; bar 7 takes an 8 and a 6-5 turn (3 steps); bar 8 climbs 8-6-5-6-8 into the next section.

## 4. rockers

```pattern
style: rockers
card: Caribbean/Synth/rockers
genre: Caribbean
subgenre: rockers
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
register: MIDI 60..84
synth[triad]  : | . . . . ' R+5+8 ~ . . ' . . . . ' R+5+9 ~ . . |
synthVel      : | . . . . ' 8 . . . ' . . . . ' 8 . . . |
```
Rockers anchor: synth brass hits on beats 2 and 4 and holds for two steps, with an octave on the first and a 9 on the second. The stabs answer the skank from above instead of doubling it.

```pattern
style: rockers
card: Caribbean/Synth/rockers
genre: Caribbean
subgenre: rockers
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
register: MIDI 60..84
synth[triad]  : | . . . . ' R+5+9 ~ . . ' . . . . ' 5+8+9 ~ . . |
synthVel      : | . . . . ' 8 . . . ' . . . . ' 8 . . . |
```
Varies verseCell1 in 2 steps: the beat-2 stab gains a 9 and the beat-4 stab moves to a 5-8-9 top.

```pattern
style: rockers
card: Caribbean/Synth/rockers
genre: Caribbean
subgenre: rockers
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
register: MIDI 60..84
synth[triad]  : | . . . . ' R+5+8 ~ . . ' R+5+9 . 5+8+9 . ' R+5+b7 ~ . . |
synthVel      : | . . . . ' 8 . . . ' 8 . 8 . ' 8 . . . |
```
Keeps the beat-2 stab, adds two stabs in beat 3 and a b7 in beat 4 that turns the phrase.

## 5. steppers

```pattern
style: steppers
card: Caribbean/Synth/steppers
genre: Caribbean
subgenre: steppers
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
register: MIDI 48..72
synth[mono]   : | R . 5 . ' 8 . 5 . ' R . 5 . ' 8 . 5 . |
synthVel      : | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . |
```
Steppers anchor: a single-line synth arpeggio on the 8ths, root to fifth to octave, running through the whole bar. It doubles the bass pulse and never stops, which is the steppers signature above the kit.

```pattern
style: steppers
card: Caribbean/Synth/steppers
genre: Caribbean
subgenre: steppers
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
register: MIDI 48..72
synth[mono]   : | R . 5 . ' 8 . 5 . ' 5 . 8 . ' R . 5 . |
synthVel      : | 7 . 5 . ' 6 . 5 . ' 5 . 6 . ' 7 . 5 . |
```
Varies verseCell1 in 2 steps: the order of the last two pairs swaps, so the arpeggio turns over at beat 3 and comes back to the root on beat 4.

```pattern
style: steppers
card: Caribbean/Synth/steppers
genre: Caribbean
subgenre: steppers
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
register: MIDI 48..72
synth[mono]   : | R . 5 . ' 8 . 5 . ' 8 . b7 . ' 6 . A ~ |
synthVel      : | 7 . 5 . ' 6 . 5 . ' 7 . 6 . ' 6 . 7 . |
```
Keeps the arpeggio in beats 1 and 2, then walks 8-b7-6-A in the last two beats to meet the next chord.

## 6. dub

```pattern
style: dub
card: Caribbean/Synth/dub
genre: Caribbean
subgenre: dub
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 40..52
synth[mono]   : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel      : | 8 . . . ' . . . . ' 6 . . . ' . . . . |
```
Dub anchor: a sub drone on the root, held for four steps, and a fifth held for four. Two events per bar, both long enough that the delay repeats them after the note has stopped.

```pattern
style: dub
card: Caribbean/Synth/dub
genre: Caribbean
subgenre: dub
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 40..52
synth[mono]   : | R ~ ~ ~ ' ~ ~ ~ ~ ' b7 ~ ~ ~ ' ~ ~ 4 ~ |
synthVel      : | 8 . . . ' . . . . ' 6 . . . ' . . 5 . |
```
Varies verseCell1 in 2 steps: the second note falls to b7 and a short 4 answers on the 'a' of 4, which the mix can echo.

```pattern
style: dub
card: Caribbean/Synth/dub
genre: Caribbean
subgenre: dub
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 40..52
synth[mono]   : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ . . ' b7 ~ A ~ |
synthVel      : | 8 . . . ' . . . . ' 6 . . . ' 6 . 7 . |
```
Holds the root through beat 2, then turns with a short fifth and a b7 to A in the last two beats.

## 7. dancehall

```pattern
style: dancehall
card: Caribbean/Synth/dancehall
genre: Caribbean
subgenre: dancehall
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
register: MIDI 60..84
synth[mono]   : | . . R . ' . . 8 . ' . . R . ' . . 5 . |
synthVel      : | . . 8 . ' . . 7 . ' . . 8 . ' . . 7 . |
```
Dancehall anchor: a short digital lead figure on the offbeat 8ths, root and octave, with a fifth at the end of the bar. Quantised and dry; the lead is a riddim hook, not a melody.

```pattern
style: dancehall
card: Caribbean/Synth/dancehall
genre: Caribbean
subgenre: dancehall
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
register: MIDI 60..84
synth[mono]   : | . . 8 . ' . . 8 . ' . . R . ' . . 6 . |
synthVel      : | . . 8 . ' . . 7 . ' . . 8 . ' . . 7 . |
```
Varies verseCell1 in 2 steps: the first note pops to the octave and the last becomes a 6, which is the small turn in the riddim.

```pattern
style: dancehall
card: Caribbean/Synth/dancehall
genre: Caribbean
subgenre: dancehall
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
register: MIDI 60..84
synth[mono]   : | . . R . ' . . 8 . ' 5 . b7 . ' 6 . A . |
synthVel      : | . . 8 . ' . . 7 . ' 7 . 6 . ' 6 . 7 . |
```
Keeps the two stabs in beats 1 and 2, then steps down 5-b7-6-A in the last two beats for the next riddim.

## 8. soca

```pattern
style: soca
card: Caribbean/Synth/soca
genre: Caribbean
subgenre: soca
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
register: MIDI 60..84
synth[triad]  : | . . R+5+8 . ' . . R+5+9 . ' . . R+5+8 . ' . . 5+8+9 . |
synthVel      : | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . |
```
Soca anchor: synth brass stabs on every offbeat 8th, three notes each, an octave above the keys. Short and bright, so the stabs sit on top of the four-on-the-floor without covering the horns.

```pattern
style: soca
card: Caribbean/Synth/soca
genre: Caribbean
subgenre: soca
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
register: MIDI 60..84
synth[triad]  : | . . R+5+8 . ' . . 5+8+9 . ' . . R+5+9 . ' . . 5+8+9 . |
synthVel      : | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . |
```
Varies verseCell1 in 2 steps: the second stab moves to a 5-8-9 top and the third gains a 9.

```pattern
style: soca
card: Caribbean/Synth/soca
genre: Caribbean
subgenre: soca
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
register: MIDI 60..84
synth[triad]  : | . . R+5+8 . ' . . R+5+9 . ' . . 5+8+9 . ' . . R+5+b7 . |
synthVel      : | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . |
```
Keeps the offbeat stabs, adds a 9 on the second and lands the last offbeat on a b7.

## 9. calypso

```pattern
style: calypso
card: Caribbean/Synth/calypso
genre: Caribbean
subgenre: calypso
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 64..84
synth[mono]   : | R ~ . 5 ' . . R . ' 5 ~ 8 ~ ' 5 . A . |
synthVel      : | 7 . . 6 ' . . 6 . ' 6 . 7 . ' 6 . 6 . |
```
Calypso anchor: a steel-pan-like single line that walks root, fifth, root, octave and a chromatic approach. It answers the vocal and leaves the comp to the piano and the guitar.

```pattern
style: calypso
card: Caribbean/Synth/calypso
genre: Caribbean
subgenre: calypso
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 64..84
synth[mono]   : | R ~ . 3 ' . . R . ' 5 ~ 8 ~ ' 5 . 6 . |
synthVel      : | 7 . . 6 ' . . 6 . ' 6 . 7 . ' 6 . 6 . |
```
Varies verseCell1 in 2 steps: the pickup becomes the third and the last approach becomes a 6, which is the softer pan answer.

```pattern
style: calypso
card: Caribbean/Synth/calypso
genre: Caribbean
subgenre: calypso
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 64..84
synth[mono]   : | R ~ . 5 ' . . R . ' 5 ~ 8 ~ ' b7 ~ A ~ |
synthVel      : | 7 . . 6 ' . . 6 . ' 6 . 7 . ' 6 . 7 . |
```
Keeps the walk in beats 1 and 2, then climbs 5-8-b7-A in the last two beats.

## 10. zouk

```pattern
style: zouk
card: Caribbean/Synth/zouk
genre: Caribbean
subgenre: zouk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
register: MIDI 56..84
synth[triad]  : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ R+5+9 ' ~ ~ ~ 5+8+9 |
synthVel      : | 7 . . . ' . . . . ' . . . 8 ' . . . 8 |
```
Zouk anchor: a wide pad held across the bar with two 16th pushes on the 'a' of 3 and the 'a' of 4, so the synth breathes with the ti-bwa instead of sitting still.

```pattern
style: zouk
card: Caribbean/Synth/zouk
genre: Caribbean
subgenre: zouk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
register: MIDI 56..84
synth[triad]  : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ 5+8+9 ' ~ ~ ~ R+5+6 |
synthVel      : | 7 . . . ' . . . . ' . . . 8 ' . . . 8 |
```
Varies verseCell1 in 2 steps: the first push moves to a 5-8-9 top and the last takes a 6, which softens the end of the bar.

```pattern
style: zouk
card: Caribbean/Synth/zouk
genre: Caribbean
subgenre: zouk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
register: MIDI 56..84
synth[triad]  : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ R+5+9 ' ~ ~ ~ R+5+b7 |
synthVel      : | 7 . . . ' . . . . ' . . . 8 ' . . . 8 |
```
Holds the pad through beat 2, pushes on the 'a' of 3 and lands the last push on a b7 into the next section.
