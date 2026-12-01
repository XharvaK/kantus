# Brazilian / Guitar: Pattern Figures

Structure-only idiomatic guitar figures for all eight Brazilian styles. Real timing and velocity come from recorded performances (see `_datasets/`); these blocks carry rhythm, density and voicing only. The 2/4 styles (samba, batucada, baiao, forro) are written on an eight-step sixteenth grid grouped 4+4. Partido-alto and samba-funk are barred in 4/4, as in the genre charts.

Each block has one `guitar[voicing]` lane plus a `guitarVel` lane, one token per step: `.` rest, `~` hold, `x` dead note, a degree or `+` stack on an attack, and a velocity digit under every attack. Groups are separated by `'` and bars by `|`. `[triad]` means exactly three notes and `[mono]` one note; the samba card takes the cavaquinho chair and sits in the upper register, the bossa card writes the batida as one lane with the root inside every shape, and both the batucada and samba-funk cards are single lines.

Only bossa-nova carries 8-bar test charts in this folder.

## 1. bossa-nova

```pattern
style: bossa-nova
card: Brazilian/Guitar/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-150
register: MIDI 45..76
guitar[triad] : | R+5+9 ~ ~ ~ ' . . R+5+9 . ' R+5+9 ~ ~ ~ ' . . R+5+9 . |
guitarVel     : | 6 . . . ' . . 5 . ' 6 . . . ' . . 5 . |
```
The bossa batida in a single lane: the thumb and fingers strike together on beat 1 and hold for a beat, answer on the 'and' of 2, restate on beat 3 and answer again on the 'and' of 4. The root is the bottom note of every shape, so the bass can lock to it, and the ninth is the colour on top.

```pattern
style: bossa-nova
card: Brazilian/Guitar/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-150
register: MIDI 45..76
guitar[triad] : | R+5+9 ~ ~ ~ ' . . R+5+9 R+5+9 ' R+5+9 ~ ~ ~ ' . . R+5+9 R+5+9 |
guitarVel     : | 6 . . . ' . . 5 4 ' 6 . . . ' . . 5 4 |
```
Varies verseCell1 in 2 steps: a short second answer lands on the 'a' of 2 and another on the 'a' of 4, which is how a bossa guitarist fills the gap left by the vocal line without adding a fill.

```pattern
style: bossa-nova
card: Brazilian/Guitar/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-150
register: MIDI 45..76
guitar[triad] : | R+5+9 ~ ~ ~ ' . . R+5+9 . ' R+5+9 ~ ~ ~ ' 3+7+9 ~ ~ ~ |
guitarVel     : | 6 . . . ' . . 5 . ' 6 . . . ' 5 . . . |
```
Beats 1 and 2 keep the batida. Beat 3 restates the chord and beat 4 moves to a rootless shape held to the bar line, the small harmonic lift a bossa player uses into the next section.

