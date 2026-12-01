# African / Synth: Pattern Figures

Structure-only idiomatic synth figures for all nine African styles. No open real-player dataset covers African synth playing, so these blocks carry structure only; the two 6/8 styles use a 12-step grid with a 6+6 grouping. Synth has no mapped Kantus id in this genre.

## 1. afrobeat

```pattern
style: afrobeat
card: African/Synth/afrobeat
genre: African
subgenre: afrobeat
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 45..84
synth[mono] : | R . 5 . ' . . 8 . ' R . 5 . ' . b7 . A |
synthVel    : | 8 . 6 . ' . . 6 . ' 8 . 6 . ' . 6 . 7 |
```
A mono lead or clavinet-style synth answering the horns: root on the One, fifth on the '&' of 1, octave on the '&' of 2, root on beat 3, fifth on the '&' of 3, flat seventh on the 'e' of 4 and a chromatic approach on the 'a' of 4. Short phrases with gaps, never a pad.

```pattern
style: afrobeat
card: African/Synth/afrobeat
genre: African
subgenre: afrobeat
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 45..84
synth[mono] : | R . 4 . ' . . 8 . ' R . 5 . ' . b7 . A |
synthVel    : | 8 . 6 . ' . . 6 . ' 8 . 6 . ' . 6 . 7 |
```
Varies verseCell1 in 2 steps: the first fifth becomes a fourth, so the phrase leans toward the subdominant before returning to the root on beat 3.

```pattern
style: afrobeat
card: African/Synth/afrobeat
genre: African
subgenre: afrobeat
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 45..84
synth[mono] : | R . 5 . ' . . 8 . ' 5 . 6 . ' b7 . A . |
synthVel    : | 8 . 6 . ' . . 6 . ' 7 . 6 . ' 6 . 7 . |
```
Keeps the horn answer in beats 1 and 2, then climbs fifth, sixth, flat seventh and a chromatic approach in beats 3 and 4.

```pattern
style: afrobeat
card: African/Synth/afrobeat
genre: African
subgenre: afrobeat
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-114
progression: | Cm | Cm | Fm | Fm | Cm | Cm | Ab | Bb |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..84
synth[mono] : | R . 5 . ' . . 8 . ' R . 5 . ' . b7 . A | R . 5 . ' . . 8 . ' R . 5 . ' . b7 . A | R . 5 . ' . . 9 . ' R . 5 . ' . 6 . A | R . 5 . ' . . 8 . ' R . 5 . ' . b7 8 A | R . 5 . ' . . 8 . ' R . 5 . ' . b7 . A | R . 5 . ' . . 8 . ' R . 5 . ' . b7 . A | R . 4 . ' . . 8 . ' R . 5 . ' . b7 . 8 | R . 5 . ' . . 8 . ' 5 . 6 . ' b7 8 A . |
synthVel    : | 8 . 6 . ' . . 6 . ' 8 . 6 . ' . 6 . 7 | 8 . 6 . ' . . 6 . ' 8 . 6 . ' . 6 . 7 | 8 . 6 . ' . . 6 . ' 8 . 6 . ' . 6 . 7 | 8 . 6 . ' . . 6 . ' 8 . 6 . ' . 6 7 8 | 8 . 6 . ' . . 6 . ' 8 . 6 . ' . 6 . 7 | 8 . 6 . ' . . 6 . ' 8 . 6 . ' . 6 . 7 | 8 . 6 . ' . . 6 . ' 8 . 6 . ' . 6 . 6 | 8 . 6 . ' . . 6 . ' 7 . 6 . ' 7 7 8 . |```
Bars 1, 2, 5 and 6 hold the horn answer; bar 3 raises the octave to a ninth and the flat seventh to a sixth (2 steps); bar 4 adds a short 8-A tail in the last beat (1 step); bar 7 turns the first fifth to a fourth and closes on the octave (2 steps); bar 8 adds a fifth and sixth on beat 3 and a b7-8-A run across beat 4.

