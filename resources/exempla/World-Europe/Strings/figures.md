# World-Europe / Strings: Pattern Figures

Structure-only string-section figures for the six World-Europe styles. One `strings[voicing]` lane per block, with `stringsVel` under it; every held note is written as ~ and every bar carries its group separators. The section is four or five players (two violins, viola, cello) unless a card says otherwise. Strings are native to musette, klezmer and tarantella, and an arrangement addition in flamenco and fado, which the cards state plainly. No dataset measures a string section in any of these styles (see `sources.md`).

## 1. flamenco-buleria

```pattern
style: flamenco-buleria
card: World-Europe/Strings/flamenco-buleria
genre: World-Europe
subgenre: flamenco-buleria
part: verseCell1
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 96-132
register: MIDI 48..84
strings[cluster] : | R+3+5+8 ~ ~ ' ~ ~ ~ ' R+3+5+8 ~ ~ ' ~ ~ ~ | R+3+5+8 ~ ~ ' ~ ~ ~ ' R+3+5+8 ~ ~ ' ~ ~ ~ |
stringsVel       : | 6 . . ' . . . ' 5 . . ' . . . | 6 . . ' . . . ' 5 . . ' . . . |
```
Strings are not part of a bulerias ensemble; in film and orchestral flamenco they enter as a pad. The section holds a four-note cluster of the bar's chord and re-bows on counts 12 and 6 (steps 1 and 7), leaving counts 8 and 10 to the rasgueo and the palmas. Nothing is played between the re-bows.

```pattern
style: flamenco-buleria
card: World-Europe/Strings/flamenco-buleria
genre: World-Europe
subgenre: flamenco-buleria
part: verseCell2
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 96-132
register: MIDI 48..84
strings[cluster] : | R+3+5+8 ~ R+3+5+8 ' ~ ~ ~ ' R+3+5+8 ~ ~ ' ~ R+3+5+8 ~ | R+3+5+8 ~ ~ ' ~ ~ ~ ' R+3+5+8 ~ ~ ' ~ ~ ~ |
stringsVel       : | 6 . 4 ' . . . ' 5 . . ' . 5 . | 6 . . ' . . . ' 5 . . ' . . . |
```
Varies verseCell1 in 2 steps, both in the first bar: the section re-bows on count 2 (step 3) and on count 10 (step 11), so the pad breathes with the cante instead of holding through the cycle.

```pattern
style: flamenco-buleria
card: World-Europe/Strings/flamenco-buleria
genre: World-Europe
subgenre: flamenco-buleria
part: turnaround
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 96-132
register: MIDI 48..84
strings[cluster] : | R+3+5+8 ~ ~ ' ~ ~ ~ ' R+3+5+8 ~ R+3+5+8 ' ~ R+3+5+8 ~ |
stringsVel       : | 6 . . ' . . . ' 5 . 4 ' . 5 . |
```
The first two dotted-quarter beats are the pad; the last two become the cierre, with a re-bow on count 8 (step 9) and again on count 10 (step 11) so the section lands with the guitar's remate.

```pattern
style: flamenco-buleria
card: World-Europe/Strings/flamenco-buleria
genre: World-Europe
subgenre: flamenco-buleria
part: verse8
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 96-132
progression: | Am | G | F | E | Am | G | F | E |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..84
strings[cluster] : | R+3+5+8 ~ ~ ' ~ ~ ~ ' R+3+5+8 ~ ~ ' ~ ~ ~ | R+3+5+8 ~ ~ ' ~ ~ ~ ' R+3+5+8 ~ ~ ' ~ ~ ~ | R+3+5+8 ~ R+3+5+8 ' ~ ~ ~ ' R+3+5+8 ~ ~ ' ~ ~ ~ | R+3+5+8 ~ ~ ' ~ ~ ~ ' R+3+5+8 ~ ~ ' ~ R+3+5+8 ~ | R+3+5+8 ~ ~ ' ~ ~ ~ ' R+3+5+8 ~ ~ ' ~ ~ ~ | R+3+5+8 ~ ~ ' ~ ~ ~ ' R+3+5+8 ~ ~ ' ~ ~ ~ | R+3+5+8 ~ ~ ' ~ ~ ~ ' R+3+5+8 ~ R+3+5+8 ' ~ ~ ~ | R+3+5+8 ~ ~ ' R+3+5+8 ~ ~ ' R+3+5+8 ~ ~ ' R+3+5+8 R+3+5+8 R+3+5+8 |
stringsVel       : | 6 . . ' . . . ' 5 . . ' . . . | 6 . . ' . . . ' 5 . . ' . . . | 6 . 4 ' . . . ' 5 . . ' . . . | 6 . . ' . . . ' 5 . . ' . 5 . | 6 . . ' . . . ' 5 . . ' . . . | 6 . . ' . . . ' 5 . . ' . . . | 6 . . ' . . . ' 5 . 4 ' . . . | 6 . . ' 5 . . ' 5 . . ' 7 6 5 |
```
Bars 1, 2, 5 and 6 hold the pad. Bar 3 re-bows on count 2 (step 3). Bar 4 adds a re-bow on count 10 inside its last group. Bar 7 re-bows on count 8 (step 9). Bar 8 adds a re-bow on count 4 and closes with a three-chord run on counts 9, 10 and 11 into the estribillo.

