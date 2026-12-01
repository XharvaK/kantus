# Soul-RnB / Guitar: Pattern Figures

Structure-only guitar figures for all eight Soul-RnB styles. Lane tokens are chord-relative degrees; the voicing in brackets matches the number of notes in every attack, and every pitched lane has a velocity lane beneath it. The new-jack-swing card is written on a 16th-triplet grid (24 steps); every other card is 4/4 on 16ths. Held chords use ~ for every held step.

```pattern
style: motown
card: Soul-RnB/Guitar/motown
genre: Soul-RnB
subgenre: motown
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 52..76
guitar[mono]  : | . . R . ' . . 5 . ' . . b7 . ' 5 . 9 . |
guitarVel     : | . . 6 . ' . . 6 . ' . . 6 . ' 7 . 6 . |
```
A clean single-note answer that leaves beat 1 and beat 3 open: root on the 'and' of 1, fifth on the 'and' of 2, flat seventh on the 'and' of 3, then a fifth-to-ninth turn in beat 4.

```pattern
style: motown
card: Soul-RnB/Guitar/motown
genre: Soul-RnB
subgenre: motown
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 52..76
guitar[mono]  : | . . R . ' . . 5 . ' . . b7 . ' R . 5 A |
guitarVel     : | . . 6 . ' . . 6 . ' . . 6 . ' 7 . 6 6 |
```
Varies the cell in three steps: moves the fifth to the root on beat 4, moves the ninth to the fifth on the 'and' of 4 and adds the chromatic approach on the 'a' of 4.

```pattern
style: motown
card: Soul-RnB/Guitar/motown
genre: Soul-RnB
subgenre: motown
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 52..76
guitar[mono]  : | . . R . ' . . 5 . ' b7 . 9 . ' 5 . A . |
guitarVel     : | . . 6 . ' . . 6 . ' 6 . 6 . ' 7 . 6 . |
```
The first two beats keep the anchor; the last two beats play the flat seventh on beat 3, the ninth on the 'and' of 3, the fifth on beat 4, the chromatic approach on the 'and' of 4, turning back into the next section.

```pattern
style: motown
card: Soul-RnB/Guitar/motown
genre: Soul-RnB
subgenre: motown
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Cm7 | F7 | Bbmaj7 | Ebmaj7 | Cm7 | F7 | Gm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..76
guitar[mono]: . . R . ' . . 5 . ' . . b7 . ' 5 . 9 . | . . R . ' . . 5 . ' . . b7 . ' 5 . 9 . | . . R . ' . . 5 . ' . . 3 . ' 5 . 7 . | . . R . ' . . 5 . ' . . 7 . ' 3 . 5 . | . . R . ' . . 5 . ' . . b7 . ' 5 . 9 . | . . R . ' . . 5 . ' . . b7 . ' 5 . 9 . | . . R . ' . . 5 . ' . . b3 . ' b7 . 9 . | . . R . ' . . 5 . ' . 9 b7 b7 ' 5 5 9 A |
guitarVel     : | . . 6 . ' . . 6 . ' . . 6 . ' 7 . 6 . | . . 6 . ' . . 6 . ' . . 6 . ' 7 . 6 . | . . 6 . ' . . 6 . ' . . 6 . ' 7 . 6 . | . . 6 . ' . . 6 . ' . . 6 . ' 7 . 6 . | . . 6 . ' . . 6 . ' . . 6 . ' 7 . 6 . | . . 6 . ' . . 6 . ' . . 6 . ' 7 . 6 . | . . 6 . ' . . 6 . ' . . 6 . ' 7 . 6 . | . . 6 . ' . . 6 . ' . 6 6 6 ' 7 6 6 6 |```
Bars 1, 2, 5 and 6 keep the anchor; bar 3 moves the flat seventh to the major third on the 'and' of 3 and moves the ninth to the major seventh on the 'and' of 4; bar 4 moves the fifth to the major third on beat 4 and moves the ninth to the fifth on the 'and' of 4; bar 7 moves the flat seventh to the minor third on the 'and' of 3 and moves the fifth to the flat seventh on beat 4; bar 8 adds the ninth on the 'e' of 3, adds the flat seventh on the 'a' of 3, adds the fifth on the 'e' of 4 and adds the chromatic approach on the 'a' of 4.