```pattern
style: afrobeat
card: African/Synth/afrobeat
genre: African
subgenre: afrobeat
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-114
progression: | Fm | Fm | Cm | Cm | Ab | Bb | Cm | Cm |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..88
synth[mono] : | R 8 . 5 ' . 8 . 5 ' 8 . 5 . ' . b7 . A | R 8 . 5 ' . 8 . 5 ' 8 . 5 . ' . b7 . A | R 8 . 5 ' . 8 . 5 ' 5 . 6 . ' . b7 . A | R 8 . 5 ' . 8 . 5 ' 8 . 5 . ' . b7 8 A | R 8 . 5 ' . 8 . 5 ' 8 . 5 . ' . b7 . A | R 8 . 5 ' . 8 . 5 ' 8 . 5 . ' . b7 . A | R 8 9 5 ' . 8 . 5 ' 8 . 5 . ' . 8 . A | R 8 . 5 ' . 8 . 5 ' 5 . 6 . ' b7 . A 8 |
synthVel    : | 9 6 . 7 ' . 7 . 6 ' 7 . 6 . ' . 7 . 8 | 9 6 . 7 ' . 7 . 6 ' 7 . 6 . ' . 7 . 8 | 9 6 . 7 ' . 7 . 6 ' 7 . 6 . ' . 7 . 8 | 9 6 . 7 ' . 7 . 6 ' 7 . 6 . ' . 7 7 8 | 9 6 . 7 ' . 7 . 6 ' 7 . 6 . ' . 7 . 8 | 9 6 . 7 ' . 7 . 6 ' 7 . 6 . ' . 7 . 8 | 9 6 7 7 ' . 7 . 6 ' 7 . 6 . ' . 8 . 9 | 9 6 . 7 ' . 8 . 6 ' 7 . 6 . ' 8 . 8 9 |```
Chorus lifts over verse8 with an octave on the second 16th, a denser four-note opening and higher velocities; bar 3 turns beat 3 to a fifth and the flat seventh to a sixth (2 steps), bar 4 adds an octave before the approach (1 step), bar 7 adds a ninth on the 'e' of 1 and lifts the flat seventh to the octave (2 steps), and bar 8 adds a fifth and sixth on beat 3, then b7-A-8 across beat 4.

## 2. afrobeats

```pattern
style: afrobeats
card: African/Synth/afrobeats
genre: African
subgenre: afrobeats
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 52..88
synth[mono] : | R . . 5 ' . 8 . . ' R . . 5 ' . 3 . . |
synthVel    : | 7 . . 5 ' . 6 . . ' 7 . . 5 ' . 5 . . |
```
A plucked marimba or synth-marimba hook: root, a fifth on the 'a' of 1, an octave on the 'e' of 2, root on beat 3, a fifth on the 'a' of 3 and a third on the 'e' of 4. Six notes and a lot of air.

```pattern
style: afrobeats
card: African/Synth/afrobeats
genre: African
subgenre: afrobeats
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 52..88
synth[mono] : | R . . b7 ' . 8 . . ' R . . 8 ' . 3 . . |
synthVel    : | 7 . . 5 ' . 6 . . ' 7 . . 6 ' . 5 . . |
```
Varies verseCell1 in 2 steps: the first fifth drops to the flat seventh and the second rises to the octave, so the hook opens up in the second half.

```pattern
style: afrobeats
card: African/Synth/afrobeats
genre: African
subgenre: afrobeats
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 52..88
synth[mono] : | R . . 5 ' . 8 . . ' 5 . 6 . ' b7 . A . |
synthVel    : | 7 . . 5 ' . 6 . . ' 6 . 6 . ' 6 . 7 . |
```
Keeps the hook in beats 1 and 2, then turns fifth, sixth, flat seventh and a chromatic approach in beats 3 and 4.

## 3. highlife

```pattern
style: highlife
card: African/Synth/highlife
genre: African
subgenre: highlife
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 48..88
synth[triad] : | R+3+5 ~ . . ' R+3+5 ~ . . ' R+3+5 ~ . . ' R+3+5 ~ . . |
synthVel     : | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . . |
```
A synth-brass or bell patch playing quarter-note triads, the horn-section stab of dance-band highlife. The short decay leaves the guitar arpeggio audible between stabs.

```pattern
style: highlife
card: African/Synth/highlife
genre: African
subgenre: highlife
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 48..88
synth[triad] : | R+3+5 ~ . . ' R+3+5 ~ . . ' 3+5+8 ~ . . ' R+3+5 ~ . 3+5+9 |
synthVel     : | 7 . . . ' 6 . . . ' 6 . . . ' 6 . . 6 |
```
Varies verseCell1 in 2 steps: beat 3 opens to a first inversion and a soft add9 stab lands on the 'a' of 4.

