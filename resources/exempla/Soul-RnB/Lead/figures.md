# Soul-RnB / Lead: Pattern Figures

Structure-only lead-line figures for all eight Soul-RnB styles. Degrees are relative to the key tonic (B flat here), one note per attack, no stacks; every lane carries its own velocity lane. The new-jack-swing card is written on a 16th-triplet grid (24 steps); every other card is 4/4 on 16ths. Held notes use ~ throughout.

```pattern
style: motown
card: Soul-RnB/Lead/motown
genre: Soul-RnB
subgenre: motown
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 60..84
degrees: key
lead          : | R . . . ' . 2 . 3 ' . . 5 . ' 3 . 2 . |
leadVel       : | 7 . . . ' . 6 . 6 ' . . 7 . ' 6 . 6 . |
```
A vocal-shaped line that starts on beat 1, answers on the 'e' and 'a' of 2, then turns down through the fifth to the second.

```pattern
style: motown
card: Soul-RnB/Lead/motown
genre: Soul-RnB
subgenre: motown
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 60..84
degrees: key
lead          : | R . . . ' . 2 . 3 ' . . 5 . ' 5 . R . |
leadVel       : | 7 . . . ' . 6 . 6 ' . . 7 . ' 6 . 6 . |
```
Varies the cell in two steps: moves the major third to the fifth on beat 4 and moves the second to the root on the 'and' of 4.

```pattern
style: motown
card: Soul-RnB/Lead/motown
genre: Soul-RnB
subgenre: motown
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 60..84
degrees: key
lead          : | R . . . ' . 2 . 3 ' 5 . 3 . ' 2 . R . |
leadVel       : | 7 . . . ' . 6 . 6 ' 6 . 7 . ' 6 . 6 . |
```
The first two beats keep the anchor; the last two beats play the fifth on beat 3, the major third on the 'and' of 3, the second on beat 4, the root on the 'and' of 4, turning back into the next section.

```pattern
style: motown
card: Soul-RnB/Lead/motown
genre: Soul-RnB
subgenre: motown
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Cm7 | F7 | Bbmaj7 | Ebmaj7 | Cm7 | F7 | Gm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 60..84
degrees: key
lead          : | R . . . ' . 2 . 3 ' . . 5 . ' 3 . 2 . | R . . . ' . 2 . 3 ' . . 5 . ' 3 . 2 . | R . . . ' . 2 . 3 ' . . 7 . ' 3 . 2 . | R . . . ' . 2 . 3 ' . . 5 . ' 5 . 6 . | R . . . ' . 2 . 3 ' . . 5 . ' 3 . 2 . | R . . . ' . 2 . 3 ' . . 5 . ' 3 . 2 . | R . . . ' . 2 . 3 ' . . 6 . ' 3 . 2 . | R . . . ' . 2 . 3 ' . 2 5 3 ' 3 5 2 6 |
leadVel       : | 7 . . . ' . 6 . 6 ' . . 7 . ' 6 . 6 . | 7 . . . ' . 6 . 6 ' . . 7 . ' 6 . 6 . | 7 . . . ' . 6 . 6 ' . . 7 . ' 6 . 6 . | 7 . . . ' . 6 . 6 ' . . 7 . ' 6 . 6 . | 7 . . . ' . 6 . 6 ' . . 7 . ' 6 . 6 . | 7 . . . ' . 6 . 6 ' . . 7 . ' 6 . 6 . | 7 . . . ' . 6 . 6 ' . . 7 . ' 6 . 6 . | 7 . . . ' . 6 . 6 ' . 6 7 6 ' 6 6 6 6 |
```
Bars 1, 2, 5 and 6 keep the anchor; bar 3 moves the fifth to the major seventh on the 'and' of 3; bar 4 moves the major third to the fifth on beat 4 and moves the second to the sixth on the 'and' of 4; bar 7 moves the fifth to the sixth on the 'and' of 3; bar 8 adds the second on the 'e' of 3, adds the major third on the 'a' of 3, adds the fifth on the 'e' of 4 and adds the sixth on the 'a' of 4.

