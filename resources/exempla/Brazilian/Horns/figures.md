# Brazilian / Horns: Pattern Figures

Structure-only idiomatic horn figures for all eight Brazilian styles. Real timing and velocity come from recorded performances (see `_datasets/`); these blocks carry rhythm, voicing and section size only. The 2/4 styles (samba, batucada, baiao, forro) are written on an eight-step sixteenth grid grouped 4+4.

Each block has one `horns[voicing]` lane plus a `hornsVel` lane, one token per step: `.` rest, `~` hold, a degree or `+` stack on an attack, and a velocity digit under every attack. Groups are separated by `'` and bars by `|`. `[cluster]` means three to six notes, `[shell]` two or three, `[mono]` one. Horn writing here is a section, so a held note is written with `~` for its whole length rather than re-attacked.

Only bossa-nova carries 8-bar test charts in this folder.

## 1. bossa-nova

```pattern
style: bossa-nova
card: Brazilian/Horns/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-150
register: MIDI 55..77
horns[shell] : | 3+7 ~ ~ ~ ' ~ ~ ~ ~ ' 3+7 ~ ~ ~ ' ~ ~ ~ ~ |
hornsVel     : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
Bossa nova rarely uses a brass section. The horn chair here is a flugelhorn and a trombone in close harmony playing a guide-tone pair: third and seventh held for two beats, then the same pair again, with no attack in between. It is a pad, not a riff, and it doubles the chord's colour rather than its root.

```pattern
style: bossa-nova
card: Brazilian/Horns/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-150
register: MIDI 55..77
horns[shell] : | 3+7 ~ ~ ~ ' ~ ~ 5+9 ~ ' 3+7 ~ ~ ~ ' ~ ~ 5+9 ~ |
hornsVel     : | 5 . . . ' . . 4 . ' 5 . . . ' . . 4 . |
```
Varies verseCell1 in 2 steps: a short fifth and ninth answers on the 'and' of 2 and another on the 'and' of 4, the only movement the horns are allowed under a bossa verse.

```pattern
style: bossa-nova
card: Brazilian/Horns/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-150
register: MIDI 55..77
horns[shell] : | 3+7 ~ ~ ~ ' ~ ~ ~ ~ ' 5+9 ~ ~ ~ ' 3+7 ~ ~ ~ |
hornsVel     : | 5 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
Beats 1 and 2 hold the guide tones. Beat 3 lifts to a fifth and ninth and beat 4 returns to the third and seventh, so the section turns on a colour change rather than a rhythmic fill.

```pattern
style: bossa-nova
card: Brazilian/Horns/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-138
progression: | Cmaj7 | Dm9 | Em7 | A7b9 | Dm9 | G13 | Cmaj7 | Bb13 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..77
horns[shell] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' b3+b7 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ 3+b7 ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+7 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+b7 ~ ~ ~ ' ~ ~ 3+5 ~ |
hornsVel     : | 5 . . . ' . . . . ' 5 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' . . 4 . | 5 . . . ' . . . . ' 5 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' . . 5 . |```
Verse8 over | Cmaj7 | Dm9 | Em7 | A7b9 | Dm9 | G13 | Cmaj7 | Bb13 |. Bars 1, 2, 5 and 6 hold the root and fifth, which is the only pair that fits every chord in those bars. Bar 3 (Em7) keeps beat 1 and moves the beat-3 pair to flat third and flat seventh (1 step). Bar 4 (A7b9) answers on the 'and' of 4 with third and flat seventh (1 step). Bar 7 (Cmaj7) moves beat 3 to third and seventh (1 step). Bar 8 (Bb13) puts third and flat seventh on beat 3 and third and fifth on the 'and' of 4 (2 steps).