```pattern
style: bossa-nova
card: Brazilian/Guitar/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-138
progression: | Cmaj7 | Dm9 | Em7 | A7b9 | Dm9 | G13 | Cmaj7 | Bb13 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..76
guitar[triad] : | R+5+9 ~ ~ ~ ' . . R+5+9 . ' R+5+9 ~ ~ ~ ' . . R+5+9 . | R+5+9 ~ ~ ~ ' . . R+5+9 . ' R+5+9 ~ ~ ~ ' . . R+5+9 . | R+5+9 ~ ~ ~ ' . . R+b3+b7 . ' R+b3+5 ~ ~ ~ ' . . R+5+9 . | R+5+9 ~ ~ ~ ' . . R+5+9 . ' R+5+9 ~ ~ ~ ' . . R+3+b7 . | R+5+9 ~ ~ ~ ' . . R+5+9 . ' R+5+9 ~ ~ ~ ' . . R+5+9 . | R+5+9 ~ ~ ~ ' . . R+5+9 . ' R+5+9 ~ ~ ~ ' . . R+5+9 . | R+5+9 ~ ~ ~ ' . . R+5+9 . ' R+3+7 ~ ~ ~ ' . . R+5+9 . | R+5+9 ~ ~ ~ ' . . R+5+9 . ' R+3+b7 ~ R+3+5 ~ ' . R+3+b7 R+3+5 . |
guitarVel     : | 6 . . . ' . . 5 . ' 6 . . . ' . . 5 . | 6 . . . ' . . 5 . ' 6 . . . ' . . 5 . | 6 . . . ' . . 5 . ' 6 . . . ' . . 5 . | 6 . . . ' . . 5 . ' 6 . . . ' . . 4 . | 6 . . . ' . . 5 . ' 6 . . . ' . . 5 . | 6 . . . ' . . 5 . ' 6 . . . ' . . 5 . | 6 . . . ' . . 5 . ' 5 . . . ' . . 5 . | 6 . . . ' . . 5 . ' 6 . 4 . ' . 5 6 . |```
Verse8 over | Cmaj7 | Dm9 | Em7 | A7b9 | Dm9 | G13 | Cmaj7 | Bb13 |. Bars 1, 2, 5 and 6 play the plain batida with the ninth on top. Bar 3 (Em7) turns the 'and' of 2 and the beat-3 chord into minor shells with the flat third (2 steps). Bar 4 (A7b9) answers in its last group with a third and flat seventh on the 'and' of 4 (1 step). Bar 7 (Cmaj7) moves the beat-3 chord to a plain third and seventh (1 step). Bar 8 (Bb13) opens the last two beats: a third and flat seventh on beat 3, a third and fifth on the 'and' of 3, and the same pair answered on the 'e' and the 'and' of 4 (4 steps).

```pattern
style: bossa-nova
card: Brazilian/Guitar/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-138
progression: | Fmaj7 | Bb7 | Am7 | D7b9 | Gm7 | C7 | Fmaj7 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..76
guitar[triad] : | R+5+9 . R+5+9 . ' . . R+5+9 . ' R+5+9 . R+5+9 . ' . . R+5+9 . | R+5+9 . R+5+9 . ' . . R+5+9 . ' R+5+9 . R+5+9 . ' . . R+5+9 . | R+5+9 . R+5+9 . ' . . R+b3+b7 . ' R+b3+5 . R+5+9 . ' . . R+5+9 . | R+5+9 . R+5+9 . ' . . R+5+9 . ' R+5+9 . R+5+9 . ' . . R+3+b7 . | R+5+9 . R+5+9 . ' . . R+5+9 . ' R+5+9 . R+5+9 . ' . . R+5+9 . | R+5+9 . R+5+9 . ' . . R+5+9 . ' R+5+9 . R+5+9 . ' . . R+5+9 . | R+5+9 . R+5+9 . ' . . R+5+9 . ' R+3+7 . R+5+9 . ' . . R+5+9 . | R+5+9 . R+5+9 . ' . . R+5+9 . ' R+3+b7 . R+3+5 . ' . R+3+b7 R+3+5 . |
guitarVel     : | 7 . 5 . ' . . 6 . ' 7 . 5 . ' . . 6 . | 7 . 5 . ' . . 6 . ' 7 . 5 . ' . . 6 . | 7 . 5 . ' . . 6 . ' 7 . 5 . ' . . 6 . | 7 . 5 . ' . . 6 . ' 7 . 5 . ' . . 5 . | 7 . 5 . ' . . 6 . ' 7 . 5 . ' . . 6 . | 7 . 5 . ' . . 6 . ' 7 . 5 . ' . . 6 . | 7 . 5 . ' . . 6 . ' 6 . 5 . ' . . 6 . | 7 . 5 . ' . . 6 . ' 7 . 5 . ' . 6 7 . |```
Chorus8 over | Fmaj7 | Bb7 | Am7 | D7b9 | Gm7 | C7 | Fmaj7 | G7 |. The batida lifts to six attacks per bar, with accents on beats 1 and 3, so the verse's held shapes become a running comp and the total velocity rises by about a third. Bars 1, 2, 5 and 6 are identical. Bar 3 (Am7) turns the 'and' of 2 and beat 3 to minor shells with the flat third (2 steps). Bar 4 (D7b9) answers on the 'and' of 4 with a third and flat seventh (1 step). Bar 7 (Fmaj7) moves beat 3 to a plain third and seventh (1 step). Bar 8 (G7) opens the last two beats with the third and flat seventh on beat 3, the third and fifth on the 'and', and the same pair on the 'e' and 'and' of 4 (4 steps).


