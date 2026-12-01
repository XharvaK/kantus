# Electronic / Keys: Pattern Figures

Structure-only idiomatic keyboard figures for all nineteen Electronic styles. Degrees are chord-relative to the bar's chord in the genre test charts (`Electronic/genre.md`, A minor); real timing and velocity curves are measured separately from recorded performances (see `_datasets/`).

## 1. classic-house (Kantus id: `houseStabs`)

```pattern
style: houseStabs
card: Electronic/Keys/classic-house
genre: Electronic
subgenre: classic-house
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
register: MIDI 40..84
keysLH[mono] : | R ~ ~ . ' . . . . ' R ~ ~ . ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]: | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . |
keysRHVel    : | . . 7 . ' . . 6 . ' . . 6 . ' . . 5 . |
```
Left hand holds the root on 1 and 3; right hand plays three-note stabs on the offbeat of each beat, short and dry.

```pattern
style: houseStabs
card: Electronic/Keys/classic-house
genre: Electronic
subgenre: classic-house
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
register: MIDI 40..84
keysLH[mono] : | R ~ ~ . ' . . . . ' R ~ ~ . ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]: | . . R+3+5 . ' . . R+3+5 . ' . . 3+5+8 . ' . . 3+5+8 . |
keysRHVel    : | . . 7 . ' . . 6 . ' . . 6 . ' . . 5 . |
```
Varies verseCell1 in 2 steps: the beat-3 and last stabs move to the first inversion.

```pattern
style: houseStabs
card: Electronic/Keys/classic-house
genre: Electronic
subgenre: classic-house
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
register: MIDI 40..84
keysLH[mono] : | R ~ ~ . ' . . . . ' 5 ~ ~ . ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]: | . . R+3+5 . ' . . R+3+5 . ' . . 3+5+8 . ' . . R+3+5 . |
keysRHVel    : | . . 7 . ' . . 6 . ' . . 6 . ' . . 5 . |
```
Root and stabs through beats 1 and 2, then the left hand moves to the fifth and the right hand answers with two inversions in the last two beats.

```pattern
style: houseStabs
card: Electronic/Keys/classic-house
genre: Electronic
subgenre: classic-house
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
progression: | Am | F | C | G | Am | F | C | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
keysLH[mono] : | R ~ ~ . ' . . . . ' R ~ ~ . ' . . . . | R ~ ~ . ' . . . . ' R ~ ~ . ' . . . . | R ~ ~ . ' . . . . ' R ~ ~ . ' . . . . | R ~ ~ . ' . . . . ' R ~ ~ . ' . . . . | R ~ ~ . ' . . . . ' R ~ ~ . ' . . . . | R ~ ~ . ' . . . . ' R ~ ~ . ' . . . . | R ~ ~ . ' . . . . ' R ~ ~ . ' . . . . | R ~ ~ . ' . . . . ' R ~ ~ . ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]: | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . 3+5+8 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . 3+5+8 R+3+5 | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . 3+5+8 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' 3+5+8 R+3+5 3+5+8 R+3+5 |
keysRHVel    : | . . 7 . ' . . 6 . ' . . 6 . ' . . 5 . | . . 7 . ' . . 6 . ' . . 6 . ' . . 5 . | . . 7 . ' . . 6 . ' . . 6 . ' . . 5 . | . . 7 . ' . . 6 . ' . . 6 . ' . . 5 4 | . . 7 . ' . . 6 . ' . . 6 . ' . . 5 . | . . 7 . ' . . 6 . ' . . 6 . ' . . 5 . | . . 7 . ' . . 6 . ' . . 6 . ' . . 5 . | . . 7 . ' . . 6 . ' . . 6 . ' 5 5 5 6 |```
Bars 1, 2, 5 and 6 keep the offbeat stabs; bar 3 inverts the beat-3 stab; bar 4 inverts the last stab and adds a pickup in its last group; bar 7 inverts the beat-2 stab; bar 8 runs four stabs through its last group into the chorus.

