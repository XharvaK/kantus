# Balkan / Strings: Pattern Figures

Structure-only string-section figures for the twelve Balkan styles. The section is a violin family layer, or a taraf violin and cello: it sustains the drone where the dance needs weight, re-attacks at the group heads, and leaves the ornaments to the clarinet or the lead violin. Pitched lanes use one token per 16th step: `.` rest, `~` hold, a degree or `+` stack on an attack. Every lane has a `stringsVel` lane, `'` separates groups and `|` bars. Voicings: `[open5]` root and fifth, `[cluster]` three to six, `[mono]` one note. Real timing and velocity come from recorded players (see `sources.md`); these blocks carry bowing, voicing and register only.

## 1. kopanitsa

```pattern
style: kopanitsa
card: Balkan/Strings/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: verseCell1
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 124-146
register: MIDI 48..79
strings[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ |
stringsVel       : | 5 . . . ' . . . . ' 6 . . . . . ' . . . . ' 5 . . . |
```
Kopanitsa strings: a sustained root, fifth and octave pad on 1, held through the two short groups, re-attacked on the long group (9), and re-attacked again on 19; the bow changes only at the group heads.

```pattern
style: kopanitsa
card: Balkan/Strings/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: verseCell2
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 124-146
register: MIDI 48..79
strings[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ |
stringsVel       : | 5 . . . ' . . . . ' 6 . . . . . ' 5 . . . ' 5 . . . |
```
Varies verseCell1 in 1 step: a re-attack on 15 adds the third inside the fourth group.

```pattern
style: kopanitsa
card: Balkan/Strings/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: turnaround
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 124-146
register: MIDI 48..79
strings[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ |
stringsVel       : | 5 . . . ' . . . . ' 6 . . . . . ' 5 . . . ' 6 . . . |
```
The first two groups keep the pad; the long group is re-attacked on 9, the fourth group takes a chord on 15, and the last group opens to a four-note chord on 19.

```pattern
style: kopanitsa
card: Balkan/Strings/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: verse8
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 124-146
progression: | Dm | Dm | Gm | Dm | A7 | Dm | Gm | A7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..79
strings[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ R+5+8 ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ R+5+8 ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ R+5+8 ~ ' ~ ~ R+5+8 ~ ' R+5+8 ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ |
stringsVel       : | 5 . . . ' . . . . ' 6 . . . . . ' . . . . ' 5 . . . | 5 . . . ' . . . . ' 6 . . . . . ' . . . . ' 5 . . . | 5 . . . ' . . . . ' 6 . . . 5 . ' . . . . ' 5 . . . | 5 . . . ' . . . . ' 6 . . . . . ' . . . . ' 5 . 5 . | 5 . . . ' . . . . ' 6 . . . . . ' . . . . ' 5 . . . | 5 . . . ' . . . . ' 6 . . . . . ' . . . . ' 5 . . . | 5 . . . ' . . . . ' 6 . . . 5 . ' . . 5 . ' 5 . . . | 5 . . . ' . . . . ' 6 . . . . . ' 6 . . . ' 6 . . . |
```
Bars 1, 2, 5 and 6 hold the sustained pad. Bar 3 re-attacks on 13 inside the 3-group. Bar 4 answers on 21 in the last group. Bar 7 re-attacks on 13 and 17. Bar 8 fills the last two groups with a chord on 15 held and a four-note chord on 19 held to the bar line.

