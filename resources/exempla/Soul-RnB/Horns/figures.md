# Soul-RnB / Horns: Pattern Figures

Structure-only horn-section figures for all eight Soul-RnB styles. Lane tokens are chord-relative degrees; the bracket label gives the written voicing size, and every lane carries its own velocity lane. The new-jack-swing card is written on a 16th-triplet grid (24 steps); every other card is 4/4 on 16ths. Sustained notes use ~ throughout.

```pattern
style: motown
card: Soul-RnB/Horns/motown
genre: Soul-RnB
subgenre: motown
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 46..77
horns[mono]   : | . . . . ' . . 5 . ' . . b7 . ' . . 9 . |
hornsVel      : | . . . . ' . . 7 . ' . . 6 . ' . . 6 . |
```
Short unison jabs in the gaps: fifth on the 'and' of 2, flat seventh on the 'and' of 3 and ninth on the 'and' of 4.

```pattern
style: motown
card: Soul-RnB/Horns/motown
genre: Soul-RnB
subgenre: motown
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 46..77
horns[mono]   : | . . . . ' . . 5 . ' . . b7 . ' . . 9 R |
hornsVel      : | . . . . ' . . 7 . ' . . 6 . ' . . 6 6 |
```
Varies the cell in one step: adds the root on the 'a' of 4.

```pattern
style: motown
card: Soul-RnB/Horns/motown
genre: Soul-RnB
subgenre: motown
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 46..77
horns[mono]   : | . . . . ' . . 5 . ' b7 . 9 . ' 5 . A . |
hornsVel      : | . . . . ' . . 7 . ' 6 . 6 . ' 6 . 6 . |
```
The first two beats keep the anchor; the last two beats play the flat seventh on beat 3, the ninth on the 'and' of 3, the fifth on beat 4, the chromatic approach on the 'and' of 4, turning back into the next section.

```pattern
style: motown
card: Soul-RnB/Horns/motown
genre: Soul-RnB
subgenre: motown
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Cm7 | F7 | Bbmaj7 | Ebmaj7 | Cm7 | F7 | Gm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 46..77
horns[mono]: . . . . ' . . 5 . ' . . b7 . ' . . 9 . | . . . . ' . . 5 . ' . . b7 . ' . . 9 . | . . . . ' . . 5 . ' . . 3 . ' . . 7 . | . . . . ' . . 5 . ' . . 7 . ' 9 . 5 . | . . . . ' . . 5 . ' . . b7 . ' . . 9 . | . . . . ' . . 5 . ' . . b7 . ' . . 9 . | . . . . ' . . 5 . ' . . b3 . ' . . 5 . | . . . . ' . . 5 . ' . 9 b7 b7 ' . 5 9 A |
hornsVel      : | . . . . ' . . 7 . ' . . 6 . ' . . 6 . | . . . . ' . . 7 . ' . . 6 . ' . . 6 . | . . . . ' . . 7 . ' . . 6 . ' . . 6 . | . . . . ' . . 7 . ' . . 6 . ' 6 . 6 . | . . . . ' . . 7 . ' . . 6 . ' . . 6 . | . . . . ' . . 7 . ' . . 6 . ' . . 6 . | . . . . ' . . 7 . ' . . 6 . ' . . 6 . | . . . . ' . . 7 . ' . 6 6 6 ' . 6 6 6 |```
Bars 1, 2, 5 and 6 keep the anchor; bar 3 moves the flat seventh to the major third on the 'and' of 3 and moves the ninth to the major seventh on the 'and' of 4; bar 4 adds the ninth on beat 4 and moves the ninth to the fifth on the 'and' of 4; bar 7 moves the flat seventh to the minor third on the 'and' of 3 and moves the ninth to the fifth on the 'and' of 4; bar 8 adds the ninth on the 'e' of 3, adds the flat seventh on the 'a' of 3, adds the fifth on the 'e' of 4 and adds the chromatic approach on the 'a' of 4.