```pattern
style: houseStabs
card: Electronic/Keys/classic-house
genre: Electronic
subgenre: classic-house
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
progression: | F | C | G | Am | F | C | G | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
keysLH[mono] : | R ~ ~ . ' . . . . ' R ~ ~ . ' . . . . | R ~ ~ . ' . . . . ' R ~ ~ . ' . . . . | R ~ ~ . ' . . . . ' R ~ ~ . ' . . . . | R ~ ~ . ' . . . . ' R ~ ~ . ' . . . . | R ~ ~ . ' . . . . ' R ~ ~ . ' . . . . | R ~ ~ . ' . . . . ' R ~ ~ . ' . . . . | R ~ ~ . ' . . . . ' R ~ ~ . ' . . . . | R ~ ~ . ' . . . . ' R ~ ~ . ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]: | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . 3+5+8 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . 3+5+8 R+3+5 | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . 3+5+8 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' 3+5+8 R+3+5 3+5+8 R+3+5 |
keysRHVel    : | . . 8 . ' . . 8 . ' . . 7 . ' . . 7 . | . . 8 . ' . . 8 . ' . . 7 . ' . . 7 . | . . 8 . ' . . 8 . ' . . 7 . ' . . 7 . | . . 8 . ' . . 8 . ' . . 7 . ' . . 7 6 | . . 8 . ' . . 8 . ' . . 7 . ' . . 7 . | . . 8 . ' . . 8 . ' . . 7 . ' . . 7 . | . . 8 . ' . . 8 . ' . . 7 . ' . . 7 . | . . 8 . ' . . 8 . ' . . 7 . ' 7 7 7 8 |```
Chorus8 lifts with harder stabs and brighter inversions; bar 3 inverts the beat-3 stab; bar 4 inverts and adds a pickup; bar 7 inverts the beat-2 stab; bar 8 runs four stabs into the next section.

## 2. deep-house (no Kantus id)

```pattern
style: deep-house
card: Electronic/Keys/deep-house
genre: Electronic
subgenre: deep-house
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-125
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' . . . . |
keysLHVel      : | 7 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[cluster]: | R+3+b7+9 ~ ~ ~ ' ~ ~ . . ' 3+5+b7 ~ ~ ~ ' . . . . |
keysRHVel      : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
Left hand holds the root under the first half and moves to the fifth; right hand plays a four-note 7th and 9th chord, then a three-note shell with b7.

```pattern
style: deep-house
card: Electronic/Keys/deep-house
genre: Electronic
subgenre: deep-house
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-125
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' . . . . |
keysLHVel      : | 7 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[cluster]: | R+3+5+9 ~ ~ ~ ' ~ ~ . . ' 3+5+b7 ~ ~ ~ ' . . . . |
keysRHVel      : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the first chord raises the b7 to a 9.

```pattern
style: deep-house
card: Electronic/Keys/deep-house
genre: Electronic
subgenre: deep-house
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-125
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ ~ ' R ~ ~ ~ ' 5 ~ ~ ~ ' b7 ~ ~ ~ |
keysLHVel      : | 7 . . . ' 5 . . . ' 6 . . . ' 5 . . . |
keysRH[cluster]: | R+3+b7+9 ~ ~ ~ ' ~ ~ . . ' 3+5+b7 ~ ~ ~ ' R+5+9 ~ ~ ~ |
keysRHVel      : | 6 . . . ' . . . . ' 5 . . . ' 4 . . . |
```
Holds the root through beats 1 and 2, then moves the left hand to 5 and b7 and the right hand to a sparse open voicing in the last two beats.

## 3. tech-house (no Kantus id)

```pattern
style: tech-house
card: Electronic/Keys/tech-house
genre: Electronic
subgenre: tech-house
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-128
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' . . . . ' R ~ ~ ~ ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]: | . . . R+3+5 ' . . . R+3+5 ' . . . R+3+5 ' . . . R+3+5 |
keysRHVel    : | . . . 6 ' . . . 5 ' . . . 6 ' . . . 5 |
```
Root held in the left hand on beats 1 and 3; right hand plays short three-note stabs on the last 16th of each beat.

```pattern
style: tech-house
card: Electronic/Keys/tech-house
genre: Electronic
subgenre: tech-house
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-128
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' . . . . ' R ~ ~ ~ ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]: | . . . R+3+5 ' . . . 3+5+8 ' . . . R+3+5 ' . . . 3+5+8 |
keysRHVel    : | . . . 6 ' . . . 5 ' . . . 6 ' . . . 5 |
```
Varies verseCell1 in 2 steps: the beat-2 and beat-4 stabs move to the first inversion.

```pattern
style: tech-house
card: Electronic/Keys/tech-house
genre: Electronic
subgenre: tech-house
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-128
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]: | . . . R+3+5 ' . . . 3+5+8 ' . . . R+3+5 ' . 3+5+8 . R+3+5 |
keysRHVel    : | . . . 6 ' . . . 5 ' . . . 6 ' . 5 . 4 |
```
Root and stabs through beats 1 and 2, then the left hand moves to the fifth and the right hand adds two stabs in the last two beats.