```pattern
style: kopanitsa
card: Balkan/Strings/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: chorus8
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 124-146
progression: | Dm | Bb | Gm | A7 | Dm | Bb | Gm | A7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..79
strings[cluster] : | R+5+8+9 ~ . . ' R+5+8 ~ . . ' R+5+8+9 ~ ~ . . . ' R+5+8 ~ . . ' R+5+8+9 ~ . . | R+5+8+9 ~ . . ' R+5+8 ~ . . ' R+5+8+9 ~ ~ . . . ' R+5+8 ~ . . ' R+5+8+9 ~ . . | R+5+8+9 ~ . . ' R+5+8 ~ . . ' R+5+8+9 ~ ~ . R+5+8+9 . ' R+5+8 ~ . . ' R+5+8+9 ~ . . | R+5+8+9 ~ . . ' R+5+8 ~ . . ' R+5+8+9 ~ ~ . . . ' R+5+8 ~ . . ' R+5+8+9 ~ R+5+8 . | R+5+8+9 ~ . . ' R+5+8 ~ . . ' R+5+8+9 ~ ~ . . . ' R+5+8 ~ . . ' R+5+8+9 ~ . . | R+5+8+9 ~ . . ' R+5+8 ~ . . ' R+5+8+9 ~ ~ . . . ' R+5+8 ~ . . ' R+5+8+9 ~ . . | R+5+8+9 ~ . . ' R+5+8 ~ . . ' R+5+8+9 ~ ~ . R+5+8+9 . ' R+5+8 ~ R+5+8 . ' R+5+8+9 ~ . . | R+5+8+9 ~ . . ' R+5+8 ~ . . ' R+5+8+9 ~ ~ . . . ' R+5+8+9 ~ . . ' R+5+8 ~ . R+5+8+9 |
stringsVel       : | 7 . . . ' 6 . . . ' 7 . . . . . ' 6 . . . ' 7 . . . | 7 . . . ' 6 . . . ' 7 . . . . . ' 6 . . . ' 7 . . . | 7 . . . ' 6 . . . ' 7 . . . 6 . ' 6 . . . ' 7 . . . | 7 . . . ' 6 . . . ' 7 . . . . . ' 6 . . . ' 7 . 7 . | 7 . . . ' 6 . . . ' 7 . . . . . ' 6 . . . ' 7 . . . | 7 . . . ' 6 . . . ' 7 . . . . . ' 6 . . . ' 7 . . . | 7 . . . ' 6 . . . ' 7 . . . 6 . ' 6 . 6 . ' 7 . . . | 7 . . . ' 6 . . . ' 7 . . . . . ' 7 . . . ' 7 . . 7 |
```
The chorus raises the pad an octave and adds a ninth, with re-attacks on all five group heads. Bars 1, 2, 5 and 6 are identical. Bar 3 re-attacks on 13. Bar 4 answers on 21. Bar 7 re-attacks on 13 and 17. Bar 8 raises the chords on 15 and 19 to four notes and adds a four-note chord on 22 for the lift.

## 2. ruchenitsa

```pattern
style: ruchenitsa
card: Balkan/Strings/ruchenitsa
genre: Balkan
subgenre: ruchenitsa
part: verseCell1
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 150-172
register: MIDI 50..81
strings[cluster] : | R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ~ ~ |
stringsVel       : | 5 . . . ' 5 . . . ' 6 . . . . . |
```
Ruchenitsa strings: a pad on 1 and a re-attack on 5, both held four steps, and a third pad on 9 held through the 3-group.

```pattern
style: ruchenitsa
card: Balkan/Strings/ruchenitsa
genre: Balkan
subgenre: ruchenitsa
part: verseCell2
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 150-172
register: MIDI 50..81
strings[cluster] : | R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ R+3+5+8 ~ |
stringsVel       : | 5 . . . ' 5 . . . ' 6 . . . 5 . |
```
Varies verseCell1 in 1 step: a re-attack on 13 adds the third at the end of the 3-group.

```pattern
style: ruchenitsa
card: Balkan/Strings/ruchenitsa
genre: Balkan
subgenre: ruchenitsa
part: turnaround
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 150-172
register: MIDI 50..81
strings[cluster] : | R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ R+3+5+8 ~ R+5+8 ~ |
stringsVel       : | 5 . . . ' 5 . . . ' 6 . 5 . 6 . |
```
The first two groups keep their pads; the 3-group answers with a four-note chord on 11 and a final attack on 13.

## 3. lesnoto

```pattern
style: lesnoto
card: Balkan/Strings/lesnoto
genre: Balkan
subgenre: lesnoto
part: verseCell1
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 96-118
register: MIDI 45..76
strings[cluster] : | R+5+8 ~ ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ |
stringsVel       : | 4 . . . . . ' 4 . . . ' 5 . . . |
```
Lesnoto strings: a low root, fifth and octave drone on 1 held through the long six-step group, then on 7 and 11; the bow changes only at the group heads.

```pattern
style: lesnoto
card: Balkan/Strings/lesnoto
genre: Balkan
subgenre: lesnoto
part: verseCell2
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 96-118
register: MIDI 45..76
strings[cluster] : | R+5+8 ~ ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ |
stringsVel       : | 4 . . . . . ' 4 . . . ' 5 . . . |
```
Varies verseCell1 in 1 step: the pad on 7 adds the octave for a thicker middle group.

```pattern
style: lesnoto
card: Balkan/Strings/lesnoto
genre: Balkan
subgenre: lesnoto
part: turnaround
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 96-118
register: MIDI 45..76
strings[cluster] : | R+5+8 ~ ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ . . |
stringsVel       : | 4 . . . . . ' 4 . . . ' 5 . . . |
```
The long first group and the second group keep their pads; the last pad adds the octave on 11 and cuts off after two steps.

