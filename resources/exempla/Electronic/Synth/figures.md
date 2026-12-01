# Electronic / Synth: Pattern Figures

Structure-only idiomatic synth figures for all nineteen Electronic styles. Degrees are chord-relative to the bar's chord in the genre test charts (`Electronic/genre.md`, A minor); real timing and velocity curves are measured separately from recorded performances (see `_datasets/`).

## 1. classic-house (Kantus id: `pump`)

```pattern
style: pump
card: Electronic/Synth/classic-house
genre: Electronic
subgenre: classic-house
part: verseCell1
same_as: African/Synth/soukous
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
register: MIDI 45..90
synth[triad]: | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . |
synthVel    : | . . 7 . ' . . 6 . ' . . 6 . ' . . 6 . |```
Pumping triad stabs on every offbeat, short and even, so the chord ducks between the kicks. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: pump
card: Electronic/Synth/classic-house
genre: Electronic
subgenre: classic-house
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
register: MIDI 45..90
synth[triad]: | . . R+3+5 . ' . . R+3+5 . ' . . 3+5+8 . ' . . 3+5+8 . |
synthVel    : | . . 7 . ' . . 6 . ' . . 6 . ' . . 6 . |
```
Varies verseCell1 in 2 steps: the beat-3 and last stabs move to the first inversion.

```pattern
style: pump
card: Electronic/Synth/classic-house
genre: Electronic
subgenre: classic-house
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
register: MIDI 45..90
synth[triad]: | . . R+3+5 . ' . . R+3+5 . ' . . 3+5+8 . ' R+3+5 . 3+5+8 . |
synthVel    : | . . 7 . ' . . 6 . ' . . 6 . ' 5 . 6 . |
```
Pumps through beats 1 and 2, then inverts and adds a pickup through the last two beats.

```pattern
style: pump
card: Electronic/Synth/classic-house
genre: Electronic
subgenre: classic-house
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
progression: | Am | F | C | G | Am | F | C | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..90
synth[triad]: | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . 3+5+8 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . 3+5+8 R+3+5 | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . 3+5+8 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' 3+5+8 R+3+5 3+5+8 R+3+5 |
synthVel    : | . . 7 . ' . . 6 . ' . . 6 . ' . . 6 . | . . 7 . ' . . 6 . ' . . 6 . ' . . 6 . | . . 7 . ' . . 6 . ' . . 6 . ' . . 6 . | . . 7 . ' . . 6 . ' . . 6 . ' . . 6 5 | . . 7 . ' . . 6 . ' . . 6 . ' . . 6 . | . . 7 . ' . . 6 . ' . . 6 . ' . . 6 . | . . 7 . ' . . 6 . ' . . 6 . ' . . 6 . | . . 7 . ' . . 6 . ' . . 6 . ' 5 5 6 6 |```
Bars 1, 2, 5 and 6 keep the offbeat pump; bar 3 inverts the beat-3 stab; bar 4 inverts the last stab and adds a pickup; bar 7 inverts the beat-2 stab; bar 8 runs four stabs through its last group into the chorus.

```pattern
style: pump
card: Electronic/Synth/classic-house
genre: Electronic
subgenre: classic-house
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
progression: | F | C | G | Am | F | C | G | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..90
synth[triad]: | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . 3+5+8 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . 3+5+8 R+3+5 | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . 3+5+8 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' 3+5+8 R+3+5 3+5+8 R+3+5 |
synthVel    : | . . 8 . ' . . 8 . ' . . 7 . ' . . 7 . | . . 8 . ' . . 8 . ' . . 7 . ' . . 7 . | . . 8 . ' . . 8 . ' . . 7 . ' . . 7 . | . . 8 . ' . . 8 . ' . . 7 . ' . . 7 6 | . . 8 . ' . . 8 . ' . . 7 . ' . . 7 . | . . 8 . ' . . 8 . ' . . 7 . ' . . 7 . | . . 8 . ' . . 8 . ' . . 7 . ' . . 7 . | . . 8 . ' . . 8 . ' . . 7 . ' 7 7 7 8 |```
Chorus8 lifts with harder stabs and brighter inversions; bar 3 inverts the beat-3 stab; bar 4 inverts and adds a pickup; bar 7 inverts the beat-2 stab; bar 8 runs four stabs into the next section.

## 2. deep-house (Kantus id: `padPulses`)

```pattern
style: padPulses
card: Electronic/Synth/deep-house
genre: Electronic
subgenre: deep-house
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-125
register: MIDI 45..90
synth[cluster]: | R+3+5+b7 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ |
synthVel      : | 5 . . . ' 5 . . . ' 4 . . . ' 4 . . . |
```
Quarter-note pad pulses: a four-note minor 7 for the first half, a 9 chord for the third beat and the minor 7 again on the last beat.

```pattern
style: padPulses
card: Electronic/Synth/deep-house
genre: Electronic
subgenre: deep-house
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-125
register: MIDI 45..90
synth[cluster]: | R+3+5+b7 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ ' 3+5+b7+8 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ |
synthVel      : | 5 . . . ' 5 . . . ' 4 . . . ' 4 . . . |
```
Varies verseCell1 in 1 step: the beat-3 chord moves up to an inversion.

```pattern
style: padPulses
card: Electronic/Synth/deep-house
genre: Electronic
subgenre: deep-house
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-125
register: MIDI 45..90
synth[cluster]: | R+3+5+b7 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ ' 3+5+b7+8 ~ ~ ~ ' R+3+5+9 ~ ~ ~ |
synthVel      : | 5 . . . ' 5 . . . ' 5 . . . ' 4 . . . |
```
Pulses through beats 1 and 2, then an inversion on beat 3 and a 9 chord on the last beat.

```pattern
style: padPulses
card: Electronic/Synth/deep-house
genre: Electronic
subgenre: deep-house
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-125
progression: | Am | F | C | G | Am | F | C | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..90
synth[cluster]: | R+3+5+b7 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ | R+3+5+b7 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ | R+3+5+b7 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ ' 3+5+b7+8 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ | R+3+5+b7 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' R+3+5+9 ~ ~ ~ | R+3+5+b7 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ | R+3+5+b7 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ | R+3+5+b7 ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ | R+3+5+b7 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ ' 3+5+b7+8 ~ ~ ~ ' R+3+5+9 ~ 3+5+b7+8 ~ |
synthVel      : | 5 . . . ' 5 . . . ' 4 . . . ' 4 . . . | 5 . . . ' 5 . . . ' 4 . . . ' 4 . . . | 5 . . . ' 5 . . . ' 4 . . . ' 4 . . . | 5 . . . ' 5 . . . ' 4 . . . ' 4 . . . | 5 . . . ' 5 . . . ' 4 . . . ' 4 . . . | 5 . . . ' 5 . . . ' 4 . . . ' 4 . . . | 5 . . . ' 5 . . . ' 4 . . . ' 4 . . . | 5 . . . ' 5 . . . ' 5 . . . ' 5 . 5 . |```
Bars 1, 2, 5 and 6 keep the pad pulses; bar 3 lifts the beat-3 chord to an inversion; bar 4 puts the 9 chord on the last beat; bar 7 moves the 9 to beat 2; bar 8 plays an inversion, a 9 chord and a final inversion into the chorus.

```pattern
style: padPulses
card: Electronic/Synth/deep-house
genre: Electronic
subgenre: deep-house
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-125
progression: | F | C | G | Am | F | C | G | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..90
synth[cluster]: | R+3+5+b7 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ | R+3+5+b7 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ | R+3+5+b7 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ ' 3+5+b7+8 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ | R+3+5+b7 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' R+3+5+9 ~ ~ ~ | R+3+5+b7 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ | R+3+5+b7 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ | R+3+5+b7 ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ | R+3+5+b7 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ ' 3+5+b7+8 ~ ~ ~ ' R+3+5+9 ~ 3+5+b7+8 ~ |
synthVel      : | 6 . . . ' 6 . . . ' 5 . . . ' 5 . . . | 6 . . . ' 6 . . . ' 5 . . . ' 5 . . . | 6 . . . ' 6 . . . ' 5 . . . ' 5 . . . | 6 . . . ' 6 . . . ' 5 . . . ' 5 . . . | 6 . . . ' 6 . . . ' 5 . . . ' 5 . . . | 6 . . . ' 6 . . . ' 5 . . . ' 5 . . . | 6 . . . ' 6 . . . ' 5 . . . ' 5 . . . | 6 . . . ' 6 . . . ' 6 . . . ' 6 . 6 . |```
Chorus8 lifts with harder pulses and a brighter 9; bar 3 lifts the beat-3 chord; bar 4 puts the 9 on the last beat; bar 7 moves the 9 to beat 2; bar 8 plays three chords into the next section.

## 3. tech-house (no Kantus id)

```pattern
style: tech-house
card: Electronic/Synth/tech-house
genre: Electronic
subgenre: tech-house
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-128
register: MIDI 45..90
synth[triad]: | . . . R+3+5 ' . . . R+3+5 ' . . . R+3+5 ' . . . R+3+5 |
synthVel    : | . . . 6 ' . . . 5 ' . . . 6 ' . . . 5 |
```
Short filtered triads on the last 16th of every beat, cut so short they read as percussion.

```pattern
style: tech-house
card: Electronic/Synth/tech-house
genre: Electronic
subgenre: tech-house
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-128
register: MIDI 45..90
synth[triad]: | . . . R+3+5 ' . . . 3+5+8 ' . . . R+3+5 ' . . . 3+5+8 |
synthVel    : | . . . 6 ' . . . 5 ' . . . 6 ' . . . 5 |
```
Varies verseCell1 in 2 steps: the beat-2 and beat-4 stabs move to the first inversion.

```pattern
style: tech-house
card: Electronic/Synth/tech-house
genre: Electronic
subgenre: tech-house
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-128
register: MIDI 45..90
synth[triad]: | . . . R+3+5 ' . . . 3+5+8 ' . . . R+3+5 ' . 3+5+8 . R+3+5 |
synthVel    : | . . . 6 ' . . . 5 ' . . . 6 ' . 5 . 4 |
```
Keeps the stabs through beats 1 and 2, then adds two inversions in the last two beats.

## 4. techno (no Kantus id)

```pattern
style: techno
card: Electronic/Synth/techno
genre: Electronic
subgenre: techno
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 45..90
synth[open5]: | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel    : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
An open fifth held for half the bar, re-attacked on beat 3: a drone with a long tail, no chord movement.