## 4. techno (no Kantus id)

```pattern
style: techno
card: Electronic/Keys/techno
genre: Electronic
subgenre: techno
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 40..84
keysLH[open5]  : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' . . . . |
keysLHVel      : | 6 . . . ' . . . . ' . . . . ' . . . . |
keysRH[cluster]: | . . . . ' . . . . ' R+5+b7+9 ~ ~ ~ ' ~ ~ . . |
keysRHVel      : | . . . . ' . . . . ' 5 . . . ' . . . . |
```
Open fifth in the left hand for half the bar; a four-note cluster with b7 and 9 enters on beat 3 and holds.

```pattern
style: techno
card: Electronic/Keys/techno
genre: Electronic
subgenre: techno
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 40..84
keysLH[open5]  : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' . . . . |
keysLHVel      : | 6 . . . ' . . . . ' . . . . ' . . . . |
keysRH[cluster]: | . . . . ' . . . . ' R+5+b7+8 ~ ~ ~ ' ~ ~ . . |
keysRHVel      : | . . . . ' . . . . ' 5 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the beat-3 cluster replaces the 9 with the octave.

```pattern
style: techno
card: Electronic/Keys/techno
genre: Electronic
subgenre: techno
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 40..84
keysLH[open5]  : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel      : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[cluster]: | . . . . ' . . . . ' R+5+b7+9 ~ ~ ~ ' R+5+9+8 ~ ~ ~ |
keysRHVel      : | . . . . ' . . . . ' 5 . . . ' 4 . . . |
```
Holds the fifth through beats 1 and 2, then plays a two-chord cluster in the last two beats.

## 5. minimal (no Kantus id)

```pattern
style: minimal
card: Electronic/Keys/minimal
genre: Electronic
subgenre: minimal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-130
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' . . . . |
keysLHVel    : | 4 . . . ' . . . . ' . . . . ' . . . . |
keysRH[open5]: | . . . . ' R+5 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . |
keysRHVel    : | . . . . ' 4 . . . ' . . . . ' . . . . |
```
One root in the left hand and one open fifth in the right, both held; four steps of silence before and after the chord.

```pattern
style: minimal
card: Electronic/Keys/minimal
genre: Electronic
subgenre: minimal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-130
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' . . . . |
keysLHVel    : | 4 . . . ' . . . . ' . . . . ' . . . . |
keysRH[open5]: | . . . R+5 ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' . . . . |
keysRHVel    : | . . . 4 ' . . . . ' . . . . ' . . . . |
```
Varies verseCell1 in 2 steps: the open fifth starts one step earlier.

```pattern
style: minimal
card: Electronic/Keys/minimal
genre: Electronic
subgenre: minimal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-130
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel    : | 4 . . . ' . . . . ' 3 . . . ' . . . . |
keysRH[open5]: | . . . . ' R+5 ~ ~ ~ ' ~ ~ R+5 ~ ' ~ ~ ~ ~ |
keysRHVel    : | . . . . ' 4 . . . ' . . 3 . ' . . . . |
```
Root held through beats 1 and 2, then the left hand moves to the fifth and the right hand re-attacks the open fifth in the last two beats.

## 6. acid (no Kantus id)

```pattern
style: acid
card: Electronic/Keys/acid
genre: Electronic
subgenre: acid
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-135
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' . . . . ' R ~ ~ ~ ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]: | . . R+3+5 . ' . . . . ' . . R+3+5 . ' . . . . |
keysRHVel    : | . . 6 . ' . . . . ' . . 5 . ' . . . . |
```
Sparse organ stab: root in the left hand on 1 and 3, a three-note stab on the and of 1 and the and of 3. The 303 owns the rest.

```pattern
style: acid
card: Electronic/Keys/acid
genre: Electronic
subgenre: acid
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-135
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' . . . . ' R ~ ~ ~ ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]: | . . 3+5+8 . ' . . . . ' . . 3+5+8 . ' . . . . |
keysRHVel    : | . . 6 . ' . . . . ' . . 5 . ' . . . . |
```
Varies verseCell1 in 2 steps: both stabs move to the first inversion.

```pattern
style: acid
card: Electronic/Keys/acid
genre: Electronic
subgenre: acid
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-135
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]: | . . R+3+5 . ' . . . . ' . . 3+5+8 . ' . R+3+5 . . |
keysRHVel    : | . . 6 . ' . . . . ' . . 5 . ' . 4 . . |
```
Root and stabs through beats 1 and 2, then the left hand moves to the fifth and the right hand adds a last-beat stab.

## 7. electro (no Kantus id)

```pattern
style: electro
card: Electronic/Keys/electro
genre: Electronic
subgenre: electro
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-130
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' . . . . ' R ~ ~ ~ ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]: | R+3+5 ~ . . ' . . . . ' R+3+5 ~ . . ' . . R+3+5 . |
keysRHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . 5 . |
```
Root in the left hand on 1 and 3; right hand plays short three-note stabs on 1, 3 and the last offbeat, like a synth-piano chord.

```pattern
style: electro
card: Electronic/Keys/electro
genre: Electronic
subgenre: electro
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-130
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' . . . . ' R ~ ~ ~ ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]: | 3+5+8 ~ . . ' . . . . ' R+3+5 ~ . . ' . . 3+5+8 . |
keysRHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . 5 . |
```
Varies verseCell1 in 2 steps: the first and last stabs move to the first inversion.

```pattern
style: electro
card: Electronic/Keys/electro
genre: Electronic
subgenre: electro
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-130
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]: | R+3+5 ~ . . ' . . . . ' 3+5+8 ~ . . ' R+3+5 . 3+5+8 . |
keysRHVel    : | 7 . . . ' . . . . ' 6 . . . ' 5 . 4 . |
```
Root and stabs through beats 1 and 2, then the left hand moves to the fifth and the right hand plays two inversions in the last two beats.

## 8. breakbeat (no Kantus id)

```pattern
style: breakbeat
card: Electronic/Keys/breakbeat
genre: Electronic
subgenre: breakbeat
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' . . . . ' R ~ ~ ~ ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[shell]: | . . . R+3+b7 ' . . R+3+b7 . ' . . . R+3+b7 ' . . . . |
keysRHVel    : | . . . 6 ' . . 5 . ' . . . 6 ' . . . . |
```
Organ shell in the right hand (root, third and flat seventh) on the a of 1, the and of 2 and the a of 3; left hand holds the root.

```pattern
style: breakbeat
card: Electronic/Keys/breakbeat
genre: Electronic
subgenre: breakbeat
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' . . . . ' R ~ ~ ~ ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[shell]: | . . . R+3+b7 ' . . 3+b7+8 . ' . . . R+3+b7 ' . . . . |
keysRHVel    : | . . . 6 ' . . 5 . ' . . . 6 ' . . . . |
```
Varies verseCell1 in 1 step: the and-of-2 shell moves up to an inversion.

```pattern
style: breakbeat
card: Electronic/Keys/breakbeat
genre: Electronic
subgenre: breakbeat
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[shell]: | . . . R+3+b7 ' . . . . ' 3+b7+8 . . R+3+b7 ' . . R+3+b7 . |
keysRHVel    : | . . . 6 ' . . . . ' 5 . . 6 ' . . 4 . |
```
Root and shells through beats 1 and 2, then the left hand moves to the fifth and the right hand answers with two shells in the last two beats.

## 9. drum-and-bass (no Kantus id)

```pattern
style: drum-and-bass
card: Electronic/Keys/drum-and-bass
genre: Electronic
subgenre: drum-and-bass
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 165-178
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel      : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[cluster]: | R+3+5+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+b7 ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel      : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
Atmospheric keyboard pad: a four-note minor 7 held for half a bar, then the same chord again. Left hand holds the root.

