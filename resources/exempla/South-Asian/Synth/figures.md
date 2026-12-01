# South-Asian / Synth: Pattern Figures

Structure-only idiomatic synth figures for all six South-Asian styles. Synth here is the modern colour layer: a tumbi-like pluck, a film string pad, a qawwali drone pad or a desi loop. The traditional frame is acoustic; each card states where the synth is an addition and where it is the production. Real timing and velocity feel come from recorded performances (see `_datasets/`).

## 1. bhangra

```pattern
style: bhangra
card: South-Asian/Synth/bhangra
genre: South-Asian
subgenre: bhangra
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 142-165
register: MIDI 40..88
synth[mono] : | R . R . ' . . 5 . ' R . R . ' . 5 8 . |
synthVel    : | 7 . 6 . ' . . 6 . ' 7 . 6 . ' . 6 7 . |
```
Tumbi-like pluck line: a repeated root on the offbeats with a fifth and an octave at the bar end. The synth stands in for the tumbi, so the line is one note at a time and short.

```pattern
style: bhangra
card: South-Asian/Synth/bhangra
genre: South-Asian
subgenre: bhangra
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 142-165
register: MIDI 40..88
synth[mono] : | R . R . ' . . 5 . ' R . 8 . ' . 5 . 5 |
synthVel    : | 7 . 6 . ' . . 6 . ' 7 . 7 . ' . 6 . 6 |
```
Varies verseCell1 in 2 steps: the octave moves to the 'and' of 3 and the phrase closes on the fifth instead of the octave.

```pattern
style: bhangra
card: South-Asian/Synth/bhangra
genre: South-Asian
subgenre: bhangra
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 142-165
register: MIDI 40..88
synth[mono] : | R . R . ' . . 5 . ' 4 . b3 . ' . 2 R . |
synthVel    : | 7 . 6 . ' . . 6 . ' 6 . 5 . ' . 5 6 . |
```
Holds the pluck through beats 1 and 2, then descends 4-b3-2-R across beats 3 and 4, the tumbi fill into the chorus.

```pattern
style: bhangra
card: South-Asian/Synth/bhangra
genre: South-Asian
subgenre: bhangra
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-162
progression: | Dm | Dm | Bb | C | Dm | Dm | Gm | A7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..88
synth[mono]: R . R . ' . . 5 . ' R . R . ' . 5 8 . | R . R . ' . . 5 . ' R . R . ' . 5 8 . | R . R . ' . . 5 . ' R . 8 . ' . 5 . 5 | R . R . ' . . 5 . ' R . R . ' . 5 6 8 | R . R . ' . . 5 . ' R . R . ' . 5 8 . | R . R . ' . . 5 . ' R . R . ' . 5 8 . | R . R . ' . . 5 . ' R . 8 . ' . 5 . 5 | R . R . ' . . 5 . ' 4 . 3 . ' 2 R 3 R |
synthVel    : | 7 . 6 . ' . . 6 . ' 7 . 6 . ' . 6 7 . | 7 . 6 . ' . . 6 . ' 7 . 6 . ' . 6 7 . | 7 . 6 . ' . . 6 . ' 7 . 7 . ' . 6 . 6 | 7 . 6 . ' . . 6 . ' 7 . 6 . ' . 6 6 7 | 7 . 6 . ' . . 6 . ' 7 . 6 . ' . 6 7 . | 7 . 6 . ' . . 6 . ' 7 . 6 . ' . 6 7 . | 7 . 6 . ' . . 6 . ' 7 . 7 . ' . 6 . 6 | 7 . 6 . ' . . 6 . ' 6 . 5 . ' 5 6 5 6 |```
Bars 1, 2, 5 and 6 anchor the tumbi pluck; bar 3 moves the octave earlier and closes on the fifth (3 steps); bar 4 runs 5-6-8 in the last group; bar 7 repeats the bar-3 move (2 steps); bar 8 descends through 4-b3-2-R across beats 3 and 4.