```pattern
style: highlife
card: African/Synth/highlife
genre: African
subgenre: highlife
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 48..88
synth[triad] : | R+3+5 ~ . . ' R+3+5 ~ . . ' R+3+5 ~ R+4+5 ~ ' 3+5+8 ~ R+3+5 ~ |
synthVel     : | 7 . . . ' 6 . . . ' 7 . 6 . ' 7 . 7 . |
```
Keeps the quarter stabs in beats 1 and 2, then doubles the stabs on beats 3 and 4 with a sus4 and a first inversion, pushing into the next section.

## 4. juju

```pattern
style: juju
card: African/Synth/juju
genre: African
subgenre: juju
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 48..86
synth[mono] : | R . 5 . ' 3 . 5 . ' R . 5 . ' 3 . 5 . |
synthVel    : | 5 . 4 . ' 4 . 4 . ' 5 . 4 . ' 4 . 4 . |
```
A thin synth line doubling one strand of the juju guitar interlock: root, fifth, third, fifth in 8ths, one note at a time, low level. It shadows the guitars, it does not lead.

```pattern
style: juju
card: African/Synth/juju
genre: African
subgenre: juju
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 48..86
synth[mono] : | R . 5 . ' 3 . 8 . ' R . 5 . ' 3 . 6 . |
synthVel    : | 5 . 4 . ' 4 . 5 . ' 5 . 4 . ' 4 . 5 . |
```
Varies verseCell1 in 2 steps: the second fifth rises to the octave and the last fifth becomes a sixth.

```pattern
style: juju
card: African/Synth/juju
genre: African
subgenre: juju
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 48..86
synth[mono] : | R . 5 . ' 3 . 5 . ' 4 . 5 . ' b7 . A . |
synthVel    : | 5 . 4 . ' 4 . 4 . ' 5 . 4 . ' 5 . 5 . |
```
Keeps the shadow line in beats 1 and 2, then walks fourth, fifth, flat seventh and a chromatic approach in beats 3 and 4.

## 5. soukous

```pattern
style: soukous
card: African/Synth/soukous
genre: African
subgenre: soukous
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-138
register: MIDI 52..90
synth[triad] : | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . |
synthVel     : | . . 6 . ' . . 5 . ' . . 6 . ' . . 5 . |
```
Synth-brass or string stabs on every offbeat, high and clipped. The sebene guitars own the 16ths; the synth owns the offbeat answer.

```pattern
style: soukous
card: African/Synth/soukous
genre: African
subgenre: soukous
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-138
register: MIDI 52..90
synth[triad] : | . . R+3+5 . ' . . 3+5+8 . ' . . R+3+5 . ' . . R+4+5 . |
synthVel     : | . . 6 . ' . . 6 . ' . . 6 . ' . . 5 . |
```
Varies verseCell1 in 2 steps: the second stab opens to a first inversion and the last becomes a sus4.

```pattern
style: soukous
card: African/Synth/soukous
genre: African
subgenre: soukous
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-138
register: MIDI 52..90
synth[triad] : | . . R+3+5 . ' . . R+3+5 . ' R+3+5 . R+3+5 . ' 3+5+8 . R+4+5 . |
synthVel     : | . . 6 . ' . . 5 . ' 7 . 6 . ' 7 . 6 . |
```
Keeps the offbeat stabs in beats 1 and 2, then moves onto the beat in beats 3 and 4 with a first inversion and a sus4.

## 6. mbalax

