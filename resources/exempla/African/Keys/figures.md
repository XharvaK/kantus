# African / Keys: Pattern Figures

Structure-only idiomatic keyboard figures for all nine African styles. Real timing and velocity feel come from recorded performances (see `_datasets/`); no open real-player dataset covers African keyboard comping, so these blocks carry structure only. The two 6/8 styles use a 12-step grid with a 6+6 grouping.

## 1. afrobeat (Kantus id: `rhythmicChords`)

```pattern
style: rhythmicChords
card: African/Keys/afrobeat
genre: African
subgenre: afrobeat
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 40..84
keysLH[open5] : | R+5 ~ . . ' . . . . ' R+5 ~ . . ' . . . . |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[triad] : | . . . R+3+5 ' . . R+3+5 . ' . . . R+3+5 ' . . R+3+5 . |
keysRHVel     : | . . . 6 ' . . 5 . ' . . . 6 ' . . 5 . |
```
Rhodes or clavinet comping: the left hand drops an open fifth on the One and beat 3, the right hand answers with short triads on the 'a' of 1, the 'and' of 2, the 'a' of 3 and the 'and' of 4. Stabs, never pads, and every gap is left for the horns.

```pattern
style: rhythmicChords
card: African/Keys/afrobeat
genre: African
subgenre: afrobeat
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 40..84
keysLH[open5] : | R+5 ~ . . ' . . . . ' R+5 ~ . . ' . . . . |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[triad] : | . . . R+3+5 ' . . R+3+5 . ' . . . 3+5+8 ' . . R+4+5 . |
keysRHVel     : | . . . 6 ' . . 5 . ' . . . 6 ' . . 5 . |
```
Varies verseCell1 in 2 steps: the 'a' of 3 opens to a first inversion and the last stab becomes a sus4, the two small changes that keep a long vamp from sounding looped.

```pattern
style: rhythmicChords
card: African/Keys/afrobeat
genre: African
subgenre: afrobeat
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 40..84
keysLH[open5] : | R+5 ~ . . ' . . . . ' R+5 ~ . . ' . . . . |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[triad] : | . . . R+3+5 ' . . R+3+5 . ' . 3+5+8 . R+3+5 ' . R+4+5 . 3+5+8 |
keysRHVel     : | . . . 6 ' . . 5 . ' . 6 . 7 ' . 6 . 7 |
```
Keeps the comp in beats 1 and 2, then turns in beats 3 and 4 with a first inversion, a sus4 and a rising top note that leads into the next section.

```pattern
style: rhythmicChords
card: African/Keys/afrobeat
genre: African
subgenre: afrobeat
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-114
progression: | Cm | Cm | Fm | Fm | Cm | Cm | Ab | Bb |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
keysLH[open5] : | R+5 ~ . . ' . . . . ' R+5 ~ . . ' . . . . | R+5 ~ . . ' . . . . ' R+5 ~ . . ' . . . . | R+5 ~ . . ' . . . . ' R+5 ~ . . ' . . . . | R+5 ~ . . ' . . . . ' R+5 ~ . . ' . . . . | R+5 ~ . . ' . . . . ' R+5 ~ . . ' . . . . | R+5 ~ . . ' . . . . ' R+5 ~ . . ' . . . . | R+5 ~ . . ' . . . . ' R+5 ~ . . ' . . . . | R+5 ~ . . ' . . . . ' R+5 ~ . . ' . . . . |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[triad] : | . . . R+3+5 ' . . R+3+5 . ' . . . R+3+5 ' . . R+3+5 . | . . . R+3+5 ' . . R+3+5 . ' . . . R+3+5 ' . . R+3+5 . | . . . R+3+5 ' . . R+3+5 . ' . . . 3+5+8 ' . . R+4+5 . | . . . R+3+5 ' . . R+3+5 . ' . . . R+3+5 ' . . R+4+5 R+3+5 | . . . R+3+5 ' . . R+3+5 . ' . . . R+3+5 ' . . R+3+5 . | . . . R+3+5 ' . . R+3+5 . ' . . . R+3+5 ' . . R+3+5 . | . . . 3+5+8 ' . . R+4+5 . ' . . . R+3+5 ' . . R+3+5 . | . . . R+3+5 ' . . R+3+5 R+4+5 ' . 3+5+8 . R+3+5 ' . R+4+5 . 3+5+8 |
keysRHVel     : | . . . 6 ' . . 5 . ' . . . 6 ' . . 5 . | . . . 6 ' . . 5 . ' . . . 6 ' . . 5 . | . . . 6 ' . . 5 . ' . . . 6 ' . . 5 . | . . . 6 ' . . 5 . ' . . . 6 ' . . 6 6 | . . . 6 ' . . 5 . ' . . . 6 ' . . 5 . | . . . 6 ' . . 5 . ' . . . 6 ' . . 5 . | . . . 6 ' . . 5 . ' . . . 6 ' . . 5 . | . . . 6 ' . . 5 6 ' . 6 . 7 ' . 7 . 8 |```
Bars 1, 2, 5 and 6 hold the comp; bar 3 opens the 'a' of 3 to a first inversion and the last stab to a sus4 (2 steps); bar 4 turns the last two stabs into a sus4-to-triad pair (2 steps, in the last beat); bar 7 opens the first stab to a first inversion and the '&' of 2 to a sus4 (2 steps); bar 8 climbs through first inversion, sus4 and a high triad into the chorus.