## 2. samba

```pattern
style: samba
card: Brazilian/Guitar/samba
genre: Brazilian
subgenre: samba
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-116
register: MIDI 55..84
guitar[triad] : | R+3+5 . . R+3+5 ' . . R+3+5 . |
guitarVel     : | 7 . . 6 ' . . 6 . |
```
The cavaquinho chair in 2/4: three-note shapes in the upper register on the 3+3+2 cell, beats 1 and 2 plus the 'and' of 1 and the 'and' of 2. Each stroke is short and damped with the palm, so the cell reads as percussion under the voice.

```pattern
style: samba
card: Brazilian/Guitar/samba
genre: Brazilian
subgenre: samba
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-116
register: MIDI 55..84
guitar[triad] : | R+3+5 . . R+5+8 ' . . R+3+5 R+3+5 |
guitarVel     : | 7 . . 5 ' . . 6 5 |
```
Varies verseCell1 in 2 steps: the 'a' of 1 opens to a fifth and octave shape and a fourth stroke answers on the 'a' of 2, the two changes that push the cell into the next bar.

```pattern
style: samba
card: Brazilian/Guitar/samba
genre: Brazilian
subgenre: samba
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-116
register: MIDI 55..84
guitar[triad] : | R+3+5 . . R+3+5 ' R+3+7 ~ ~ ~ |
guitarVel     : | 7 . . 6 ' 7 . . . |
```
Beat 1 keeps the cell. Beat 2 lands a third and seventh on the beat and holds it to the bar line, which is the cavaquinho's way of announcing the next chord rather than filling.


## 3. batucada

```pattern
style: batucada
card: Brazilian/Guitar/batucada
genre: Brazilian
subgenre: batucada
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
register: MIDI 40..64
guitar[mono] : | R x x 5 ' x x R x |
guitarVel    : | 6 2 2 4 ' 2 2 5 2 |
```
A bateria has no guitar; when the style is used inside a song, the guitar plays a low muted chank that doubles the tamborim's accents. Sixteenths on the root with dead notes between, a fifth on the 'a' of 1 and the root again on the 'and' of 2, all heavily damped.

```pattern
style: batucada
card: Brazilian/Guitar/batucada
genre: Brazilian
subgenre: batucada
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
register: MIDI 40..64
guitar[mono] : | R x 5 5 ' x x R 5 |
guitarVel    : | 6 2 4 4 ' 2 2 5 4 |
```
Varies verseCell1 in 2 steps: the 'and' of 1 becomes a real fifth instead of a dead note and the 'a' of 2 gets a fifth on top of the chank.

```pattern
style: batucada
card: Brazilian/Guitar/batucada
genre: Brazilian
subgenre: batucada
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
register: MIDI 40..64
guitar[mono] : | R x x 5 ' x x 5 x |
guitarVel    : | 6 2 2 4 ' 2 2 6 2 |
```
Beat 1 keeps the chank; beat 2 lifts the 'and' to a fifth and ends on a dead note, so the guitar drops out of the way of the parada.


## 4. partido-alto

```pattern
style: partido-alto
card: Brazilian/Guitar/partido-alto
genre: Brazilian
subgenre: partido-alto
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 45..76
guitar[triad] : | R+3+7 . . R+3+7 ' . . R+3+7 . ' . . R+3+7 . ' . . R+3+7 . |
guitarVel     : | 6 . . 5 ' . . 6 . ' . . 5 . ' . . 6 . |
```
The partido-alto guitar doubles the tamborim cell: attacks on beat 1, the 'a' of 1, the 'and' of 2, the 'and' of 3 and the 'and' of 4, with the third and seventh in the shape so the harmony is carried without a keyboard. The last sixteenth stays empty for the singer.

