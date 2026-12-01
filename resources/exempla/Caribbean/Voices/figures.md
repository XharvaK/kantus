# Caribbean / Voices: Pattern Figures

Structure-only idiomatic backing-vocal figures for all ten Caribbean styles, in 4/4 with 16th-note steps and 4+4+4+4 grouping. Every bar carries its group separators. Voicings are `[triad]`, `[cluster]` and `[mono]`, and every stack matches its label. Long vowels are written with `~`; the syllable and vowel shape are named in the cards. Real timing and velocity curves are measured separately from recorded performances (see `_datasets/`).

## 1. ska

```pattern
style: ska
card: Caribbean/Voices/ska
genre: Caribbean
subgenre: ska
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
register: MIDI 48..79
voices[triad] : | . . R+5+8 . ' . . . . ' . . R+5+8 . ' . . . . |
voicesVel : | . . 7 . ' . . . . ' . . 6 . ' . . . . |
```
Ska anchor: a three-note triad on the 'and' of 1 and 3 (steps 3 and 11), one step each, with the vowel 'oh'. The group answers the lead and cuts off before the next beat.

```pattern
style: ska
card: Caribbean/Voices/ska
genre: Caribbean
subgenre: ska
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
register: MIDI 48..79
voices[triad] : | . . R+5+8 . ' . . R+5+8 ~ ' . . R+5+8 . ' . . . . |
voicesVel : | . . 7 . ' . . 7 . ' . . 6 . ' . . . . |
```
Varies verseCell1 in 2 steps: a third answer is added on the 'and' of 2 and held through the 'a' of 2.

```pattern
style: ska
card: Caribbean/Voices/ska
genre: Caribbean
subgenre: ska
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
register: MIDI 48..79
voices[triad] : | . . R+5+8 . ' . . R+5+8 . ' R+5+8 . R+5+9 . ' 5+8+R . R+5+8 . |
voicesVel : | . . 7 . ' . . 7 . ' 8 . 8 . ' 8 . 8 . |
```
Keeps the two offbeat answers, then turns the last two beats into four short 'hey' stabs.

```pattern
style: ska
card: Caribbean/Voices/ska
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
voices[triad] : | . . R+5+8 . ' . . . . ' . . R+5+8 . ' . . . . | . . R+5+8 . ' . . . . ' . . R+5+8 . ' . . . . | . . R+5+8 . ' . . R+5+8 ~ ' . . R+5+8 . ' . . . . | . . R+5+8 . ' . . . . ' . . R+5+8 . ' R+5+8 R+5+9 5+8+R R+5+8 | . . R+5+8 . ' . . . . ' . . R+5+8 . ' . . . . | . . R+5+8 . ' . . . . ' . . R+5+8 . ' . . . . | . . R+5+8 . ' . . . . ' . . R+5+8 . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+8 ~ ' 5+8+R R+5+9 R+5+8 R+5+6 ' R+5+8 R+5+9 5+8+R R+5+8 |
voicesVel : | . . 7 . ' . . . . ' . . 6 . ' . . . . | . . 7 . ' . . . . ' . . 6 . ' . . . . | . . 7 . ' . . 7 . ' . . 6 . ' . . . . | . . 7 . ' . . . . ' . . 6 . ' 8 8 8 8 | . . 7 . ' . . . . ' . . 6 . ' . . . . | . . 7 . ' . . . . ' . . 6 . ' . . . . | . . 7 . ' . . . . ' . . 6 . ' . . 8 . | . . 7 . ' . . 7 . ' 8 8 8 8 ' 8 8 9 9 |```
Bars 1, 2, 5 and 6 are the same two offbeat answers. Bar 3 adds a third answer on the 'and' of 2 and holds it (2 steps). Bar 4 turns the last beat into four short 'hey' stabs (4 steps). Bar 7 adds a single answer on the 'and' of 4 (1 step). Bar 8 runs a shout from the 'a' of 2 through beat 4 and lands on the tonic.