```pattern
style: rhythmicChords
card: African/Keys/afrobeat
genre: African
subgenre: afrobeat
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-114
progression: | Fm | Fm | Cm | Cm | Ab | Bb | Cm | Cm |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
keysLH[unison+12] : | R+8 ~ . . ' . . . . ' R+8 ~ . . ' . . . . | R+8 ~ . . ' . . . . ' R+8 ~ . . ' . . . . | R+8 ~ . . ' . . . . ' R+8 ~ . . ' . . . . | R+8 ~ . . ' . . . . ' R+8 ~ . . ' . . . . | R+8 ~ . . ' . . . . ' R+8 ~ . . ' . . . . | R+8 ~ . . ' . . . . ' R+8 ~ . . ' . . . . | R+8 ~ . . ' . . . . ' R+8 ~ . . ' . . . . | R+8 ~ . . ' . . . . ' R+8 ~ . . ' . . . . |
keysLHVel         : | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad]     : | . . R+3+5 . ' . . . R+3+5 ' . . R+3+5 . ' . . . R+3+5 | . . R+3+5 . ' . . . R+3+5 ' . . R+3+5 . ' . . . R+3+5 | . . R+3+5 . ' . . . R+3+5 ' . . 3+5+8 . ' . . . R+4+5 | . . R+3+5 . ' . . . R+3+5 ' . . R+3+5 . ' . . 3+5+8 R+3+5 | . . R+3+5 . ' . . . R+3+5 ' . . R+3+5 . ' . . . R+3+5 | . . R+3+5 . ' . . . R+3+5 ' . . R+3+5 . ' . . . R+3+5 | . . R+4+5 . ' . . . 3+5+8 ' . . R+3+5 . ' . . . R+3+5 | . . R+3+5 R+4+5 ' . . 3+5+8 . ' . 3+5+8 . R+3+5 ' . R+4+5 . 3+5+8 |
keysRHVel         : | . . 7 . ' . . . 7 ' . . 8 . ' . . . 8 | . . 7 . ' . . . 7 ' . . 8 . ' . . . 8 | . . 7 . ' . . . 7 ' . . 8 . ' . . . 8 | . . 7 . ' . . . 7 ' . . 8 . ' . . 8 8 | . . 7 . ' . . . 7 ' . . 8 . ' . . . 8 | . . 7 . ' . . . 7 ' . . 8 . ' . . . 8 | . . 7 . ' . . . 7 ' . . 8 . ' . . . 8 | . . 7 6 ' . . 7 . ' . 7 . 8 ' . 7 . 9 |```
Chorus lifts over verse8 with left-hand octaves instead of fifths, stabs on the '&' of 1 and the 'a' of 2, and higher velocities; bar 3 opens the '&' of 3 stab and lifts the last one to a sus4 (2 steps), bar 4 adds a sus4 before the final triad (1 step), bar 7 opens the first and second stabs (2 steps), and bar 8 climbs to the top voicing.

## 2. afrobeats

```pattern
style: afrobeats
card: African/Keys/afrobeats
genre: African
subgenre: afrobeats
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 40..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ . ' R+5 ~ ~ ~ ' ~ ~ ~ . |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[triad] : | . . R+3+5 . ' . . . . ' . . R+3+5 . ' . . . . |
keysRHVel     : | . . 6 . ' . . . . ' . . 6 . ' . . . . |
```
Electric-piano pad and two plucks: the left hand holds an open fifth across the bar, the right hand drops a close triad on the 'and' of 1 and the 'and' of 3. Two stabs per bar, both out of the vocal's way.