```pattern
style: techno
card: Electronic/Synth/techno
genre: Electronic
subgenre: techno
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 45..90
synth[open5]: | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' . R+5 ~ ~ ' ~ ~ ~ ~ |
synthVel    : | 6 . . . ' . . . . ' . 5 . . ' . . . . |
```
Varies verseCell1 in 2 steps: the second open fifth starts one step later.

```pattern
style: techno
card: Electronic/Synth/techno
genre: Electronic
subgenre: techno
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 45..90
synth[open5]: | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
synthVel    : | 6 . . . ' . . . . ' 5 . . . ' 4 . . . |
```
Holds the fifth through beats 1 and 2, then re-attacks it twice in the last two beats.

## 5. minimal (Kantus id: `arpRandom`)

```pattern
style: arpRandom
card: Electronic/Synth/minimal
genre: Electronic
subgenre: minimal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-130
register: MIDI 45..90
synth[mono]: | . . R . ' . 5 . . ' . b7 . . ' . 8 . . |
synthVel   : | . . 4 . ' . 3 . . ' . 4 . . ' . 3 . . |
```
Four single-note blips at irregular steps, each one step long: a random-feeling sequence with no contour.

```pattern
style: arpRandom
card: Electronic/Synth/minimal
genre: Electronic
subgenre: minimal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-130
register: MIDI 45..90
synth[mono]: | . . R . ' . b3 . . ' . b7 . . ' . R . . |
synthVel   : | . . 4 . ' . 3 . . ' . 4 . . ' . 3 . . |
```
Varies verseCell1 in 2 steps: the and of 2 drops to a flat third and the a of 3 returns to the root.

```pattern
style: arpRandom
card: Electronic/Synth/minimal
genre: Electronic
subgenre: minimal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-130
register: MIDI 45..90
synth[mono]: | . . R . ' . 5 . . ' b7 . R . ' . 8 . A |
synthVel   : | . . 4 . ' . 3 . . ' 4 . 4 . ' . 3 . 4 |
```
Keeps the blips through beats 1 and 2, then adds a b7, a root and a chromatic approach in the last two beats.