```pattern
style: motown
card: Soul-RnB/Horns/motown
genre: Soul-RnB
subgenre: motown
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Bbmaj7 | Gm7 | Cm7 | F7 | Ebmaj7 | Bb/D | Cm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 46..77
horns[mono]: . . R . ' . . 5 . ' . . 3 . ' 9 . 5 . | . . R . ' . . 5 . ' . . 3 . ' 9 . 5 . | . . R . ' . . 5 . ' . . b3 . ' b7 . 5 . | . . R . ' . . 5 . ' . . b7 . ' b7 . 9 . | . . R . ' . . 5 . ' . . 3 . ' 9 . 5 . | . . R . ' . . 5 . ' . . 3 . ' 9 . 5 . | . . R . ' . . 5 . ' . . b3 . ' 5 . 5 . | . . R . ' . . 5 . ' . b7 b7 9 ' 9 5 5 A |
hornsVel: . . 7 . ' . . 8 . ' . . 7 . ' 7 . 7 . | . . 7 . ' . . 8 . ' . . 7 . ' 7 . 7 . | . . 7 . ' . . 8 . ' . . 7 . ' 7 . 7 . | . . 7 . ' . . 8 . ' . . 7 . ' 7 . 7 . | . . 7 . ' . . 8 . ' . . 7 . ' 7 . 7 . | . . 7 . ' . . 8 . ' . . 7 . ' 7 . 7 . | . . 7 . ' . . 8 . ' . . 7 . ' 7 . 7 . | . . 7 . ' . . 8 . ' . 7 7 7 ' 7 7 7 7 |```
Chorus8 lifts over verse8 with 5 attacks against 3 and brighter velocities; bar 3 moves the flat seventh to the minor third on the 'and' of 3 and moves the ninth to the flat seventh on beat 4; bar 4 moves the ninth to the flat seventh on beat 4 and moves the fifth to the ninth on the 'and' of 4; bar 7 moves the flat seventh to the minor third on the 'and' of 3 and moves the ninth to the fifth on beat 4; bar 8 adds the flat seventh on the 'e' of 3, adds the ninth on the 'a' of 3, adds the fifth on the 'e' of 4 and adds the chromatic approach on the 'a' of 4.

```pattern
style: stax-southern-soul
card: Soul-RnB/Horns/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 41..77
horns[mono]   : | R . . . ' . . 5 . ' b7 . . . ' 5 ~ ~ ~ |
hornsVel      : | 7 . . . ' . . 6 . ' 6 . . . ' 6 . . . |
```
A unison riff that starts on beat 1, answers on the 'and' of 2, hits the flat seventh on beat 3, then a fifth on beat 4 that rings to the bar line.

```pattern
style: stax-southern-soul
card: Soul-RnB/Horns/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 41..77
horns[mono]   : | R . . . ' . . 5 . ' b7 . 9 . ' 5 ~ ~ ~ |
hornsVel      : | 7 . . . ' . . 6 . ' 6 . 6 . ' 6 . . . |
```
Varies the cell in one step: adds the ninth on the 'and' of 3.

```pattern
style: stax-southern-soul
card: Soul-RnB/Horns/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 41..77
horns[mono]   : | R . . . ' . . 5 . ' 5 . b7 . ' 9 . A . |
hornsVel      : | 7 . . . ' . . 6 . ' 6 . 6 . ' 6 . 6 . |
```
The first two beats keep the anchor; the last two beats play the fifth on beat 3, the flat seventh on the 'and' of 3, the ninth on beat 4, the chromatic approach on the 'and' of 4, turning back into the next section.

```pattern
style: philly-soul
card: Soul-RnB/Horns/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 46..82
horns[triad]  : | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
hornsVel      : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
A written three-note ninth chord of root, fifth and ninth on beat 1 and beat 3, sustained under the vocal rather than stabbed.

```pattern
style: philly-soul
card: Soul-RnB/Horns/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 46..82
horns[triad]  : | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ 9+11+5 ~ |
hornsVel      : | 6 . . . ' . . . . ' 6 . . . ' . . 5 . |
```
Varies the cell in one step: attacks the ninth, eleventh and fifth on the 'and' of 4.

```pattern
style: philly-soul
card: Soul-RnB/Horns/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 46..82
horns[triad]  : | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ ' 9+11+5 ~ ~ ~ |
hornsVel      : | 6 . . . ' . . . . ' 6 . . . ' 5 . . . |
```
The first two beats keep the anchor; the last two beats play the fifth, ninth and eleventh on beat 3, the ninth, eleventh and fifth on beat 4, turning back into the next section.

```pattern
style: soul-ballad
card: Soul-RnB/Horns/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-74
register: MIDI 41..72
horns[triad]  : | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
hornsVel      : | 6 . . . ' . . . . ' . . . . ' . . . . |
```
One soft three-note swell on beat 1, held for the bar, with the section entering under the voice and never above it.

```pattern
style: soul-ballad
card: Soul-RnB/Horns/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-74
register: MIDI 41..72
horns[triad]  : | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
hornsVel      : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
Varies the cell in one step: attacks the root, fifth and ninth on beat 3.