```pattern
style: afrobeats
card: African/Keys/afrobeats
genre: African
subgenre: afrobeats
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 40..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ . ' R+5 ~ ~ ~ ' ~ ~ ~ . |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[triad] : | . . 3+5+8 . ' . . . . ' . . R+4+5 . ' . . . . |
keysRHVel     : | . . 6 . ' . . . . ' . . 6 . ' . . . . |
```
Varies verseCell1 in 2 steps: the first pluck becomes a first inversion and the second a sus4, so the two stabs answer each other.

```pattern
style: afrobeats
card: African/Keys/afrobeats
genre: African
subgenre: afrobeats
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 40..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ . ' R+5 ~ ~ ~ ' ~ ~ ~ . |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[triad] : | . . R+3+5 . ' . . . . ' . . R+4+5 . ' . 3+5+8 . R+3+5 |
keysRHVel     : | . . 6 . ' . . . . ' . . 6 . ' . 6 . 7 |
```
Holds the pad and the first stab, then turns in the last two beats with a sus4 and a first inversion that climb into the next section.

## 3. highlife

```pattern
style: highlife
card: African/Keys/highlife
genre: African
subgenre: highlife
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 40..86
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[mono]  : | R . 3 . ' 5 . 8 . ' 5 . 3 . ' R . 5 . |
keysRHVel     : | 6 . 5 . ' 5 . 6 . ' 5 . 5 . ' 6 . 6 . |
```
The palm-wine guitar arpeggio moved to keys: the right hand plays root, third, fifth, octave, fifth, third, root, fifth in 8ths while the left hand holds an open fifth. One note at a time in the right hand, which is why the lane is mono.

```pattern
style: highlife
card: African/Keys/highlife
genre: African
subgenre: highlife
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 40..86
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[mono]  : | R . 3 . ' 5 . 6 . ' 5 . 3 . ' R . 3 . |
keysRHVel     : | 6 . 5 . ' 5 . 6 . ' 5 . 5 . ' 6 . 6 . |
```
Varies verseCell1 in 2 steps: the octave on the 'and' of 2 becomes a sixth and the last fifth becomes a third, the two turns a highlife guitarist uses at the end of a phrase.

```pattern
style: highlife
card: African/Keys/highlife
genre: African
subgenre: highlife
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 40..86
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[mono]  : | R . 3 . ' 5 . 8 . ' 5 . 6 . ' b7 . 8 . |
keysRHVel     : | 6 . 5 . ' 5 . 6 . ' 6 . 6 . ' 6 . 7 . |
```
Keeps the arpeggio in beats 1 and 2, then climbs fifth, sixth, flat seventh and octave in beats 3 and 4, the standard highlife lift into a new section.

## 4. juju

```pattern
style: juju
card: African/Keys/juju
genre: African
subgenre: juju
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 43..86
keysLH[open5] : | R+5 ~ . . ' ~ ~ ~ . ' R+5 ~ . . ' ~ ~ ~ . |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[mono]  : | R . 5 . ' 3 . 5 . ' R . 5 . ' 3 . 5 . |
keysRHVel     : | 5 . 4 . ' 4 . 4 . ' 5 . 4 . ' 4 . 4 . |
```
A quiet keyboard ostinato that doubles one strand of the guitar interlock: root, fifth, third, fifth in 8ths, one note at a time, soft. The talking drum is the lead, so the keys stay under it.

```pattern
style: juju
card: African/Keys/juju
genre: African
subgenre: juju
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 43..86
keysLH[open5] : | R+5 ~ . . ' ~ ~ ~ . ' R+5 ~ . . ' ~ ~ ~ . |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[mono]  : | R . 5 . ' 3 . 8 . ' R . 5 . ' 3 . 6 . |
keysRHVel     : | 5 . 4 . ' 4 . 5 . ' 5 . 4 . ' 4 . 5 . |
```
Varies verseCell1 in 2 steps: the second fifth rises to the octave and the last fifth becomes a sixth, small changes that keep the ostinato from sounding mechanical.

```pattern
style: juju
card: African/Keys/juju
genre: African
subgenre: juju
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 43..86
keysLH[open5] : | R+5 ~ . . ' ~ ~ ~ . ' R+5 ~ . . ' ~ ~ ~ . |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[mono]  : | R . 5 . ' 3 . 5 . ' 4 . 5 . ' b7 . A . |
keysRHVel     : | 5 . 4 . ' 4 . 4 . ' 5 . 4 . ' 5 . 5 . |
```
Keeps the ostinato in beats 1 and 2, then walks fourth, fifth, flat seventh and a chromatic approach in beats 3 and 4.

