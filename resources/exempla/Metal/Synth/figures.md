# Metal / Synth: Pattern Figures

Structure-only idiomatic synth figures for all twelve Metal styles. The synth covers the riff in three ways: a sub or choir drone holding the root while the guitar moves, a pad doubling the power chord, or a lead line doubling the riff an octave up. In thrash, death, black and sludge it is an optional colour layer, not a core instrument. Real timing and velocity come from recordings (see `_datasets/`); no dataset lists Metal/Synth.

## 1. doom-metal

```pattern
style: doom-metal
card: Metal/Synth/doom-metal
genre: Metal
subgenre: doom-metal
part: verseCell1
same_as: African/Synth/mbalax
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
register: MIDI 40..72
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel     : | 5 . . . ' . . . . ' 4 . . . ' . . . . |```
Slow minor pad doubling the doom riff: a three-note triad swells on beat 1 and holds for half the bar, then answers on beat 3 with the same triad. The synth stays under the guitar's midrange and only supports the riff. Register 40..72. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: doom-metal
card: Metal/Synth/doom-metal
genre: Metal
subgenre: doom-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
register: MIDI 40..72
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+8 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel     : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the second swell opens the top of the triad to the octave, so the pad widens without moving the root.

```pattern
style: doom-metal
card: Metal/Synth/doom-metal
genre: Metal
subgenre: doom-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
register: MIDI 40..72
synth[triad] : | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ |
synthVel     : | 5 . . . ' 4 . . . ' 5 . . . ' 4 . . . |
```
One bar: the pad swells hold beats 1 and 2, then four quarter-note triads turn the last two beats around.

```pattern
style: doom-metal
card: Metal/Synth/doom-metal
genre: Metal
subgenre: doom-metal
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
progression: | Em | Em | C | C | Em | Em | C | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..72
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+8 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ R+3+5 ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+8 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+8 ~ R+3+5 ~ ' R+3+5 ~ R+3+5 ~ |
synthVel     : | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' 5 . . . | 5 . . . ' . . . . ' 4 . . . ' 5 . 5 . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' 5 . . . | 5 . . . ' . . . . ' 4 . 5 . ' 5 . 5 . |```
Bars 1, 2, 5 and 6 hold the two slow triad swells; bar 3 opens the second swell to the octave and adds a triad at the phrase end (2 steps); bar 4 answers with two triads in the last group; bar 7 repeats the lift; bar 8 opens the second swell to the octave and adds triads on the 'and' of 3, beat 4 and the 'and' of 4.

```pattern
style: doom-metal
card: Metal/Synth/doom-metal
genre: Metal
subgenre: doom-metal
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
progression: | Em | C | G | D | Em | C | D | Em |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..72
synth[triad] : | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 R+3+5 ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 R+3+5 ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ R+3+5 ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 R+3+5 ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 R+3+5 ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+8 ~ R+3+5 ~ ' R+3+8 ~ R+3+5 ~ |
synthVel     : | 6 . . . ' 5 . . . ' 6 . . . ' 5 . . . | 6 . . . ' 5 . . . ' 6 . . . ' 5 . . . | 6 . . . ' 5 6 . . ' 6 . . . ' 5 5 . . | 6 . . . ' 5 . . . ' 6 . . . ' 6 . 5 . | 6 . . . ' 5 . . . ' 6 . . . ' 5 . . . | 6 . . . ' 5 . . . ' 6 . . . ' 5 . . . | 6 . . . ' 5 6 . . ' 6 . . . ' 5 5 . . | 6 . . . ' 5 . . . ' 6 . 6 . ' 6 . 6 . |```
Chorus8 lifts over verse8 with four quarter-note triads instead of two swells and a brighter filter; bar 3 adds triads on the 'and' of 2 and the 'and' of 4 (2 steps), bar 4 answers with one triad in the last group, bar 7 repeats the bar 3 lift, bar 8 opens the second triad to the octave and adds triads on the 'and' of 3, beat 4 and the 'and' of 4.

## 2. sludge

```pattern
style: sludge
card: Metal/Synth/sludge
genre: Metal
subgenre: sludge
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-86
register: MIDI 40..67
synth[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel       : | 4 . . . ' . . . . ' 5 . . . ' . . . . |
```
Dirty drone pad doubling the sludge riff: a three-note cluster (root, fifth, octave) holds for half a bar at a time, deliberately flat and buzzy, so the synth thickens the bass instead of competing with it. Register 40..67.

