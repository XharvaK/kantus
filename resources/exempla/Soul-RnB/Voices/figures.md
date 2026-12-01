# Soul-RnB / Voices: Pattern Figures

Structure-only backing-vocal figures for all eight Soul-RnB styles. Lane tokens are chord-relative degrees; the bracket label gives the written part count, and every lane carries its own velocity lane. The new-jack-swing card is written on a 16th-triplet grid (24 steps); every other card is 4/4 on 16ths. Sustains use ~; syllable and vowel shapes are described in the cards.

```pattern
style: motown
card: Soul-RnB/Voices/motown
genre: Soul-RnB
subgenre: motown
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 48..79
voices[triad] : | . . . . ' . . R+5+9 ~ ' . . . . ' . . 9+11+5 ~ |
voicesVel     : | . . . . ' . . 6 . ' . . . . ' . . 6 . |
```
A three-part 'ooh' answer on the 'and' of 2 and the 'and' of 4, each held for two 16ths and cut before the lead returns.

```pattern
style: motown
card: Soul-RnB/Voices/motown
genre: Soul-RnB
subgenre: motown
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 48..79
voices[triad] : | . . . . ' . . R+5+9 ~ ' . . . . ' . . 5+9+11 ~ |
voicesVel     : | . . . . ' . . 6 . ' . . . . ' . . 6 . |
```
Varies the cell in one step: moves the ninth, eleventh and fifth to the fifth, ninth and eleventh on the 'and' of 4.

```pattern
style: motown
card: Soul-RnB/Voices/motown
genre: Soul-RnB
subgenre: motown
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 48..79
voices[triad] : | . . . . ' . . R+5+9 ~ ' . . 5+9+11 . ' 9+11+5 ~ ~ ~ |
voicesVel     : | . . . . ' . . 6 . ' . . 5 . ' 5 . . . |
```
The first two beats keep the anchor; the last two beats play the fifth, ninth and eleventh on the 'and' of 3, the ninth, eleventh and fifth on beat 4, turning back into the next section.

```pattern
style: motown
card: Soul-RnB/Voices/motown
genre: Soul-RnB
subgenre: motown
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Cm7 | F7 | Bbmaj7 | Ebmaj7 | Cm7 | F7 | Gm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..79
voices[triad] : | . . . . ' . . R+5+9 ~ ' . . . . ' . . 9+11+5 ~ | . . . . ' . . R+5+9 ~ ' . . . . ' . . 9+11+5 ~ | . . . . ' . . R+5+9 ~ ' . . . . ' . . 3+5+9 ~ | . . . . ' . . R+5+9 ~ ' . . . . ' 5+9+11 . 9+11+5 ~ | . . . . ' . . R+5+9 ~ ' . . . . ' . . 9+11+5 ~ | . . . . ' . . R+5+9 ~ ' . . . . ' . . 9+11+5 ~ | . . . . ' . . R+5+9 ~ ' . . . . ' . . b3+5+b7 ~ | . . . . ' . . R+5+9 ~ ' . 9+11+5 . 5+9+11 ' . 5+9+11 9+11+5 3+5+9 |
voicesVel     : | . . . . ' . . 6 . ' . . . . ' . . 6 . | . . . . ' . . 6 . ' . . . . ' . . 6 . | . . . . ' . . 6 . ' . . . . ' . . 6 . | . . . . ' . . 6 . ' . . . . ' 5 . 6 . | . . . . ' . . 6 . ' . . . . ' . . 6 . | . . . . ' . . 6 . ' . . . . ' . . 6 . | . . . . ' . . 6 . ' . . . . ' . . 6 . | . . . . ' . . 6 . ' . 5 . 5 ' . 5 6 5 |```
Bars 1, 2, 5 and 6 keep the anchor; bar 3 moves the ninth, eleventh and fifth to the major third, fifth and ninth on the 'and' of 4; bar 4 adds the fifth, ninth and eleventh on beat 4; bar 7 moves the ninth, eleventh and fifth to the minor third, fifth and flat seventh on the 'and' of 4; bar 8 adds the ninth, eleventh and fifth on the 'e' of 3, adds the fifth, ninth and eleventh on the 'a' of 3, adds the fifth, ninth and eleventh on the 'e' of 4 and attacks the major third, fifth and ninth on the 'a' of 4.

