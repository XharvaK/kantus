# Balkan / Horns: Pattern Figures

Structure-only horn-section figures for the twelve Balkan styles. The section is a wedding-band or brass-band layer: it punches the group heads that the clarinet leaves, holds the long group where the dance needs weight, and stays out of the lead's register. Pitched lanes use one token per 16th step: `.` rest, `~` hold, a degree or `+` stack on an attack. Every lane has a `hornsVel` lane, `'` separates groups and `|` bars. Voicings: `[triad]` three notes, `[shell]` root, third and seventh, `[cluster]` three to six. Real timing and velocity come from recorded players (see `sources.md`); these blocks carry section rhythm, voicing and register only.

## 1. kopanitsa

```pattern
style: kopanitsa
card: Balkan/Horns/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: verseCell1
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 124-146
register: MIDI 46..74
horns[triad] : | R+3+5 ~ ~ . ' . . . . ' R+3+5 ~ ~ ~ . . ' . . . . ' R+3+5 ~ ~ . |
hornsVel     : | 6 . . . ' . . . . ' 6 . . . . . ' . . . . ' 5 . . . |
```
Wedding-band horn section anchor: a three-note stab on the first group head (1), a longer chord on the long group (9), and a short answer on 19, with the section breathing between them.

```pattern
style: kopanitsa
card: Balkan/Horns/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: verseCell2
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 124-146
register: MIDI 46..74
horns[triad] : | R+3+5 ~ ~ . ' . . . . ' R+3+5 ~ ~ ~ . . ' R+3+5 . . . ' R+3+5 ~ ~ . |
hornsVel     : | 6 . . . ' . . . . ' 6 . . . . . ' 5 . . . ' 5 . . . |
```
Varies verseCell1 in 1 step: a short stab on 15 answers inside the fourth group before the fifth-group chord.

```pattern
style: kopanitsa
card: Balkan/Horns/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: turnaround
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 124-146
register: MIDI 46..74
horns[triad] : | R+3+5 ~ ~ . ' . . . . ' R+3+5 ~ ~ ~ . . ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ |
hornsVel     : | 6 . . . ' . . . . ' 6 . . . . . ' 6 . . . ' 5 . . . |
```
Groups 1 and 2 keep the anchor; the long group holds through 12, and the last two groups carry a stab on 15 and a chord on 19 held to the bar line.

```pattern
style: kopanitsa
card: Balkan/Horns/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: verse8
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 124-146
progression: | Dm | Dm | Gm | Dm | A7 | Dm | Gm | A7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 46..74
horns[triad] : | R+3+5 ~ ~ . ' . . . . ' R+3+5 ~ ~ ~ . . ' . . . . ' R+3+5 ~ ~ . | R+3+5 ~ ~ . ' . . . . ' R+3+5 ~ ~ ~ . . ' . . . . ' R+3+5 ~ ~ . | R+3+5 ~ ~ . ' . . . . ' R+3+5 ~ ~ ~ R+3+5 . ' . . . . ' R+3+5 ~ ~ . | R+3+5 ~ ~ . ' . . . . ' R+3+5 ~ ~ ~ . . ' . . . . ' R+3+5 R+3+5 ~ R+3+5 | R+3+5 ~ ~ . ' . . . . ' R+3+5 ~ ~ ~ . . ' . . . . ' R+3+5 ~ ~ . | R+3+5 ~ ~ . ' . . . . ' R+3+5 ~ ~ ~ . . ' . . . . ' R+3+5 ~ ~ . | R+3+5 ~ ~ . ' . . . . ' R+3+5 ~ ~ ~ R+3+5 . ' . R+3+5 . . ' R+3+5 ~ ~ . | R+3+5 ~ ~ . ' . . . . ' R+3+5 ~ ~ ~ . . ' R+3+5 ~ . . ' R+3+5 ~ ~ R+3+5 |
hornsVel     : | 6 . . . ' . . . . ' 6 . . . . . ' . . . . ' 5 . . . | 6 . . . ' . . . . ' 6 . . . . . ' . . . . ' 5 . . . | 6 . . . ' . . . . ' 6 . . . 5 . ' . . . . ' 5 . . . | 6 . . . ' . . . . ' 6 . . . . . ' . . . . ' 5 6 . 5 | 6 . . . ' . . . . ' 6 . . . . . ' . . . . ' 5 . . . | 6 . . . ' . . . . ' 6 . . . . . ' . . . . ' 5 . . . | 6 . . . ' . . . . ' 6 . . . 6 . ' . 5 . . ' 5 . . . | 6 . . . ' . . . . ' 6 . . . . . ' 6 . . . ' 6 . . 5 |
```
Bars 1, 2, 5 and 6 hold the section anchor. Bar 3 adds a short stab on 13 inside the 3-group. Bar 4 answers in the last group on 20 and 22. Bar 7 adds stabs on 13 and 16. Bar 8 fills the last two groups with a chord on 15 held two steps and a stab on 22.

```pattern
style: kopanitsa
card: Balkan/Horns/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: chorus8
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 124-146
progression: | Dm | Bb | Gm | A7 | Dm | Bb | Gm | A7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 46..74
horns[cluster] : | R+3+5+8 ~ . . ' R+3+5 ~ . . ' R+3+5+8 ~ ~ . . . ' R+3+5 ~ . . ' R+3+5+8 ~ . . | R+3+5+8 ~ . . ' R+3+5 ~ . . ' R+3+5+8 ~ ~ . . . ' R+3+5 ~ . . ' R+3+5+8 ~ . . | R+3+5+8 ~ . . ' R+3+5 ~ . . ' R+3+5+8 ~ ~ . R+3+5+8 . ' R+3+5 ~ . . ' R+3+5+8 ~ . . | R+3+5+8 ~ . . ' R+3+5 ~ . . ' R+3+5+8 ~ ~ . . . ' R+3+5 ~ . . ' R+3+5+8 ~ R+3+5 . | R+3+5+8 ~ . . ' R+3+5 ~ . . ' R+3+5+8 ~ ~ . . . ' R+3+5 ~ . . ' R+3+5+8 ~ . . | R+3+5+8 ~ . . ' R+3+5 ~ . . ' R+3+5+8 ~ ~ . . . ' R+3+5 ~ . . ' R+3+5+8 ~ . . | R+3+5+8 ~ . . ' R+3+5 ~ . . ' R+3+5+8 ~ ~ . R+3+5+8 . ' R+3+5 ~ R+3+5 . ' R+3+5+8 ~ . . | R+3+5+8 ~ . . ' R+3+5 ~ . . ' R+3+5+8 ~ ~ . . . ' R+3+5+8 ~ . . ' R+3+5 ~ . R+3+5+8 |
hornsVel       : | 7 . . . ' 6 . . . ' 7 . . . . . ' 6 . . . ' 7 . . . | 7 . . . ' 6 . . . ' 7 . . . . . ' 6 . . . ' 7 . . . | 7 . . . ' 6 . . . ' 7 . . . 6 . ' 6 . . . ' 7 . . . | 7 . . . ' 6 . . . ' 7 . . . . . ' 6 . . . ' 7 . 7 . | 7 . . . ' 6 . . . ' 7 . . . . . ' 6 . . . ' 7 . . . | 7 . . . ' 6 . . . ' 7 . . . . . ' 6 . . . ' 7 . . . | 7 . . . ' 6 . . . ' 7 . . . 6 . ' 6 . 6 . ' 7 . . . | 7 . . . ' 6 . . . ' 7 . . . . . ' 7 . . . ' 7 . . 7 |
```
The chorus fills the section out with four-note voicings and a chord on every group head, so total velocity rises well above the verse. Bars 1, 2, 5 and 6 are identical. Bar 3 adds a four-note stab on 13. Bar 4 answers on 21. Bar 7 adds four-note stabs on 13 and 17. Bar 8 runs four-note chords through 15, 19 and 22 for the lift.

## 2. ruchenitsa

```pattern
style: ruchenitsa
card: Balkan/Horns/ruchenitsa
genre: Balkan
subgenre: ruchenitsa
part: verseCell1
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 150-172
register: MIDI 48..76
horns[triad] : | R+3+5 ~ . . ' R+3+5 ~ . . ' . . R+3+5 ~ R+3+5 ~ |
hornsVel     : | 6 . . . ' 5 . . . ' . . 5 . 6 . |
```
Ruchenitsa section: a chord on 1 held two steps, the same on 5, and the 3-group answered by two short chords on 11 and 13.

```pattern
style: ruchenitsa
card: Balkan/Horns/ruchenitsa
genre: Balkan
subgenre: ruchenitsa
part: verseCell2
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 150-172
register: MIDI 48..76
horns[triad] : | R+3+5 ~ . . ' R+3+5 ~ R+3+5 . ' . . R+3+5 ~ R+3+5 ~ |
hornsVel     : | 6 . . . ' 5 . 5 . ' . . 5 . 6 . |
```
Varies verseCell1 in 1 step: a short chord on 7 answers the second group before the 3-group.

```pattern
style: ruchenitsa
card: Balkan/Horns/ruchenitsa
genre: Balkan
subgenre: ruchenitsa
part: turnaround
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 150-172
register: MIDI 48..76
horns[triad] : | R+3+5 ~ . . ' R+3+5 ~ . . ' R+3+5 ~ R+3+5 ~ R+3+5 ~ |
hornsVel     : | 6 . . . ' 5 . . . ' 6 . 5 . 6 . |
```
The first two groups keep their chords; the 3-group starts with a stab on 9, holds two steps, and closes on 11 and 13.

## 3. lesnoto

```pattern
style: lesnoto
card: Balkan/Horns/lesnoto
genre: Balkan
subgenre: lesnoto
part: verseCell1
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 96-118
register: MIDI 43..69
horns[cluster] : | R+5+8 ~ ~ ~ ~ ~ ' . . . . ' R+5+8 ~ ~ ~ |
hornsVel       : | 5 . . . . . ' . . . . ' 4 . . . |
```
Lesnoto section: one low pad on 1 held through the long six-step group and a second on 11; the section does not answer inside the long group.

```pattern
style: lesnoto
card: Balkan/Horns/lesnoto
genre: Balkan
subgenre: lesnoto
part: verseCell2
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 96-118
register: MIDI 43..69
horns[cluster] : | R+5+8 ~ ~ ~ ~ ~ ' . . . . ' R+3+5+8 ~ ~ ~ |
hornsVel       : | 5 . . . . . ' . . . . ' 4 . . . |
```
Varies verseCell1 in 1 step: the second pad adds the chord third for a warmer ending.

```pattern
style: lesnoto
card: Balkan/Horns/lesnoto
genre: Balkan
subgenre: lesnoto
part: turnaround
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 96-118
register: MIDI 43..69
horns[cluster] : | R+5+8 ~ ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ . . |
hornsVel       : | 5 . . . . . ' 5 . . . ' 4 . . . |
```
The long first group keeps its pad; the second group adds a chord on 7, and the last chord cuts off after two steps.

## 4. daichovo

```pattern
style: daichovo
card: Balkan/Horns/daichovo
genre: Balkan
subgenre: daichovo
part: verseCell1
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 128-148
register: MIDI 48..76
horns[triad] : | R+3+5 ~ . . ' R+3+5 . . . ' R+3+5 ~ . . ' R+3+5 ~ ~ . . . |
hornsVel     : | 6 . . . ' 5 . . . ' 5 . . . ' 6 . . . . . |
```
Daichovo section: a chord on each of the first three heads (1, 5, 9) and a longer chord on 13 that rings through the long group.

```pattern
style: daichovo
card: Balkan/Horns/daichovo
genre: Balkan
subgenre: daichovo
part: verseCell2
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 128-148
register: MIDI 48..76
horns[triad] : | R+3+5 ~ . . ' R+3+5 . . . ' R+3+5 ~ . . ' R+3+5 ~ ~ . R+3+5 . |
hornsVel     : | 6 . . . ' 5 . . . ' 5 . . . ' 6 . . . 5 . |
```
Varies verseCell1 in 1 step: a short chord on 17 answers inside the long group.

```pattern
style: daichovo
card: Balkan/Horns/daichovo
genre: Balkan
subgenre: daichovo
part: turnaround
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 128-148
register: MIDI 48..76
horns[triad] : | R+3+5 ~ . . ' R+3+5 . . . ' R+3+5 ~ R+3+5 . ' R+3+5 ~ ~ . R+3+5 ~ |
hornsVel     : | 6 . . . ' 5 . . . ' 5 . 6 . ' 6 . . . 6 . |
```
Groups 1 and 2 keep the anchor; the third group adds a chord on 11 and the long group restates 13 and holds 17.

## 5. elenino-horo

```pattern
style: elenino-horo
card: Balkan/Horns/elenino-horo
genre: Balkan
subgenre: elenino-horo
part: verseCell1
meter: 13/8
grouping: 4+4+4+4+4+6
grid: 16th
tempo: 138-160
register: MIDI 50..79
horns[triad] : | R+3+5 ~ . . ' R+3+5 ~ . . ' R+3+5 ~ . . ' R+3+5 ~ . . ' R+3+5 ~ . . ' R+3+5 ~ ~ . . . |
hornsVel     : | 6 . . . ' 5 . . . ' 5 . . . ' 5 . . . ' 5 . . . ' 6 . . . . . |
```
Elenino section: a chord on each of the six group heads, held two steps on the five short groups and through the start of the long group.

```pattern
style: elenino-horo
card: Balkan/Horns/elenino-horo
genre: Balkan
subgenre: elenino-horo
part: verseCell2
meter: 13/8
grouping: 4+4+4+4+4+6
grid: 16th
tempo: 138-160
register: MIDI 50..79
horns[triad] : | R+3+5 ~ . . ' R+3+5 ~ . . ' R+3+5 ~ . . ' R+3+5 ~ . . ' R+3+5 ~ . . ' R+3+5 ~ ~ . R+3+5 . |
hornsVel     : | 6 . . . ' 5 . . . ' 5 . . . ' 5 . . . ' 5 . . . ' 6 . . . 5 . |
```
Varies verseCell1 in 1 step: a short chord on 25 closes the long group.

```pattern
style: elenino-horo
card: Balkan/Horns/elenino-horo
genre: Balkan
subgenre: elenino-horo
part: turnaround
meter: 13/8
grouping: 4+4+4+4+4+6
grid: 16th
tempo: 138-160
register: MIDI 50..79
horns[triad] : | R+3+5 ~ . . ' R+3+5 ~ . . ' R+3+5 ~ . . ' R+3+5 ~ . . ' R+3+5 ~ R+3+5 . ' R+3+5 ~ ~ . R+3+5 ~ |
hornsVel     : | 6 . . . ' 5 . . . ' 5 . . . ' 5 . . . ' 5 . 6 . ' 6 . . . 5 . |
```
The first four groups keep the anchor; the fifth group adds a chord on 19, and the long group restates 21 and 25 and holds 25.

## 6. paidushko

```pattern
style: paidushko
card: Balkan/Horns/paidushko
genre: Balkan
subgenre: paidushko
part: verseCell1
meter: 5/8
grouping: 4+6
grid: 16th
tempo: 150-172
register: MIDI 46..72
horns[triad] : | R+3+5 ~ . . ' R+3+5 ~ . . . . |
hornsVel     : | 7 . . . ' 6 . . . . . |
```
Paidushko section: a chord on 1 held two steps and a chord on 5 held two steps; the end of the long group is left silent so the limp is heard.

```pattern
style: paidushko
card: Balkan/Horns/paidushko
genre: Balkan
subgenre: paidushko
part: verseCell2
meter: 5/8
grouping: 4+6
grid: 16th
tempo: 150-172
register: MIDI 46..72
horns[triad] : | R+3+5 ~ R+3+5 . ' R+3+5 ~ . . . . |
hornsVel     : | 7 . 5 . ' 6 . . . . . |
```
Varies verseCell1 in 1 step: a short chord on 3 answers inside the short group.

```pattern
style: paidushko
card: Balkan/Horns/paidushko
genre: Balkan
subgenre: paidushko
part: turnaround
meter: 5/8
grouping: 4+6
grid: 16th
tempo: 150-172
register: MIDI 46..72
horns[triad] : | R+3+5 ~ . . ' R+3+5 ~ R+3+5 ~ . . |
hornsVel     : | 7 . . . ' 6 . 6 . . . |
```
The short group keeps its chord; the long group holds 5 and adds a chord on 7 held two steps, so the section pushes into the next bar.

## 7. pravo-horo

```pattern
style: pravo-horo
card: Balkan/Horns/pravo-horo
genre: Balkan
subgenre: pravo-horo
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
register: MIDI 48..74
horns[triad] : | R+3+5 ~ . . ' . . R+3+5 ~ |
hornsVel     : | 6 . . . ' . . 6 . |
```
Pravo section: a chord on 1 held two steps and a lifted chord on 7 held two steps; beat 2 is answered, not marked on every eighth.

```pattern
style: pravo-horo
card: Balkan/Horns/pravo-horo
genre: Balkan
subgenre: pravo-horo
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
register: MIDI 48..74
horns[triad] : | R+3+5 ~ . . ' R+3+5 . R+3+5 ~ |
hornsVel     : | 6 . . . ' 5 . 6 . |
```
Varies verseCell1 in 1 step: a short chord on 5 marks the second beat before the lift on 7.

```pattern
style: pravo-horo
card: Balkan/Horns/pravo-horo
genre: Balkan
subgenre: pravo-horo
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
register: MIDI 48..74
horns[triad] : | R+3+5 ~ . . ' R+3+5 . R+3+5 . |
hornsVel     : | 6 . . . ' 6 . 6 . |
```
Beat 1 keeps its chord; the second beat takes a chord on 5 and a short lift on 7, with the last eighth left silent for the next section.

## 8. cocek

```pattern
style: cocek
card: Balkan/Horns/cocek
genre: Balkan
subgenre: cocek
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 46..74
horns[shell] : | . . R+3+b7 . ' . . R+3+b7 . ' . . R+3+b7 . ' R+3+b7 . R+3+b7 . |
hornsVel     : | . . 6 . ' . . 5 . ' . . 5 . ' 6 . 6 . |
```
Cocek horn section: offbeat shell stabs on 3, 7 and 11 and a short pair on 13 and 15, with the root, third and flat seventh in every chord.

```pattern
style: cocek
card: Balkan/Horns/cocek
genre: Balkan
subgenre: cocek
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 46..74
horns[shell] : | R+3+b7 . R+3+b7 . ' . . R+3+b7 . ' . . R+3+b7 . ' R+3+b7 . R+3+b7 . |
hornsVel     : | 6 . 6 . ' . . 5 . ' . . 5 . ' 6 . 6 . |
```
Varies verseCell1 in 1 step: a stab on 1 doubles the displaced downbeat.

```pattern
style: cocek
card: Balkan/Horns/cocek
genre: Balkan
subgenre: cocek
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
register: MIDI 46..74
horns[shell] : | . . R+3+b7 . ' . . R+3+b7 . ' R+3+b7 . R+3+b7 . ' R+3+b7 ~ R+3+b7 . |
hornsVel     : | . . 6 . ' . . 5 . ' 6 . 5 . ' 6 . 6 . |
```
The first two beats keep the offbeat stabs; the last two beats add a stab on 9 and hold the chord on 13 through the bar line.

## 9. serbian-brass

```pattern
style: serbian-brass
card: Balkan/Horns/serbian-brass
genre: Balkan
subgenre: serbian-brass
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 120-140
register: MIDI 50..79
horns[triad] : | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 ~ |
hornsVel     : | 7 . 6 . ' 6 . 7 . |
```
Serbian brass section: the front line punches 1, 3, 5 and 7 in the march, with the last chord held into the next bar.

```pattern
style: serbian-brass
card: Balkan/Horns/serbian-brass
genre: Balkan
subgenre: serbian-brass
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 120-140
register: MIDI 50..79
horns[triad] : | R+3+5 . R+5+8 . ' R+3+5 . R+3+5 ~ |
hornsVel     : | 7 . 6 . ' 6 . 7 . |
```
Varies verseCell1 in 1 step: the chord on 3 drops its third and plays root, fifth and octave.

```pattern
style: serbian-brass
card: Balkan/Horns/serbian-brass
genre: Balkan
subgenre: serbian-brass
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 120-140
register: MIDI 50..79
horns[triad] : | R+3+5 . R+3+5 . ' R+3+5 R+3+5 R+3+5 . |
hornsVel     : | 7 . 6 . ' 6 7 7 . |
```
The first two beats keep the punches; the second beat adds a chord on 6 and cuts the last chord, so the section stops with the tuba.

## 10. romanian-hora

```pattern
style: romanian-hora
card: Balkan/Horns/romanian-hora
genre: Balkan
subgenre: romanian-hora
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-116
register: MIDI 45..72
horns[cluster] : | R+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ |
hornsVel       : | 6 . . . ' 5 . . . ' 6 . . . |
```
Romanian hora section: a pad on each beat, with the middle beat adding the third and the first and last beats open fifths.

```pattern
style: romanian-hora
card: Balkan/Horns/romanian-hora
genre: Balkan
subgenre: romanian-hora
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-116
register: MIDI 45..72
horns[cluster] : | R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ |
hornsVel       : | 6 . . . ' 5 . . . ' 6 . . . |
```
Varies verseCell1 in 1 step: the middle pad drops its third and holds a plain root, fifth and octave.

```pattern
style: romanian-hora
card: Balkan/Horns/romanian-hora
genre: Balkan
subgenre: romanian-hora
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-116
register: MIDI 45..72
horns[cluster] : | R+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+5+8 ~ . . |
hornsVel       : | 6 . . . ' 5 . . . ' 6 . . . |
```
The first two beats keep their pads; the last pad cuts off after two steps so the next strain starts clean.

## 11. sirba

```pattern
style: sirba
card: Balkan/Horns/sirba
genre: Balkan
subgenre: sirba
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-164
register: MIDI 50..77
horns[triad] : | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . |
hornsVel     : | 7 . 6 . ' 6 . 7 . |
```
Sirba section: short stabs on 1, 3, 5 and 7, one per eighth, with the last stab left short so the dance stays fast.

```pattern
style: sirba
card: Balkan/Horns/sirba
genre: Balkan
subgenre: sirba
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-164
register: MIDI 50..77
horns[triad] : | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 R+3+5 |
hornsVel     : | 7 . 6 . ' 6 . 7 6 |
```
Varies verseCell1 in 1 step: a stab on 8 pushes into the next bar.

```pattern
style: sirba
card: Balkan/Horns/sirba
genre: Balkan
subgenre: sirba
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-164
register: MIDI 50..77
horns[triad] : | R+3+5 . R+3+5 . ' R+3+5 R+3+5 R+3+5 ~ |
hornsVel     : | 7 . 6 . ' 6 7 7 . |
```
The first beat keeps its pair; the second beat adds a stab on 6 and holds 7 through the bar line.

## 12. kalamatianos

```pattern
style: kalamatianos
card: Balkan/Horns/kalamatianos
genre: Balkan
subgenre: kalamatianos
part: verseCell1
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 108-132
register: MIDI 46..74
horns[triad] : | R+3+5 ~ . . . . ' R+3+5 ~ . . ' R+3+5 ~ . . |
hornsVel     : | 6 . . . . . ' 5 . . . ' 6 . . . |
```
Kalamatianos section: a chord on each group head (1, 7, 11), held two steps, with the long first group otherwise left to the clarinet.

```pattern
style: kalamatianos
card: Balkan/Horns/kalamatianos
genre: Balkan
subgenre: kalamatianos
part: verseCell2
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 108-132
register: MIDI 46..74
horns[triad] : | R+3+5 ~ R+3+5 . . . ' R+3+5 ~ . . ' R+3+5 ~ . . |
hornsVel     : | 6 . 5 . . . ' 5 . . . ' 6 . . . |
```
Varies verseCell1 in 1 step: a short chord on 3 answers inside the long group.

```pattern
style: kalamatianos
card: Balkan/Horns/kalamatianos
genre: Balkan
subgenre: kalamatianos
part: turnaround
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 108-132
register: MIDI 46..74
horns[triad] : | R+3+5 ~ . . . . ' R+3+5 ~ R+3+5 . ' R+3+5 ~ R+3+5 ~ |
hornsVel     : | 6 . . . . . ' 5 . 6 . ' 6 . 5 . |
```
The long first group keeps its chord; the second group adds a chord on 9, and the last chord on 13 is held through the bar line.