```pattern
style: mbalax
card: African/Synth/mbalax
genre: African
subgenre: mbalax
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 48..86
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
A soft synth pad on the half bars with a short swell, no attack. It fills the harmony the organ would play without adding rhythm; the sabar and bass own the syncopation.

```pattern
style: mbalax
card: African/Synth/mbalax
genre: African
subgenre: mbalax
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 48..86
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' ~ ~ ~ 3+5+9 |
synthVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . 6 |
```
Varies verseCell1 in 2 steps: beat 3 opens to a first inversion and an add9 stab lands on the 'a' of 4, a small colour change without rhythm.

```pattern
style: mbalax
card: African/Synth/mbalax
genre: African
subgenre: mbalax
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
register: MIDI 48..86
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ R+4+5 ~ ' 3+5+8 ~ R+3+5 ~ |
synthVel     : | 6 . . . ' . . . . ' 7 . 6 . ' 7 . 7 . |
```
Holds the pad through beats 1 and 2, then doubles the stabs on beats 3 and 4 with a sus4 and a first inversion.

## 7. amapiano

```pattern
style: amapiano
card: African/Synth/amapiano
genre: African
subgenre: amapiano
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
register: MIDI 43..88
synth[mono] : | R . . 5 ' . . 8 . ' R . . 5 ' . b7 . . |
synthVel    : | 7 . . 5 ' . . 6 . ' 7 . . 5 ' . 6 . . |
```
A plucked synth hook above the log drum: root, a fifth on the 'a' of 1, an octave on the '&' of 2, root on beat 3, a fifth on the 'a' of 3 and a flat seventh on the 'e' of 4. Six notes, wide gaps, no chord.

```pattern
style: amapiano
card: African/Synth/amapiano
genre: African
subgenre: amapiano
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
register: MIDI 43..88
synth[mono] : | R . . 3 ' . . 8 . ' R . . 5 ' . b7 . . |
synthVel    : | 7 . . 5 ' . . 6 . ' 7 . . 5 ' . 6 . . |
```
Varies verseCell1 in 1 step: the first fifth becomes a third, brightening the top of the hook.

```pattern
style: amapiano
card: African/Synth/amapiano
genre: African
subgenre: amapiano
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
register: MIDI 43..88
synth[mono] : | R . . 5 ' . . 8 . ' 5 . b7 . ' A . . . |
synthVel    : | 7 . . 5 ' . . 6 . ' 6 . 6 . ' 6 . . . |
```
Keeps the hook in beats 1 and 2, then moves fifth, flat seventh and a chromatic approach in beats 3 and 4, the small slide into the next chord.

## 8. ethio-jazz

```pattern
style: ethio-jazz
card: African/Synth/ethio-jazz
genre: African
subgenre: ethio-jazz
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 84-112
register: MIDI 48..90
synth[cluster] : | R+5+9 ~ ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ~ ~ |
synthVel       : | 5 . . . . . ' 5 . . . . . |
```
A sustained quartal pad, the organ or string bed of ethio-jazz: one cluster on each dotted-quarter beat, held through the group, no rhythmic attack. It states the mode and leaves the melody to the horns.

```pattern
style: ethio-jazz
card: African/Synth/ethio-jazz
genre: African
subgenre: ethio-jazz
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 84-112
register: MIDI 48..90
synth[cluster] : | R+5+8 ~ ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ~ ~ |
synthVel       : | 5 . . . . . ' 6 . . . . . |
```
Varies verseCell1 in 2 steps: the first cluster becomes a sus voicing and the second widens to four notes, a harmonic lift in the second group.

```pattern
style: ethio-jazz
card: African/Synth/ethio-jazz
genre: African
subgenre: ethio-jazz
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 84-112
register: MIDI 48..90
synth[cluster] : | R+5+9 ~ ~ ~ ~ ~ ' R+5+8 ~ R+3+5+9 ~ R+5+9 ~ |
synthVel       : | 5 . . . . . ' 6 . 5 . 6 . |
```
Holds the first group, then breaks the pad into three short clusters in the second group, a lift into the next section without a rhythm.

## 9. gnawa

```pattern
style: gnawa
card: African/Synth/gnawa
genre: African
subgenre: gnawa
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 92-128
register: MIDI 45..84
synth[mono] : | R ~ ~ ~ 5 . ' R ~ ~ ~ b7 . |
synthVel    : | 6 . . . 5 . ' 6 . . . 5 . |
```
A drone and a modal riff: a long root on the One, a fifth at the end of the first group, then the root and flat seventh in the second. It stands in for the guembri's low ostinato at the top of the texture.

```pattern
style: gnawa
card: African/Synth/gnawa
genre: African
subgenre: gnawa
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 92-128
register: MIDI 45..84
synth[mono] : | R ~ ~ ~ 4 . ' R ~ ~ ~ 6 . |
synthVel    : | 6 . . . 5 . ' 6 . . . 5 . |
```
Varies verseCell1 in 2 steps: the first fifth drops to a fourth and the second becomes a sixth, the small modal turn that keeps a long cycle alive.

```pattern
style: gnawa
card: African/Synth/gnawa
genre: African
subgenre: gnawa
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 92-128
register: MIDI 45..84
synth[mono] : | R ~ ~ ~ 5 . ' 4 . 5 . A . |
synthVel    : | 6 . . . 5 . ' 5 . 5 . 6 . |
```
Keeps the drone through the first group, then turns in the second with a fourth, fifth and chromatic approach before the cycle repeats.