```pattern
style: sludge
card: Metal/Synth/sludge
genre: Metal
subgenre: sludge
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-86
register: MIDI 40..67
synth[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+b7 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel       : | 4 . . . ' . . . . ' 5 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the second drone adds the flat seventh to the cluster, the dissonance a sludge band would lean on.

```pattern
style: sludge
card: Metal/Synth/sludge
genre: Metal
subgenre: sludge
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-86
register: MIDI 40..67
synth[cluster] : | R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ |
synthVel       : | 4 . . . ' 5 . . . ' 4 . . . ' 4 . . . |
```
One bar: the drones hold beats 1 and 2, then four quarter-note clusters turn the last two beats around.

## 3. thrash

```pattern
style: thrash
card: Metal/Synth/thrash
genre: Metal
subgenre: thrash
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-210
register: MIDI 52..88
synth[mono] : | R . R R ' R . R R ' 5 . 5 5 ' R . b7 A |
synthVel    : | 8 . 6 6 ' 7 . 6 6 ' 7 . 6 6 ' 7 . 6 6 |
```
Thin saw lead doubling the thrash riff an octave above the guitar: one note at a time, same gallop and chromatic approach as the bass. Classic thrash has no synth in the lineup, so this is an optional colour layer, not a core part. Register 52..88.

```pattern
style: thrash
card: Metal/Synth/thrash
genre: Metal
subgenre: thrash
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-210
register: MIDI 52..88
synth[mono] : | R . R R ' R . R R ' 8 . 5 5 ' R . 6 A |
synthVel    : | 8 . 6 6 ' 7 . 6 6 ' 7 . 6 6 ' 7 . 6 6 |
```
Varies verseCell1 in 2 steps: takes the beat-3 fifth up an octave and the flat seventh down to a sixth.

```pattern
style: thrash
card: Metal/Synth/thrash
genre: Metal
subgenre: thrash
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-210
register: MIDI 52..88
synth[mono] : | R . R . ' R . R . ' 5 . b7 . ' 6 . A . |
synthVel    : | 8 . 6 . ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . |
```
One bar: the 8th-note unison line holds beats 1 and 2, then fifth, flat seventh, sixth and approach note turn the last two beats around.

## 4. death-metal

```pattern
style: death-metal
card: Metal/Synth/death-metal
genre: Metal
subgenre: death-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 190-244
register: MIDI 40..64
synth[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' b5 ~ ~ ~ ' R ~ b7 ~ |
synthVel    : | 6 . . . ' . . . . ' 6 . . . ' 6 . 5 . |
```
Low choir or sub drone under the death metal riff: single notes only, root, tritone and flat seventh, held long so the tremolo guitars keep the movement. Death metal rarely uses synth, so the layer is an intro/outro texture. Register 40..64.

```pattern
style: death-metal
card: Metal/Synth/death-metal
genre: Metal
subgenre: death-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 190-244
register: MIDI 40..64
synth[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' b5 ~ ~ ~ ' 5 ~ b7 ~ |
synthVel    : | 6 . . . ' . . . . ' 6 . . . ' 6 . 5 . |
```
Varies verseCell1 in 1 step: the last root drops to the fifth, so the drone opens at the end of the bar.

```pattern
style: death-metal
card: Metal/Synth/death-metal
genre: Metal
subgenre: death-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 190-244
register: MIDI 40..64
synth[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' b5 ~ ~ ~ ' 5 ~ A ~ |
synthVel    : | 6 . . . ' . . . . ' 6 . . . ' 6 . 5 . |
```
One bar: the low drone holds beats 1 and 2, then tritone, fifth and approach note turn the last two beats around.

## 5. black-metal

```pattern
style: black-metal
card: Metal/Synth/black-metal
genre: Metal
subgenre: black-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-212
register: MIDI 60..88
synth[open5] : | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
synthVel     : | 4 . . . ' 3 . . . ' 4 . . . ' 3 . . . |
```
Cold high pad doubling the black metal tremolo: open fifths held on each quarter, thin and distant, sitting above the guitars. The synth covers the riff only by holding its root and fifth while the tremolo moves. Register 60..88.

```pattern
style: black-metal
card: Metal/Synth/black-metal
genre: Metal
subgenre: black-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-212
register: MIDI 60..88
synth[open5] : | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ R+5 ~ |
synthVel     : | 4 . . . ' 3 . . . ' 4 . . . ' 3 . 3 . |
```
Varies verseCell1 in 1 step: adds a short fifth on the last 16th, the only rhythmic movement the pad allows.

```pattern
style: black-metal
card: Metal/Synth/black-metal
genre: Metal
subgenre: black-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-212
register: MIDI 60..88
synth[open5] : | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ R+5 ~ |
synthVel     : | 4 . . . ' 3 . . . ' 4 . . . ' 3 . 3 . |
```
One bar: the fifths hold beats 1 and 2, then the last two beats repeat the fifth with a short answer on the final 16th.

## 6. power-metal

```pattern
style: power-metal
card: Metal/Synth/power-metal
genre: Metal
subgenre: power-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-188
register: MIDI 48..84
synth[triad] : | R+3+5 R+3+5 R+3+5 . ' R+3+5 R+3+5 R+3+5 . ' R+3+5 R+3+5 R+3+5 . ' R+3+5 R+3+5 R+3+5 . |
synthVel     : | 8 6 5 . ' 8 6 5 . ' 8 6 5 . ' 8 6 5 . |
```
Synth brass doubling the power metal gallop: block triads on the same three-16th gallop as the guitar, with the top voice opening on the last beat. This is the one metal style where the synth is a lead voice, not a pad. Register 48..84.

```pattern
style: power-metal
card: Metal/Synth/power-metal
genre: Metal
subgenre: power-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-188
register: MIDI 48..84
synth[triad] : | R+3+5 R+3+5 R+3+5 . ' R+3+5 R+3+5 R+3+5 . ' R+3+5 R+3+5 R+3+5 . ' 3+5+8 R+3+5 R+3+5 . |
synthVel     : | 8 6 5 . ' 8 6 5 . ' 8 6 5 . ' 7 6 5 . |
```
Varies verseCell1 in 1 step: the beat-4 triad opens to a brighter first inversion.

```pattern
style: power-metal
card: Metal/Synth/power-metal
genre: Metal
subgenre: power-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-188
register: MIDI 48..84
synth[triad] : | R+3+5 R+3+5 R+3+5 . ' R+3+5 R+3+5 R+3+5 . ' R+3+5 . R+3+5 . ' 3+5+8 . R+3+5 . |
synthVel     : | 8 6 5 . ' 8 6 5 . ' 8 . 6 . ' 7 . 6 . |
```
One bar: the brass gallop holds beats 1 and 2, then the last two beats turn around with a shorter gallop and a bright inversion.

## 7. metalcore

```pattern
style: metalcore
card: Metal/Synth/metalcore
genre: Metal
subgenre: metalcore
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-190
register: MIDI 40..64
synth[mono] : | R ~ ~ ~ ' . . R ~ ' ~ ~ . . ' b7 ~ ~ ~ |
synthVel    : | 6 . . . ' . . 6 . ' . . . . ' 5 . . . |
```
Sub drone and low synth doubling the metalcore chug: single notes on the riff's structural hits, held through the gaps, so the low end thickens without filling the space the breakdown needs. Register 40..64.

```pattern
style: metalcore
card: Metal/Synth/metalcore
genre: Metal
subgenre: metalcore
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-190
register: MIDI 40..64
synth[mono] : | R ~ ~ ~ ' . . 5 ~ ' ~ ~ . . ' 6 ~ ~ ~ |
synthVel    : | 6 . . . ' . . 6 . ' . . . . ' 5 . . . |
```
Varies verseCell1 in 2 steps: the second root drops to the fifth and the flat seventh closes on a sixth.

```pattern
style: metalcore
card: Metal/Synth/metalcore
genre: Metal
subgenre: metalcore
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-190
register: MIDI 40..64
synth[mono] : | R ~ ~ ~ ' . . R ~ ' ~ ~ . . ' 5 ~ A ~ |
synthVel    : | 6 . . . ' . . 6 . ' . . . . ' 5 . 6 . |
```
One bar: the low drone holds beats 1 and 2, then fifth and approach note turn the last two beats around.

## 8. djent

```pattern
style: djent
card: Metal/Synth/djent
genre: Metal
subgenre: djent
part: verseCell1
same_as: Metal/Synth/sludge
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-150
register: MIDI 52..88
synth[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel       : | 4 . . . ' . . . . ' 4 . . . ' . . . . |```
Ambient pad under the djent riff: a three-note cluster swells on each bar half and holds, so the synth colours the gaps between the displaced chugs instead of doubling them. Register 52..88. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: djent
card: Metal/Synth/djent
genre: Metal
subgenre: djent
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-150
register: MIDI 52..88
synth[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+b7 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel       : | 4 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the second swell adds the flat seventh, the suspended colour djent pads usually use.

```pattern
style: djent
card: Metal/Synth/djent
genre: Metal
subgenre: djent
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-150
register: MIDI 52..88
synth[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+b7 ~ ~ ~ |
synthVel       : | 4 . . . ' . . . . ' 4 . . . ' 4 . . . |
```
One bar: the swells hold beats 1 and 2, then a second swell and a flat-seventh cluster turn the last two beats around.

## 9. nu-metal

```pattern
style: nu-metal
card: Metal/Synth/nu-metal
genre: Metal
subgenre: nu-metal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-106
register: MIDI 40..72
synth[mono] : | R . . . ' . . b7 . ' . . 8 . ' . . A . |
synthVel    : | 6 . . . ' . . 5 . ' . . 6 . ' . . 5 . |
```
Lo-fi synth lead or sample stab doubling the nu-metal riff: single notes on the riff's syncopations, thin and slightly detuned, so the synth answers the drop-tuned guitar without filling the low end. Register 40..72.

```pattern
style: nu-metal
card: Metal/Synth/nu-metal
genre: Metal
subgenre: nu-metal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-106
register: MIDI 40..72
synth[mono] : | R . . . ' . . R . ' . . 5 . ' . . b7 . |
synthVel    : | 6 . . . ' . . 5 . ' . . 6 . ' . . 5 . |
```
Varies verseCell1 in 3 steps: the flat seventh becomes the root, the octave answer drops to the fifth and the approach note falls to the flat seventh.

```pattern
style: nu-metal
card: Metal/Synth/nu-metal
genre: Metal
subgenre: nu-metal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-106
register: MIDI 40..72
synth[mono] : | R . . . ' . . b7 . ' 5 . b7 . ' 6 . A . |
synthVel    : | 6 . . . ' . . 5 . ' 6 . 6 . ' 6 . 5 . |
```
One bar: the sparse stabs hold beats 1 and 2, then fifth, flat seventh, sixth and approach note turn the last two beats around.

## 10. prog-metal-7-8

```pattern
style: prog-metal-7-8
card: Metal/Synth/prog-metal-7-8
genre: Metal
subgenre: prog-metal-7-8
part: verseCell1
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 104-142
register: MIDI 60..88
synth[mono] : | R . 5 . ' b7 . 8 . ' 5 . b7 . A . |
synthVel    : | 7 . 6 . ' 6 . 7 . ' 6 . 6 . 6 . |
```
Lead synth doubling the 7/8 riff: a single-note line that follows the 4+4+6 grouping and leaves the last sixth of the bar to the guitar. Register 60..88.

```pattern
style: prog-metal-7-8
card: Metal/Synth/prog-metal-7-8
genre: Metal
subgenre: prog-metal-7-8
part: verseCell2
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 104-142
register: MIDI 60..88
synth[mono] : | R . 8 . ' b7 . 8 . ' 5 . 6 . A . |
synthVel    : | 7 . 6 . ' 6 . 7 . ' 6 . 6 . 6 . |
```
Varies verseCell1 in 2 steps: the second answer opens the fifth to the octave and the flat seventh closes on a sixth.

```pattern
style: prog-metal-7-8
card: Metal/Synth/prog-metal-7-8
genre: Metal
subgenre: prog-metal-7-8
part: turnaround
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 104-142
register: MIDI 60..88
synth[mono] : | R . 5 . ' b7 . 8 . ' 5 . b7 . A . |
synthVel    : | 7 . 6 . ' 6 . 7 . ' 6 . 6 . 6 . |
```
One bar: the lead line holds the 4+4 opening, then the 6-group turns around on fifth, flat seventh and approach note.

## 11. prog-metal-11-8

```pattern
style: prog-metal-11-8
card: Metal/Synth/prog-metal-11-8
genre: Metal
subgenre: prog-metal-11-8
part: verseCell1
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 92-136
register: MIDI 60..88
synth[mono] : | R . 5 . ' b7 . 8 . ' 5 . b7 . R . ' 5 . b7 . ' 8 . A . |
synthVel    : | 7 . 6 . ' 6 . 7 . ' 6 . 6 . 7 . ' 6 . 6 . ' 7 . 6 . |
```
Lead synth doubling the 11/8 riff: the line marks all five groups and turns inside the 6-group, so the synth makes the meter audible when the guitar drops out. Register 60..88.

```pattern
style: prog-metal-11-8
card: Metal/Synth/prog-metal-11-8
genre: Metal
subgenre: prog-metal-11-8
part: verseCell2
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 92-136
register: MIDI 60..88
synth[mono] : | R . 5 . ' 6 . 8 . ' 5 . b7 . R . ' 5 . b7 . ' 5 . A . |
synthVel    : | 7 . 6 . ' 6 . 7 . ' 6 . 6 . 7 . ' 6 . 6 . ' 7 . 6 . |
```
Varies verseCell1 in 2 steps: the 6-group answer moves to a sixth and the last fifth opens to the octave.

```pattern
style: prog-metal-11-8
card: Metal/Synth/prog-metal-11-8
genre: Metal
subgenre: prog-metal-11-8
part: turnaround
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 92-136
register: MIDI 60..88
synth[mono] : | R . 5 . ' b7 . 8 . ' 5 . b7 . R . ' 5 . b7 . ' 8 . A . |
synthVel    : | 7 . 6 . ' 6 . 7 . ' 6 . 6 . 7 . ' 6 . 6 . ' 7 . 6 . |
```
One bar: the line holds the first three groups, then the last two 4-groups turn around on fifth, flat seventh and approach note.

## 12. prog-metal-13-8

```pattern
style: prog-metal-13-8
card: Metal/Synth/prog-metal-13-8
genre: Metal
subgenre: prog-metal-13-8
part: verseCell1
meter: 13/8
grouping: 6+6+6+8
grid: 16th
tempo: 92-136
register: MIDI 60..88
synth[mono] : | R . 5 . b7 . ' 8 . 5 . b7 . ' R . 5 . b7 . ' 8 . 5 . b7 . A . |
synthVel    : | 7 . 6 . 6 . ' 7 . 6 . 6 . ' 7 . 6 . 6 . ' 7 . 6 . 6 . 6 . |
```
Lead synth doubling the 13/8 riff: the line marks the three 3-eighth groups and the long 8 at the end, sitting an octave above the guitar so the last group reads as the release. Register 60..88.

```pattern
style: prog-metal-13-8
card: Metal/Synth/prog-metal-13-8
genre: Metal
subgenre: prog-metal-13-8
part: verseCell2
meter: 13/8
grouping: 6+6+6+8
grid: 16th
tempo: 92-136
register: MIDI 60..88
synth[mono] : | R . 5 . b7 . ' 8 . 6 . b7 . ' R . 5 . b7 . ' 8 . 8 . b7 . A . |
synthVel    : | 7 . 6 . 6 . ' 7 . 6 . 6 . ' 7 . 6 . 6 . ' 7 . 6 . 6 . 6 . |
```
Varies verseCell1 in 2 steps: the second group turns to a sixth and the fifth before the close opens to the octave.

```pattern
style: prog-metal-13-8
card: Metal/Synth/prog-metal-13-8
genre: Metal
subgenre: prog-metal-13-8
part: turnaround
meter: 13/8
grouping: 6+6+6+8
grid: 16th
tempo: 92-136
register: MIDI 60..88
synth[mono] : | R . 5 . b7 . ' 8 . 5 . b7 . ' R . 5 . b7 . ' 8 . 5 . b7 . A . |
synthVel    : | 7 . 6 . 6 . ' 7 . 6 . 6 . ' 7 . 6 . 6 . ' 7 . 6 . 6 . 6 . |
```
One bar: the line holds the first three 6-groups, then the last 8-group turns around on fifth, flat seventh and approach note.