```pattern
style: drum-and-bass
card: Electronic/Keys/drum-and-bass
genre: Electronic
subgenre: drum-and-bass
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 165-178
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel      : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[cluster]: | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+b7 ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel      : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the first chord raises the b7 to a 9.

```pattern
style: drum-and-bass
card: Electronic/Keys/drum-and-bass
genre: Electronic
subgenre: drum-and-bass
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 165-178
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel      : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[cluster]: | R+3+5+b7 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+b7+8 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ |
keysRHVel      : | 5 . . . ' . . . . ' 5 . . . ' 4 . . . |
```
Holds the pad through beats 1 and 2, then the left hand moves to the fifth and the right hand to a higher inversion in the last two beats.

## 10. jungle (no Kantus id)

```pattern
style: jungle
card: Electronic/Keys/jungle
genre: Electronic
subgenre: jungle
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 160-175
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' . . . . ' R ~ ~ ~ ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]: | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . |
keysRHVel    : | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . |
```
Reggae skank: right hand plays short three-note chords on the offbeat of every beat while the left hand holds the root on 1 and 3.

```pattern
style: jungle
card: Electronic/Keys/jungle
genre: Electronic
subgenre: jungle
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 160-175
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' . . . . ' R ~ ~ ~ ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]: | . . 3+5+8 . ' . . R+3+5 . ' . . 3+5+8 . ' . . R+3+5 . |
keysRHVel    : | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . |
```
Varies verseCell1 in 2 steps: the offbeats of 1 and 3 move to the first inversion.

```pattern
style: jungle
card: Electronic/Keys/jungle
genre: Electronic
subgenre: jungle
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 160-175
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]: | . . R+3+5 . ' . . 3+5+8 . ' . . R+3+5 . ' . 3+5+8 . . |
keysRHVel    : | . . 6 . ' . . 5 . ' . . 6 . ' . 5 . . |
```
Root and skank through beats 1 and 2, then the left hand moves to the fifth and the right hand plays two inversions in the last two beats.

## 11. uk-garage (no Kantus id)

```pattern
style: uk-garage
card: Electronic/Keys/uk-garage
genre: Electronic
subgenre: uk-garage
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-136
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ ~ . . ' . . . . . . ' R ~ ~ ~ . . ' . . . . . . |
keysLHVel      : | 7 . . . . . ' . . . . . . ' 6 . . . . . ' . . . . . . |
keysRH[cluster]: | . . . . 3+b7+9 . ' . . . . 3+b7+9 . ' . . . . 3+b7+9 . ' . . . . 3+b7+9 . |
keysRHVel      : | . . . . 6 . ' . . . . 5 . ' . . . . 6 . ' . . . . 5 . |
```
Rhodes chords: three-note stacks (third, flat seventh and ninth) on the skip positions, with the left hand holding the root at the top of beats 1 and 3.

```pattern
style: uk-garage
card: Electronic/Keys/uk-garage
genre: Electronic
subgenre: uk-garage
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-136
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ ~ . . ' . . . . . . ' R ~ ~ ~ . . ' . . . . . . |
keysLHVel      : | 7 . . . . . ' . . . . . . ' 6 . . . . . ' . . . . . . |
keysRH[cluster]: | . . . . R+3+b7 . ' . . . . 3+b7+9 . ' . . . . R+3+b7 . ' . . . . 3+b7+9 . |
keysRHVel      : | . . . . 6 . ' . . . . 5 . ' . . . . 6 . ' . . . . 5 . |
```
Varies verseCell1 in 2 steps: the first and third chords drop to a root-position shell.

```pattern
style: uk-garage
card: Electronic/Keys/uk-garage
genre: Electronic
subgenre: uk-garage
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-136
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ ~ . . ' . . . . . . ' R ~ ~ . . . ' . . . . . . |
keysLHVel      : | 7 . . . . . ' . . . . . . ' 6 . . . . . ' . . . . . . |
keysRH[cluster]: | . . . . 3+b7+9 . ' . . . . R+3+b7 . ' . . . . 3+b7+9 . ' . R+3+b7 . . 3+b7+9 . |
keysRHVel      : | . . . . 6 . ' . . . . 5 . ' . . . . 6 . ' . 5 . . 4 . |
```
Root and chords through beats 1 and 2, then the left hand moves and the right hand adds two chords in the last two beats.

## 12. dubstep (no Kantus id)

```pattern
style: dubstep
card: Electronic/Keys/dubstep
genre: Electronic
subgenre: dubstep
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 138-142
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[open5]: | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel    : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
Dark open fifth held for half a bar in the right hand, root in the left; the chord is a frame for the sub, not a harmony part.