```pattern
style: motown
card: Soul-RnB/Voices/motown
genre: Soul-RnB
subgenre: motown
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Bbmaj7 | Gm7 | Cm7 | F7 | Ebmaj7 | Bb/D | Cm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..79
voices[triad] : | R+5+9 ~ ~ ~ ' . . R+5+9 ~ ' . . . . ' . . 9+11+5 ~ | R+5+9 ~ ~ ~ ' . . R+5+9 ~ ' . . . . ' . . 9+11+5 ~ | R+5+9 ~ ~ ~ ' . . R+5+9 ~ ' . . . . ' . . b3+5+b7 ~ | R+5+9 ~ ~ ~ ' . . R+5+9 ~ ' . . . . ' b7+9+5 . 5+9+11 ~ | R+5+9 ~ ~ ~ ' . . R+5+9 ~ ' . . . . ' . . 9+11+5 ~ | R+5+9 ~ ~ ~ ' . . R+5+9 ~ ' . . . . ' . . 9+11+5 ~ | R+5+9 ~ ~ ~ ' . . R+5+9 ~ ' . . . . ' b3+5+9 . b3+5+b7 ~ | R+5+9 ~ ~ ~ ' . . R+5+9 ~ ' . 9+11+5 . 5+9+11 ' . 5+9+11 9+11+5 3+5+9 |
voicesVel     : | 6 . . . ' . . 7 . ' . . . . ' . . 7 . | 6 . . . ' . . 7 . ' . . . . ' . . 7 . | 6 . . . ' . . 7 . ' . . . . ' . . 7 . | 6 . . . ' . . 7 . ' . . . . ' 6 . 7 . | 6 . . . ' . . 7 . ' . . . . ' . . 7 . | 6 . . . ' . . 7 . ' . . . . ' . . 7 . | 6 . . . ' . . 7 . ' . . . . ' 6 . 7 . | 6 . . . ' . . 7 . ' . 6 . 6 ' . 6 7 6 |```
Chorus8 lifts over verse8 with 3 attacks against 2 and brighter velocities; bar 3 moves the ninth, eleventh and fifth to the minor third, fifth and flat seventh on the 'and' of 4; bar 4 adds the flat seventh, ninth and fifth on beat 4 and moves the ninth, eleventh and fifth to the fifth, ninth and eleventh on the 'and' of 4; bar 7 adds the minor third, fifth and ninth on beat 4 and moves the ninth, eleventh and fifth to the minor third, fifth and flat seventh on the 'and' of 4; bar 8 adds the ninth, eleventh and fifth on the 'e' of 3, adds the fifth, ninth and eleventh on the 'a' of 3, adds the fifth, ninth and eleventh on the 'e' of 4 and attacks the major third, fifth and ninth on the 'a' of 4.

```pattern
style: stax-southern-soul
card: Soul-RnB/Voices/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 45..77
voices[triad] : | . . . . ' R+5+9 . . . ' . . . . ' R+5+9 . . . |
voicesVel     : | . . . . ' 7 . . . ' . . . . ' 7 . . . |
```
A three-part shout on beat 2 and beat 4, short and hard, with the group cutting off together.

```pattern
style: stax-southern-soul
card: Soul-RnB/Voices/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 45..77
voices[triad] : | . . . . ' R+5+9 . . . ' . . . . ' R+5+9 . 5+9+11 . |
voicesVel     : | . . . . ' 7 . . . ' . . . . ' 7 . 6 . |
```
Varies the cell in one step: adds the fifth, ninth and eleventh on the 'and' of 4.

