# Ballad-Songwriter / Guitar: Pattern Figures

Structure-only idiomatic guitar figures for all six Ballad-Songwriter styles. The piano-ballad, acoustic-ballad, folk and chamber-pop blocks are 4/4 on the 16th grid with 4+4+4+4 grouping; ballad-6-8 uses 12 steps as 6+6 and waltz-3-4 uses 12 steps as 4+4+4. Each block has one `guitar[...]` lane and one `guitarVel` lane. Every held note uses `~`, groups are separated by `'` and bars by `|`.

## 1. piano-ballad

```pattern
style: piano-ballad
card: Ballad-Songwriter/Guitar/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
register: MIDI 45..72
guitar[mono]    : | R ~ ~ ~ ' 5 ~ ~ ~ ' 8 ~ ~ ~ ' 5 ~ 3 ~ |
guitarVel       : | 5 . . . ' 3 . . . ' 3 . . . ' 3 . 2 . |
```
Half-note fingerpicking under the piano: root on beat 1, fifth on beat 2, octave on beat 3, then fifth and third inside beat 4. The thumb takes beats 1 and 3, the fingers answer, and nothing is strummed.

```pattern
style: piano-ballad
card: Ballad-Songwriter/Guitar/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
register: MIDI 45..72
guitar[mono]    : | R ~ ~ ~ ' 5 ~ ~ ~ ' 8 ~ ~ ~ ' 5 ~ 9 ~ |
guitarVel       : | 5 . . . ' 3 . . . ' 3 . . . ' 3 . 2 . |
```
Varies verseCell1 in 1 step: the 'and' of 4 climbs from the third to the ninth, so the bar points up into the next chord instead of closing down.

```pattern
style: piano-ballad
card: Ballad-Songwriter/Guitar/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
register: MIDI 45..72
guitar[mono]    : | R ~ ~ ~ ' 5 ~ ~ ~ ' 8 ~ 9 ~ ' 3 ~ 5 ~ |
guitarVel       : | 5 . . . ' 3 . . . ' 4 . 3 . ' 3 . 3 . |
```
Beats 1 and 2 keep the half-note shape; beat 3 moves to the octave and the 'and' of 3 to the ninth, then beat 4 walks third and fifth into the new section.

```pattern
style: piano-ballad
card: Ballad-Songwriter/Guitar/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
progression: | Am | F | C | G | Am | F | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..72
guitar[mono]    : | R ~ ~ ~ ' 5 ~ ~ ~ ' 8 ~ ~ ~ ' 5 ~ 3 ~ | R ~ ~ ~ ' 5 ~ ~ ~ ' 8 ~ ~ ~ ' 5 ~ 3 ~ | R ~ ~ ~ ' 5 ~ ~ ~ ' 8 ~ 9 ~ ' 5 ~ 3 ~ | R ~ ~ ~ ' 5 ~ ~ ~ ' 8 ~ ~ ~ ' 5 ~ 2 3 | R ~ ~ ~ ' 5 ~ ~ ~ ' 8 ~ ~ ~ ' 5 ~ 3 ~ | R ~ ~ ~ ' 5 ~ ~ ~ ' 8 ~ ~ ~ ' 5 ~ 3 ~ | R ~ ~ ~ ' 5 ~ ~ ~ ' 8 ~ ~ ~ ' 5 ~ b7 ~ | R ~ ~ ~ ' 5 ~ ~ ~ ' 8 ~ 9 ~ ' 3 ~ 2 5 |
guitarVel       : | 5 . . . ' 3 . . . ' 3 . . . ' 3 . 2 . | 5 . . . ' 3 . . . ' 3 . . . ' 3 . 2 . | 5 . . . ' 3 . . . ' 3 . 3 . ' 3 . 2 . | 5 . . . ' 3 . . . ' 3 . . . ' 3 . 2 3 | 5 . . . ' 3 . . . ' 3 . . . ' 3 . 2 . | 5 . . . ' 3 . . . ' 3 . . . ' 3 . 2 . | 5 . . . ' 3 . . . ' 3 . . . ' 3 . 2 . | 5 . . . ' 3 . . . ' 3 . 3 . ' 3 . 3 3 |
```
Bars 1, 2, 5 and 6 are the anchor. Bar 3 lifts the 'and' of 3 to the ninth (1 step). Bar 4 turns down to the second on the 'and' of 4 and back to the third on the 'a' of 4 (2 steps). Bar 7 colours the 'and' of 4 with the flat seventh of the minor-7 chord (1 step). Bar 8 repeats the ninth on the 'and' of 3, then answers third on beat 4, second on the 'and' of 4 and fifth on the 'a' of 4 (4 steps), a bigger lift than bar 4.