```pattern
style: dubstep
card: Electronic/Keys/dubstep
genre: Electronic
subgenre: dubstep
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 138-142
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[open5]: | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' . R+5 ~ ~ ' ~ ~ ~ ~ |
keysRHVel    : | 6 . . . ' . . . . ' . 5 . . ' . . . . |
```
Varies verseCell1 in 2 steps: the second open fifth starts one step later.

```pattern
style: dubstep
card: Electronic/Keys/dubstep
genre: Electronic
subgenre: dubstep
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 138-142
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[open5]: | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
keysRHVel    : | 6 . . . ' . . . . ' 5 . . . ' 4 . . . |
```
Holds the fifth through beats 1 and 2, then the left hand moves and the right hand re-attacks the open fifth in the last two beats.

## 13. trance (no Kantus id)

```pattern
style: trance
card: Electronic/Keys/trance
genre: Electronic
subgenre: trance
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-140
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' . . . . ' R ~ ~ ~ ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]: | R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ ' R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ |
keysRHVel    : | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . . |
```
Quarter-note triads: root position on 1 and 3, first inversion on 2 and 4, each held for a beat under the pad.

```pattern
style: trance
card: Electronic/Keys/trance
genre: Electronic
subgenre: trance
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-140
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' . . . . ' R ~ ~ ~ ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]: | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ |
keysRHVel    : | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . . |
```
Varies verseCell1 in 2 steps: beats 2 and 4 stay in root position.