```pattern
style: partido-alto
card: Brazilian/Guitar/partido-alto
genre: Brazilian
subgenre: partido-alto
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 45..76
guitar[triad] : | R+3+7 . . R+3+7 ' . . R+3+7 R+3+5 ' . . R+3+7 . ' . . R+3+7 R+3+7 |
guitarVel     : | 6 . . 5 ' . . 6 4 ' . . 5 . ' . . 6 5 |
```
Varies verseCell1 in 2 steps: the 'a' of 2 becomes a fifth shape and the last sixteenth gets a short chord, the answer that sets up the response group's entry.

```pattern
style: partido-alto
card: Brazilian/Guitar/partido-alto
genre: Brazilian
subgenre: partido-alto
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 45..76
guitar[triad] : | R+3+7 . . R+3+7 ' . . R+3+7 . ' R+3+7 ~ ~ ~ ' R+3+5 ~ ~ ~ |
guitarVel     : | 6 . . 5 ' . . 6 . ' 6 . . . ' 5 . . . |
```
Beats 1 and 2 keep the cell. Beat 3 restates the chord and holds it, and beat 4 answers with a fifth shape held to the bar line, so the circle lands together on the next downbeat.


## 5. baiao

```pattern
style: baiao
card: Brazilian/Guitar/baiao
genre: Brazilian
subgenre: baiao
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
register: MIDI 45..79
guitar[triad] : | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . |
guitarVel     : | 7 . 5 . ' 6 . 5 . |
```
The baião violão: a three-note shape on every 8th, low on beat 1 and lighter on the offbeat, with the wrist muting the strings between strokes. There is no 3+3+2 here; the guitar is a two-beat chank that sits beside the zabumba rather than imitating it.

```pattern
style: baiao
card: Brazilian/Guitar/baiao
genre: Brazilian
subgenre: baiao
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
register: MIDI 45..79
guitar[triad] : | R+3+5 . R+3+5 R+5+8 ' R+3+5 . R+3+5 R+3+5 |
guitarVel     : | 7 . 5 5 ' 6 . 5 4 |
```
Varies verseCell1 in 2 steps: a fifth and octave lands on the 'a' of 1 and the 'a' of 2 answers with a short chord, the pair that makes the bar lean forward.

```pattern
style: baiao
card: Brazilian/Guitar/baiao
genre: Brazilian
subgenre: baiao
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
register: MIDI 45..79
guitar[triad] : | R+3+5 . R+3+5 . ' R+3+5 R+3+7 ~ ~ |
guitarVel     : | 7 . 5 . ' 6 5 . . |
```
Beat 1 keeps the chank. Beat 2 strikes the chord on the beat and again on the 'e', then holds the third and seventh to the bar line over the zabumba's pickup.


## 6. forro

```pattern
style: forro
card: Brazilian/Guitar/forro
genre: Brazilian
subgenre: forro
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 110-150
register: MIDI 48..79
guitar[triad] : | R+3+5 R+3+5 . R+3+5 ' . R+3+5 R+3+5 . |
guitarVel     : | 7 4 . 5 ' . 5 4 . |
```
Forró guitar is busier than baião: five strokes in the bar, two pairs of consecutive sixteenths, all short and muted, so the violão reads as another drum beside the zabumba. The shapes stay in the middle register under the accordion.

```pattern
style: forro
card: Brazilian/Guitar/forro
genre: Brazilian
subgenre: forro
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 110-150
register: MIDI 48..79
guitar[triad] : | R+3+5 R+3+5 R+5+8 R+3+5 ' . R+3+5 R+3+5 R+3+5 |
guitarVel     : | 7 4 4 5 ' . 5 4 5 |
```
Varies verseCell1 in 2 steps: a fifth and octave lands on the 'and' of 1 and the 'a' of 2 gets a fourth stroke, which is how the guitar answers the accordion's short phrase.