```pattern
style: piano-ballad
card: Ballad-Songwriter/Guitar/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
progression: | C | G | Am | F | C | G | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..79
guitar[mono]    : | R ~ 3 ~ ' 5 ~ 8 ~ ' 5 ~ 3 ~ ' 5 ~ 8 ~ | R ~ 3 ~ ' 5 ~ 8 ~ ' 5 ~ 3 ~ ' 5 ~ 8 ~ | R ~ 3 ~ ' 5 ~ 9 ~ ' 5 ~ 3 ~ ' 5 ~ 8 ~ | R ~ 3 ~ ' 5 ~ 8 ~ ' 5 ~ 3 ~ ' 5 ~ 9 8 | R ~ 3 ~ ' 5 ~ 8 ~ ' 5 ~ 3 ~ ' 5 ~ 8 ~ | R ~ 3 ~ ' 5 ~ 8 ~ ' 5 ~ 3 ~ ' 5 ~ 8 ~ | R ~ 3 ~ ' 5 ~ 8 ~ ' 5 ~ b7 ~ ' 5 ~ 8 ~ | R ~ 3 ~ ' 5 ~ 8 ~ ' 8 ~ 9 ~ ' 5 ~ 3 ~ |
guitarVel       : | 6 . 5 . ' 5 . 5 . ' 4 . 4 . ' 4 . 5 . | 6 . 5 . ' 5 . 5 . ' 4 . 4 . ' 4 . 5 . | 6 . 5 . ' 5 . 5 . ' 4 . 4 . ' 4 . 5 . | 6 . 5 . ' 5 . 5 . ' 4 . 4 . ' 4 . 5 4 | 6 . 5 . ' 5 . 5 . ' 4 . 4 . ' 4 . 5 . | 6 . 5 . ' 5 . 5 . ' 4 . 4 . ' 4 . 5 . | 6 . 5 . ' 5 . 5 . ' 4 . 4 . ' 4 . 5 . | 6 . 5 . ' 5 . 5 . ' 5 . 5 . ' 4 . 4 . |
```
The chorus doubles the figure into 8ths an octave higher and lifts every velocity, so the guitar still never strums. Bars 1, 2, 5 and 6 are the anchor. Bar 3 moves the 'and' of 2 to the ninth (step 7, 1 step). Bar 4 closes on the ninth and the octave across the 'and' and 'a' of 4 (2 steps). Bar 7 puts the flat seventh of the minor-7 chord on the 'and' of 3 (step 11, 1 step). Bar 8 jumps to the octave on beat 3, the ninth on the 'and' of 3, then falls back to the fifth on beat 4 and the third on the 'and' of 4 (3 steps), a longer lift than bar 4.

## 2. acoustic-ballad

```pattern
style: acoustic-ballad
card: Ballad-Songwriter/Guitar/acoustic-ballad
genre: Ballad-Songwriter
subgenre: acoustic-ballad
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-84
register: MIDI 48..76
guitar[mono]    : | R ~ 3 ~ ' 5 ~ 3 ~ ' R ~ 3 ~ ' 5 ~ 8 ~ |
guitarVel       : | 5 . 4 . ' 5 . 4 . ' 5 . 4 . ' 5 . 5 . |
```
Alternating-bass fingerpicking: the thumb takes root, fifth, root and fifth on the four beats while the fingers add the third between the bass notes and the octave on the 'a' of 4. The top finger note is the melody of the accompaniment.