## 4. daichovo

```pattern
style: daichovo
card: Balkan/Strings/daichovo
genre: Balkan
subgenre: daichovo
part: verseCell1
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 128-148
register: MIDI 50..81
strings[cluster] : | R+5+8 ~ . . ' R+5+8 . . . ' R+5+8 ~ . . ' R+5+8 ~ ~ . . . |
stringsVel       : | 5 . . . ' 5 . . . ' 5 . . . ' 6 . . . . . |
```
Daichovo strings: a pad on each of the first three heads (1, 5, 9) and a longer pad on 13 that rings through the long group.

```pattern
style: daichovo
card: Balkan/Strings/daichovo
genre: Balkan
subgenre: daichovo
part: verseCell2
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 128-148
register: MIDI 50..81
strings[cluster] : | R+5+8 ~ . . ' R+5+8 . . . ' R+5+8 ~ . . ' R+5+8 ~ ~ . R+5+8 . |
stringsVel       : | 5 . . . ' 5 . . . ' 5 . . . ' 6 . . . 5 . |
```
Varies verseCell1 in 1 step: a re-attack on 17 answers inside the long group.

```pattern
style: daichovo
card: Balkan/Strings/daichovo
genre: Balkan
subgenre: daichovo
part: turnaround
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 128-148
register: MIDI 50..81
strings[cluster] : | R+5+8 ~ . . ' R+5+8 . . . ' R+5+8 ~ R+3+5+8 . ' R+5+8 ~ ~ . R+5+8 ~ |
stringsVel       : | 5 . . . ' 5 . . . ' 5 . 5 . ' 6 . . . 6 . |
```
The first two groups keep the anchor; the third group adds the third on 11 and the long group restates 13 and holds 17.

## 5. elenino-horo

```pattern
style: elenino-horo
card: Balkan/Strings/elenino-horo
genre: Balkan
subgenre: elenino-horo
part: verseCell1
meter: 13/8
grouping: 4+4+4+4+4+6
grid: 16th
tempo: 138-160
register: MIDI 52..83
strings[cluster] : | R+5+8 ~ . . ' R+5+8 ~ . . ' R+5+8 ~ . . ' R+5+8 ~ . . ' R+5+8 ~ . . ' R+5+8 ~ ~ . . . |
stringsVel       : | 5 . . . ' 5 . . . ' 5 . . . ' 5 . . . ' 5 . . . ' 6 . . . . . |
```
Elenino strings: a pad on each of the six group heads, held two steps on the short groups and through the start of the long group.

```pattern
style: elenino-horo
card: Balkan/Strings/elenino-horo
genre: Balkan
subgenre: elenino-horo
part: verseCell2
meter: 13/8
grouping: 4+4+4+4+4+6
grid: 16th
tempo: 138-160
register: MIDI 52..83
strings[cluster] : | R+5+8 ~ . . ' R+5+8 ~ . . ' R+5+8 ~ . . ' R+5+8 ~ . . ' R+5+8 ~ . . ' R+5+8 ~ ~ . R+5+8 . |
stringsVel       : | 5 . . . ' 5 . . . ' 5 . . . ' 5 . . . ' 5 . . . ' 6 . . . 5 . |
```
Varies verseCell1 in 1 step: a re-attack on 25 closes the long group.

```pattern
style: elenino-horo
card: Balkan/Strings/elenino-horo
genre: Balkan
subgenre: elenino-horo
part: turnaround
meter: 13/8
grouping: 4+4+4+4+4+6
grid: 16th
tempo: 138-160
register: MIDI 52..83
strings[cluster] : | R+5+8 ~ . . ' R+5+8 ~ . . ' R+5+8 ~ . . ' R+5+8 ~ . . ' R+5+8 ~ R+3+5+8 . ' R+5+8 ~ ~ . R+5+8 ~ |
stringsVel       : | 5 . . . ' 5 . . . ' 5 . . . ' 5 . . . ' 5 . 5 . ' 6 . . . 5 . |
```
The first four groups keep the anchor; the fifth group adds the third on 19, and the long group restates 21 and 25.

## 6. paidushko

```pattern
style: paidushko
card: Balkan/Strings/paidushko
genre: Balkan
subgenre: paidushko
part: verseCell1
meter: 5/8
grouping: 4+6
grid: 16th
tempo: 150-172
register: MIDI 48..79
strings[open5] : | R+5 ~ . . ' R+5 ~ . . . . |
stringsVel     : | 5 . . . ' 5 . . . . . |
```
Paidushko strings: an open-fifth pad on 1 and a second on 5, each held two steps; the end of the long group is silent so the limp stays audible.