```pattern
style: bhangra
card: South-Asian/Synth/bhangra
genre: South-Asian
subgenre: bhangra
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-162
progression: | Bb | C | Dm | Dm | Bb | C | A7 | Dm |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..88
synth[mono] : | R . R R ' . 5 . 5 ' R . R R ' . 5 8 8 | R . R R ' . 5 . 5 ' R . R R ' . 5 8 8 | R . R R ' . 5 . 8 ' R . R R ' 8 5 8 8 | R . R R ' . 5 . 5 ' R . R R ' 5 6 8 8 | R . R R ' . 5 . 5 ' R . R R ' . 5 8 8 | R . R R ' . 5 . 5 ' R . R R ' . 5 8 8 | R . R R ' . 5 . 5 ' R . 8 R ' . 5 . 5 | R . R R ' . 5 . 5 ' 4 . b3 . ' 2 R b3 8 |
synthVel    : | 8 . 7 6 ' . 6 . 6 ' 8 . 7 6 ' . 6 7 7 | 8 . 7 6 ' . 6 . 6 ' 8 . 7 6 ' . 6 7 7 | 8 . 7 6 ' . 6 . 7 ' 8 . 7 6 ' 7 6 7 7 | 8 . 7 6 ' . 6 . 6 ' 8 . 7 6 ' 7 6 7 7 | 8 . 7 6 ' . 6 . 6 ' 8 . 7 6 ' . 6 7 7 | 8 . 7 6 ' . 6 . 6 ' 8 . 7 6 ' . 6 7 7 | 8 . 7 6 ' . 6 . 6 ' 8 . 7 6 ' . 6 . 6 | 8 . 7 6 ' . 6 . 6 ' 7 . 6 . ' 6 7 6 7 |```
Chorus8 lifts over verse8 with a denser pluck, a higher register and louder velocities; bar 3 adds an octave on the 'a' of 2 and an octave pickup on the last beat (2 steps); bar 4 runs 5-6-8 in the last group; bar 7 moves the octave to the 'a' of 3 and closes on the fifth (2 steps); bar 8 descends and lands on the octave.

## 2. bollywood-pop

```pattern
style: bollywood-pop
card: South-Asian/Synth/bollywood-pop
genre: South-Asian
subgenre: bollywood-pop
part: verseCell1
same_as: Pop/Synth/modern-pop
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-122
register: MIDI 52..88
synth[triad] : | . . R+3+5 ~ ' . . R+3+5 ~ ' . . R+3+5 ~ ' . . R+3+5 ~ |
synthVel     : | . . 6 . ' . . 6 . ' . . 6 . ' . . 6 . |```
Film string-pad pulse: soft triad attacks on the 'and' of each beat, held through the next beat. The pad sits above the vocal and never comps the dholak accents. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: bollywood-pop
card: South-Asian/Synth/bollywood-pop
genre: South-Asian
subgenre: bollywood-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-122
register: MIDI 52..88
synth[triad] : | . . R+3+5 ~ ' . . R+3+5 ~ ' . . 3+5+9 ~ ' . . R+3+5 ~ |
synthVel     : | . . 6 . ' . . 6 . ' . . 7 . ' . . 6 . |
```
Varies verseCell1 in 1 step: the third pulse opens to an add9 voicing, a small colour lift.

```pattern
style: bollywood-pop
card: South-Asian/Synth/bollywood-pop
genre: South-Asian
subgenre: bollywood-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-122
register: MIDI 52..88
synth[triad] : | . . R+3+5 ~ ' . . R+3+5 ~ ' 3+5+8 ~ . . ' . . R+3+5 ~ |
synthVel     : | . . 6 . ' . . 6 . ' 7 . . . ' . . 6 . |
```
Holds the pulse through beats 1 and 2, then turns with a first-inversion triad on beat 3 before the final pulse.

## 3. filmi-classic

```pattern
style: filmi-classic
card: South-Asian/Synth/filmi-classic
genre: South-Asian
subgenre: filmi-classic
part: verseCell1
same_as: Cinematic/Synth/emotional-piano
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 48..84
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
synthVel     : | 4 . . . ' . . . . ' . . . . ' . . . . |```
Early analog string pad: one soft sustained triad per bar, doubling the harmonium or the string section. In this era the synth is a colour, not a core voice; the harmonium and strings lead. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: filmi-classic
card: South-Asian/Synth/filmi-classic
genre: South-Asian
subgenre: filmi-classic
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 48..84
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel     : | 4 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies verseCell1 in 1 step: a first inversion on beat 3 gives the pad a gentle lift without changing the harmony.

```pattern
style: filmi-classic
card: South-Asian/Synth/filmi-classic
genre: South-Asian
subgenre: filmi-classic
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 48..84
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' 3+5+8 ~ ~ ~ |
synthVel     : | 4 . . . ' . . . . ' 4 . . . ' 4 . . . |
```
Holds the pad through beats 1 and 2, then re-attacks the inversion on beat 3 and again on beat 4 for the string cadence.

