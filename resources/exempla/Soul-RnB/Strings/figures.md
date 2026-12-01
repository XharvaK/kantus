# Soul-RnB / Strings: Pattern Figures

Structure-only string-section figures for all eight Soul-RnB styles. Lane tokens are chord-relative degrees; the bracket label gives the written divisi or voicing size, and every lane carries its own velocity lane. The new-jack-swing card is written on a 16th-triplet grid (24 steps); every other card is 4/4 on 16ths. Pads hold with ~, never with repeated dots.

```pattern
style: motown
card: Soul-RnB/Strings/motown
genre: Soul-RnB
subgenre: motown
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 55..84
strings[triad]: | . . R+5+9 ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel    : | . . 6 . ' . . . . ' . . . . ' . . . . |
```
A three-note ninth chord entering on the 'and' of 1 and held to the bar line, sweetening the vocal without covering it.

```pattern
style: motown
card: Soul-RnB/Strings/motown
genre: Soul-RnB
subgenre: motown
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 55..84
strings[triad]: | . . R+5+9 ~ ' ~ ~ ~ ~ ' 9+11+5 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel    : | . . 6 . ' . . . . ' 5 . . . ' . . . . |
```
Varies the cell in one step: attacks the ninth, eleventh and fifth on beat 3.

```pattern
style: motown
card: Soul-RnB/Strings/motown
genre: Soul-RnB
subgenre: motown
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 55..84
strings[triad]: | . . R+5+9 ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ ' 9+11+5 ~ ~ ~ |
stringsVel    : | . . 6 . ' . . . . ' 5 . . . ' 5 . . . |
```
The first two beats keep the anchor; the last two beats play the fifth, ninth and eleventh on beat 3, the ninth, eleventh and fifth on beat 4, turning back into the next section.

```pattern
style: motown
card: Soul-RnB/Strings/motown
genre: Soul-RnB
subgenre: motown
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Cm7 | F7 | Bbmaj7 | Ebmaj7 | Cm7 | F7 | Gm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..84
strings[triad]: | . . R+5+9 ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | . . R+5+9 ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | . . R+5+9 ~ ' ~ ~ ~ ~ ' 3+7+9 ~ ~ ~ ' ~ ~ ~ ~ | . . R+5+9 ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' 9+11+5 ~ 5+9+11 ~ | . . R+5+9 ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | . . R+5+9 ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | . . R+5+9 ~ ' ~ ~ ~ ~ ' b3+5+b7 ~ ~ ~ ' ~ ~ ~ ~ | . . R+5+9 ~ ' ~ ~ ~ ~ ' ~ b7+9+5 ~ 5+9+11 ' ~ 9+11+5 ~ A+5+9 |
stringsVel    : | . . 6 . ' . . . . ' . . . . ' . . . . | . . 6 . ' . . . . ' . . . . ' . . . . | . . 6 . ' . . . . ' 5 . . . ' . . . . | . . 6 . ' . . . . ' . . . . ' 5 . 5 . | . . 6 . ' . . . . ' . . . . ' . . . . | . . 6 . ' . . . . ' . . . . ' . . . . | . . 6 . ' . . . . ' 5 . . . ' . . . . | . . 6 . ' . . . . ' . 5 . 5 ' . 5 . 5 |```
Bars 1, 2, 5 and 6 keep the anchor; bar 3 attacks the major third, major seventh and ninth on beat 3; bar 4 attacks the ninth, eleventh and fifth on beat 4 and attacks the fifth, ninth and eleventh on the 'and' of 4; bar 7 attacks the minor third, fifth and flat seventh on beat 3; bar 8 attacks the flat seventh, ninth and fifth on the 'e' of 3, attacks the fifth, ninth and eleventh on the 'a' of 3, attacks the ninth, eleventh and fifth on the 'e' of 4 and attacks the chromatic approach, fifth and ninth on the 'a' of 4.