```pattern
style: acoustic-ballad
card: Ballad-Songwriter/Guitar/acoustic-ballad
genre: Ballad-Songwriter
subgenre: acoustic-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-84
register: MIDI 48..76
guitar[mono]    : | R ~ 3 ~ ' 5 ~ 3 ~ ' R ~ 3 ~ ' 5 ~ 9 ~ |
guitarVel       : | 5 . 4 . ' 5 . 4 . ' 5 . 4 . ' 5 . 5 . |
```
Varies verseCell1 in 1 step: the 'and' of 4 rises from the octave to the ninth, the only colour note in the verse.

```pattern
style: acoustic-ballad
card: Ballad-Songwriter/Guitar/acoustic-ballad
genre: Ballad-Songwriter
subgenre: acoustic-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-84
register: MIDI 48..76
guitar[mono]    : | R ~ 3 ~ ' 5 ~ 3 ~ ' 5 ~ 8 ~ ' 9 ~ 5 ~ |
guitarVel       : | 5 . 4 . ' 5 . 4 . ' 5 . 5 . ' 4 . 5 . |
```
Beats 1 and 2 keep the Travis thumb; beat 3 moves the thumb to the fifth and the fingers climb to the octave, then the ninth and fifth walk into the new section.

## 3. ballad-6-8

```pattern
style: ballad-6-8
card: Ballad-Songwriter/Guitar/ballad-6-8
genre: Ballad-Songwriter
subgenre: ballad-6-8
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 60-80
register: MIDI 45..74
guitar[mono]    : | R ~ 3 ~ 5 ~ ' 8 ~ 3 ~ 5 ~ |
guitarVel       : | 5 . 4 . 5 . ' 5 . 4 . 5 . |
```
6/8 fingerpick in two groups of three 8ths: root, third, fifth in the first group and octave, third, fifth in the second. The thumb plays one bass note at the start of each 3+3 group.

```pattern
style: ballad-6-8
card: Ballad-Songwriter/Guitar/ballad-6-8
genre: Ballad-Songwriter
subgenre: ballad-6-8
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 60-80
register: MIDI 45..74
guitar[mono]    : | R ~ 3 ~ 5 ~ ' 8 ~ 3 ~ 9 ~ |
guitarVel       : | 5 . 4 . 5 . ' 5 . 4 . 5 . |
```
Varies verseCell1 in 1 step: the sixth 8th becomes the ninth, so the second group arches higher over the bar.

```pattern
style: ballad-6-8
card: Ballad-Songwriter/Guitar/ballad-6-8
genre: Ballad-Songwriter
subgenre: ballad-6-8
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 60-80
register: MIDI 45..74
guitar[mono]    : | R ~ 3 ~ 5 ~ ' 3 ~ 5 ~ 8 ~ |
guitarVel       : | 5 . 4 . 5 . ' 4 . 5 . 6 . |
```
The first group keeps the root-third-fifth roll; the second group turns third, fifth, octave and holds the octave into the next section.

## 4. waltz-3-4

```pattern
style: waltz-3-4
card: Ballad-Songwriter/Guitar/waltz-3-4
genre: Ballad-Songwriter
subgenre: waltz-3-4
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 72-90
register: MIDI 50..74
guitar[triad]    : | R+3+5 ~ ~ ~ ' 3+5+R ~ ~ ~ ' 5+R+3 ~ ~ ~ |
guitarVel        : | 6 . . . ' 4 . . . ' 4 . . . |
```
Waltz comp: a three-note chord with the root in the bass on beat 1, held through the bar, then two lighter inversions on beats 2 and 3, damped almost at once. One chord per bar.

```pattern
style: waltz-3-4
card: Ballad-Songwriter/Guitar/waltz-3-4
genre: Ballad-Songwriter
subgenre: waltz-3-4
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 72-90
register: MIDI 50..74
guitar[triad]    : | R+3+5 ~ ~ ~ ' 3+5+R ~ ~ ~ ' R+3+9 ~ ~ ~ |
guitarVel        : | 6 . . . ' 4 . . . ' 4 . . . |
```
Varies verseCell1 in 1 step: the beat-3 answer lifts to a root, third and ninth voicing, the first colour of the verse.