```pattern
style: trance
card: Electronic/Keys/trance
genre: Electronic
subgenre: trance
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-140
register: MIDI 40..84
keysLH[mono] : | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]: | R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ ' R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ |
keysRHVel    : | 7 . . . ' 6 . . . ' 6 . . . ' 5 . . . |
```
Triads through beats 1 and 2, then the left hand moves to the fifth and the right hand holds the same triads with a softer touch in the last two beats.

## 14. synthwave (no Kantus id)

```pattern
style: synthwave
card: Electronic/Keys/synthwave
genre: Electronic
subgenre: synthwave
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-118
register: MIDI 40..84
keysLH[open5]: | R+5 ~ ~ ~ ' . . . . ' R+5 ~ ~ ~ ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]: | R+3+5 ~ ~ ~ ' . . . . ' 3+5+8 ~ ~ ~ ' . . . . |
keysRHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
```
Half-note chords: open fifth in the left hand, a bright triad in the right, one chord per two beats.

```pattern
style: synthwave
card: Electronic/Keys/synthwave
genre: Electronic
subgenre: synthwave
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-118
register: MIDI 40..84
keysLH[open5]: | R+5 ~ ~ ~ ' . . . . ' R+5 ~ ~ ~ ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]: | R+3+5 ~ ~ ~ ' . . . . ' R+3+5 ~ ~ ~ ' . . . . |
keysRHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the second chord returns to root position.

```pattern
style: synthwave
card: Electronic/Keys/synthwave
genre: Electronic
subgenre: synthwave
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-118
register: MIDI 40..84
keysLH[open5]: | R+5 ~ ~ ~ ' . . . . ' R+5 ~ ~ ~ ' . . . . |
keysLHVel    : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]: | R+3+5 ~ ~ ~ ' . . . . ' 3+5+8 ~ ~ ~ ' R+3+5 ~ ~ ~ |
keysRHVel    : | 7 . . . ' . . . . ' 6 . . . ' 5 . . . |
```
Holds the fifth and triad through beats 1 and 2, then the right hand adds a final triad in the last beat.

## 15. idm (no Kantus id)

```pattern
style: idm
card: Electronic/Keys/idm
genre: Electronic
subgenre: idm
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ . ' . . . . ' . . 5 ~ ' . . . . |
keysLHVel      : | 6 . . . ' . . . . ' . . 5 . ' . . . . |
keysRH[cluster]: | . . . 3+b7+9 ' ~ . . . ' . 3+b7+9 ~ . ' . . R+b3+5 ~ |
keysRHVel      : | . . . 5 ' . . . . ' . 4 . . ' . . 4 . |
```
Prepared chords: a three-note b7 and 9 stack on the a of 1, the same stack on the a of 3 and a bare minor stack on the last beat; the left hand is a short root and a fifth.

```pattern
style: idm
card: Electronic/Keys/idm
genre: Electronic
subgenre: idm
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ . ' . . . . ' . . 5 ~ ' . . . . |
keysLHVel      : | 6 . . . ' . . . . ' . . 5 . ' . . . . |
keysRH[cluster]: | . . . 3+b7+9 ' ~ . . . ' . R+b3+5 ~ . ' . . R+b3+5 ~ |
keysRHVel      : | . . . 5 ' . . . . ' . 4 . . ' . . 4 . |
```
Varies verseCell1 in 1 step: the second stack drops to a bare minor triad.

```pattern
style: idm
card: Electronic/Keys/idm
genre: Electronic
subgenre: idm
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ . ' . . . . ' 5 ~ . . ' . . . . |
keysLHVel      : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[cluster]: | . . . 3+b7+9 ' ~ . . . ' R+b3+5 . . . ' 3+b7+9 ~ R+b3+5 ~ |
keysRHVel      : | . . . 5 ' . . . . ' 6 . . . ' 5 . 4 . |
```
Keeps the broken chord placements through beats 1 and 2, then adds a cluster on the a of 3 and a minor stack on the last beat.

## 16. trip-hop (no Kantus id)

```pattern
style: trip-hop
card: Electronic/Keys/trip-hop
genre: Electronic
subgenre: trip-hop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 70-95
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel      : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[cluster]: | R+b3+5+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+b3+5+b7 ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel      : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Dark Rhodes: a four-note minor 7 held for half a bar, then the same chord an octave region lower. Left hand holds the root.