## 5. soukous

```pattern
style: soukous
card: African/Keys/soukous
genre: African
subgenre: soukous
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-138
register: MIDI 43..88
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[triad] : | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . |
keysRHVel     : | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . |
```
Offbeat triads over a held fifth: the right hand stabs the 'and' of every beat while the left hand holds the root and fifth. A bright, clipped comp that stays out of the sebene guitars' way.

```pattern
style: soukous
card: African/Keys/soukous
genre: African
subgenre: soukous
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-138
register: MIDI 43..88
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[triad] : | . . R+3+5 . ' . . 3+5+8 . ' . . R+3+5 . ' . . R+4+5 . |
keysRHVel     : | . . 6 . ' . . 6 . ' . . 6 . ' . . 5 . |
```
Varies verseCell1 in 2 steps: the second stab opens to a first inversion and the last becomes a sus4, so the four offbeats are not identical.

```pattern
style: soukous
card: African/Keys/soukous
genre: African
subgenre: soukous
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-138
register: MIDI 43..88
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[triad] : | . . R+3+5 . ' . . R+3+5 . ' R+3+5 . R+3+5 . ' 3+5+8 . R+4+5 . |
keysRHVel     : | . . 6 . ' . . 5 . ' 7 . 6 . ' 7 . 6 . |
```
Keeps the offbeat comp in beats 1 and 2, then moves to the beat in beats 3 and 4 with a first inversion and a sus4 that push into the next section.

## 6. mbalax

```pattern
style: mbalax
card: African/Keys/mbalax
genre: African
subgenre: mbalax
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 40..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[triad] : | . . . R+3+5 ' . . R+3+5 . ' . . . R+3+5 ' . . . . |
keysRHVel     : | . . . 6 ' . . 5 . ' . . . 6 ' . . . . |
```
Organ or piano stabs on the 'a' of 1, the 'and' of 2 and the 'a' of 3, over a held fifth. Three stabs, all short, all out of the sabar's way.

```pattern
style: mbalax
card: African/Keys/mbalax
genre: African
subgenre: mbalax
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 40..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[triad] : | . . . R+3+5 ' . . 3+5+8 . ' . . . R+4+5 ' . . . . |
keysRHVel     : | . . . 6 ' . . 5 . ' . . . 6 ' . . . . |
```
Varies verseCell1 in 2 steps: the middle stab opens to a first inversion and the third becomes a sus4.

```pattern
style: mbalax
card: African/Keys/mbalax
genre: African
subgenre: mbalax
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 40..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[triad] : | . . . R+3+5 ' . . R+3+5 . ' R+3+5 . R+4+5 . ' 3+5+8 . R+3+5 . |
keysRHVel     : | . . . 6 ' . . 5 . ' 7 . 6 . ' 7 . 7 . |
```
Keeps the two opening stabs, then turns on the beat through beats 3 and 4 with a first inversion and a sus4, answering the sabar rather than copying it.

## 7. amapiano

```pattern
style: amapiano
card: African/Keys/amapiano
genre: African
subgenre: amapiano
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
register: MIDI 36..84
keysLH[shell]   : | R+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[cluster] : | . . R+5+9 . ' . . . . ' . . R+5+9 . ' . . 3+5+9 . |
keysRHVel       : | . . 6 . ' . . . . ' . . 6 . ' . . 5 . |
```
Rhodes shell and quartal stabs: the left hand holds root and flat seventh, the right hand drops a root-fifth-ninth cluster on the 'and' of 1 and the 'and' of 3, plus a third-based cluster on the 'a' of 4. Wide, jazzy and very sparse.

```pattern
style: amapiano
card: African/Keys/amapiano
genre: African
subgenre: amapiano
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
register: MIDI 36..84
keysLH[shell]   : | R+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[cluster] : | . . R+5+8 . ' . . . . ' . . R+5+9 . ' . . R+3+5+9 . |
keysRHVel       : | . . 6 . ' . . . . ' . . 6 . ' . . 6 . |
```
Varies verseCell1 in 2 steps: the first stab becomes a sus cluster and the last widens to four notes, a small harmonic opening at the end of the loop.