```pattern
style: motown
card: Soul-RnB/Guitar/motown
genre: Soul-RnB
subgenre: motown
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Bbmaj7 | Gm7 | Cm7 | F7 | Ebmaj7 | Bb/D | Cm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..76
guitar[mono]: 8 . 5 . ' . 8 . . ' 5 . 3 . ' 9 . 5 . | 8 . 5 . ' . 8 . . ' 5 . 3 . ' 9 . 5 . | 8 . 5 . ' . 8 . . ' 5 . b3 . ' b7 . 5 . | 8 . 5 . ' . 8 . . ' 5 . b7 . ' b7 . 9 . | 8 . 5 . ' . 8 . . ' 5 . 3 . ' 9 . 5 . | 8 . 5 . ' . 8 . . ' 5 . 3 . ' 9 . 5 . | 8 . 5 . ' . 8 . . ' 5 . b3 . ' 5 . 5 . | 8 . 5 . ' . 8 . . ' 5 b7 b7 9 ' 9 5 5 A |
guitarVel: 8 . 7 . ' . 7 . . ' 7 . 7 . ' 8 . 7 . | 8 . 7 . ' . 7 . . ' 7 . 7 . ' 8 . 7 . | 8 . 7 . ' . 7 . . ' 7 . 7 . ' 8 . 7 . | 8 . 7 . ' . 7 . . ' 7 . 7 . ' 8 . 7 . | 8 . 7 . ' . 7 . . ' 7 . 7 . ' 8 . 7 . | 8 . 7 . ' . 7 . . ' 7 . 7 . ' 8 . 7 . | 8 . 7 . ' . 7 . . ' 7 . 7 . ' 8 . 7 . | 8 . 7 . ' . 7 . . ' 7 7 7 7 ' 8 7 7 7 |```
Chorus8 lifts over verse8 with 7 attacks against 5 and brighter velocities; bar 3 moves the flat seventh to the minor third on the 'and' of 3 and moves the ninth to the flat seventh on beat 4; bar 4 moves the ninth to the flat seventh on beat 4 and moves the fifth to the ninth on the 'and' of 4; bar 7 moves the flat seventh to the minor third on the 'and' of 3 and moves the ninth to the fifth on beat 4; bar 8 adds the flat seventh on the 'e' of 3, adds the ninth on the 'a' of 3, adds the fifth on the 'e' of 4 and adds the chromatic approach on the 'a' of 4.

```pattern
style: stax-southern-soul
card: Soul-RnB/Guitar/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 48..72
guitar[shell] : | R+b7 ~ ~ ~ ' . . R+b7 . ' . . . . ' R+b7 ~ ~ ~ |
guitarVel     : | 7 . . . ' . . 6 . ' . . . . ' 7 . . . |
```
A dry two-note shell of root and flat seventh on beat 1, the 'and' of 2 and beat 4, each held for an eighth and separated by silence.

```pattern
style: stax-southern-soul
card: Soul-RnB/Guitar/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 48..72
guitar[shell] : | R+b7 ~ ~ ~ ' . . R+b7 . ' . 5+b7 . . ' R+b7 ~ ~ . |
guitarVel     : | 7 . . . ' . . 6 . ' . 6 . . ' 7 . . . |
```
Varies the cell in two steps: adds the fifth and flat seventh on the 'e' of 3 and drops a held note on the 'a' of 4.

```pattern
style: stax-southern-soul
card: Soul-RnB/Guitar/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 48..72
guitar[shell] : | R+b7 ~ ~ ~ ' . . R+b7 . ' 5+b7 . 9+5 . ' b7+5 . A+5 . |
guitarVel     : | 7 . . . ' . . 6 . ' 6 . 6 . ' 7 . 6 . |
```
The first two beats keep the anchor; the last two beats play the fifth and flat seventh on beat 3, the ninth and fifth on the 'and' of 3, the flat seventh and fifth on beat 4, the chromatic approach and fifth on the 'and' of 4, turning back into the next section.