```pattern
style: arpRandom
card: Electronic/Synth/minimal
genre: Electronic
subgenre: minimal
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-130
progression: | Am | F | C | G | Am | F | C | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..90
synth[mono]: | . . R . ' . 5 . . ' . b7 . . ' . 8 . . | . . R . ' . 5 . . ' . b7 . . ' . 8 . . | . . R . ' . 5 . . ' . b7 . . ' . 5 . . | . . R . ' . 5 . . ' . b7 . . ' . 8 R . | . . R . ' . 5 . . ' . b7 . . ' . 8 . . | . . R . ' . 5 . . ' . b7 . . ' . 8 . . | . . R . ' . 8 . . ' . b7 . . ' . 8 . . | . . R . ' . 5 . . ' . b7 b7 . ' 5 R . A |
synthVel   : | . . 4 . ' . 3 . . ' . 4 . . ' . 3 . . | . . 4 . ' . 3 . . ' . 4 . . ' . 3 . . | . . 4 . ' . 3 . . ' . 4 . . ' . 3 . . | . . 4 . ' . 3 . . ' . 4 . . ' . 3 3 . | . . 4 . ' . 3 . . ' . 4 . . ' . 3 . . | . . 4 . ' . 3 . . ' . 4 . . ' . 3 . . | . . 4 . ' . 3 . . ' . 4 . . ' . 3 . . | . . 4 . ' . 3 . . ' . 4 4 . ' 3 4 . 4 |```
Bars 1, 2, 5 and 6 keep the four blips; bar 3 drops the last blip to the fifth; bar 4 adds a root on the last 16th; bar 7 raises the second blip to the octave; bar 8 adds a four-note run into the chorus.

```pattern
style: arpRandom
card: Electronic/Synth/minimal
genre: Electronic
subgenre: minimal
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-130
progression: | F | C | G | Am | F | C | G | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..90
synth[mono]: | . . R . ' . 5 . . ' . b7 . . ' . 8 . . | . . R . ' . 5 . . ' . b7 . . ' . 8 . . | . . R . ' . 5 . . ' . b7 . . ' . 5 . . | . . R . ' . 5 . . ' . b7 . . ' . 8 R . | . . R . ' . 5 . . ' . b7 . . ' . 8 . . | . . R . ' . 5 . . ' . b7 . . ' . 8 . . | . . R . ' . 8 . . ' . b7 . . ' . 8 . . | . . R . ' . 5 . . ' . b7 b7 . ' 5 R . A |
synthVel   : | . . 5 . ' . 4 . . ' . 5 . . ' . 4 . . | . . 5 . ' . 4 . . ' . 5 . . ' . 4 . . | . . 5 . ' . 4 . . ' . 5 . . ' . 4 . . | . . 5 . ' . 4 . . ' . 5 . . ' . 4 4 . | . . 5 . ' . 4 . . ' . 5 . . ' . 4 . . | . . 5 . ' . 4 . . ' . 5 . . ' . 4 . . | . . 5 . ' . 4 . . ' . 5 . . ' . 4 . . | . . 5 . ' . 4 . . ' . 5 5 . ' 4 5 . 5 |```
Chorus8 lifts with harder blips and a wider spread; bar 3 drops to the fifth; bar 4 adds a root; bar 7 raises the second blip; bar 8 adds a four-note run.

## 6. acid (no Kantus id)

```pattern
style: acid
card: Electronic/Synth/acid
genre: Electronic
subgenre: acid
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-135
register: MIDI 45..90
synth[mono]: | 8 8 b3 5 ' . . 8 . ' 8 . b3 5 ' . . 8 b7 |
synthVel   : | 7 6 5 6 ' . . 6 . ' 7 . 5 6 ' . . 6 5 |
```
High 303 answer: single notes in 16ths an octave above the bass, with a flat third, a fifth and a flat seventh around the root.

```pattern
style: acid
card: Electronic/Synth/acid
genre: Electronic
subgenre: acid
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-135
register: MIDI 45..90
synth[mono]: | 8 8 5 5 ' . . 8 . ' 8 . 5 5 ' . . 8 b7 |
synthVel   : | 7 6 5 6 ' . . 6 . ' 7 . 5 6 ' . . 6 5 |
```
Varies verseCell1 in 2 steps: the flat third and the octave on beat 2 drop to the fifth.

```pattern
style: acid
card: Electronic/Synth/acid
genre: Electronic
subgenre: acid
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-135
register: MIDI 45..90
synth[mono]: | 8 8 b3 5 ' . . 8 . ' 5 . b7 . ' 8 . A . |
synthVel   : | 7 6 5 6 ' . . 6 . ' 6 . 6 . ' 6 . 7 . |
```
Keeps the high 303 through beats 1 and 2, then plays 5, b7, 8 and a chromatic approach in the last two beats.

## 7. electro (no Kantus id)

```pattern
style: electro
card: Electronic/Synth/electro
genre: Electronic
subgenre: electro
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-130
register: MIDI 45..90
synth[mono]: | 8 8 8 . ' 5 . 8 . ' 8 . b7 . ' 8 . 5 8 |
synthVel   : | 7 6 7 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 6 |
```
A high octave sequence with single-note jumps: octave hits through beat 1, a fifth on beat 2, octave on beat 3 and a fifth-octave tag at the end.

```pattern
style: electro
card: Electronic/Synth/electro
genre: Electronic
subgenre: electro
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-130
register: MIDI 45..90
synth[mono]: | 8 8 8 . ' 8 . 8 . ' 8 . 5 . ' 8 . 5 8 |
synthVel   : | 7 6 7 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 6 |
```
Varies verseCell1 in 2 steps: the beat-2 fifth jumps to the octave and the b7 on the and of 3 drops to the fifth.

```pattern
style: electro
card: Electronic/Synth/electro
genre: Electronic
subgenre: electro
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-130
register: MIDI 45..90
synth[mono]: | 8 8 8 . ' 8 . 8 . ' 5 ~ b7 ~ ' 8 ~ A ~ |
synthVel   : | 7 6 7 . ' 6 . 5 . ' 6 . 6 . ' 5 . 7 . |
```
Keeps the sequence through beats 1 and 2, then plays 5, b7, 8 and a chromatic approach in the last two beats.

## 8. breakbeat (no Kantus id)

```pattern
style: breakbeat
card: Electronic/Synth/breakbeat
genre: Electronic
subgenre: breakbeat
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 45..90
synth[triad]: | . . . R+3+5 ' . . . . ' . . R+3+5 . ' . . R+3+5 . |
synthVel    : | . . . 6 ' . . . . ' . . 5 . ' . . 5 . |
```
Short organ-style triads on the a of 1, the and of 3 and the a of 4, answering the break.

```pattern
style: breakbeat
card: Electronic/Synth/breakbeat
genre: Electronic
subgenre: breakbeat
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 45..90
synth[triad]: | . . . 3+5+8 ' . . . . ' . . R+3+5 . ' . . R+3+5 . |
synthVel    : | . . . 6 ' . . . . ' . . 5 . ' . . 5 . |
```
Varies verseCell1 in 1 step: the first stab moves to the first inversion.