## 4. qawwali

```pattern
style: qawwali
card: South-Asian/Synth/qawwali
genre: South-Asian
subgenre: qawwali
part: verseCell1
same_as: Electronic/Synth/ambient
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-120
register: MIDI 48..79
synth[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
synthVel     : | 3 . . . ' . . . . ' . . . . ' . . . . |```
Modern production pad, not a traditional voice: a very soft open fifth under the harmonium drone. Traditional qawwali has no synth; this layer only thickens the drone in a modern mix. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: qawwali
card: South-Asian/Synth/qawwali
genre: South-Asian
subgenre: qawwali
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-120
register: MIDI 48..79
synth[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel     : | 3 . . . ' . . . . ' 3 . . . ' . . . . |
```
Varies verseCell1 in 1 step: a second soft open fifth at beat 3, following the harmonium's bellows re-attack.

```pattern
style: qawwali
card: South-Asian/Synth/qawwali
genre: South-Asian
subgenre: qawwali
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-120
register: MIDI 48..79
synth[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
synthVel     : | 3 . . . ' . . . . ' 3 . . . ' 3 . . . |
```
Holds the drone through beats 1 and 2, then re-attacks the fifth at beats 3 and 4 as the cycle turns.

## 5. indian-fusion

```pattern
style: indian-fusion
card: South-Asian/Synth/indian-fusion
genre: South-Asian
subgenre: indian-fusion
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-114
register: MIDI 52..88
synth[mono] : | R ~ . . ' . . b3 ~ ' 5 ~ . . ' . 4 b3 . |
synthVel    : | 7 . . . ' . . 6 . ' 6 . . . ' . 5 6 . |
```
Analog lead line: root, flat third and fifth in long notes, with a fourth and flat third turn at the end of the bar. The line answers the theme rather than doubling it.

```pattern
style: indian-fusion
card: South-Asian/Synth/indian-fusion
genre: South-Asian
subgenre: indian-fusion
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-114
register: MIDI 52..88
synth[mono] : | R ~ . . ' . . b3 ~ ' 5 ~ . . ' . 6 5 . |
synthVel    : | 7 . . . ' . . 6 . ' 6 . . . ' . 5 6 . |
```
Varies verseCell1 in 2 steps: the end of the phrase reaches the sixth and settles on the fifth instead of the flat third.

```pattern
style: indian-fusion
card: South-Asian/Synth/indian-fusion
genre: South-Asian
subgenre: indian-fusion
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-114
register: MIDI 52..88
synth[mono] : | R ~ . . ' . . b3 ~ ' 5 ~ . . ' . 2 R ~ |
synthVel    : | 7 . . . ' . . 6 . ' 6 . . . ' . 5 6 . |
```
Holds the theme through beats 1 and 2, then turns through the second degree back to the root across beats 3 and 4.

## 6. desi-hip-hop

```pattern
style: desi-hip-hop
card: South-Asian/Synth/desi-hip-hop
genre: South-Asian
subgenre: desi-hip-hop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 86-94
register: MIDI 48..84
synth[mono] : | R . R . ' R . R . ' 5 . 5 . ' R . R . |
synthVel    : | 6 . 5 . ' 6 . 5 . ' 5 . 5 . ' 6 . 5 . |
```
Dark pluck loop: root on the 8ths, fifth in the second half, one note at a time. The loop is the hook; it leaves the vocal and the dhol sample their space.

```pattern
style: desi-hip-hop
card: South-Asian/Synth/desi-hip-hop
genre: South-Asian
subgenre: desi-hip-hop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 86-94
register: MIDI 48..84
synth[mono] : | R . R . ' R . R . ' 5 . 5 . ' 8 . R 5 |
synthVel    : | 6 . 5 . ' 6 . 5 . ' 5 . 5 . ' 6 . 6 5 |
```
Varies verseCell1 in 3 steps: the octave enters on beat 4 and the loop closes on the fifth, the hook version of the figure.

```pattern
style: desi-hip-hop
card: South-Asian/Synth/desi-hip-hop
genre: South-Asian
subgenre: desi-hip-hop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 86-94
register: MIDI 48..84
synth[mono] : | R . R . ' R . R . ' 5 . b3 . ' . 2 R . |
synthVel    : | 6 . 5 . ' 6 . 5 . ' 5 . 5 . ' . 5 6 . |
```
Holds the loop through beats 1 and 2, then descends 5-b3-2-R across beats 3 and 4, the pre-hook turn.