```pattern
style: trip-hop
card: Electronic/Keys/trip-hop
genre: Electronic
subgenre: trip-hop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 70-95
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel      : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[cluster]: | R+b3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+b3+5+b7 ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel      : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the first chord raises the b7 to a 9.

```pattern
style: trip-hop
card: Electronic/Keys/trip-hop
genre: Electronic
subgenre: trip-hop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 70-95
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel      : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[cluster]: | R+b3+5+b7 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+b7+8 ~ ~ ~ ' R+b3+5+b7 ~ ~ ~ |
keysRHVel      : | 5 . . . ' . . . . ' 5 . . . ' 4 . . . |
```
Holds the minor 7 through beats 1 and 2, then the left hand moves and the right hand plays a higher inversion in the last two beats.

## 17. downtempo (no Kantus id)

```pattern
style: downtempo
card: Electronic/Keys/downtempo
genre: Electronic
subgenre: downtempo
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-110
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ ~ ' . . . . ' R ~ ~ ~ ' . . . . |
keysLHVel      : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[cluster]: | R+3+5+b7 ~ ~ ~ ' ~ ~ . . ' R+3+5+b7 ~ ~ ~ ' ~ ~ . . |
keysRHVel      : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
Warm 7th chords: root in the left hand on 1 and 3, a four-note major-minor 7 in the right hand held for six steps.

```pattern
style: downtempo
card: Electronic/Keys/downtempo
genre: Electronic
subgenre: downtempo
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-110
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ ~ ' . . . . ' R ~ ~ ~ ' . . . . |
keysLHVel      : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[cluster]: | R+3+5+b7 ~ ~ ~ ' ~ ~ . . ' 3+5+b7+8 ~ ~ ~ ' ~ ~ . . |
keysRHVel      : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the second chord moves to a higher inversion.

```pattern
style: downtempo
card: Electronic/Keys/downtempo
genre: Electronic
subgenre: downtempo
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-110
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' . . . . |
keysLHVel      : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[cluster]: | R+3+5+b7 ~ ~ ~ ' ~ ~ . . ' 3+5+b7+8 ~ ~ ~ ' R+3+5+b7 ~ ~ ~ |
keysRHVel      : | 5 . . . ' . . . . ' 5 . . . ' 4 . . . |
```
Holds the 7th through beats 1 and 2, then the left hand moves and the right hand plays an inversion in the last two beats.

## 18. psychill (Kantus id: `modulatedPad`)

```pattern
style: modulatedPad
card: Electronic/Keys/psychill
genre: Electronic
subgenre: psychill
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-110
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel      : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
keysRH[cluster]: | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel      : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Slow four-note pad (root, third, fifth and ninth) held for half a bar, then repeated; the left hand holds the root under it.

```pattern
style: modulatedPad
card: Electronic/Keys/psychill
genre: Electronic
subgenre: psychill
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-110
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel      : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
keysRH[cluster]: | R+3+5+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel      : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the first chord lowers the 9 to a b7.

```pattern
style: modulatedPad
card: Electronic/Keys/psychill
genre: Electronic
subgenre: psychill
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-110
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel      : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
keysRH[cluster]: | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+9+b7 ~ ~ ~ ' R+3+5+9 ~ ~ ~ |
keysRHVel      : | 5 . . . ' . . . . ' 5 . . . ' 4 . . . |
```
Holds the add9 pad through beats 1 and 2, then the left hand moves and the right hand slides to a b7 colour in the last two beats.

```pattern
style: modulatedPad
card: Electronic/Keys/psychill
genre: Electronic
subgenre: psychill
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-110
progression: | Am | F | C | G | Am | F | C | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel      : | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . |
keysRH[cluster]: | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+b7 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' ~ ~ R+3+5+9 ~ | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ | 3+5+9+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+b7 ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' 3+5+9+b7 ~ ~ ~ ' R+3+5+9 ~ ~ ~ |
keysRHVel      : | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . 4 . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' 5 . . . ' 5 . . . ' 5 . . . |```
Bars 1, 2, 5 and 6 keep the add9 pad; bar 3 lowers the 9 to a b7 in the second half; bar 4 adds a short re-attack in its last group; bar 7 moves the first chord to a higher inversion; bar 8 re-attacks four times through the bar into the chorus.