```pattern
style: breakbeat
card: Electronic/Synth/breakbeat
genre: Electronic
subgenre: breakbeat
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 45..90
synth[triad]: | . . . R+3+5 ' . . . . ' . . 3+5+8 . ' R+3+5 . 3+5+8 . |
synthVel    : | . . . 6 ' . . . . ' . . 5 . ' 5 . 4 . |
```
Keeps the stabs through beats 1 and 2, then plays two inversions in the last two beats.

## 9. drum-and-bass (Kantus id: `sequencedBass`)

```pattern
style: sequencedBass
card: Electronic/Synth/drum-and-bass
genre: Electronic
subgenre: drum-and-bass
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 165-178
register: MIDI 45..90
synth[mono]: | 8 ~ ~ ~ ' ~ ~ 5 ~ ' 8 ~ ~ ~ ' ~ ~ b7 ~ |
synthVel   : | 8 . . . ' . . 5 . ' 7 . . . ' . . 5 . |
```
Sequenced high bass: an octave held across beat 1, a fifth pickup, an octave across beat 3 and a flat seventh in the last beat.

```pattern
style: sequencedBass
card: Electronic/Synth/drum-and-bass
genre: Electronic
subgenre: drum-and-bass
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 165-178
register: MIDI 45..90
synth[mono]: | 8 ~ ~ ~ ' ~ ~ 5 ~ ' b7 ~ ~ ~ ' ~ ~ b7 ~ |
synthVel   : | 8 . . . ' . . 5 . ' 7 . . . ' . . 5 . |
```
Varies verseCell1 in 1 step: the second half drops to the flat seventh.

```pattern
style: sequencedBass
card: Electronic/Synth/drum-and-bass
genre: Electronic
subgenre: drum-and-bass
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 165-178
register: MIDI 45..90
synth[mono]: | 8 ~ ~ ~ ' 8 ~ . . ' 5 ~ b7 ~ ' 8 ~ A ~ |
synthVel   : | 8 . . . ' 5 . . . ' 6 . 6 . ' 5 . 7 . |
```
Holds the octave through beats 1 and 2, then plays 5, b7, 8 and a chromatic approach in the last two beats.

```pattern
style: sequencedBass
card: Electronic/Synth/drum-and-bass
genre: Electronic
subgenre: drum-and-bass
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 165-178
progression: | Am | F | C | G | Am | F | C | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..90
synth[mono]: | 8 ~ ~ ~ ' ~ ~ 5 ~ ' 8 ~ ~ ~ ' ~ ~ b7 ~ | 8 ~ ~ ~ ' ~ ~ 5 ~ ' 8 ~ ~ ~ ' ~ ~ b7 ~ | 8 ~ ~ ~ ' ~ ~ 5 ~ ' 8 ~ ~ ~ ' ~ ~ 8 ~ | 8 ~ ~ ~ ' ~ ~ 5 ~ ' 8 ~ ~ ~ ' 5 ~ A ~ | 8 ~ ~ ~ ' ~ ~ 5 ~ ' 8 ~ ~ ~ ' ~ ~ b7 ~ | 8 ~ ~ ~ ' ~ ~ 5 ~ ' 8 ~ ~ ~ ' ~ ~ b7 ~ | 8 ~ ~ ~ ' ~ ~ b7 ~ ' 8 ~ ~ ~ ' ~ ~ b7 ~ | 8 ~ ~ ~ ' ~ ~ 5 ~ ' 5 ~ b7 ~ ' 8 ~ A ~ |
synthVel   : | 8 . . . ' . . 5 . ' 7 . . . ' . . 5 . | 8 . . . ' . . 5 . ' 7 . . . ' . . 5 . | 8 . . . ' . . 5 . ' 7 . . . ' . . 5 . | 8 . . . ' . . 5 . ' 7 . . . ' 5 . 6 . | 8 . . . ' . . 5 . ' 7 . . . ' . . 5 . | 8 . . . ' . . 5 . ' 7 . . . ' . . 5 . | 8 . . . ' . . 5 . ' 7 . . . ' . . 5 . | 8 . . . ' . . 5 . ' 6 . 6 . ' 6 . 8 . |```
Bars 1, 2, 5 and 6 keep the octave sequence; bar 3 returns to the octave on the last beat; bar 4 plays 5 then A in its last group; bar 7 drops the pickup to b7; bar 8 walks 5, b7, 8 and A into the chorus.

```pattern
style: sequencedBass
card: Electronic/Synth/drum-and-bass
genre: Electronic
subgenre: drum-and-bass
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 165-178
progression: | F | C | G | Am | F | C | G | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..90
synth[mono]: | 8 ~ ~ ~ ' ~ ~ 5 ~ ' 8 ~ ~ ~ ' ~ ~ b7 ~ | 8 ~ ~ ~ ' ~ ~ 5 ~ ' 8 ~ ~ ~ ' ~ ~ b7 ~ | 8 ~ ~ ~ ' ~ ~ 5 ~ ' 8 ~ ~ ~ ' ~ ~ 8 ~ | 8 ~ ~ ~ ' ~ ~ 5 ~ ' 8 ~ ~ ~ ' 5 ~ A ~ | 8 ~ ~ ~ ' ~ ~ 5 ~ ' 8 ~ ~ ~ ' ~ ~ b7 ~ | 8 ~ ~ ~ ' ~ ~ 5 ~ ' 8 ~ ~ ~ ' ~ ~ b7 ~ | 8 ~ ~ ~ ' ~ ~ b7 ~ ' 8 ~ ~ ~ ' ~ ~ b7 ~ | 8 ~ ~ ~ ' ~ ~ 5 ~ ' 5 ~ b7 ~ ' 8 ~ A ~ |
synthVel   : | 9 . . . ' . . 6 . ' 8 . . . ' . . 6 . | 9 . . . ' . . 6 . ' 8 . . . ' . . 6 . | 9 . . . ' . . 6 . ' 8 . . . ' . . 6 . | 9 . . . ' . . 6 . ' 8 . . . ' 6 . 7 . | 9 . . . ' . . 6 . ' 8 . . . ' . . 6 . | 9 . . . ' . . 6 . ' 8 . . . ' . . 6 . | 9 . . . ' . . 6 . ' 8 . . . ' . . 6 . | 9 . . . ' . . 6 . ' 7 . 7 . ' 7 . 9 . |```
Chorus8 lifts with harder notes and a wider octave; bar 3 returns to the octave; bar 4 plays 5 then A; bar 7 drops the pickup to b7; bar 8 walks 5, b7, 8 and A.

## 10. jungle (no Kantus id)