```pattern
style: ska
card: Caribbean/Voices/ska
genre: Caribbean
subgenre: ska
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-165
progression: | C | Am | F | G | C | Am | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..79
voices[triad] : | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+9 . ' . . R+5+8 . ' . . 5+8+R . | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' R+5+8 R+5+9 5+8+R R+5+8 | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . | . . R+5+9 . ' . . R+5+8 . ' . . R+5+6 . ' . . R+5+8 . | . . R+5+8 . ' . . R+5+8 . ' R+5+8 R+5+9 5+8+R R+5+6 ' R+5+8 R+5+9 5+8+R R+5+8 |
voicesVel : | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . | . . 8 . ' . . 8 . ' . . 8 . ' 9 9 9 9 | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . | . . 8 . ' . . 8 . ' 9 9 9 9 ' 9 9 9 9 |```
The chorus lifts with all four offbeat answers present and a higher velocity. Bars 1, 2, 5 and 6 are identical. Bar 3 opens the second answer to a 9 and turns the fourth to a 5-8-R (2 steps). Bar 4 fills the last beat with four stabs (4 steps). Bar 7 opens the first answer to a 9 and takes a 6 on the third (2 steps). Bar 8 runs eight shouts from beat 3 through the 'a' of 4 and lands on the tonic.

## 2. rocksteady

```pattern
style: rocksteady
card: Caribbean/Voices/rocksteady
genre: Caribbean
subgenre: rocksteady
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
register: MIDI 48..76
voices[triad] : | . . . . ' R+5+8 ~ . . ' . . . . ' R+5+8 ~ . . |
voicesVel : | . . . . ' 6 . . . ' . . . . ' 6 . . . |
```
Rocksteady anchor: long 'ooh' pads on beats 2 and 4 (steps 5 and 13), each held two steps and released before the next entry.

```pattern
style: rocksteady
card: Caribbean/Voices/rocksteady
genre: Caribbean
subgenre: rocksteady
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
register: MIDI 48..76
voices[triad] : | . . . . ' R+5+9 ~ . . ' . . . . ' R+5+6 ~ . . |
voicesVel : | . . . . ' 6 . . . ' . . . . ' 6 . . . |
```
Varies verseCell1 in 2 steps: the beat-2 pad gains a 9 and the beat-4 pad takes a 6.

```pattern
style: rocksteady
card: Caribbean/Voices/rocksteady
genre: Caribbean
subgenre: rocksteady
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
register: MIDI 48..76
voices[triad] : | . . . . ' R+5+8 ~ . . ' R+5+8 ~ . . ' R+5+9 ~ . . |
voicesVel : | . . . . ' 6 . . . ' 6 . . . ' 6 . . . |
```
Keeps the two pads, then adds a third entry on beat 3 and a 9 on beat 4, both held, into the chorus.

## 3. reggae-one-drop

```pattern
style: reggae-one-drop
card: Caribbean/Voices/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 48..76
voices[triad] : | . . . . ' . . . . ' R+5+8 ~ ~ ~ ' . . . . |
voicesVel : | . . . . ' . . . . ' 6 . . . ' . . . . |
```
One-drop anchor: a three-part 'ooh' on beat 3, held four steps. Nothing on beat 1; the group enters with the drop.

```pattern
style: reggae-one-drop
card: Caribbean/Voices/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 48..76
voices[triad] : | . . . . ' . . . . ' R+5+9 ~ ~ ~ ' . . . R+5+8 |
voicesVel : | . . . . ' . . . . ' 6 . . . ' . . . 5 |
```
Varies verseCell1 in 2 steps: the chord gains a 9 and a short answer is added on the 'a' of 4.

```pattern
style: reggae-one-drop
card: Caribbean/Voices/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 48..76
voices[triad] : | . . . . ' . . . . ' R+5+8 ~ ~ ~ ' . R+5+8 ~ ~ |
voicesVel : | . . . . ' . . . . ' 6 . . . ' . 5 . . |
```
Keeps the beat-3 pad, then adds a second pad on the 'a' of 3 and holds it through the 'a' of 4.

## 4. rockers

```pattern
style: rockers
card: Caribbean/Voices/rockers
genre: Caribbean
subgenre: rockers
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
register: MIDI 48..79
voices[cluster] : | . . . . ' . . . . ' R+5+8+9 ~ ~ ~ ' . . . . |
voicesVel : | . . . . ' . . . . ' 7 . . . ' . . . . |
```
Rockers anchor: a four-part cluster on beat 3, held four steps. The group is fuller and darker than a one-drop.

```pattern
style: rockers
card: Caribbean/Voices/rockers
genre: Caribbean
subgenre: rockers
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
register: MIDI 48..79
voices[cluster] : | . . . . ' . . . . ' R+5+8+b7 ~ ~ ~ ' . . . R+5+8+9 |
voicesVel : | . . . . ' . . . . ' 7 . . . ' . . . 6 |
```
Varies verseCell1 in 2 steps: the cluster takes a b7 and a short answer is added on the 'a' of 4.