```pattern
style: paidushko
card: Balkan/Strings/paidushko
genre: Balkan
subgenre: paidushko
part: verseCell2
meter: 5/8
grouping: 4+6
grid: 16th
tempo: 150-172
register: MIDI 48..79
strings[open5] : | R+5 ~ R+5 . ' R+5 ~ . . . . |
stringsVel     : | 5 . 4 . ' 5 . . . . . |
```
Varies verseCell1 in 1 step: a short pad on 3 answers inside the short group.

```pattern
style: paidushko
card: Balkan/Strings/paidushko
genre: Balkan
subgenre: paidushko
part: turnaround
meter: 5/8
grouping: 4+6
grid: 16th
tempo: 150-172
register: MIDI 48..79
strings[open5] : | R+5 ~ . . ' R+5 ~ R+5 ~ . . |
stringsVel     : | 5 . . . ' 5 . 5 . . . |
```
The short group keeps its pad; the long group holds 5 and adds a pad on 7 held two steps.

## 7. pravo-horo

```pattern
style: pravo-horo
card: Balkan/Strings/pravo-horo
genre: Balkan
subgenre: pravo-horo
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
register: MIDI 50..81
strings[open5] : | R+5 ~ . . ' . . R+5 ~ |
stringsVel     : | 5 . . . ' . . 5 . |
```
Pravo strings: a pad on 1 held two steps and a lifted pad on 7 held two steps, with beat 2 answered rather than marked on every eighth.

```pattern
style: pravo-horo
card: Balkan/Strings/pravo-horo
genre: Balkan
subgenre: pravo-horo
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
register: MIDI 50..81
strings[open5] : | R+5 ~ . . ' R+5 . R+5 ~ |
stringsVel     : | 5 . . . ' 4 . 5 . |
```
Varies verseCell1 in 1 step: a short pad on 5 marks the second beat.

```pattern
style: pravo-horo
card: Balkan/Strings/pravo-horo
genre: Balkan
subgenre: pravo-horo
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
register: MIDI 50..81
strings[open5] : | R+5 ~ . . ' R+5 . R+5 . |
stringsVel     : | 5 . . . ' 5 . 5 . |
```
Beat 1 keeps its pad; the second beat takes a pad on 5 and a short lift on 7, with the last eighth silent.

## 8. cocek

```pattern
style: cocek
card: Balkan/Strings/cocek
genre: Balkan
subgenre: cocek
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 45..76
strings[open5] : | R+5 ~ . . ' . . R+5 . ' R+5 ~ . . ' R+5 . R+5 . |
stringsVel     : | 6 . . . ' . . 5 . ' 6 . . . ' 5 . 6 . |
```
Cocek strings: open-fifth double stops on 1, 7 and 9, and a short pair on 13 and 15, following the dance's displaced accents rather than the offbeats.

```pattern
style: cocek
card: Balkan/Strings/cocek
genre: Balkan
subgenre: cocek
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 45..76
strings[open5] : | R+5 ~ . . ' R+5 . R+5 . ' R+5 ~ . . ' R+5 . R+5 . |
stringsVel     : | 6 . . . ' 5 . 5 . ' 6 . . . ' 5 . 6 . |
```
Varies verseCell1 in 1 step: a short double stop on 5 fills the gap before the second accent.

```pattern
style: cocek
card: Balkan/Strings/cocek
genre: Balkan
subgenre: cocek
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 45..76
strings[open5] : | R+5 ~ . . ' . . R+5 . ' R+5 ~ R+5 . ' R+5 ~ R+5 . |
stringsVel     : | 6 . . . ' . . 5 . ' 6 . 5 . ' 6 . 6 . |
```
The first two beats keep their double stops; the last two beats add one on 11, restate 13 and hold it through the bar line.

## 9. serbian-brass

```pattern
style: serbian-brass
card: Balkan/Strings/serbian-brass
genre: Balkan
subgenre: serbian-brass
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 120-140
register: MIDI 55..84
strings[mono] : | R . 3 . ' 5 . 3 . |
stringsVel    : | 6 . 5 . ' 6 . 5 . |
```
Serbian brass strings, an optional unison violin line: root, third, fifth and third on the four eighths, doubling the trumpet's outline rather than the tuba.