```pattern
style: jungle
card: Electronic/Synth/jungle
genre: Electronic
subgenre: jungle
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 160-175
register: MIDI 45..90
synth[mono]: | 8 ~ ~ ~ ' b7 ~ 8 ~ ' . . 5 ~ ' . . 8 ~ |
synthVel   : | 7 . . . ' 6 . 6 . ' . . 5 . ' . . 6 . |
```
Dub siren: a high octave held over beat 1, a flat seventh, an octave again, a fifth and a final octave. Long notes with gaps.

```pattern
style: jungle
card: Electronic/Synth/jungle
genre: Electronic
subgenre: jungle
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 160-175
register: MIDI 45..90
synth[mono]: | 8 ~ ~ ~ ' b7 ~ 8 ~ ' . . b7 ~ ' . . 8 ~ |
synthVel   : | 7 . . . ' 6 . 6 . ' . . 5 . ' . . 6 . |
```
Varies verseCell1 in 1 step: the beat-3 fifth drops to the flat seventh.

```pattern
style: jungle
card: Electronic/Synth/jungle
genre: Electronic
subgenre: jungle
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 160-175
register: MIDI 45..90
synth[mono]: | 8 ~ ~ ~ ' b7 ~ . . ' 5 ~ b7 ~ ' 8 ~ A ~ |
synthVel   : | 7 . . . ' 6 . . . ' 6 . 5 . ' 6 . 7 . |
```
Holds the octave and b7 through beats 1 and 2, then plays 5, b7, 8 and a chromatic approach in the last two beats.

## 11. uk-garage (no Kantus id)

```pattern
style: uk-garage
card: Electronic/Synth/uk-garage
genre: Electronic
subgenre: uk-garage
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-136
register: MIDI 45..90
synth[cluster]: | . . . 3+b7+9 . . ' . . . 3+b7+9 . . ' . . . 3+b7+9 . . ' . . . 3+b7+9 . . |
synthVel      : | . . . 6 . . ' . . . 5 . . ' . . . 6 . . ' . . . 5 . . |
```
Three-note chords on the swung skip positions, short and dry: third, flat seventh and ninth over the root.

```pattern
style: uk-garage
card: Electronic/Synth/uk-garage
genre: Electronic
subgenre: uk-garage
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-136
register: MIDI 45..90
synth[cluster]: | . . . R+3+b7 . . ' . . . 3+b7+9 . . ' . . . R+3+b7 . . ' . . . 3+b7+9 . . |
synthVel      : | . . . 6 . . ' . . . 5 . . ' . . . 6 . . ' . . . 5 . . |
```
Varies verseCell1 in 2 steps: the first and third chords drop to a root-position shell.

```pattern
style: uk-garage
card: Electronic/Synth/uk-garage
genre: Electronic
subgenre: uk-garage
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-136
register: MIDI 45..90
synth[cluster]: | . . . 3+b7+9 . . ' . . . R+3+b7 . . ' . . . 3+b7+9 . . ' R+3+b7 . . 3+b7+9 . . |
synthVel      : | . . . 6 . . ' . . . 5 . . ' . . . 6 . . ' 5 . . 4 . . |
```
Keeps the chords through beats 1 and 2, then adds two shells in the last two beats.

## 12. dubstep (no Kantus id)

```pattern
style: dubstep
card: Electronic/Synth/dubstep
genre: Electronic
subgenre: dubstep
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 138-142
register: MIDI 45..90
synth[mono]: | 8 ~ ~ ~ ' b7 ~ 8 ~ ' b7 ~ ~ ~ ' 8 ~ ~ ~ |
synthVel   : | 8 . . . ' 7 . 7 . ' 8 . . . ' 7 . . . |
```
Wobble line: an octave held for half a bar, a b7 answer, then a long b7 across beat 3 and an octave on the last beat. The movement is in the filter, not the notes.

```pattern
style: dubstep
card: Electronic/Synth/dubstep
genre: Electronic
subgenre: dubstep
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 138-142
register: MIDI 45..90
synth[mono]: | 8 ~ ~ ~ ' 8 ~ 8 ~ ' b7 ~ ~ ~ ' 5 ~ ~ ~ |
synthVel   : | 8 . . . ' 7 . 7 . ' 8 . . . ' 7 . . . |
```
Varies verseCell1 in 2 steps: the beat-2 b7 jumps to the octave and the last octave drops to the fifth.

```pattern
style: dubstep
card: Electronic/Synth/dubstep
genre: Electronic
subgenre: dubstep
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 138-142
register: MIDI 45..90
synth[mono]: | 8 ~ ~ ~ ' b7 ~ . . ' 8 ~ b7 ~ ' 8 ~ A ~ |
synthVel   : | 8 . . . ' 7 . . . ' 7 . 7 . ' 6 . 8 . |
```
Holds the octave and b7 through beats 1 and 2, then moves b7, 8 and a chromatic approach in the last two beats.

## 13. trance (Kantus id: `arpUp`)

```pattern
style: arpUp
card: Electronic/Synth/trance
genre: Electronic
subgenre: trance
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-140
register: MIDI 45..90
synth[mono]: | R 3 5 8 ' R 3 5 8 ' R 3 5 8 ' R 3 5 8 |
synthVel   : | 7 5 6 6 ' 7 5 6 6 ' 7 5 6 6 ' 7 5 6 6 |
```
Ascending 16th arpeggio: root, third, fifth, octave, repeating four times, with the accent on each root.

```pattern
style: arpUp
card: Electronic/Synth/trance
genre: Electronic
subgenre: trance
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-140
register: MIDI 45..90
synth[mono]: | R 3 5 8 ' R 3 5 3 ' R 3 5 8 ' R 3 5 3 |
synthVel   : | 7 5 6 6 ' 7 5 6 6 ' 7 5 6 6 ' 7 5 6 6 |
```
Varies verseCell1 in 2 steps: the last note of the second and fourth groups drops to the third.

```pattern
style: arpUp
card: Electronic/Synth/trance
genre: Electronic
subgenre: trance
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-140
register: MIDI 45..90
synth[mono]: | R 3 5 8 ' R 3 5 8 ' 5 ~ b7 8 ' 5 ~ A ~ |
synthVel   : | 7 5 6 6 ' 7 5 6 6 ' 6 . 6 6 ' 6 . 8 . |
```
Runs the arpeggio through beats 1 and 2, then turns to 5, b7, 8 and a chromatic approach in the last two beats.