```pattern
style: motown
card: Soul-RnB/Strings/motown
genre: Soul-RnB
subgenre: motown
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Bbmaj7 | Gm7 | Cm7 | F7 | Ebmaj7 | Bb/D | Cm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..84
strings[triad]: | . R+5+9 ~ ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ ' ~ ~ ~ ~ | . R+5+9 ~ ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ ' ~ ~ ~ ~ | . R+5+9 ~ ~ ' ~ ~ ~ ~ ' b3+5+b7 ~ ~ ~ ' ~ ~ ~ ~ | . R+5+9 ~ ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ ' b7+9+5 ~ 5+9+11 ~ | . R+5+9 ~ ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ ' ~ ~ ~ ~ | . R+5+9 ~ ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ ' ~ ~ ~ ~ | . R+5+9 ~ ~ ' ~ ~ ~ ~ ' b3+5+b7 ~ ~ ~ ' b3+5+9 ~ ~ ~ | . R+5+9 ~ ~ ' ~ ~ ~ ~ ' 5+9+11 b7+9+5 ~ 5+9+11 ' ~ 9+11+5 ~ A+5+9 |
stringsVel    : | . 6 . . ' . . . . ' 6 . . . ' . . . . | . 6 . . ' . . . . ' 6 . . . ' . . . . | . 6 . . ' . . . . ' 6 . . . ' . . . . | . 6 . . ' . . . . ' 6 . . . ' 6 . 6 . | . 6 . . ' . . . . ' 6 . . . ' . . . . | . 6 . . ' . . . . ' 6 . . . ' . . . . | . 6 . . ' . . . . ' 6 . . . ' 6 . . . | . 6 . . ' . . . . ' 6 6 . 6 ' . 6 . 6 |```
Chorus8 lifts over verse8 with 2 attacks against 1 and brighter velocities; bar 3 moves the fifth, ninth and eleventh to the minor third, fifth and flat seventh on beat 3; bar 4 attacks the flat seventh, ninth and fifth on beat 4 and attacks the fifth, ninth and eleventh on the 'and' of 4; bar 7 moves the fifth, ninth and eleventh to the minor third, fifth and flat seventh on beat 3 and attacks the minor third, fifth and ninth on beat 4; bar 8 attacks the flat seventh, ninth and fifth on the 'e' of 3, attacks the fifth, ninth and eleventh on the 'a' of 3, attacks the ninth, eleventh and fifth on the 'e' of 4 and attacks the chromatic approach, fifth and ninth on the 'a' of 4.

```pattern
style: stax-southern-soul
card: Soul-RnB/Strings/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 48..79
strings[triad]: | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel    : | 5 . . . ' . . . . ' . . . . ' . . . . |
```
A low three-note chord on beat 1 held for the whole bar, dry and close, more a bed than a line.

```pattern
style: stax-southern-soul
card: Soul-RnB/Strings/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 48..79
strings[triad]: | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel    : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies the cell in one step: attacks the root, fifth and ninth on beat 3.

```pattern
style: stax-southern-soul
card: Soul-RnB/Strings/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 48..79
strings[triad]: | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ ' 9+11+5 ~ ~ ~ |
stringsVel    : | 5 . . . ' . . . . ' 4 . . . ' 4 . . . |
```
The first two beats keep the anchor; the last two beats play the fifth, ninth and eleventh on beat 3, the ninth, eleventh and fifth on beat 4, turning back into the next section.

```pattern
style: philly-soul
card: Soul-RnB/Strings/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 50..86
strings[cluster]: | R+b7+9+11 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel    : | 6 . . . ' . . . . ' . . . . ' . . . . |
```
A four-note seventh-ninth-eleventh chord on beat 1 held across the bar in a wide voicing, with the top note left to bloom.

```pattern
style: philly-soul
card: Soul-RnB/Strings/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 50..86
strings[cluster]: | R+b7+9+11 ~ ~ ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel    : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
Varies the cell in one step: attacks the fifth, ninth and eleventh on beat 3.

```pattern
style: philly-soul
card: Soul-RnB/Strings/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 50..86
strings[cluster]: | R+b7+9+11 ~ ~ ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ ' 9+11+5 ~ ~ ~ |
stringsVel    : | 6 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
The first two beats keep the anchor; the last two beats play the fifth, ninth and eleventh on beat 3, the ninth, eleventh and fifth on beat 4, turning back into the next section.

```pattern
style: soul-ballad
card: Soul-RnB/Strings/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: verseCell1
same_as: Soul-RnB/Strings/stax-southern-soul
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-74
register: MIDI 48..84
strings[triad]: | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel    : | 5 . . . ' . . . . ' . . . . ' . . . . |```
One three-note swell on beat 1 held for the bar, entering under the voice and rising in weight rather than in pitch. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: soul-ballad
card: Soul-RnB/Strings/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-74
register: MIDI 48..84
strings[triad]: | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel    : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies the cell in one step: attacks the root, fifth and ninth on beat 3.

```pattern
style: soul-ballad
card: Soul-RnB/Strings/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-74
register: MIDI 48..84
strings[triad]: | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ ' 9+11+5 ~ ~ ~ |
stringsVel    : | 5 . . . ' . . . . ' 4 . . . ' 4 . . . |
```
The first two beats keep the anchor; the last two beats play the fifth, ninth and eleventh on beat 3, the ninth, eleventh and fifth on beat 4, turning back into the next section.

```pattern
style: new-jack-swing
card: Soul-RnB/Strings/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
register: MIDI 55..84
strings[triad]: | . . . R+5+9 . . ' . . . R+5+9 . . ' . . . . . . ' . . . R+5+9 . . |
stringsVel    : | . . . 7 . . ' . . . 6 . . ' . . . . . . ' . . . 6 . . |
```
Short synth-string triads on the swung offbeat of beats 1, 2 and 4, cut short like the horn stabs.