```pattern
style: soul-ballad
card: Soul-RnB/Horns/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-74
register: MIDI 41..72
horns[triad]  : | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ ' 9+11+5 ~ ~ ~ |
hornsVel      : | 6 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
The first two beats keep the anchor; the last two beats play the fifth, ninth and eleventh on beat 3, the ninth, eleventh and fifth on beat 4, turning back into the next section.

```pattern
style: new-jack-swing
card: Soul-RnB/Horns/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
register: MIDI 46..79
horns[triad]  : | . . . R+5+9 . . ' . . . R+5+9 . . ' . . . . . . ' . . . R+5+9 . . |
hornsVel      : | . . . 7 . . ' . . . 6 . . ' . . . . . . ' . . . 6 . . |
```
Short synth-brass triads on the swung offbeat of beats 1, 2 and 4, each cut short against the loop.

```pattern
style: new-jack-swing
card: Soul-RnB/Horns/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
register: MIDI 46..79
horns[triad]  : | . . . R+5+9 . . ' . . . R+5+9 . . ' . . . . . . ' . 5+9+11 . 5+9+11 . . |
hornsVel      : | . . . 7 . . ' . . . 6 . . ' . . . . . . ' . 6 . 6 . . |
```
Varies the cell in two steps: adds the fifth, ninth and eleventh on triplet 2 of beat 4 and moves the root, fifth and ninth to the fifth, ninth and eleventh on triplet 4 of beat 4.

```pattern
style: new-jack-swing
card: Soul-RnB/Horns/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
register: MIDI 46..79
horns[triad]  : | . . . R+5+9 . . ' . . . R+5+9 . . ' . . 5+9+11 . . . ' . . 9+11+5 . . . |
hornsVel      : | . . . 7 . . ' . . . 6 . . ' . . 6 . . . ' . . 6 . . . |
```
The first two beats keep the anchor; the last two beats play the fifth, ninth and eleventh on triplet 3 of beat 3, the ninth, eleventh and fifth on triplet 3 of beat 4, turning back into the next section.

```pattern
style: 90s-rnb
card: Soul-RnB/Horns/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
register: MIDI 48..79
horns[mono]   : | R . . . ' . . 5 . ' . . b7 . ' 9 . . . |
hornsVel      : | 6 . . . ' . . 5 . ' . . 5 . ' 5 . . . |
```
A sparse sampled line: root on beat 1, fifth on the 'and' of 2, flat seventh on the 'and' of 3 and ninth on beat 4.

```pattern
style: 90s-rnb
card: Soul-RnB/Horns/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
register: MIDI 48..79
horns[mono]   : | R . . . ' . . 5 . ' . . b7 . ' 9 . 5 . |
hornsVel      : | 6 . . . ' . . 5 . ' . . 5 . ' 5 . 5 . |
```
Varies the cell in one step: adds the fifth on the 'and' of 4.

```pattern
style: 90s-rnb
card: Soul-RnB/Horns/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
register: MIDI 48..79
horns[mono]   : | R . . . ' . . 5 . ' b7 . 9 . ' 5 . A . |
hornsVel      : | 6 . . . ' . . 5 . ' 6 . 5 . ' 5 . 5 . |
```
The first two beats keep the anchor; the last two beats play the flat seventh on beat 3, the ninth on the 'and' of 3, the fifth on beat 4, the chromatic approach on the 'and' of 4, turning back into the next section.

```pattern
style: neo-soul
card: Soul-RnB/Horns/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
register: MIDI 41..74
horns[cluster]: | R+5+9+11 ~ ~ ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ ' ~ ~ ~ ~ |
hornsVel      : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
One four-note eleventh chord on beat 1 and a fifth-ninth-eleventh answer on beat 3, both held and slightly late.

```pattern
style: neo-soul
card: Soul-RnB/Horns/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
register: MIDI 41..74
horns[cluster]: | R+5+9+11 ~ ~ ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ ' ~ ~ 9+11+5 ~ |
hornsVel      : | 6 . . . ' . . . . ' 6 . . . ' . . 5 . |
```
Varies the cell in one step: attacks the ninth, eleventh and fifth on the 'and' of 4.

```pattern
style: neo-soul
card: Soul-RnB/Horns/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
register: MIDI 41..74
horns[cluster]: | R+5+9+11 ~ ~ ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ ' 9+11+5 ~ ~ ~ |
hornsVel      : | 6 . . . ' . . . . ' 6 . . . ' 5 . . . |
```
The first two beats keep the anchor; the last two beats play the fifth, ninth and eleventh on beat 3, the ninth, eleventh and fifth on beat 4, turning back into the next section.

```pattern
style: contemporary-rnb
card: Soul-RnB/Horns/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
register: MIDI 46..72
horns[mono]   : | R ~ ~ ~ ' ~ ~ ~ ~ ' . 5 ~ ~ ' ~ ~ ~ ~ |
hornsVel      : | 6 . . . ' . . . . ' . 5 . . ' . . . . |
```
A lone muted line: root on beat 1 held for the bar and a fifth on the 'e' of 3, with no section stack behind it.

```pattern
style: contemporary-rnb
card: Soul-RnB/Horns/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
register: MIDI 46..72
horns[mono]   : | R ~ ~ ~ ' ~ ~ ~ ~ ' . 9 ~ ~ ' ~ ~ ~ ~ |
hornsVel      : | 6 . . . ' . . . . ' . 5 . . ' . . . . |
```
Varies the cell in one step: moves the fifth to the ninth on the 'e' of 3.

```pattern
style: contemporary-rnb
card: Soul-RnB/Horns/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
register: MIDI 46..72
horns[mono]   : | R ~ ~ ~ ' ~ ~ ~ ~ ' . 5 . . ' 9 ~ ~ ~ |
hornsVel      : | 6 . . . ' . . . . ' . 5 . . ' 5 . . . |
```
The first two beats keep the anchor; the last two beats play the fifth on the 'e' of 3, the ninth on beat 4, turning back into the next section.