```pattern
style: arpUp
card: Electronic/Synth/trance
genre: Electronic
subgenre: trance
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-140
progression: | Am | F | C | G | Am | F | C | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..90
synth[mono]: | R 3 5 8 ' R 3 5 8 ' R 3 5 8 ' R 3 5 8 | R 3 5 8 ' R 3 5 8 ' R 3 5 8 ' R 3 5 8 | R 3 5 8 ' R 3 5 8 ' R 3 5 8 ' R 5 5 8 | R 3 5 8 ' R 3 5 8 ' R 3 5 8 ' R 3 8 3 | R 3 5 8 ' R 3 5 8 ' R 3 5 8 ' R 3 5 8 | R 3 5 8 ' R 3 5 8 ' R 3 5 8 ' R 3 5 8 | R 3 5 8 ' R 3 8 8 ' R 3 5 8 ' R 3 5 8 | R 3 5 8 ' R 3 5 8 ' 5 3 b7 8 ' 8 3 A R |
synthVel   : | 7 5 6 6 ' 7 5 6 6 ' 7 5 6 6 ' 7 5 6 6 | 7 5 6 6 ' 7 5 6 6 ' 7 5 6 6 ' 7 5 6 6 | 7 5 6 6 ' 7 5 6 6 ' 7 5 6 6 ' 7 6 6 6 | 7 5 6 6 ' 7 5 6 6 ' 7 5 6 6 ' 7 5 6 5 | 7 5 6 6 ' 7 5 6 6 ' 7 5 6 6 ' 7 5 6 6 | 7 5 6 6 ' 7 5 6 6 ' 7 5 6 6 ' 7 5 6 6 | 7 5 6 6 ' 7 5 5 6 ' 7 5 6 6 ' 7 5 6 6 | 7 5 6 6 ' 7 5 6 6 ' 6 5 6 6 ' 6 5 8 8 |```
Bars 1, 2, 5 and 6 keep the ascending arp; bar 3 raises the second note of the fourth group to the fifth; bar 4 turns the last two notes to 8 and 3; bar 7 raises the third note of the second group to the octave; bar 8 breaks into 5, b7, 8, A and root into the chorus.

```pattern
style: arpUp
card: Electronic/Synth/trance
genre: Electronic
subgenre: trance
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-140
progression: | F | C | G | Am | F | C | G | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..90
synth[mono]: | R 3 5 8 ' R 3 5 8 ' R 3 5 8 ' R 3 5 8 | R 3 5 8 ' R 3 5 8 ' R 3 5 8 ' R 3 5 8 | R 3 5 8 ' R 3 5 8 ' R 3 5 8 ' R 5 5 8 | R 3 5 8 ' R 3 5 8 ' R 3 5 8 ' R 3 8 3 | R 3 5 8 ' R 3 5 8 ' R 3 5 8 ' R 3 5 8 | R 3 5 8 ' R 3 5 8 ' R 3 5 8 ' R 3 5 8 | R 3 5 8 ' R 3 8 8 ' R 3 5 8 ' R 3 5 8 | R 3 5 8 ' R 3 5 8 ' 5 3 b7 8 ' 8 3 A R |
synthVel   : | 8 6 7 7 ' 8 6 7 7 ' 8 6 7 7 ' 8 6 7 7 | 8 6 7 7 ' 8 6 7 7 ' 8 6 7 7 ' 8 6 7 7 | 8 6 7 7 ' 8 6 7 7 ' 8 6 7 7 ' 8 7 7 7 | 8 6 7 7 ' 8 6 7 7 ' 8 6 7 7 ' 8 6 7 6 | 8 6 7 7 ' 8 6 7 7 ' 8 6 7 7 ' 8 6 7 7 | 8 6 7 7 ' 8 6 7 7 ' 8 6 7 7 ' 8 6 7 7 | 8 6 7 7 ' 8 6 6 7 ' 8 6 7 7 ' 8 6 7 7 | 8 6 7 7 ' 8 6 7 7 ' 7 6 7 7 ' 7 6 9 9 |```
Chorus8 lifts with a harder accent on the roots and a wider last group; bar 3 drops to the third; bar 4 runs 8 and 3; bar 7 raises the third note of the second group; bar 8 runs 5, b7, 8, A and root.

## 14. synthwave (Kantus id: `arpDown`)

```pattern
style: arpDown
card: Electronic/Synth/synthwave
genre: Electronic
subgenre: synthwave
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-118
register: MIDI 45..90
synth[mono]: | 8 5 3 R ' 8 5 3 R ' 8 5 3 R ' 8 5 3 R |
synthVel   : | 7 6 6 5 ' 7 6 6 5 ' 7 6 6 5 ' 7 6 6 5 |
```
Descending 16th arpeggio: octave, fifth, third, root, repeating four times with the accent on the octave.

```pattern
style: arpDown
card: Electronic/Synth/synthwave
genre: Electronic
subgenre: synthwave
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-118
register: MIDI 45..90
synth[mono]: | 8 5 3 5 ' 8 5 3 R ' 8 5 3 5 ' 8 5 3 R |
synthVel   : | 7 6 6 5 ' 7 6 6 5 ' 7 6 6 5 ' 7 6 6 5 |
```
Varies verseCell1 in 2 steps: the last note of the first and third groups rises to the fifth.

```pattern
style: arpDown
card: Electronic/Synth/synthwave
genre: Electronic
subgenre: synthwave
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-118
register: MIDI 45..90
synth[mono]: | 8 5 3 R ' 8 5 3 R ' 5 ~ b7 8 ' 5 ~ A ~ |
synthVel   : | 7 6 6 5 ' 7 6 6 5 ' 6 . 6 6 ' 5 . 7 . |
```
Runs the descending arp through beats 1 and 2, then turns to 5, b7, 8 and a chromatic approach in the last two beats.

```pattern
style: arpDown
card: Electronic/Synth/synthwave
genre: Electronic
subgenre: synthwave
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-118
progression: | Am | F | C | G | Am | F | C | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..90
synth[mono]: | 8 5 3 R ' 8 5 3 R ' 8 5 3 R ' 8 5 3 R | 8 5 3 R ' 8 5 3 R ' 8 5 3 R ' 8 5 3 R | 8 5 3 5 ' 8 5 3 R ' 8 5 3 R ' 8 5 3 R | 8 5 3 R ' 8 5 3 R ' 8 5 3 R ' 8 5 5 3 | 8 5 3 R ' 8 5 3 R ' 8 5 3 R ' 8 5 3 R | 8 5 3 R ' 8 5 3 R ' 8 5 3 R ' 8 5 3 R | 8 5 3 R ' 8 5 3 R ' 8 5 3 5 ' 8 5 3 R | 8 5 3 R ' 8 5 3 R ' 5 b7 8 5 ' 3 R A R |
synthVel   : | 7 6 6 5 ' 7 6 6 5 ' 7 6 6 5 ' 7 6 6 5 | 7 6 6 5 ' 7 6 6 5 ' 7 6 6 5 ' 7 6 6 5 | 7 6 6 5 ' 7 6 6 5 ' 7 6 6 5 ' 7 6 6 5 | 7 6 6 5 ' 7 6 6 5 ' 7 6 6 5 ' 7 6 5 5 | 7 6 6 5 ' 7 6 6 5 ' 7 6 6 5 ' 7 6 6 5 | 7 6 6 5 ' 7 6 6 5 ' 7 6 6 5 ' 7 6 6 5 | 7 6 6 5 ' 7 6 6 5 ' 7 6 6 5 ' 7 6 6 5 | 7 6 6 5 ' 7 6 6 5 ' 6 6 6 6 ' 6 5 6 6 |```
Bars 1, 2, 5 and 6 keep the descending arp; bar 3 raises the root of the first group to the fifth; bar 4 raises the last two notes to 5 and 3; bar 7 raises the last note of the third group to the fifth; bar 8 breaks into 5, b7, 8, 5, 3, R, A and root into the chorus.