```pattern
style: motown
card: Soul-RnB/Lead/motown
genre: Soul-RnB
subgenre: motown
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Bbmaj7 | Gm7 | Cm7 | F7 | Ebmaj7 | Bb/D | Cm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 60..84
degrees: key
lead          : | 8 . 2 . ' . 3 . 5 ' . . 3 . ' 2 . R . | 8 . 2 . ' . 3 . 5 ' . . 3 . ' 2 . R . | 8 . 2 . ' . 3 . 5 ' . . 4 . ' 2 . R . | 8 . 2 . ' . 3 . 5 ' . . 3 . ' 5 . 2 . | 8 . 2 . ' . 3 . 5 ' . . 3 . ' 2 . R . | 8 . 2 . ' . 3 . 5 ' . . 3 . ' 2 . R . | 8 . 2 . ' . 3 . 5 ' . . 4 . ' 2 . R . | 8 . 2 . ' . 3 . 5 ' . 2 3 3 ' 2 5 R 6 |
leadVel       : | 8 . 7 . ' . 7 . 7 ' . . 8 . ' 7 . 7 . | 8 . 7 . ' . 7 . 7 ' . . 8 . ' 7 . 7 . | 8 . 7 . ' . 7 . 7 ' . . 8 . ' 7 . 7 . | 8 . 7 . ' . 7 . 7 ' . . 8 . ' 7 . 7 . | 8 . 7 . ' . 7 . 7 ' . . 8 . ' 7 . 7 . | 8 . 7 . ' . 7 . 7 ' . . 8 . ' 7 . 7 . | 8 . 7 . ' . 7 . 7 ' . . 8 . ' 7 . 7 . | 8 . 7 . ' . 7 . 7 ' . 7 8 7 ' 7 7 7 7 |
```
Chorus8 lifts over verse8 with 7 attacks against 6 and brighter velocities; bar 3 moves the major third to the fourth on the 'and' of 3; bar 4 moves the second to the fifth on beat 4 and moves the root to the second on the 'and' of 4; bar 7 moves the major third to the fourth on the 'and' of 3; bar 8 adds the second on the 'e' of 3, adds the major third on the 'a' of 3, adds the fifth on the 'e' of 4 and adds the sixth on the 'a' of 4.

```pattern
style: stax-southern-soul
card: Soul-RnB/Lead/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 58..82
degrees: key
lead          : | R . 3 . ' 5 . 6 . ' . 5 . 3 ' . 2 . R |
leadVel       : | 7 . 6 . ' 6 . 6 . ' . 6 . 6 ' . 6 . 6 |
```
A bluesy line from the root, major third and fifth, with a sixth on the 'and' of 2, then a fall through fifth, third, second and root across beats 3 and 4.

```pattern
style: stax-southern-soul
card: Soul-RnB/Lead/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 58..82
degrees: key
lead          : | R . 3 . ' 5 . 6 . ' . 5 . 3 ' . 2 . 2 |
leadVel       : | 7 . 6 . ' 6 . 6 . ' . 6 . 6 ' . 6 . 6 |
```
Varies the cell in one step: moves the root to the second on the 'a' of 4.

```pattern
style: stax-southern-soul
card: Soul-RnB/Lead/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 58..82
degrees: key
lead          : | R . 3 . ' 5 . 6 . ' 5 . 3 . ' 2 . R . |
leadVel       : | 7 . 6 . ' 6 . 6 . ' 7 . 6 . ' 6 . 6 . |
```
The first two beats keep the anchor; the last two beats play the fifth on beat 3, the major third on the 'and' of 3, the second on beat 4, the root on the 'and' of 4, turning back into the next section.

```pattern
style: philly-soul
card: Soul-RnB/Lead/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 62..86
degrees: key
lead          : | 5 ~ ~ ~ ' 6 ~ ~ ~ ' 5 ~ 3 ~ ' 2 ~ ~ ~ |
leadVel       : | 6 . . . ' 5 . . . ' 5 . 5 . ' 5 . . . |
```
A lyrical line that holds the fifth for a beat, moves to the sixth on beat 2, then falls through the fifth, third and second across beats 3 and 4.