```pattern
style: bossa-nova
card: Brazilian/Horns/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-138
progression: | Fmaj7 | Bb7 | Am7 | D7b9 | Gm7 | C7 | Fmaj7 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..77
horns[shell] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' b3+b7 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ 3+b7 ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+7 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+b7 ~ ~ ~ ' ~ ~ 3+5 ~ |
hornsVel     : | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' . . 5 . | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' . . 6 . |```
Chorus8 over | Fmaj7 | Bb7 | Am7 | D7b9 | Gm7 | C7 | Fmaj7 | G7 |. The section adds a third player and plays the same two pairs a step louder, so the chorus is a wider, warmer pad rather than a new figure and total velocity is about a fifth above the verse. Bars 1, 2, 5 and 6 are identical. Bar 3 (Am7) moves beat 3 to flat third and flat seventh (1 step). Bar 4 (D7b9) answers on the 'and' of 4 with third and flat seventh (1 step). Bar 7 (Fmaj7) moves beat 3 to third and seventh (1 step). Bar 8 (G7) puts third and flat seventh on beat 3 and third and fifth on the 'and' of 4 (2 steps).


## 2. samba

```pattern
style: samba
card: Brazilian/Horns/samba
genre: Brazilian
subgenre: samba
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-116
register: MIDI 50..79
horns[cluster] : | . . R+3+5 . ' . . R+3+5 . |
hornsVel       : | . . 6 . ' . . 6 . |
```
A three-part section (trumpet, trombone, tenor) playing offbeat stabs on the 'and' of 1 and the 'and' of 2, short and clipped so the refrain's last syllable lands in the gap. The stabs are voiced from the third up, leaving the root to the bass and the guitar.

```pattern
style: samba
card: Brazilian/Horns/samba
genre: Brazilian
subgenre: samba
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-116
register: MIDI 50..79
horns[cluster] : | . R+3+5 R+3+5 . ' . . R+3+5 R+3+5 |
hornsVel       : | . 4 6 . ' . . 6 5 |
```
Varies verseCell1 in 2 steps: a short stab on the 'e' of 1 and another on the 'a' of 2 thicken the answer under the response group without changing the pitch content.

```pattern
style: samba
card: Brazilian/Horns/samba
genre: Brazilian
subgenre: samba
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-116
register: MIDI 50..79
horns[cluster] : | . . R+3+5 . ' R+3+7 ~ ~ ~ |
hornsVel       : | . . 6 . ' 7 . . . |
```
Beat 1 keeps its offbeat stab. Beat 2 lands a third and seventh on the beat and holds it, which is the section's cue for the parada.


## 3. batucada

```pattern
style: batucada
card: Brazilian/Horns/batucada
genre: Brazilian
subgenre: batucada
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
register: MIDI 58..79
horns[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ |
hornsVel    : | 7 . . . ' . . . . |
```
A bateria has no horn section. The horn chair is written as a single unison shout that only exists on the parada: one note on beat 1, held across the bar and cut with the ensemble. The rest of the block is silence, which is the correct horn part for a batucada.

```pattern
style: batucada
card: Brazilian/Horns/batucada
genre: Brazilian
subgenre: batucada
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
register: MIDI 58..79
horns[mono] : | R ~ ~ ~ ' 5 ~ ~ ~ |
hornsVel    : | 7 . . . ' 6 . . . |
```
Varies verseCell1 in 1 step: the shout re-attacks on beat 2 on the fifth, so the parada has a two-note answer instead of one held note.

```pattern
style: batucada
card: Brazilian/Horns/batucada
genre: Brazilian
subgenre: batucada
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
register: MIDI 58..79
horns[mono] : | R ~ ~ ~ ' R . . . |
hornsVel    : | 7 . . . ' 7 . . . |
```
Beat 1 holds the shout; beat 2 restates it short and stops, leaving the last sixteenth silent for the repinique's cue.


## 4. partido-alto

```pattern
style: partido-alto
card: Brazilian/Horns/partido-alto
genre: Brazilian
subgenre: partido-alto
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 52..79
horns[shell] : | 3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5 ~ ~ ~ ' ~ ~ . 3+5 |
hornsVel     : | 5 . . . ' . . . . ' 5 . . . ' . . . 5 |
```
Two horns (alto and tenor, or trumpet and trombone) answer the refrain in thirds: a pair held for a beat on beat 1 and beat 3, and a short answer on the last sixteenth of the bar so the response group can come in on top.