```pattern
style: arpDown
card: Electronic/Synth/synthwave
genre: Electronic
subgenre: synthwave
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-118
progression: | F | C | G | Am | F | C | G | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..90
synth[mono]: | 8 5 3 R ' 8 5 3 R ' 8 5 3 R ' 8 5 3 R | 8 5 3 R ' 8 5 3 R ' 8 5 3 R ' 8 5 3 R | 8 5 3 5 ' 8 5 3 R ' 8 5 3 R ' 8 5 3 R | 8 5 3 R ' 8 5 3 R ' 8 5 3 R ' 8 5 5 3 | 8 5 3 R ' 8 5 3 R ' 8 5 3 R ' 8 5 3 R | 8 5 3 R ' 8 5 3 R ' 8 5 3 R ' 8 5 3 R | 8 5 3 R ' 8 5 3 R ' 8 5 3 5 ' 8 5 3 R | 8 5 3 R ' 8 5 3 R ' 5 b7 8 5 ' 3 R A R |
synthVel   : | 8 7 7 6 ' 8 7 7 6 ' 8 7 7 6 ' 8 7 7 6 | 8 7 7 6 ' 8 7 7 6 ' 8 7 7 6 ' 8 7 7 6 | 8 7 7 6 ' 8 7 7 6 ' 8 7 7 6 ' 8 7 7 6 | 8 7 7 6 ' 8 7 7 6 ' 8 7 7 6 ' 8 7 6 6 | 8 7 7 6 ' 8 7 7 6 ' 8 7 7 6 ' 8 7 7 6 | 8 7 7 6 ' 8 7 7 6 ' 8 7 7 6 ' 8 7 7 6 | 8 7 7 6 ' 8 7 7 6 ' 8 7 7 6 ' 8 7 7 6 | 8 7 7 6 ' 8 7 7 6 ' 7 7 7 7 ' 7 6 7 7 |```
Chorus8 lifts with harder accents on the octave; bar 3 raises the first root to the fifth; bar 4 raises the last two notes; bar 7 raises the third group; bar 8 runs 5, b7, 8, 5, 3, R, A and root.

## 15. idm (Kantus id: `arpUpDown`)

```pattern
style: arpUpDown
card: Electronic/Synth/idm
genre: Electronic
subgenre: idm
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 45..90
synth[mono]: | R 3 5 8 ' 5 3 R 3 ' . 3 5 8 ' . 3 R 3 |
synthVel   : | 6 5 6 7 ' 6 5 6 5 ' . 5 6 7 ' . 5 6 5 |
```
Up-and-down 16th arpeggio with gaps: root, third, fifth, octave, fifth, third, root, third, then a broken second half.

```pattern
style: arpUpDown
card: Electronic/Synth/idm
genre: Electronic
subgenre: idm
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 45..90
synth[mono]: | R 3 b3 8 ' 5 3 R 3 ' . 3 5 8 ' . 5 R 3 |
synthVel   : | 6 5 6 7 ' 6 5 6 5 ' . 5 6 7 ' . 5 6 5 |
```
Varies verseCell1 in 2 steps: the fifth on beat 1 drops to a flat third and the late third rises to the fifth.

```pattern
style: arpUpDown
card: Electronic/Synth/idm
genre: Electronic
subgenre: idm
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 45..90
synth[mono]: | R 3 5 . ' 8 5 . . ' 5 . b7 . ' 8 . A ~ |
synthVel   : | 6 5 6 . ' 7 6 . . ' 6 . 6 . ' 6 . 7 . |
```
Keeps the up-down shape through beats 1 and 2, then breaks to 5, b7, 8 and a chromatic approach in the last two beats.

```pattern
style: arpUpDown
card: Electronic/Synth/idm
genre: Electronic
subgenre: idm
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
progression: | Am | F | C | G | Am | F | C | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..90
synth[mono]: | R 3 5 8 ' 5 3 R 3 ' . 3 5 8 ' . 3 R 3 | R 3 5 8 ' 5 3 R 3 ' . 3 5 8 ' . 3 R 3 | R 3 5 8 ' 5 3 R 3 ' . 3 5 8 ' . R R 3 | R 3 5 8 ' 5 3 R 3 ' . 3 5 8 ' . 3 5 A | R 3 5 8 ' 5 3 R 3 ' . 3 5 8 ' . 3 R 3 | R 3 5 8 ' 5 3 R 3 ' . 3 5 8 ' . 3 R 3 | R 3 5 8 ' 5 8 R 3 ' . 3 5 8 ' . 3 R 3 | R 3 5 8 ' 5 3 R 3 ' 5 3 b7 8 ' 8 3 A R |
synthVel   : | 6 5 6 7 ' 6 5 6 5 ' . 5 6 7 ' . 5 6 5 | 6 5 6 7 ' 6 5 6 5 ' . 5 6 7 ' . 5 6 5 | 6 5 6 7 ' 6 5 6 5 ' . 5 6 7 ' . 5 6 5 | 6 5 6 7 ' 6 5 6 5 ' . 5 6 7 ' . 5 6 7 | 6 5 6 7 ' 6 5 6 5 ' . 5 6 7 ' . 5 6 5 | 6 5 6 7 ' 6 5 6 5 ' . 5 6 7 ' . 5 6 5 | 6 5 6 7 ' 6 6 6 5 ' . 5 6 7 ' . 5 6 5 | 6 5 6 7 ' 6 5 6 5 ' 6 5 6 7 ' 6 5 8 8 |```
Bars 1, 2, 5 and 6 keep the broken arp; bar 3 lowers the late third to the root; bar 4 plays 5 then A in its last group; bar 7 raises the late third to the octave; bar 8 runs 5, b7, 8, A and root into the chorus.