```pattern
style: philly-soul
card: Soul-RnB/Lead/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 62..86
degrees: key
lead          : | 5 ~ ~ ~ ' 6 ~ ~ ~ ' 5 ~ 3 ~ ' 3 ~ ~ ~ |
leadVel       : | 6 . . . ' 5 . . . ' 5 . 5 . ' 5 . . . |
```
Varies the cell in one step: moves the second to the major third on beat 4.

```pattern
style: philly-soul
card: Soul-RnB/Lead/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 62..86
degrees: key
lead          : | 5 ~ ~ ~ ' 6 ~ ~ ~ ' 5 ~ 3 ~ ' 2 ~ R ~ |
leadVel       : | 6 . . . ' 5 . . . ' 5 . 5 . ' 5 . 5 . |
```
The first two beats keep the anchor; the last two beats play the fifth on beat 3, the major third on the 'and' of 3, the second on beat 4, the root on the 'and' of 4, turning back into the next section.

```pattern
style: soul-ballad
card: Soul-RnB/Lead/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-74
register: MIDI 60..82
degrees: key
lead          : | R ~ ~ ~ ' 2 ~ ~ ~ ' 3 ~ ~ ~ ' 2 ~ R ~ |
leadVel       : | 5 . . . ' 4 . . . ' 4 . . . ' 4 . 4 . |
```
Long notes: root on beat 1, second on beat 2, major third on beat 3 and a second that falls back to the root.

```pattern
style: soul-ballad
card: Soul-RnB/Lead/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-74
register: MIDI 60..82
degrees: key
lead          : | R ~ ~ ~ ' 2 ~ ~ ~ ' 3 ~ ~ ~ ' 2 ~ 2 ~ |
leadVel       : | 5 . . . ' 4 . . . ' 4 . . . ' 4 . 4 . |
```
Varies the cell in one step: moves the root to the second on the 'and' of 4.

```pattern
style: soul-ballad
card: Soul-RnB/Lead/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-74
register: MIDI 60..82
degrees: key
lead          : | R ~ ~ ~ ' 2 ~ ~ ~ ' 3 ~ 2 ~ ' R ~ ~ ~ |
leadVel       : | 5 . . . ' 4 . . . ' 4 . 4 . ' 4 . . . |
```
The first two beats keep the anchor; the last two beats play the major third on beat 3, the second on the 'and' of 3, the root on beat 4, turning back into the next section.

```pattern
style: new-jack-swing
card: Soul-RnB/Lead/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
register: MIDI 60..86
degrees: key
lead          : | R . . 2 . . ' 3 . . 2 . . ' R . . 5 . . ' 3 . 2 . R . |
leadVel       : | 7 . . 6 . . ' 7 . . 6 . . ' 6 . . 6 . . ' 6 . 6 . 6 . |
```
A swung call that puts the root on beats 1 and 3, the second on the swung offbeat of beats 1 and 2, a fifth on the swung offbeat of beat 3, then third, second and root across beat 4.

```pattern
style: new-jack-swing
card: Soul-RnB/Lead/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
register: MIDI 60..86
degrees: key
lead          : | R . . 2 . . ' 3 . . 2 . . ' R . . 5 . . ' 3 . 2 . 2 . |
leadVel       : | 7 . . 6 . . ' 7 . . 6 . . ' 6 . . 6 . . ' 6 . 6 . 6 . |
```
Varies the cell in one step: moves the root to the second on triplet 5 of beat 4.

```pattern
style: new-jack-swing
card: Soul-RnB/Lead/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
register: MIDI 60..86
degrees: key
lead          : | R . . 2 . . ' 3 . . 2 . . ' 5 . . 3 . . ' 2 . R . . . |
leadVel       : | 7 . . 6 . . ' 7 . . 6 . . ' 6 . . 6 . . ' 6 . 6 . . . |
```
The first two beats keep the anchor; the last two beats play the fifth on beat 3, the major third on triplet 4 of beat 3, the second on beat 4, the root on triplet 3 of beat 4, turning back into the next section.