```pattern
style: flamenco-buleria
card: World-Europe/Strings/flamenco-buleria
genre: World-Europe
subgenre: flamenco-buleria
part: chorus8
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 96-132
progression: | F | G | Am | E7 | F | G | Am | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..84
strings[cluster] : | R+3+5+8 ~ ~ ' ~ R+3+5+8 ~ ' R+3+5+8 ~ ~ ' ~ R+3+5+8 ~ | R+3+5+8 ~ ~ ' ~ R+3+5+8 ~ ' R+3+5+8 ~ ~ ' ~ R+3+5+8 ~ | R+3+5+8 R+3+5+8 ~ ' ~ R+3+5+8 ~ ' R+3+5+8 ~ ~ ' ~ R+3+5+8 ~ | R+3+5+8 ~ ~ ' ~ R+3+5+8 ~ ' R+3+5+8 ~ ~ ' ~ R+3+5+8 R+3+5+8 | R+3+5+8 ~ ~ ' ~ R+3+5+8 ~ ' R+3+5+8 ~ ~ ' ~ R+3+5+8 ~ | R+3+5+8 ~ ~ ' ~ R+3+5+8 ~ ' R+3+5+8 ~ ~ ' ~ R+3+5+8 ~ | R+3+5+8 ~ R+3+5+8 ' ~ R+3+5+8 ~ ' R+3+5+8 ~ R+3+5+8 ' ~ R+3+5+8 ~ | R+3+5+8 ~ ~ ' R+3+5+8 R+3+5+8 ~ ' R+3+5+8 R+3+5+8 R+3+5+8 ' R+3+5+8 R+3+5+8 R+3+5+8 |
stringsVel       : | 7 . . ' . 5 . ' 6 . . ' . 6 . | 7 . . ' . 5 . ' 6 . . ' . 6 . | 7 4 . ' . 5 . ' 6 . . ' . 6 . | 7 . . ' . 5 . ' 6 . . ' . 6 5 | 7 . . ' . 5 . ' 6 . . ' . 6 . | 7 . . ' . 5 . ' 6 . . ' . 6 . | 7 . 4 ' . 5 . ' 6 . 4 ' . 6 . | 7 . . ' 6 5 . ' 6 5 4 ' 7 6 5 |
```
The estribillo pad is fuller and louder: it re-bows on counts 12, 4, 6 and 10 of every cycle and every bow is harder. Bars 1, 2, 5 and 6 hold it. Bar 3 adds a re-bow on count 1 (step 2). Bar 4 ends with two chords on counts 10 and 11. Bar 7 adds a re-bow on count 2 (step 3) and count 8 (step 9). Bar 8 adds a bow on count 3 and then re-bows on counts 7 to 11, five chords into the next section.

## 2. flamenco-rumba

```pattern
style: flamenco-rumba
card: World-Europe/Strings/flamenco-rumba
genre: World-Europe
subgenre: flamenco-rumba
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-118
register: MIDI 48..84
strings[triad] : | R+3+5 ~ ~ ~ ' ~ ~ R+3+5 ~ ' R+3+5 ~ ~ ~ ' ~ ~ R+3+5 ~ | R+3+5 ~ ~ ~ ' ~ ~ R+3+5 ~ ' R+3+5 ~ ~ ~ ' ~ ~ R+3+5 ~ |
stringsVel     : | 5 . . . ' . . 4 . ' 4 . . . ' . . 4 . | 5 . . . ' . . 4 . ' 4 . . . ' . . 4 . |
```
The rumba string pad in an arranged pop-flamenco setting: a three-note chord on beat 1 (step 1), then answers with the palmas on the 'and' of 2 (step 7), beat 3 (step 9) and the 'and' of 4 (step 15), each held for three steps. The section doubles the claps' accents instead of marking the beat, and the guitar's strum carries the 16th movement.

```pattern
style: flamenco-rumba
card: World-Europe/Strings/flamenco-rumba
genre: World-Europe
subgenre: flamenco-rumba
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-118
register: MIDI 48..84
strings[triad] : | R+3+5 ~ R+3+5 ~ ' ~ ~ R+3+5 ~ ' R+3+5 ~ R+3+5 ~ ' ~ ~ R+3+5 ~ | R+3+5 ~ ~ ~ ' ~ ~ R+3+5 ~ ' R+3+5 ~ ~ ~ ' ~ ~ R+3+5 ~ |
stringsVel     : | 5 . 4 . ' . . 4 . ' 4 . 4 . ' . . 5 . | 5 . . . ' . . 4 . ' 4 . . . ' . . 4 . |
```
Varies verseCell1 in 2 steps: the section re-bows on the 'e' of 1 (step 3) and on the 'and' of 3 (step 11) in the first bar, filling the two accents the guitar leaves open.