```pattern
style: philly-soul
card: Soul-RnB/Guitar/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 55..79
guitar[cluster]: | R+b7+9 ~ ~ ~ ' . . . . ' R+b7+9 ~ ~ ~ ' . . . . |
guitarVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
A wide seventh-and-ninth chord on beat 1 and beat 3, each left to ring for two beats while the top voice waits for the vocal.

```pattern
style: philly-soul
card: Soul-RnB/Guitar/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 55..79
guitar[cluster]: | R+b7+9 ~ ~ ~ ' . . . . ' R+b7+9 ~ ~ ~ ' . . 5+9+11 . |
guitarVel     : | 6 . . . ' . . . . ' 5 . . . ' . . 5 . |
```
Varies the cell in one step: adds the fifth, ninth and eleventh on the 'and' of 4.

```pattern
style: philly-soul
card: Soul-RnB/Guitar/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 55..79
guitar[cluster]: | R+b7+9 ~ ~ ~ ' . . . . ' 5+9+11 . 9+11+5 . ' b7+9+5 . A+5+9 . |
guitarVel     : | 6 . . . ' . . . . ' 5 . 5 . ' 5 . 5 . |
```
The first two beats keep the anchor; the last two beats play the fifth, ninth and eleventh on beat 3, the ninth, eleventh and fifth on the 'and' of 3, the flat seventh, ninth and fifth on beat 4, the chromatic approach, fifth and ninth on the 'and' of 4, turning back into the next section.

```pattern
style: soul-ballad
card: Soul-RnB/Guitar/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-74
register: MIDI 48..72
guitar[mono]  : | R ~ ~ ~ ' 5 ~ ~ ~ ' b7 ~ ~ ~ ' 9 ~ ~ ~ |
guitarVel     : | 6 . . . ' 5 . . . ' 5 . . . ' 5 . . . |
```
A slow fingerpicked arpeggio: root on beat 1, fifth on beat 2, flat seventh on beat 3 and ninth on beat 4, every note held into the next.

```pattern
style: soul-ballad
card: Soul-RnB/Guitar/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-74
register: MIDI 48..72
guitar[mono]  : | R ~ ~ ~ ' 5 ~ ~ ~ ' b7 ~ ~ ~ ' 6 ~ ~ ~ |
guitarVel     : | 6 . . . ' 5 . . . ' 5 . . . ' 5 . . . |
```
Varies the cell in one step: moves the ninth to the sixth on beat 4.

```pattern
style: soul-ballad
card: Soul-RnB/Guitar/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-74
register: MIDI 48..72
guitar[mono]  : | R ~ ~ ~ ' 5 ~ ~ ~ ' b7 ~ ~ ~ ' A ~ ~ ~ |
guitarVel     : | 6 . . . ' 5 . . . ' 5 . . . ' 5 . . . |
```
The first two beats keep the anchor; the last two beats play the flat seventh on beat 3, the chromatic approach on beat 4, turning back into the next section.

```pattern
style: new-jack-swing
card: Soul-RnB/Guitar/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
register: MIDI 52..76
guitar[triad] : | . . . R+5+9 . . ' . . . R+5+9 . . ' . . . . . . ' . . . R+5+9 . . |
guitarVel     : | . . . 7 . . ' . . . 6 . . ' . . . . . . ' . . . 6 . . |
```
Short three-note stabs on the swung offbeat of beats 1, 2 and 4 (triplet 4 of each group), each cut short and answering the vocal.

```pattern
style: new-jack-swing
card: Soul-RnB/Guitar/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
register: MIDI 52..76
guitar[triad] : | . . . R+5+9 . . ' . . . R+5+9 . . ' . . . . . . ' . . . 5+9+11 . . |
guitarVel     : | . . . 7 . . ' . . . 6 . . ' . . . . . . ' . . . 6 . . |
```
Varies the cell in one step: moves the root, fifth and ninth to the fifth, ninth and eleventh on triplet 4 of beat 4.

```pattern
style: new-jack-swing
card: Soul-RnB/Guitar/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
register: MIDI 52..76
guitar[triad] : | . . . R+5+9 . . ' . . . R+5+9 . . ' . . 5+9+11 . . . ' . . 9+11+5 . . . |
guitarVel     : | . . . 7 . . ' . . . 6 . . ' . . 6 . . . ' . . 6 . . . |
```
The first two beats keep the anchor; the last two beats play the fifth, ninth and eleventh on triplet 3 of beat 3, the ninth, eleventh and fifth on triplet 3 of beat 4, turning back into the next section.

```pattern
style: 90s-rnb
card: Soul-RnB/Guitar/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
register: MIDI 52..76
guitar[cluster]: | R+b7+9 ~ . . ' . . R+b7+9 . ' . . . . ' R+b7+9 ~ . . |
guitarVel     : | 6 . . . ' . . 5 . ' . . . . ' 6 . . . |
```
A ninth chord on beat 1, the 'and' of 2 and beat 4, each held for an eighth, with the top voice left hanging over the programmed pocket.

```pattern
style: 90s-rnb
card: Soul-RnB/Guitar/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
register: MIDI 52..76
guitar[cluster]: | R+b7+9 ~ . . ' . . R+b7+9 . ' . . . . ' 5+9+11 ~ . . |
guitarVel     : | 6 . . . ' . . 5 . ' . . . . ' 6 . . . |
```
Varies the cell in one step: moves the root, flat seventh and ninth to the fifth, ninth and eleventh on beat 4.

```pattern
style: 90s-rnb
card: Soul-RnB/Guitar/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
register: MIDI 52..76
guitar[cluster]: | R+b7+9 ~ . . ' . . R+b7+9 . ' 5+9+11 . . . ' 9+11+5 . A+5+9 . |
guitarVel     : | 6 . . . ' . . 5 . ' 5 . . . ' 6 . 5 . |
```
The first two beats keep the anchor; the last two beats play the fifth, ninth and eleventh on beat 3, the ninth, eleventh and fifth on beat 4, the chromatic approach, fifth and ninth on the 'and' of 4, turning back into the next section.

```pattern
style: neo-soul
card: Soul-RnB/Guitar/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
register: MIDI 48..72
guitar[cluster]: | . R+b7+9+11 ~ . ' . . 5+9+11 . ' . . . . ' 9+11+5 ~ . . |
guitarVel     : | . 6 . . ' . . 6 . ' . . . . ' 5 . . . |
```
A dirty ninth-eleventh chord struck late on the second 16th, again on the 'and' of 2 and once more on beat 4, left to ring while the top voice leans into the next chord.

```pattern
style: neo-soul
card: Soul-RnB/Guitar/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
register: MIDI 48..72
guitar[cluster]: | . R+b7+9+11 ~ . ' . . 5+9+11 . ' . 5+9+11 . . ' 9+11+5 ~ . . |
guitarVel     : | . 6 . . ' . . 6 . ' . 5 . . ' 5 . . . |
```
Varies the cell in one step: adds the fifth, ninth and eleventh on the 'e' of 3.

```pattern
style: neo-soul
card: Soul-RnB/Guitar/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
register: MIDI 48..72
guitar[cluster]: | . R+b7+9+11 ~ . ' . . 5+9+11 . ' 5+9+11 . 9+11+5 . ' A+5+9 . 5+9+11 . |
guitarVel     : | . 6 . . ' . . 6 . ' 5 . 5 . ' 5 . 5 . |
```
The first two beats keep the anchor; the last two beats play the fifth, ninth and eleventh on beat 3, the ninth, eleventh and fifth on the 'and' of 3, the chromatic approach, fifth and ninth on beat 4, the fifth, ninth and eleventh on the 'and' of 4, turning back into the next section.

```pattern
style: contemporary-rnb
card: Soul-RnB/Guitar/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
register: MIDI 55..79
guitar[mono]  : | R ~ ~ ~ ' ~ ~ ~ ~ ' . 5 . . ' ~ ~ ~ ~ |
guitarVel     : | 6 . . . ' . . . . ' . 5 . . ' . . . . |
```
A root on beat 1 held for the whole bar, then a fifth on the 'e' of 3 left to ring; two events and a lot of air.

```pattern
style: contemporary-rnb
card: Soul-RnB/Guitar/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
register: MIDI 55..79
guitar[mono]  : | R ~ ~ ~ ' ~ ~ ~ ~ ' . 9 . . ' ~ ~ ~ ~ |
guitarVel     : | 6 . . . ' . . . . ' . 5 . . ' . . . . |
```
Varies the cell in one step: moves the fifth to the ninth on the 'e' of 3.

```pattern
style: contemporary-rnb
card: Soul-RnB/Guitar/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
register: MIDI 55..79
guitar[mono]  : | R ~ ~ ~ ' ~ ~ ~ ~ ' . 5 . . ' 9 ~ ~ ~ |
guitarVel     : | 6 . . . ' . . . . ' . 5 . . ' 5 . . . |
```
The first two beats keep the anchor; the last two beats play the fifth on the 'e' of 3, the ninth on beat 4, turning back into the next section.