```pattern
style: 90s-rnb
card: Soul-RnB/Lead/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
register: MIDI 62..88
degrees: key
lead          : | R . 2 . ' 3 . 5 . ' 6 . 5 . ' 3 . 2 . |
leadVel       : | 7 . 6 . ' 6 . 6 . ' 7 . 6 . ' 6 . 6 . |
```
A smooth 16th line: root, second, third, fifth, then sixth down to fifth and third to second.

```pattern
style: 90s-rnb
card: Soul-RnB/Lead/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
register: MIDI 62..88
degrees: key
lead          : | R . 2 . ' 3 . 5 . ' 6 . 5 . ' 3 . R . |
leadVel       : | 7 . 6 . ' 6 . 6 . ' 7 . 6 . ' 6 . 6 . |
```
Varies the cell in one step: moves the second to the root on the 'and' of 4.

```pattern
style: 90s-rnb
card: Soul-RnB/Lead/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
register: MIDI 62..88
degrees: key
lead          : | R . 2 . ' 3 . 5 . ' 5 . 3 . ' 2 . R . |
leadVel       : | 7 . 6 . ' 6 . 6 . ' 7 . 6 . ' 6 . 6 . |
```
The first two beats keep the anchor; the last two beats play the fifth on beat 3, the major third on the 'and' of 3, the second on beat 4, the root on the 'and' of 4, turning back into the next section.

```pattern
style: neo-soul
card: Soul-RnB/Lead/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
register: MIDI 58..82
degrees: key
lead          : | . R . . ' 2 . 3 . ' . 5 . 6 ' . 5 2 . |
leadVel       : | . 6 . . ' 5 . 6 . ' . 5 . 5 ' . 5 5 . |
```
A late line that starts on the second 16th, steps up through the second and third, answers on the fifth and sixth, then drops to the second.

```pattern
style: neo-soul
card: Soul-RnB/Lead/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
register: MIDI 58..82
degrees: key
lead          : | . R . . ' 2 . 3 . ' . 5 . 6 ' . R 2 . |
leadVel       : | . 6 . . ' 5 . 6 . ' . 5 . 5 ' . 5 5 . |
```
Varies the cell in one step: moves the fifth to the root on the 'e' of 4.

```pattern
style: neo-soul
card: Soul-RnB/Lead/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
register: MIDI 58..82
degrees: key
lead          : | . R . . ' 2 . 3 . ' 5 . 6 . ' 5 2 R . |
leadVel       : | . 6 . . ' 5 . 6 . ' 5 . 5 . ' 5 5 5 . |
```
The first two beats keep the anchor; the last two beats play the fifth on beat 3, the sixth on the 'and' of 3, the fifth on beat 4, the second on the 'e' of 4, the root on the 'and' of 4, turning back into the next section.

```pattern
style: contemporary-rnb
card: Soul-RnB/Lead/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
register: MIDI 60..84
degrees: key
lead          : | R ~ ~ ~ ' ~ ~ ~ ~ ' . 5 ~ ~ ' ~ ~ ~ ~ |
leadVel       : | 5 . . . ' . . . . ' . 4 . . ' . . . . |
```
A root held for a full bar, then a fifth on the 'e' of 3 held to the bar line; two notes carry the phrase.

```pattern
style: contemporary-rnb
card: Soul-RnB/Lead/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
register: MIDI 60..84
degrees: key
lead          : | R ~ ~ ~ ' ~ ~ ~ ~ ' . 9 ~ ~ ' ~ ~ ~ ~ |
leadVel       : | 5 . . . ' . . . . ' . 4 . . ' . . . . |
```
Varies the cell in one step: moves the fifth to the ninth on the 'e' of 3.

```pattern
style: contemporary-rnb
card: Soul-RnB/Lead/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
register: MIDI 60..84
degrees: key
lead          : | R ~ ~ ~ ' ~ ~ ~ ~ ' . 5 . . ' 9 ~ ~ ~ |
leadVel       : | 5 . . . ' . . . . ' . 4 . . ' 4 . . . |
```
The first two beats keep the anchor; the last two beats play the fifth on the 'e' of 3, the ninth on beat 4, turning back into the next section.