```pattern
style: flamenco-rumba
card: World-Europe/Strings/flamenco-rumba
genre: World-Europe
subgenre: flamenco-rumba
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-118
register: MIDI 48..84
strings[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ R+3+5 ~ ' ~ ~ R+3+5 ~ |
stringsVel     : | 5 . . . ' . . . . ' 4 . 4 . ' . . 5 . |
```
The first two beats are the plain pad; the last two are the turn, with a re-bow on beat 3 (step 9), on the 'and' of 3 (step 11) and on the 'and' of 4 (step 15), so the section lands with the guitar's final cadence.

## 3. musette-waltz

```pattern
style: musette-waltz
card: World-Europe/Strings/musette-waltz
genre: World-Europe
subgenre: musette-waltz
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 168-204
register: MIDI 48..84
strings[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ |
stringsVel       : | 6 . . . ' . . . . ' 5 . . . | 6 . . . ' . . . . ' 5 . . . |
```
The musette string section plays under the accordion, not instead of it: a four-note cluster on beat 1 held through the bar, re-bowed on beat 3 (step 9) so the pad turns with the waltz. The two violins double the top note and the cello holds the root an octave below.

```pattern
style: musette-waltz
card: World-Europe/Strings/musette-waltz
genre: World-Europe
subgenre: musette-waltz
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 168-204
register: MIDI 48..84
strings[cluster] : | R+3+5+8 ~ ~ ~ ' ~ R+3+5+8 ~ ~ ' R+3+5+8 ~ R+3+5+8 ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ |
stringsVel       : | 6 . . . ' . 4 . . ' 5 . 4 . | 6 . . . ' . . . . ' 5 . . . |
```
Varies verseCell1 in 2 steps: the section re-bows on beat 2 (step 6) and the 'and' of 3 (step 11) in the first bar, the two places the accordion's melody tends to change harmony.

```pattern
style: musette-waltz
card: World-Europe/Strings/musette-waltz
genre: World-Europe
subgenre: musette-waltz
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 168-204
register: MIDI 48..84
strings[cluster] : | R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ R+3+5+8 ~ ' R+3+5+8 ~ R+3+5+8 ~ |
stringsVel       : | 6 . . . ' 5 . 4 . ' 6 . 5 . |
```
The first beat is the pad; the last two beats become a marcato lift, with a re-bow on beat 2, the 'and' of 2, beat 3 and the 'and' of 3, so the section pushes the next strain instead of merely holding it.

## 4. klezmer-freylekhs

```pattern
style: klezmer-freylekhs
card: World-Europe/Strings/klezmer-freylekhs
genre: World-Europe
subgenre: klezmer-freylekhs
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 48..84
strings[cluster] : | R+3+5+8 ~ ~ ~ ' 3+5+8 ~ ~ . ' . . . . ' 3+5+8 ~ ~ . | R+3+5+8 ~ ~ ~ ' 3+5+8 ~ ~ . ' . . . . ' 3+5+8 ~ ~ . |
stringsVel       : | 7 . . . ' 6 . . . ' . . . . ' 6 . . . | 7 . . . ' 6 . . . ' . . . . ' 6 . . . |
```
The sekund: the second violin and viola play the chord on beat 1 and answer on beats 2 and 4 (steps 5 and 13) with a short offbeat chord, while the first violin doubles the clarinet's line. The downbeat is held and the offbeats are cut short, which is what gives the freylekhs its limp.

```pattern
style: klezmer-freylekhs
card: World-Europe/Strings/klezmer-freylekhs
genre: World-Europe
subgenre: klezmer-freylekhs
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 48..84
strings[cluster] : | R+3+5+8 ~ ~ ~ ' 3+5+8 ~ ~ . ' . . 3+5+8 . ' 3+5+8 ~ ~ . | R+3+5+8 ~ ~ ~ ' 3+5+8 ~ ~ . ' . . . . ' 3+5+8 ~ ~ . |
stringsVel       : | 7 . . . ' 6 . . . ' . . 5 . ' 6 . . . | 7 . . . ' 6 . . . ' . . . . ' 6 . . . |
```
Varies verseCell1 in 1 step: the offbeat answer also lands on the 'and' of 3 (step 11), an extra chord in the bar before beat 4.