```pattern
style: waltz-3-4
card: Ballad-Songwriter/Guitar/waltz-3-4
genre: Ballad-Songwriter
subgenre: waltz-3-4
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 72-90
register: MIDI 50..74
guitar[triad]    : | R+3+5 ~ ~ ~ ' R+3+9 ~ ~ ~ ' 3+5+8 ~ ~ ~ |
guitarVel        : | 6 . . . ' 4 . . . ' 5 . . . |
```
Beat 1 keeps the root chord; beat 2 lifts to a root, third and ninth voicing and beat 3 turns to a first inversion with the third in the bass, so the bar walks up into the next section.

## 5. folk-singer-songwriter

```pattern
style: folk-singer-songwriter
card: Ballad-Songwriter/Guitar/folk-singer-songwriter
genre: Ballad-Songwriter
subgenre: folk-singer-songwriter
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-90
register: MIDI 48..76
guitar[shell]    : | R+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+3+5 ~ ~ ~ |
guitarVel        : | 6 . . . ' 4 . . . ' 6 . . . ' 4 . . . |
```
Boom-chuck: a root-and-fifth boom on beats 1 and 3 and a three-note chuck on beats 2 and 4, the chuck damped immediately. The bass strings carry the boom, the treble strings the chuck.

```pattern
style: folk-singer-songwriter
card: Ballad-Songwriter/Guitar/folk-singer-songwriter
genre: Ballad-Songwriter
subgenre: folk-singer-songwriter
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-90
register: MIDI 48..76
guitar[shell]    : | R+5 ~ ~ ~ ' 3+5+R ~ ~ ~ ' R+5 ~ ~ ~ ' R+3+5 ~ ~ ~ |
guitarVel        : | 6 . . . ' 4 . . . ' 6 . . . ' 4 . . . |
```
Varies verseCell1 in 1 step: the beat-2 chuck inverts so the third sits in the bass, smoothing the move to the next chord.

```pattern
style: folk-singer-songwriter
card: Ballad-Songwriter/Guitar/folk-singer-songwriter
genre: Ballad-Songwriter
subgenre: folk-singer-songwriter
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-90
register: MIDI 48..76
guitar[shell]    : | R+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+5 ~ R+3+5 ~ ' 3+5+8 ~ ~ ~ |
guitarVel        : | 6 . . . ' 4 . . . ' 6 . 4 . ' 4 . . . |
```
Beats 1 and 2 keep the boom-chuck; beat 3 keeps the boom and the 'and' of 3 adds a chuck, then beat 4 replaces the chuck with an add9 shape and lets it ring across the section join.

## 6. chamber-pop

```pattern
style: chamber-pop
card: Ballad-Songwriter/Guitar/chamber-pop
genre: Ballad-Songwriter
subgenre: chamber-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 65-88
register: MIDI 50..78
guitar[mono]    : | R ~ ~ . ' 3 ~ 5 ~ ' 8 ~ ~ . ' 6 ~ 5 ~ |
guitarVel       : | 4 . . . ' 4 . 4 . ' 5 . . . ' 4 . 4 . |
```
A written single-line figure inside the chord: root on beat 1, third on beat 2, fifth on the 'and' of 2, octave on beat 3, then sixth and fifth across beat 4, with rests where the vocal phrase begins.

```pattern
style: chamber-pop
card: Ballad-Songwriter/Guitar/chamber-pop
genre: Ballad-Songwriter
subgenre: chamber-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 65-88
register: MIDI 50..78
guitar[mono]    : | R ~ ~ . ' 3 ~ 5 ~ ' 8 ~ ~ . ' 4 ~ 5 ~ |
guitarVel       : | 4 . . . ' 4 . 4 . ' 5 . . . ' 4 . 4 . |
```
Varies verseCell1 in 1 step: the sixth on beat 4 becomes the fourth, a softer turn inside the chord.

```pattern
style: chamber-pop
card: Ballad-Songwriter/Guitar/chamber-pop
genre: Ballad-Songwriter
subgenre: chamber-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 65-88
register: MIDI 50..78
guitar[mono]    : | R ~ ~ . ' 3 ~ 5 ~ ' 8 ~ 9 ~ ' 5 ~ R ~ |
guitarVel       : | 4 . . . ' 4 . 4 . ' 5 . 4 . ' 4 . 4 . |
```
Beats 1 and 2 keep the written cell; the 'and' of 3 rises to the ninth, beat 4 falls to the fifth and closes on the tonic, handing the line back to the strings.