```pattern
style: serbian-brass
card: Balkan/Strings/serbian-brass
genre: Balkan
subgenre: serbian-brass
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 120-140
register: MIDI 55..84
strings[mono] : | R . 3 . ' 5 . 3 R |
stringsVel    : | 6 . 5 . ' 6 . 5 5 |
```
Varies verseCell1 in 1 step: the line closes on the root at 8 instead of the third.

```pattern
style: serbian-brass
card: Balkan/Strings/serbian-brass
genre: Balkan
subgenre: serbian-brass
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 120-140
register: MIDI 55..84
strings[mono] : | R . 3 . ' 5 R 3 ~ |
stringsVel    : | 6 . 5 . ' 6 5 5 . |
```
The first beat keeps the outline; the second beat adds a root on 6 and holds 7 through the tune change.

## 10. romanian-hora

```pattern
style: romanian-hora
card: Balkan/Strings/romanian-hora
genre: Balkan
subgenre: romanian-hora
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-116
register: MIDI 48..79
strings[cluster] : | R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ |
stringsVel       : | 5 . . . ' 4 . . . ' 5 . . . |
```
Romanian hora strings: a root, fifth and octave pad on each beat, held through the beat, with the first beat the heaviest.

```pattern
style: romanian-hora
card: Balkan/Strings/romanian-hora
genre: Balkan
subgenre: romanian-hora
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-116
register: MIDI 48..79
strings[cluster] : | R+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ |
stringsVel       : | 5 . . . ' 4 . . . ' 5 . . . |
```
Varies verseCell1 in 1 step: the middle pad adds the octave for a thicker second beat.

```pattern
style: romanian-hora
card: Balkan/Strings/romanian-hora
genre: Balkan
subgenre: romanian-hora
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-116
register: MIDI 48..79
strings[cluster] : | R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ . . |
stringsVel       : | 5 . . . ' 4 . . . ' 5 . . . |
```
The first two beats keep their pads; the last pad cuts off after two steps so the next strain starts clean.

## 11. sirba

```pattern
style: sirba
card: Balkan/Strings/sirba
genre: Balkan
subgenre: sirba
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-164
register: MIDI 52..83
strings[open5] : | . . R+5 . ' . . R+5 R+5 |
stringsVel     : | . . 4 . ' . . 5 5 |
```
Sirba strings: short open-fifth double stops on 3, 7 and 8, with the first beat left to the bass so the running dance stays light.

```pattern
style: sirba
card: Balkan/Strings/sirba
genre: Balkan
subgenre: sirba
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-164
register: MIDI 52..83
strings[open5] : | R+5 . R+5 . ' . . R+5 R+5 |
stringsVel     : | 5 . 4 . ' . . 5 5 |
```
Varies verseCell1 in 1 step: a double stop on 1 doubles the bass root.

```pattern
style: sirba
card: Balkan/Strings/sirba
genre: Balkan
subgenre: sirba
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-164
register: MIDI 52..83
strings[open5] : | R+5 . R+5 . ' . . R+5 R+5 |
stringsVel     : | 5 . 4 . ' . . 5 5 |
```
Both beats take double stops, with the pair on 7 and 8 pushing into the next bar.

## 12. kalamatianos

```pattern
style: kalamatianos
card: Balkan/Strings/kalamatianos
genre: Balkan
subgenre: kalamatianos
part: verseCell1
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 108-132
register: MIDI 48..79
strings[cluster] : | R+5+8 ~ R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ |
stringsVel       : | 5 . 4 . . . ' 5 . . . ' 6 . . . |
```
Kalamatianos strings: a pad on each group head (1, 7 and 11), an answer on 3 inside the long first group, and the group held through so the clarinet keeps the space above.

```pattern
style: kalamatianos
card: Balkan/Strings/kalamatianos
genre: Balkan
subgenre: kalamatianos
part: verseCell2
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 108-132
register: MIDI 48..79
strings[cluster] : | R+5+8 ~ R+5+8 R+3+5+8 ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ |
stringsVel       : | 5 . 4 5 . . ' 5 . . . ' 6 . . . |
```
Varies verseCell1 in 1 step: a four-note chord on 4 adds the third inside the long group.

```pattern
style: kalamatianos
card: Balkan/Strings/kalamatianos
genre: Balkan
subgenre: kalamatianos
part: turnaround
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 108-132
register: MIDI 48..79
strings[cluster] : | R+5+8 ~ R+5+8 ~ ~ ~ ' R+5+8 ~ R+5+8 ~ ' R+5+8 ~ R+5+8 ~ |
stringsVel       : | 5 . 4 . . . ' 5 . 5 . ' 6 . 4 . |
```
The long first group keeps its pad; the second group adds a re-attack on 9 and the last pad holds 13.