```pattern
style: rockers
card: Caribbean/Voices/rockers
genre: Caribbean
subgenre: rockers
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
register: MIDI 48..79
voices[cluster] : | . . . . ' . . . . ' R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ |
voicesVel : | . . . . ' . . . . ' 7 . . . ' 7 . . . |
```
Keeps the beat-3 cluster, then adds a second cluster on beat 4 and holds it into the next section.

## 5. steppers

```pattern
style: steppers
card: Caribbean/Voices/steppers
genre: Caribbean
subgenre: steppers
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
register: MIDI 48..79
voices[triad] : | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . |
voicesVel : | . . 8 . ' . . 7 . ' . . 8 . ' . . 7 . |
```
Steppers anchor: four short 'ah' stabs on the offbeat 8ths (steps 3, 7, 11 and 15), one step each. The group is a rhythm instrument.

```pattern
style: steppers
card: Caribbean/Voices/steppers
genre: Caribbean
subgenre: steppers
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
register: MIDI 48..79
voices[triad] : | . . R+5+8 . ' . . R+5+9 . ' . . R+5+8 . ' . . R+5+6 . |
voicesVel : | . . 8 . ' . . 7 . ' . . 8 . ' . . 7 . |
```
Varies verseCell1 in 2 steps: the second stab gains a 9 and the last takes a 6.

```pattern
style: steppers
card: Caribbean/Voices/steppers
genre: Caribbean
subgenre: steppers
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
register: MIDI 48..79
voices[triad] : | . . R+5+8 . ' . . R+5+9 . ' R+5+8 . R+5+9 . ' R+5+8 . R+5+b7 . |
voicesVel : | . . 8 . ' . . 7 . ' 9 . 9 . ' 9 . 9 . |
```
Keeps the offbeat stabs, then turns the last two beats into four stabs with a b7 on the 'and' of 4.

## 6. dub

```pattern
style: dub
card: Caribbean/Voices/dub
genre: Caribbean
subgenre: dub
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 48..72
voices[mono] : | . . . . ' . . . . ' R ~ ~ ~ ' ~ ~ . . |
voicesVel : | . . . . ' . . . . ' 5 . . . ' . . . . |
```
Dub anchor: one long note on beat 3, held six steps, with the vowel 'oh'. No second phrase; the delay tail is the event.

```pattern
style: dub
card: Caribbean/Voices/dub
genre: Caribbean
subgenre: dub
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 48..72
voices[mono] : | . . . . ' . . . . ' b3 ~ ~ ~ ' ~ ~ . R |
voicesVel : | . . . . ' . . . . ' 5 . . . ' . . . 4 |
```
Varies verseCell1 in 2 steps: the long note drops to b3 and a short tonic answers on the 'a' of 4.

```pattern
style: dub
card: Caribbean/Voices/dub
genre: Caribbean
subgenre: dub
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 48..72
voices[mono] : | . . . . ' . . . . ' R ~ ~ ~ ' . . b7 ~ |
voicesVel : | . . . . ' . . . . ' 5 . . . ' . . 5 . |
```
Keeps the long note on beat 3, then adds a b7 on the 'and' of 4 and holds it into the delay.

## 7. dancehall

```pattern
style: dancehall
card: Caribbean/Voices/dancehall
genre: Caribbean
subgenre: dancehall
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
register: MIDI 52..79
voices[triad] : | . . . . ' . . . . ' . . R+5+8 . ' . . . . |
voicesVel : | . . . . ' . . . . ' . . 8 . ' . . . . |
```
Dancehall anchor: one clipped three-part 'hey' on the 'and' of 3 (step 11), one step. The rest of the bar is empty.

```pattern
style: dancehall
card: Caribbean/Voices/dancehall
genre: Caribbean
subgenre: dancehall
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
register: MIDI 52..79
voices[triad] : | . . R+5+9 . ' . . . . ' . . 5+8+R . ' . . . . |
voicesVel : | . . 8 . ' . . . . ' . . 8 . ' . . . . |
```
Varies verseCell1 in 2 steps: a second shout is added on the 'and' of 1 and the answer on the 'and' of 3 turns to a 5-8-R.

```pattern
style: dancehall
card: Caribbean/Voices/dancehall
genre: Caribbean
subgenre: dancehall
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
register: MIDI 52..79
voices[triad] : | . . R+5+8 . ' . . R+5+9 . ' . . R+5+8 . ' . . R+5+b7 . |
voicesVel : | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . |
```
Keeps the shout, then adds a 9 on the 'and' of 2 and a b7 on the 'and' of 4 to turn into the next riddim.