```pattern
style: arpUpDown
card: Electronic/Synth/idm
genre: Electronic
subgenre: idm
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
progression: | F | C | G | Am | F | C | G | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..90
synth[mono]: | R 3 5 8 ' 5 3 R 3 ' . 3 5 8 ' . 3 R 3 | R 3 5 8 ' 5 3 R 3 ' . 3 5 8 ' . 3 R 3 | R 3 5 8 ' 5 3 R 3 ' . 3 5 8 ' . R R 3 | R 3 5 8 ' 5 3 R 3 ' . 3 5 8 ' . 3 5 A | R 3 5 8 ' 5 3 R 3 ' . 3 5 8 ' . 3 R 3 | R 3 5 8 ' 5 3 R 3 ' . 3 5 8 ' . 3 R 3 | R 3 5 8 ' 5 8 R 3 ' . 3 5 8 ' . 3 R 3 | R 3 5 8 ' 5 3 R 3 ' 5 3 b7 8 ' 8 3 A R |
synthVel   : | 7 6 7 8 ' 7 6 7 6 ' . 6 7 8 ' . 6 7 6 | 7 6 7 8 ' 7 6 7 6 ' . 6 7 8 ' . 6 7 6 | 7 6 7 8 ' 7 6 7 6 ' . 6 7 8 ' . 6 7 6 | 7 6 7 8 ' 7 6 7 6 ' . 6 7 8 ' . 6 7 8 | 7 6 7 8 ' 7 6 7 6 ' . 6 7 8 ' . 6 7 6 | 7 6 7 8 ' 7 6 7 6 ' . 6 7 8 ' . 6 7 6 | 7 6 7 8 ' 7 7 7 6 ' . 6 7 8 ' . 6 7 6 | 7 6 7 8 ' 7 6 7 6 ' 7 6 7 8 ' 7 6 9 9 |```
Chorus8 lifts with harder accents and a denser second half; bar 3 lowers the late third to the root; bar 4 plays 5 then A; bar 7 raises the late third; bar 8 runs 5, b7, 8, A and root.

## 16. trip-hop (no Kantus id)

```pattern
style: trip-hop
card: Electronic/Synth/trip-hop
genre: Electronic
subgenre: trip-hop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 70-95
register: MIDI 45..90
synth[cluster]: | R+b3+5+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+b3+5+b7 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel      : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
A dark four-note minor 7 held for half a bar, then the same chord again: a drone with a slow filter, no rhythm.

```pattern
style: trip-hop
card: Electronic/Synth/trip-hop
genre: Electronic
subgenre: trip-hop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 70-95
register: MIDI 45..90
synth[cluster]: | R+b3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+b3+5+b7 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel      : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the first chord raises the b7 to a 9.

```pattern
style: trip-hop
card: Electronic/Synth/trip-hop
genre: Electronic
subgenre: trip-hop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 70-95
register: MIDI 45..90
synth[cluster]: | R+b3+5+b7 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+b7+8 ~ ~ ~ ' R+b3+5+b7 ~ ~ ~ |
synthVel      : | 5 . . . ' . . . . ' 5 . . . ' 4 . . . |
```
Holds the minor 7 through beats 1 and 2, then moves to a higher inversion and back in the last two beats.

## 17. downtempo (no Kantus id)

```pattern
style: downtempo
card: Electronic/Synth/downtempo
genre: Electronic
subgenre: downtempo
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-110
register: MIDI 45..90
synth[cluster]: | R+3+5+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+b7 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel      : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
A warm four-note minor 7 held for half a bar, then repeated: a pad with no rhythm.

```pattern
style: downtempo
card: Electronic/Synth/downtempo
genre: Electronic
subgenre: downtempo
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-110
register: MIDI 45..90
synth[cluster]: | R+3+5+b7 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+b7+8 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel      : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the second chord moves to a higher inversion.

```pattern
style: downtempo
card: Electronic/Synth/downtempo
genre: Electronic
subgenre: downtempo
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-110
register: MIDI 45..90
synth[cluster]: | R+3+5+b7 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+b7+8 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ |
synthVel      : | 5 . . . ' . . . . ' 5 . . . ' 4 . . . |
```
Holds the 7th through beats 1 and 2, then moves to an inversion and back in the last two beats.

## 18. psychill (no Kantus id)

```pattern
style: psychill
card: Electronic/Synth/psychill
genre: Electronic
subgenre: psychill
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-110
register: MIDI 45..90
synth[cluster]: | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+b7 ~ ~ ~ |
synthVel      : | 5 . . . ' . . . . ' . . . . ' 4 . . . |
```
A slow add9 pad held for three beats, then a b7 colour on the last beat: one chord per bar, moved by filter and delay.

```pattern
style: psychill
card: Electronic/Synth/psychill
genre: Electronic
subgenre: psychill
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-110
register: MIDI 45..90
synth[cluster]: | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+b7+8 ~ ~ ~ |
synthVel      : | 5 . . . ' . . . . ' . . . . ' 4 . . . |
```
Varies verseCell1 in 1 step: the last chord moves to a higher inversion.

```pattern
style: psychill
card: Electronic/Synth/psychill
genre: Electronic
subgenre: psychill
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-110
register: MIDI 45..90
synth[cluster]: | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+9+b7 ~ ~ ~ ' R+3+5+9 ~ ~ ~ |
synthVel      : | 5 . . . ' . . . . ' 5 . . . ' 4 . . . |
```
Holds the add9 through beats 1 and 2, then slides to a b7 colour and back in the last two beats.

## 19. ambient (no Kantus id)

```pattern
style: ambient
card: Electronic/Synth/ambient
genre: Electronic
subgenre: ambient
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-90
register: MIDI 45..90
synth[open5]: | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
synthVel    : | 4 . . . ' . . . . ' . . . . ' . . . . |
```
One open fifth held for the whole bar with no re-attack: a drone, not a chord part.

```pattern
style: ambient
card: Electronic/Synth/ambient
genre: Electronic
subgenre: ambient
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-90
register: MIDI 45..90
synth[open5]: | R+5 ~ ~ ~ ' ~ ~ R+5 ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
synthVel    : | 4 . . . ' . . 3 . ' . . . . ' . . . . |
```
Varies verseCell1 in 1 step: the drone re-attacks at the midpoint.

```pattern
style: ambient
card: Electronic/Synth/ambient
genre: Electronic
subgenre: ambient
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-90
register: MIDI 45..90
synth[open5]: | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ |
synthVel    : | 4 . . . ' . . . . ' . . . . ' 3 . . . |
```
Holds the fifth through the first three beats, then re-attacks it in the last beat.