```pattern
style: partido-alto
card: Brazilian/Horns/partido-alto
genre: Brazilian
subgenre: partido-alto
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 52..79
horns[shell] : | 3+5 ~ ~ ~ ' ~ ~ 3+5 ~ ' 3+5 ~ ~ ~ ' ~ ~ 3+5 3+5 |
hornsVel     : | 5 . . . ' . . 4 . ' 5 . . . ' . . 4 5 |
```
Varies verseCell1 in 2 steps: the 'and' of 2 gets a short third and fifth and the last sixteenth answers again, which is the pair the horns use when the response line is longer.

```pattern
style: partido-alto
card: Brazilian/Horns/partido-alto
genre: Brazilian
subgenre: partido-alto
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 52..79
horns[shell] : | 3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5 ~ ~ ~ ' 3+5 ~ ~ ~ |
hornsVel     : | 5 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
Beats 1 and 2 keep the first pair. Beat 3 restates it and beat 4 adds a second pair held to the bar line, so the circle turns with the horns rather than the tamborim.


## 5. baiao

```pattern
style: baiao
card: Brazilian/Horns/baiao
genre: Brazilian
subgenre: baiao
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
register: MIDI 50..77
horns[cluster] : | R+3+5 . . R+3+5 ' . R+3+5 . . |
hornsVel       : | 7 . . 5 ' . 6 . . |
```
A three-part section answering the accordion: a stab on beat 1, a shorter one on the 'a' of 1 and a third on the 'e' of 2, all voiced with the third on top so the horns brighten the baião rather than thickening the low end.

```pattern
style: baiao
card: Brazilian/Horns/baiao
genre: Brazilian
subgenre: baiao
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
register: MIDI 50..77
horns[cluster] : | R+3+5 . R+3+5 R+3+5 ' . R+3+5 . R+3+5 |
hornsVel       : | 7 . 5 5 ' . 6 . 4 |
```
Varies verseCell1 in 2 steps: the 'and' of 1 gets a stab and the 'a' of 2 answers, so the horns fill the two gaps the zabumba leaves in a faster baião.

```pattern
style: baiao
card: Brazilian/Horns/baiao
genre: Brazilian
subgenre: baiao
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
register: MIDI 50..77
horns[cluster] : | R+3+5 . . R+3+5 ' R+3+7 ~ ~ ~ |
hornsVel       : | 7 . . 5 ' 6 . . . |
```
Beat 1 keeps the stab and its short answer. Beat 2 lands a third and seventh and holds it over the zabumba's pickup, which is the baião equivalent of a big-band shout.


## 6. forro

```pattern
style: forro
card: Brazilian/Horns/forro
genre: Brazilian
subgenre: forro
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 110-150
register: MIDI 55..77
horns[mono] : | R . 3 . ' 5 . 3 . |
hornsVel    : | 6 . 5 . ' 6 . 5 . |
```
Forró pé-de-serra has no horn section, so the horn chair is a single tenor sax doubling the accordion's melody an octave down: four 8th notes per bar, no harmony, phrased with the accordion so the two read as one line.

```pattern
style: forro
card: Brazilian/Horns/forro
genre: Brazilian
subgenre: forro
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 110-150
register: MIDI 55..77
horns[mono] : | R 3 3 . ' 5 . 3 2 |
hornsVel    : | 6 4 5 . ' 6 . 5 4 |
```
Varies verseCell1 in 2 steps: a third lands on the 'e' of 1 and the last sixteenth steps down to the second, the turn the accordion makes at the end of its phrase.

```pattern
style: forro
card: Brazilian/Horns/forro
genre: Brazilian
subgenre: forro
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 110-150
register: MIDI 55..77
horns[mono] : | R . 3 . ' 5 ~ ~ ~ |
hornsVel    : | 6 . 5 . ' 6 . . . |
```
Beat 1 keeps the melodic cell. Beat 2 lands the fifth and holds it through the bar line, so the sax hangs on the note the refrain starts from.


## 7. mpb

```pattern
style: mpb
card: Brazilian/Horns/mpb
genre: Brazilian
subgenre: mpb
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-100
register: MIDI 46..79
horns[cluster] : | R+3+7 ~ ~ ~ ' ~ ~ ~ ~ ' . . 3+5+8 ~ ' ~ ~ ~ ~ |
hornsVel       : | 5 . . . ' . . . . ' . . 4 . ' . . . . |
```
The MPB horn section is a pad, not a riff: a three-note chord on beat 1 held through the bar, with one colour chord on the 'and' of 3. It sits under the vocal and moves only when the harmony moves, and the whole section can be replaced by a string pad without changing the arrangement.

```pattern
style: mpb
card: Brazilian/Horns/mpb
genre: Brazilian
subgenre: mpb
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-100
register: MIDI 46..79
horns[cluster] : | R+3+7 ~ ~ ~ ' R+5+8 ~ ~ ~ ' . . 3+5+8 ~ ' ~ ~ R+3+7 ~ |
hornsVel       : | 5 . . . ' 4 . . . ' . . 4 . ' . . 4 . |
```
Varies verseCell1 in 2 steps: a second chord on beat 2 and a short answer on the 'and' of 4, which is how the section follows a lyric that moves faster than one chord per bar.

```pattern
style: mpb
card: Brazilian/Horns/mpb
genre: Brazilian
subgenre: mpb
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-100
register: MIDI 46..79
horns[cluster] : | R+3+7 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' R+3+7 ~ ~ ~ |
hornsVel       : | 5 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
Beats 1 and 2 hold the opening chord. Beat 3 moves to the colour voicing and beat 4 returns to the plain shape, so the bridge starts on a colour the verse never used.