```pattern
style: stax-southern-soul
card: Soul-RnB/Voices/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
register: MIDI 45..77
voices[triad] : | . . . . ' R+5+9 . . . ' . . 5+9+11 . ' 9+11+5 . . . |
voicesVel     : | . . . . ' 7 . . . ' . . 6 . ' 7 . . . |
```
The first two beats keep the anchor; the last two beats play the fifth, ninth and eleventh on the 'and' of 3, the ninth, eleventh and fifth on beat 4, turning back into the next section.

```pattern
style: philly-soul
card: Soul-RnB/Voices/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 50..81
voices[cluster]: | R+b7+9+11 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel     : | 5 . . . ' . . . . ' . . . . ' . . . . |
```
A four-part 'ah' chord on beat 1 held across the bar, wide and soft, sitting behind the lead.

```pattern
style: philly-soul
card: Soul-RnB/Voices/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 50..81
voices[cluster]: | R+b7+9+11 ~ ~ ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel     : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies the cell in one step: attacks the fifth, ninth and eleventh on beat 3.

```pattern
style: philly-soul
card: Soul-RnB/Voices/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 50..81
voices[cluster]: | R+b7+9+11 ~ ~ ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ ' 9+11+5 ~ ~ ~ |
voicesVel     : | 5 . . . ' . . . . ' 4 . . . ' 4 . . . |
```
The first two beats keep the anchor; the last two beats play the fifth, ninth and eleventh on beat 3, the ninth, eleventh and fifth on beat 4, turning back into the next section.

```pattern
style: soul-ballad
card: Soul-RnB/Voices/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-74
register: MIDI 45..79
voices[triad] : | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel     : | 5 . . . ' . . . . ' . . . . ' . . . . |
```
One three-part 'ooh' swell on beat 1 held for the bar, breathy and quiet, entering only after the lead line.

```pattern
style: soul-ballad
card: Soul-RnB/Voices/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-74
register: MIDI 45..79
voices[triad] : | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel     : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies the cell in one step: attacks the root, fifth and ninth on beat 3.

```pattern
style: soul-ballad
card: Soul-RnB/Voices/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-74
register: MIDI 45..79
voices[triad] : | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ ' 9+11+5 ~ ~ ~ |
voicesVel     : | 5 . . . ' . . . . ' 4 . . . ' 4 . . . |
```
The first two beats keep the anchor; the last two beats play the fifth, ninth and eleventh on beat 3, the ninth, eleventh and fifth on beat 4, turning back into the next section.

```pattern
style: new-jack-swing
card: Soul-RnB/Voices/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
register: MIDI 48..81
voices[triad] : | . . . R+5+9 . . ' . . . R+5+9 . . ' . . . . . . ' . . . R+5+9 . . |
voicesVel     : | . . . 7 . . ' . . . 6 . . ' . . . . . . ' . . . 6 . . |
```
Stacked three-part 'oh' stabs on the swung offbeat of beats 1, 2 and 4, short and bright.

```pattern
style: new-jack-swing
card: Soul-RnB/Voices/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
register: MIDI 48..81
voices[triad] : | . . . R+5+9 . . ' . . . R+5+9 . . ' . . . . . . ' . 5+9+11 . 5+9+11 . . |
voicesVel     : | . . . 7 . . ' . . . 6 . . ' . . . . . . ' . 6 . 6 . . |
```
Varies the cell in two steps: adds the fifth, ninth and eleventh on triplet 2 of beat 4 and moves the root, fifth and ninth to the fifth, ninth and eleventh on triplet 4 of beat 4.

```pattern
style: new-jack-swing
card: Soul-RnB/Voices/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
register: MIDI 48..81
voices[triad] : | . . . R+5+9 . . ' . . . R+5+9 . . ' . . 5+9+11 . . . ' . . 9+11+5 . . . |
voicesVel     : | . . . 7 . . ' . . . 6 . . ' . . 6 . . . ' . . 6 . . . |
```
The first two beats keep the anchor; the last two beats play the fifth, ninth and eleventh on triplet 3 of beat 3, the ninth, eleventh and fifth on triplet 3 of beat 4, turning back into the next section.