```pattern
style: new-jack-swing
card: Soul-RnB/Strings/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
register: MIDI 55..84
strings[triad]: | . . . R+5+9 . . ' . . . R+5+9 . . ' . . . . . . ' . 5+9+11 . 5+9+11 . . |
stringsVel    : | . . . 7 . . ' . . . 6 . . ' . . . . . . ' . 6 . 6 . . |
```
Varies the cell in two steps: adds the fifth, ninth and eleventh on triplet 2 of beat 4 and moves the root, fifth and ninth to the fifth, ninth and eleventh on triplet 4 of beat 4.

```pattern
style: new-jack-swing
card: Soul-RnB/Strings/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
register: MIDI 55..84
strings[triad]: | . . . R+5+9 . . ' . . . R+5+9 . . ' . . 5+9+11 . . . ' . . 9+11+5 . . . |
stringsVel    : | . . . 7 . . ' . . . 6 . . ' . . 6 . . . ' . . 6 . . . |
```
The first two beats keep the anchor; the last two beats play the fifth, ninth and eleventh on triplet 3 of beat 3, the ninth, eleventh and fifth on triplet 3 of beat 4, turning back into the next section.

```pattern
style: 90s-rnb
card: Soul-RnB/Strings/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
register: MIDI 52..84
strings[triad]: | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' 9+11+5 ~ ~ ~ |
stringsVel    : | 6 . . . ' . . . . ' . . . . ' 6 . . . |
```
A sustained ninth chord from beat 1, with a second ninth-and-eleventh attack on beat 4 to lift the end of the bar.

```pattern
style: 90s-rnb
card: Soul-RnB/Strings/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
register: MIDI 52..84
strings[triad]: | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ |
stringsVel    : | 6 . . . ' . . . . ' . . . . ' 6 . . . |
```
Varies the cell in one step: moves the ninth, eleventh and fifth to the fifth, ninth and eleventh on beat 4.

```pattern
style: 90s-rnb
card: Soul-RnB/Strings/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
register: MIDI 52..84
strings[triad]: | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ ' 9+11+5 ~ ~ ~ |
stringsVel    : | 6 . . . ' . . . . ' 5 . . . ' 6 . . . |
```
The first two beats keep the anchor; the last two beats play the fifth, ninth and eleventh on beat 3, the ninth, eleventh and fifth on beat 4, turning back into the next section.

```pattern
style: neo-soul
card: Soul-RnB/Strings/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
register: MIDI 48..81
strings[cluster]: | R+b7+9 ~ ~ ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel    : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
A four-note eleventh chord on beat 1, then a fifth-ninth-eleventh answer on beat 3, both sustained and loose.

```pattern
style: neo-soul
card: Soul-RnB/Strings/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
register: MIDI 48..81
strings[cluster]: | R+b7+9 ~ ~ ~ ' ~ ~ ~ ~ ' 3+7+9 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel    : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies the cell in one step: moves the fifth, ninth and eleventh to the major third, major seventh and ninth on beat 3.

```pattern
style: neo-soul
card: Soul-RnB/Strings/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
register: MIDI 48..81
strings[cluster]: | R+b7+9 ~ ~ ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ ' 9+11+5 ~ ~ ~ |
stringsVel    : | 5 . . . ' . . . . ' 4 . . . ' 4 . . . |
```
The first two beats keep the anchor; the last two beats play the fifth, ninth and eleventh on beat 3, the ninth, eleventh and fifth on beat 4, turning back into the next section.

```pattern
style: contemporary-rnb
card: Soul-RnB/Strings/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
register: MIDI 52..86
strings[cluster]: | R+5+9+11 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel    : | 5 . . . ' . . . . ' . . . . ' . . . . |
```
One four-note open chord on beat 1 held across the bar, with a second attack on the 'and' of 3 that barely moves.

```pattern
style: contemporary-rnb
card: Soul-RnB/Strings/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
register: MIDI 52..86
strings[cluster]: | R+5+9+11 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ 5+9+11 ~ ' ~ ~ ~ ~ |
stringsVel    : | 5 . . . ' . . . . ' . . 4 . ' . . . . |
```
Varies the cell in one step: attacks the fifth, ninth and eleventh on the 'and' of 3.

```pattern
style: contemporary-rnb
card: Soul-RnB/Strings/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
register: MIDI 52..86
strings[cluster]: | R+5+9+11 ~ ~ ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ ' 9+11+5 ~ ~ ~ |
stringsVel    : | 5 . . . ' . . . . ' 4 . . . ' 4 . . . |
```
The first two beats keep the anchor; the last two beats play the fifth, ninth and eleventh on beat 3, the ninth, eleventh and fifth on beat 4, turning back into the next section.