```pattern
style: forro
card: Brazilian/Guitar/forro
genre: Brazilian
subgenre: forro
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 110-150
register: MIDI 48..79
guitar[triad] : | R+3+5 R+3+5 . R+3+5 ' R+3+5 ~ ~ ~ |
guitarVel     : | 7 4 . 5 ' 7 . . . |
```
Beat 1 keeps the push. Beat 2 lands one chord on the beat and holds it, leaving the second half of the bar to the triangle and the accordion's turn.


## 7. mpb

```pattern
style: mpb
card: Brazilian/Guitar/mpb
genre: Brazilian
subgenre: mpb
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-100
register: MIDI 43..76
guitar[triad] : | R+3+7 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
guitarVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
The MPB violão: two long chords per bar, one on beat 1 and one on beat 3, each held for a full beat pair, with the bass note on the bottom and the colour tones on top. The guitar carries the harmony and leaves the melody to the voice.

```pattern
style: mpb
card: Brazilian/Guitar/mpb
genre: Brazilian
subgenre: mpb
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-100
register: MIDI 43..76
guitar[triad] : | R+3+7 ~ ~ ~ ' ~ ~ R+3+7 ~ ' 3+5+8 ~ ~ ~ ' ~ ~ R+5+9 ~ |
guitarVel     : | 6 . . . ' . . 4 . ' 5 . . . ' . . 4 . |
```
Varies verseCell1 in 2 steps: a short chord answers on the 'and' of 2 and another on the 'and' of 4, the small movement a violão player adds under the second half of a verse.

```pattern
style: mpb
card: Brazilian/Guitar/mpb
genre: Brazilian
subgenre: mpb
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-100
register: MIDI 43..76
guitar[triad] : | R+3+7 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' R+7+9 ~ ~ ~ |
guitarVel     : | 6 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
Beats 1 and 2 hold the opening chord. Beat 3 moves to the colour voicing and beat 4 lands a rootless shape held to the bar line, the harmonic turn into the bridge.


## 8. samba-funk

```pattern
style: samba-funk
card: Brazilian/Guitar/samba-funk
genre: Brazilian
subgenre: samba-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-120
register: MIDI 40..72
guitar[mono] : | R x x R ' . x R x ' R x 5 . ' x R . 5 |
guitarVel    : | 6 2 2 4 ' . 2 5 2 ' 6 2 3 . ' 2 5 . 4 |
```
The samba-funk guitar doubles the bass riff rather than comping chords: a single line of roots, fifths and dead notes in sixteenths, played with the palm resting on the strings so the mutes are as loud as the notes. The riff locks to the kick's syncopation.

```pattern
style: samba-funk
card: Brazilian/Guitar/samba-funk
genre: Brazilian
subgenre: samba-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-120
register: MIDI 40..72
guitar[mono] : | R x x R ' 5 x R x ' R x 5 x ' x R . 5 |
guitarVel    : | 6 2 2 4 ' 3 2 5 2 ' 6 2 3 2 ' 2 5 . 4 |
```
Varies verseCell1 in 2 steps: the 'e' of 2 becomes a fifth and the 'a' of 3 turns into a mute, which shortens the riff before the repeat.

```pattern
style: samba-funk
card: Brazilian/Guitar/samba-funk
genre: Brazilian
subgenre: samba-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-120
register: MIDI 40..72
guitar[mono] : | R x x R ' . x R x ' R x 5 R ' x 5 ~ ~ |
guitarVel    : | 6 2 2 4 ' . 2 5 2 ' 6 2 3 5 ' 2 6 . . |
```
Beats 1 and 2 keep the riff. Beat 3 climbs to the fifth on the 'a' and beat 4 lands a fifth on the 'e' and holds it, so the guitar hangs on the note the horns enter on.