```pattern
style: 90s-rnb
card: Soul-RnB/Voices/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
register: MIDI 48..81
voices[cluster]: | R+b7+9 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' 9+11+5 ~ ~ ~ |
voicesVel     : | 6 . . . ' . . . . ' . . . . ' 6 . . . |
```
A four-part stacked chord from beat 1 with a second attack on beat 4, both sustained under the lead.

```pattern
style: 90s-rnb
card: Soul-RnB/Voices/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
register: MIDI 48..81
voices[cluster]: | R+b7+9 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ |
voicesVel     : | 6 . . . ' . . . . ' . . . . ' 6 . . . |
```
Varies the cell in one step: moves the ninth, eleventh and fifth to the fifth, ninth and eleventh on beat 4.

```pattern
style: 90s-rnb
card: Soul-RnB/Voices/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
register: MIDI 48..81
voices[cluster]: | R+b7+9 ~ ~ ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ ' 9+11+5 ~ ~ ~ |
voicesVel     : | 6 . . . ' . . . . ' 5 . . . ' 6 . . . |
```
The first two beats keep the anchor; the last two beats play the fifth, ninth and eleventh on beat 3, the ninth, eleventh and fifth on beat 4, turning back into the next section.

```pattern
style: neo-soul
card: Soul-RnB/Voices/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
register: MIDI 45..79
voices[triad] : | . R+5+9 ~ ~ ' . . 5+9+11 . ' . . . . ' 9+11+5 ~ . . |
voicesVel     : | . 6 . . ' . . 6 . ' . . . . ' 5 . . . |
```
A close three-part chord entering late on the second 16th, then the 'and' of 2 and beat 4, each held just behind the beat.

```pattern
style: neo-soul
card: Soul-RnB/Voices/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
register: MIDI 45..79
voices[triad] : | . R+5+9 ~ ~ ' . . 3+7+9 . ' . . . . ' 9+11+5 ~ . . |
voicesVel     : | . 6 . . ' . . 6 . ' . . . . ' 5 . . . |
```
Varies the cell in one step: moves the fifth, ninth and eleventh to the major third, major seventh and ninth on the 'and' of 2.

```pattern
style: neo-soul
card: Soul-RnB/Voices/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
register: MIDI 45..79
voices[triad] : | . R+5+9 ~ ~ ' . . 5+9+11 . ' 5+9+11 . 9+11+5 . ' A+5+9 . 5+9+11 . |
voicesVel     : | . 6 . . ' . . 6 . ' 5 . 5 . ' 5 . 5 . |
```
The first two beats keep the anchor; the last two beats play the fifth, ninth and eleventh on beat 3, the ninth, eleventh and fifth on the 'and' of 3, the chromatic approach, fifth and ninth on beat 4, the fifth, ninth and eleventh on the 'and' of 4, turning back into the next section.

```pattern
style: contemporary-rnb
card: Soul-RnB/Voices/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: verseCell1
same_as: Soul-RnB/Voices/soul-ballad
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
register: MIDI 50..81
voices[triad] : | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel     : | 5 . . . ' . . . . ' . . . . ' . . . . |```
One airy three-part chord on beat 1 held for the bar, with a second soft attack on the 'and' of 3. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: contemporary-rnb
card: Soul-RnB/Voices/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
register: MIDI 50..81
voices[triad] : | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ 5+9+11 ~ ' ~ ~ ~ ~ |
voicesVel     : | 5 . . . ' . . . . ' . . 4 . ' . . . . |
```
Varies the cell in one step: attacks the fifth, ninth and eleventh on the 'and' of 3.

```pattern
style: contemporary-rnb
card: Soul-RnB/Voices/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
register: MIDI 50..81
voices[triad] : | R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' 5+9+11 ~ ~ ~ ' 9+11+5 ~ ~ ~ |
voicesVel     : | 5 . . . ' . . . . ' 4 . . . ' 4 . . . |
```
The first two beats keep the anchor; the last two beats play the fifth, ninth and eleventh on beat 3, the ninth, eleventh and fifth on beat 4, turning back into the next section.