## 8. soca

```pattern
style: soca
card: Caribbean/Voices/soca
genre: Caribbean
subgenre: soca
part: verseCell1
same_as: Caribbean/Voices/steppers
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
register: MIDI 52..82
voices[triad] : | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . |
voicesVel : | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . |```
Soca anchor: four bright 'eh' stabs on the offbeat 8ths (steps 3, 7, 11 and 15), one step each. The group answers the lead. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: soca
card: Caribbean/Voices/soca
genre: Caribbean
subgenre: soca
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
register: MIDI 52..82
voices[triad] : | . . R+5+8 . ' . . R+5+9 . ' . . R+5+8 . ' . . R+5+6 . |
voicesVel : | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . |
```
Varies verseCell1 in 2 steps: the second shout gains a 9 and the last takes a 6.

```pattern
style: soca
card: Caribbean/Voices/soca
genre: Caribbean
subgenre: soca
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
register: MIDI 52..82
voices[triad] : | . . R+5+8 . ' . . R+5+9 . ' R+5+8 . R+5+9 . ' R+5+8 . R+5+b7 . |
voicesVel : | . . 8 . ' . . 8 . ' 9 . 9 . ' 9 . 9 . |
```
Keeps the offbeat shouts, then turns the last two beats into four shouts with a b7 on the 'and' of 4.

## 9. calypso

```pattern
style: calypso
card: Caribbean/Voices/calypso
genre: Caribbean
subgenre: calypso
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 48..79
voices[triad] : | . . . . ' R+5+8 ~ . . ' . . . . ' 5+8+R ~ . . |
voicesVel : | . . . . ' 6 . . . ' . . . . ' 6 . . . |
```
Calypso anchor: a harmonized answer on beat 2, held two steps, and a second answer on beat 4, held two. The group sings a vowel under the lead.

```pattern
style: calypso
card: Caribbean/Voices/calypso
genre: Caribbean
subgenre: calypso
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 48..79
voices[triad] : | . . . . ' R+5+9 ~ . . ' . . . . ' R+5+6 ~ . . |
voicesVel : | . . . . ' 6 . . . ' . . . . ' 6 . . . |
```
Varies verseCell1 in 2 steps: the beat-2 answer gains a 9 and the beat-4 answer takes a 6.

```pattern
style: calypso
card: Caribbean/Voices/calypso
genre: Caribbean
subgenre: calypso
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 48..79
voices[triad] : | . . . . ' R+5+8 ~ . . ' R+5+8 ~ . . ' R+5+b7 ~ . . |
voicesVel : | . . . . ' 6 . . . ' 6 . . . ' 6 . . . |
```
Keeps the first answer, then adds a chord on beat 3 and a b7 on beat 4, both held, into the tag.

## 10. zouk

```pattern
style: zouk
card: Caribbean/Voices/zouk
genre: Caribbean
subgenre: zouk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
register: MIDI 48..84
voices[cluster] : | . . . . ' R+5+8+9 ~ ~ . ' . . . . ' R+5+8+9 ~ ~ . |
voicesVel : | . . . . ' 6 . . . ' . . . . ' 6 . . . |
```
Zouk anchor: two lush four-part clusters on the 'and' of 2 and 4 (steps 5 and 13), each held three steps. The group is a pad under the lead.

```pattern
style: zouk
card: Caribbean/Voices/zouk
genre: Caribbean
subgenre: zouk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
register: MIDI 48..84
voices[cluster] : | . . . . ' R+5+8+6 ~ ~ . ' . . . . ' R+5+8+b7 ~ ~ . |
voicesVel : | . . . . ' 6 . . . ' . . . . ' 6 . . . |
```
Varies verseCell1 in 2 steps: the first cluster takes a 6 and the second takes a b7.

```pattern
style: zouk
card: Caribbean/Voices/zouk
genre: Caribbean
subgenre: zouk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
register: MIDI 48..84
voices[cluster] : | . . . . ' R+5+8+9 ~ ~ . ' R+5+8+9 ~ ~ . ' R+5+8+b7 ~ ~ . |
voicesVel : | . . . . ' 6 . . . ' 6 . . . ' 6 . . . |
```
Keeps the two clusters, then adds a third on beat 3 and a b7 on beat 4, both held, into the chorus.