## 8. samba-funk

```pattern
style: samba-funk
card: Brazilian/Horns/samba-funk
genre: Brazilian
subgenre: samba-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-120
register: MIDI 46..79
horns[cluster] : | R+3+5 . R+3+5 . ' . . R+b7+9 . ' R+3+5 . R+3+5 . ' . . 3+5+b7 . |
hornsVel       : | 7 . 5 . ' . . 6 . ' 7 . 5 . ' . . 6 . |
```
The samba-funk horn section plays tight four-note stabs on beat 1, the 'and' of 1, beat 3 and the 'and' of 3, with a third, flat seventh and ninth on the 'and' of 2 and a plain third, fifth and flat seventh on the 'and' of 4. Every stab is short, voiced from the third up, and written to leave the backbeat and the vocal lane empty.

```pattern
style: samba-funk
card: Brazilian/Horns/samba-funk
genre: Brazilian
subgenre: samba-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-120
register: MIDI 46..79
horns[cluster] : | R+3+5 . R+3+5 . ' R+3+5 . R+b7+9 . ' R+3+5 . R+3+5 . ' . 3+5+b7 3+5+b7 . |
hornsVel       : | 7 . 5 . ' 5 . 6 . ' 7 . 5 . ' . 4 6 . |
```
Varies verseCell1 in 2 steps: a stab lands on beat 2 and a short chord answers on the 'e' of 4, the short-scale call and response the section uses against the vocal.

```pattern
style: samba-funk
card: Brazilian/Horns/samba-funk
genre: Brazilian
subgenre: samba-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-120
register: MIDI 46..79
horns[cluster] : | R+3+5 . R+3+5 . ' . . R+b7+9 . ' R+3+5 . R+3+5 . ' R+b7+9 ~ ~ ~ |
hornsVel       : | 7 . 5 . ' . . 6 . ' 7 . 5 . ' 7 . . . |
```
Beats 1 to 3 keep the stabs. Beat 4 lands a third, flat seventh and ninth and holds it, the chord the whole band hits while the percussion stops.