```pattern
style: modulatedPad
card: Electronic/Keys/psychill
genre: Electronic
subgenre: psychill
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-110
progression: | F | C | G | Am | F | C | G | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel      : | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . |
keysRH[cluster]: | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+b7 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' ~ ~ R+3+5+9 ~ | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ | 3+5+9+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+b7 ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' 3+5+9+b7 ~ ~ ~ ' R+3+5+9 ~ ~ ~ |
keysRHVel      : | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . 5 . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' 6 . . . ' 6 . . . ' 6 . . . |```
Chorus8 lifts with a louder pad and more re-attacks; bar 3 lowers the 9 to b7; bar 4 re-attacks in its last group; bar 7 moves the first chord up; bar 8 re-attacks four times into the next section.

## 19. ambient (Kantus id: `synthPad`)

```pattern
style: synthPad
card: Electronic/Keys/ambient
genre: Electronic
subgenre: ambient
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-90
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel      : | 4 . . . ' . . . . ' . . . . ' . . . . |
keysRH[cluster]: | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel      : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Two long stacks: a wide root, fifth and ninth held for half a bar, then repeated. The left hand holds a single root under the whole bar.

```pattern
style: synthPad
card: Electronic/Keys/ambient
genre: Electronic
subgenre: ambient
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-90
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel      : | 4 . . . ' . . . . ' . . . . ' . . . . |
keysRH[cluster]: | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel      : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the second stack lowers the 9 to the octave.

```pattern
style: synthPad
card: Electronic/Keys/ambient
genre: Electronic
subgenre: ambient
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-90
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel      : | 4 . . . ' . . . . ' . . . . ' . . . . |
keysRH[cluster]: | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+9 ~ ~ ~ |
keysRHVel      : | 5 . . . ' . . . . ' 4 . . . ' 3 . . . |
```
Holds the stack through beats 1 and 2, then moves to a narrower voicing and a third stack in the last two beats.

```pattern
style: synthPad
card: Electronic/Keys/ambient
genre: Electronic
subgenre: ambient
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-90
progression: | Am | F | C | G | Am | F | C | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel      : | 4 . . . ' . . . . ' . . . . ' . . . . | 4 . . . ' . . . . ' . . . . ' . . . . | 4 . . . ' . . . . ' . . . . ' . . . . | 4 . . . ' . . . . ' . . . . ' . . . . | 4 . . . ' . . . . ' . . . . ' . . . . | 4 . . . ' . . . . ' . . . . ' . . . . | 4 . . . ' . . . . ' . . . . ' . . . . | 4 . . . ' . . . . ' . . . . ' . . . . |
keysRH[cluster]: | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ R+5+9 ~ | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ | R+5+9 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+9 ~ ~ ~ ' R+5+8 ~ ~ ~ |
keysRHVel      : | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . 4 . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' 5 . . . ' 4 . . . ' 4 . . . |```
Bars 1, 2, 5 and 6 keep the wide stack; bar 3 narrows the second half; bar 4 adds a re-attack in its last group; bar 7 narrows the first half; bar 8 re-attacks four times into the chorus.

```pattern
style: synthPad
card: Electronic/Keys/ambient
genre: Electronic
subgenre: ambient
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-90
progression: | F | C | G | Am | F | C | G | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
keysLH[mono]   : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel      : | 4 . . . ' . . . . ' . . . . ' . . . . | 4 . . . ' . . . . ' . . . . ' . . . . | 4 . . . ' . . . . ' . . . . ' . . . . | 4 . . . ' . . . . ' . . . . ' . . . . | 4 . . . ' . . . . ' . . . . ' . . . . | 4 . . . ' . . . . ' . . . . ' . . . . | 4 . . . ' . . . . ' . . . . ' . . . . | 4 . . . ' . . . . ' . . . . ' . . . . |
keysRH[cluster]: | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ R+5+9 ~ | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ | R+5+9 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+9 ~ ~ ~ ' R+5+8 ~ ~ ~ |
keysRHVel      : | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . 5 . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' 6 . . . ' 5 . . . ' 5 . . . |```
Chorus8 lifts with a louder stack and more movement; bar 3 narrows the second half; bar 4 re-attacks in its last group; bar 7 narrows the first half; bar 8 re-attacks four times.