```pattern
style: amapiano
card: African/Keys/amapiano
genre: African
subgenre: amapiano
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
register: MIDI 36..84
keysLH[shell]   : | R+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[cluster] : | . . R+5+9 . ' . . . . ' . . R+5+8 . ' . R+3+5+9 . R+5+9 |
keysRHVel       : | . . 6 . ' . . . . ' . . 6 . ' . 6 . 7 |
```
Keeps the first cluster, then turns in the last beat and a half with a sus cluster, a four-note cluster and a final quartal stab.

## 8. ethio-jazz

```pattern
style: ethio-jazz
card: African/Keys/ethio-jazz
genre: African
subgenre: ethio-jazz
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 84-112
register: MIDI 36..84
keysLH[shell]   : | R+b7 ~ ~ ~ ~ ~ ' R+b7 ~ ~ ~ ~ ~ |
keysLHVel       : | 6 . . . . . ' 5 . . . . . |
keysRH[cluster] : | . . R+5+9 . . . ' . . R+5+8 . . . |
keysRHVel       : | . . 5 . . . ' . . 5 . . . |
```
A modal 6/8 vamp on a 12-step grid: left hand holds root and flat seventh on both dotted-quarter beats, right hand answers with a quartal cluster on the 3rd 16th of each group. Piano or organ, no fills.

```pattern
style: ethio-jazz
card: African/Keys/ethio-jazz
genre: African
subgenre: ethio-jazz
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 84-112
register: MIDI 36..84
keysLH[shell]   : | R+b7 ~ ~ ~ ~ ~ ' R+b7 ~ ~ ~ ~ ~ |
keysLHVel       : | 6 . . . . . ' 5 . . . . . |
keysRH[cluster] : | . . R+5+8 . . . ' . . R+3+5+9 . . . |
keysRHVel       : | . . 5 . . . ' . . 6 . . . |
```
Varies verseCell1 in 2 steps: both clusters change voicing, the first to a sus voicing and the second to four notes, brightening the second group.

```pattern
style: ethio-jazz
card: African/Keys/ethio-jazz
genre: African
subgenre: ethio-jazz
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 84-112
register: MIDI 36..84
keysLH[shell]   : | R+b7 ~ ~ ~ ~ ~ ' R+b7 ~ ~ ~ ~ ~ |
keysLHVel       : | 6 . . . . . ' 5 . . . . . |
keysRH[cluster] : | . . R+5+9 . . . ' R+5+8 . R+3+5+9 . R+5+9 . |
keysRHVel       : | . . 5 . . . ' 5 . 6 . 7 . |
```
Keeps the first group, then turns inside the second group with a sus cluster, a four-note cluster and a closing quartal stab, so the vamp lifts into the next section.

## 9. gnawa

```pattern
style: gnawa
card: African/Keys/gnawa
genre: African
subgenre: gnawa
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 92-128
register: MIDI 36..84
keysLH[open5] : | R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ |
keysLHVel     : | 6 . . . . . ' 6 . . . . . |
keysRH[mono]  : | R . 5 . b7 . ' R . 4 . 5 . |
keysRHVel     : | 6 . 5 . 6 . ' 6 . 5 . 6 . |
```
A drone and a modal riff: the left hand holds root and fifth on both dotted-quarter beats, the right hand plays root, fifth, flat seventh, then root, fourth, fifth, one note at a time. Hypnotic and unvaried, like the guembri.

```pattern
style: gnawa
card: African/Keys/gnawa
genre: African
subgenre: gnawa
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 92-128
register: MIDI 36..84
keysLH[open5] : | R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ |
keysLHVel     : | 6 . . . . . ' 6 . . . . . |
keysRH[mono]  : | R . 5 . 6 . ' R . 3 . 5 . |
keysRHVel     : | 6 . 5 . 6 . ' 6 . 5 . 6 . |
```
Varies verseCell1 in 2 steps: the flat seventh becomes a sixth and the fourth becomes a third, so the riff turns toward the relative major for one cycle.

```pattern
style: gnawa
card: African/Keys/gnawa
genre: African
subgenre: gnawa
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 92-128
register: MIDI 36..84
keysLH[open5] : | R+5 ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ |
keysLHVel     : | 6 . . . . . ' 6 . . . . . |
keysRH[mono]  : | R . 5 . b7 . ' 4 . 5 . A . |
keysRHVel     : | 6 . 5 . 6 . ' 5 . 5 . 6 . |
```
Keeps the drone and the first riff group, then turns in the second group with a fourth, fifth and chromatic approach, the small lift that starts a new trance cycle.