```pattern
style: klezmer-freylekhs
card: World-Europe/Strings/klezmer-freylekhs
genre: World-Europe
subgenre: klezmer-freylekhs
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 48..84
strings[cluster] : | R+3+5+8 ~ ~ ~ ' 3+5+8 ~ ~ . ' 3+5+8 ~ ~ . ' 3+5+8 ~ ~ . |
stringsVel       : | 7 . . . ' 6 . . . ' 6 . . . ' 8 . . . |
```
The first half is the plain sekund; the last two beats answer on beat 3 and beat 4 (steps 9 and 13) with a short offbeat chord, the doubled tsum that pushes the next strain.

## 5. fado

```pattern
style: fado
card: World-Europe/Strings/fado
genre: World-Europe
subgenre: fado
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-84
register: MIDI 48..84
strings[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ R+3+5+8 ~ ' ~ ~ R+3+5+8 ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ R+3+5+8 ~ ' ~ ~ R+3+5+8 ~ ' ~ ~ ~ ~ |
stringsVel       : | 4 . . . ' . . 3 . ' . . 3 . ' . . . . | 4 . . . ' . . 3 . ' . . 3 . ' . . . . |
```
In classic fado there is no string section; when one is added (the orchestral recordings), it is a pad under the voice. A four-note cluster on beat 1, then two quiet re-bows on the 'and' of 2 (step 7) and the 'and' of 3 (step 11), so the pad follows the singer's breath rather than a bar line. The cello takes the root and the violins stay close to the voice's register without crossing it.

```pattern
style: fado
card: World-Europe/Strings/fado
genre: World-Europe
subgenre: fado
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-84
register: MIDI 48..84
strings[cluster] : | R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ R+3+5+8 ~ ' ~ ~ R+3+5+8 ~ ' R+3+5+8 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ R+3+5+8 ~ ' ~ ~ R+3+5+8 ~ ' ~ ~ ~ ~ |
stringsVel       : | 4 . . . ' 3 . 3 . ' . . 3 . ' 3 . . . | 4 . . . ' . . 3 . ' . . 3 . ' . . . . |
```
Varies verseCell1 in 2 steps: the section adds re-bows on beat 2 (step 5) and beat 4 (step 13) in the first bar, so the pad breathes with the singer's line instead of holding through the bar.

```pattern
style: fado
card: World-Europe/Strings/fado
genre: World-Europe
subgenre: fado
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-84
register: MIDI 48..84
strings[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ R+3+5+8 ~ ' R+3+5+8 ~ ~ ~ |
stringsVel       : | 4 . . . ' . . . . ' 4 . 3 . ' 5 . . . |
```
The first two beats are the plain pad; the last two are the cadence, with a re-bow on beat 3, the 'and' of 3 and beat 4, then the final chord is left to ring under the voice and the guitarra.

## 6. tarantella

```pattern
style: tarantella
card: World-Europe/Strings/tarantella
genre: World-Europe
subgenre: tarantella
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 152-184
register: MIDI 48..84
strings[triad] : | R+3+5 ~ ~ ' ~ ~ ~ ' R+3+5 ~ ~ ' ~ ~ ~ | R+3+5 ~ ~ ' ~ ~ ~ ' R+3+5 ~ ~ ' ~ ~ ~ |
stringsVel     : | 7 . . ' . . . ' 6 . . ' . . . | 7 . . ' . . . ' 6 . . ' . . . |
```
The tarantella string section doubles the organetto's harmony: one chord per dotted-quarter beat (steps 1 and 7), held for six steps, with the first violins on the melody an octave above and the viola and cello on this pad. The bow is short on the beat and the chord is left ringing.

```pattern
style: tarantella
card: World-Europe/Strings/tarantella
genre: World-Europe
subgenre: tarantella
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 152-184
register: MIDI 48..84
strings[triad] : | R+3+5 ~ ~ ' R+3+5 ~ ~ ' R+3+5 ~ ~ ' R+3+5 ~ ~ | R+3+5 ~ ~ ' ~ ~ ~ ' R+3+5 ~ ~ ' ~ ~ ~ |
stringsVel     : | 7 . . ' 5 . . ' 6 . . ' 5 . . | 7 . . ' . . . ' 6 . . ' . . . |
```
Varies verseCell1 in 2 steps: the section re-bows on the second eighth of each group (steps 4 and 10), the marcato answer the strings add when the B strain starts.

```pattern
style: tarantella
card: World-Europe/Strings/tarantella
genre: World-Europe
subgenre: tarantella
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 152-184
register: MIDI 48..84
strings[triad] : | R+3+5 ~ ~ ' ~ ~ ~ ' R+3+5 ~ ~ ' R+3+5 ~ R+3+5 |
stringsVel     : | 7 . . ' . . . ' 6 . . ' 7 . 8 |
```
The first group is the pad; the second group turns into a three-stroke lift on steps 7, 10 and 12, landing on the next strain as the dance accelerates.
