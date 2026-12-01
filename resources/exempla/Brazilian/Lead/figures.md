# Brazilian / Lead: Pattern Figures

Structure-only idiomatic lead figures for all eight Brazilian styles. Real timing and velocity come from recorded performances (see `_datasets/`); these blocks carry rhythm, phrasing and pitch choice only. The 2/4 styles (samba, batucada, baiao, forro) are written on an eight-step sixteenth grid grouped 4+4.

Lead is a single line: one degree per attack, never a stack, and every block carries `degrees: key`, so the numbers are scale degrees of C major (R = C, 6 = A, b7 = B flat). Each block has a `lead` lane and a `leadVel` lane, one token per step: `.` rest, `~` hold, a degree on an attack, and a velocity digit under every attack. Groups are separated by `'` and bars by `|`. Sustains are written with `~`, never re-attacked.

Only bossa-nova carries 8-bar test charts in this folder.

## 1. bossa-nova

```pattern
style: bossa-nova
card: Brazilian/Lead/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-150
register: MIDI 55..84
degrees: key
lead    : | 6 . . 5 ' . . R . ' 2 . . 3 ' . . 5 . |
leadVel : | 6 . . 5 ' . . 5 . ' 5 . . 5 ' . . 5 . |
```
The bossa lead is a flute or a voice-like sax, not a soloist's showpiece: one note on beat 1, a step down on the 'a' of 1, the tonic on the 'and' of 2, then a slow rise through the second half. Every note is held and released with a soft tongue, and the phrase leaves the middle of beats 2 and 4 empty for the voice.

```pattern
style: bossa-nova
card: Brazilian/Lead/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-150
register: MIDI 55..84
degrees: key
lead    : | 6 2 . 5 ' . . R . ' 2 . . 3 ' . . 5 6 |
leadVel : | 6 5 . 5 ' . . 5 . ' 5 . . 5 ' . . 5 5 |
```
Varies verseCell1 in 2 steps: a passing second on the 'e' of 1 and a turn up to the sixth on the 'a' of 4, the two places a bossa soloist is allowed to ornament.

```pattern
style: bossa-nova
card: Brazilian/Lead/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-150
register: MIDI 55..84
degrees: key
lead    : | 6 . . 5 ' . . R . ' 2 . 3 . ' 2 . R . |
leadVel : | 6 . . 5 ' . . 5 . ' 5 . 4 . ' 4 . 4 . |
```
Beats 1 and 2 keep the opening phrase. Beats 3 and 4 descend through 2 and 3 to the tonic on the last 'and', so the next section starts from rest.

```pattern
style: bossa-nova
card: Brazilian/Lead/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-138
progression: | Cmaj7 | Dm9 | Em7 | A7b9 | Dm9 | G13 | Cmaj7 | Bb13 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..84
degrees: key
lead    : | 6 . . 5 ' . . R . ' 2 . . 3 ' . . 5 . | 6 . . 5 ' . . R . ' 2 . . 3 ' . . 5 . | 6 . . 7 ' . . R . ' 2 . . 3 ' . . 5 . | 6 . . 5 ' . . R . ' 2 . . 3 ' . 6 5 . | 6 . . 5 ' . . R . ' 2 . . 3 ' . . 5 . | 6 . . 5 ' . . R . ' 2 . . 3 ' . . 5 . | 6 . . 5 ' . . R . ' 2 . 3 3 ' . . 5 . | 6 . . 5 ' . . R . ' 2 . . 3 ' 2 5 3 R |
leadVel : | 6 . . 5 ' . . 5 . ' 5 . . 5 ' . . 5 . | 6 . . 5 ' . . 5 . ' 5 . . 5 ' . . 5 . | 6 . . 5 ' . . 5 . ' 5 . . 5 ' . . 5 . | 6 . . 5 ' . . 5 . ' 5 . . 5 ' . 4 5 . | 6 . . 5 ' . . 5 . ' 5 . . 5 ' . . 5 . | 6 . . 5 ' . . 5 . ' 5 . . 5 ' . . 5 . | 6 . . 5 ' . . 5 . ' 5 . 4 5 ' . . 5 . | 6 . . 5 ' . . 5 . ' 5 . . 5 ' 5 5 5 5 |
```
Verse8 over | Cmaj7 | Dm9 | Em7 | A7b9 | Dm9 | G13 | Cmaj7 | Bb13 |. Bars 1, 2, 5 and 6 are the same cell, which fits all four chords because every note is a chord tone or a ninth of one of them. Bar 3 (Em7) lifts the 'a' of 1 to the fifth of the chord (1 step). Bar 4 (A7b9) answers on the 'e' of 4 with the sixth (1 step). Bar 7 (Cmaj7) adds a third on the 'and' of 3 (1 step). Bar 8 (Bb13) fills beat 4 with the second, the fifth, the third and the tonic (4 steps).

```pattern
style: bossa-nova
card: Brazilian/Lead/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-138
progression: | Fmaj7 | Bb7 | Am7 | D7b9 | Gm7 | C7 | Fmaj7 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..84
degrees: key
lead    : | 8 . . 6 ' . . R . ' 5 . . 2 ' . . 5 . | 8 . . 6 ' . . R . ' 5 . . 2 ' . . 5 . | 8 . . 8 ' . . R . ' 5 . . 2 ' . . 2 . | 8 . . 6 ' . . R . ' 5 . . 2 ' . 6 5 . | 8 . . 6 ' . . R . ' 5 . . 2 ' . . 5 . | 8 . . 6 ' . . R . ' 5 . . 2 ' . . 5 . | 8 . . 6 ' . . R . ' 5 . 3 2 ' . . 5 . | 8 . . 6 ' . . R . ' 5 . . 2 ' 2 5 3 R |
leadVel : | 7 . . 6 ' . . 6 . ' 6 . . 5 ' . . 5 . | 7 . . 6 ' . . 6 . ' 6 . . 5 ' . . 5 . | 7 . . 6 ' . . 6 . ' 6 . . 5 ' . . 5 . | 7 . . 6 ' . . 6 . ' 6 . . 5 ' . 5 5 . | 7 . . 6 ' . . 6 . ' 6 . . 5 ' . . 5 . | 7 . . 6 ' . . 6 . ' 6 . . 5 ' . . 5 . | 7 . . 6 ' . . 6 . ' 6 . 5 5 ' . . 5 . | 7 . . 6 ' . . 6 . ' 6 . . 5 ' 6 6 6 6 |
```
Chorus8 over | Fmaj7 | Bb7 | Am7 | D7b9 | Gm7 | C7 | Fmaj7 | G7 |. The line moves up an octave and holds longer notes, so the chorus is higher rather than faster and total velocity rises by about a half. Bars 1, 2, 5 and 6 are identical. Bar 3 (Am7) lifts the 'a' of 1 back to the octave and anticipates the next chord with the second on the 'and' of 4 (2 steps). Bar 4 (D7b9) answers on the 'e' of 4 with the sixth (1 step). Bar 7 (Fmaj7) adds a third on the 'and' of 3 (1 step). Bar 8 (G7) fills beat 4 with the second, fifth, third and tonic (4 steps).


## 2. samba

```pattern
style: samba
card: Brazilian/Lead/samba
genre: Brazilian
subgenre: samba
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-116
register: MIDI 60..88
degrees: key
lead    : | 8 . 6 . ' 5 . 3 . |
leadVel : | 7 . 5 . ' 6 . 5 . |
```
The samba lead is a short high cell, usually a flute, cavaquinho or a solo voice: two notes in each beat, on the first and third sixteenths, with the second beat a step lower. It states the phrase and then leaves the next bar to the chorus, because samba solos are built from short calls rather than long lines.

```pattern
style: samba
card: Brazilian/Lead/samba
genre: Brazilian
subgenre: samba
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-116
register: MIDI 60..88
degrees: key
lead    : | 8 2 6 . ' 5 . 3 6 |
leadVel : | 7 5 5 . ' 6 . 5 5 |
```
Varies verseCell1 in 2 steps: a passing second on the 'e' of 1 and a turn up to the sixth on the 'a' of 2, the answer that leads back into the call.

```pattern
style: samba
card: Brazilian/Lead/samba
genre: Brazilian
subgenre: samba
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-116
register: MIDI 60..88
degrees: key
lead    : | 8 . 6 . ' 5 ~ ~ ~ |
leadVel : | 7 . 5 . ' 7 . . . |
```
Beat 1 keeps the call. Beat 2 lands the fifth and holds it through the bar line, so the chorus enters under a sustained note rather than a fresh attack.


## 3. batucada

```pattern
style: batucada
card: Brazilian/Lead/batucada
genre: Brazilian
subgenre: batucada
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
register: MIDI 67..91
degrees: key
lead    : | 8 . . . ' . . 8 . |
leadVel : | 8 . . . ' . . 7 . |
```
A batucada has no lead line: the closest thing is the apito, a whistle that cues the breaks. The lane carries that role: one high note on beat 1 and one on the 'and' of 2, short, piercing and cut, with the whole middle of the bar silent so the bateria's response is heard.

```pattern
style: batucada
card: Brazilian/Lead/batucada
genre: Brazilian
subgenre: batucada
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
register: MIDI 67..91
degrees: key
lead    : | 8 . . 6 ' . . 8 . |
leadVel : | 8 . . 6 ' . . 7 . |
```
Varies verseCell1 in 1 step: another cue lands on the 'a' of 1, which is the signal for the surdos to change block.

```pattern
style: batucada
card: Brazilian/Lead/batucada
genre: Brazilian
subgenre: batucada
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
register: MIDI 67..91
degrees: key
lead    : | 8 . . . ' 6 8 . . |
leadVel : | 8 . . . ' 7 8 . . |
```
Beat 1 keeps the first cue. Beat 2 fires two short high notes, the call that brings the parada.


## 4. partido-alto

```pattern
style: partido-alto
card: Brazilian/Lead/partido-alto
genre: Brazilian
subgenre: partido-alto
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 55..84
degrees: key
lead    : | 8 . 6 . ' 5 . 3 . ' 2 . R . ' . . 5 . |
leadVel : | 6 . 5 . ' 6 . 5 . ' 5 . 5 . ' . . 5 . |
```
The partido-alto lead is the soloist's chant: a descending line that lands on the tonic at the end of the bar, with two notes per beat rather than a run. It answers the tamborim's lean on the 'and' of 2 and stops short so the response group can come in.

```pattern
style: partido-alto
card: Brazilian/Lead/partido-alto
genre: Brazilian
subgenre: partido-alto
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 55..84
degrees: key
lead    : | 8 . 6 5 ' 5 . 3 . ' 2 . R . ' . . 5 2 |
leadVel : | 6 . 5 5 ' 6 . 5 . ' 5 . 5 . ' . . 5 5 |
```
Varies verseCell1 in 2 steps: the 'a' of 1 steps down to the fifth and the last sixteenth falls to the second, the two turns the soloist uses when the line runs long.

```pattern
style: partido-alto
card: Brazilian/Lead/partido-alto
genre: Brazilian
subgenre: partido-alto
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 55..84
degrees: key
lead    : | 8 . 6 . ' 5 . 3 . ' 2 . R . ' 2 . 5 . |
leadVel : | 6 . 5 . ' 6 . 5 . ' 5 . 5 . ' 5 . 5 . |
```
Beats 1 to 3 keep the descent. Beat 4 moves to the second and then the fifth instead of the tonic, so the soloist hands the refrain back to the group.


## 5. baiao

```pattern
style: baiao
card: Brazilian/Lead/baiao
genre: Brazilian
subgenre: baiao
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
register: MIDI 60..84
degrees: key
lead    : | 5 . 3 5 ' R . 2 . |
leadVel : | 7 . 5 6 ' 6 . 5 . |
```
The baião lead is the accordion's line, or a sax or flute taking the accordion's chair: a short turn on beat 1, three sixteenths that circle the third, then the tonic and the second on beat 2. It is played with the bellows accent of an accordion, which lands hard on the first note of the turn.

```pattern
style: baiao
card: Brazilian/Lead/baiao
genre: Brazilian
subgenre: baiao
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
register: MIDI 60..84
degrees: key
lead    : | 5 . 3 5 ' R 2 2 3 |
leadVel : | 7 . 5 6 ' 6 5 5 5 |
```
Varies verseCell1 in 2 steps: the 'e' of 2 repeats the second and the 'a' of 2 closes on the third, the small turn the accordion adds at the end of a phrase.

```pattern
style: baiao
card: Brazilian/Lead/baiao
genre: Brazilian
subgenre: baiao
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
register: MIDI 60..84
degrees: key
lead    : | 5 . 3 5 ' R ~ ~ ~ |
leadVel : | 7 . 5 6 ' 6 . . . |
```
Beat 1 keeps the turn. Beat 2 lands the tonic and holds it across the bar line, so the refrain begins under a sustained note.


## 6. forro

```pattern
style: forro
card: Brazilian/Lead/forro
genre: Brazilian
subgenre: forro
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 110-150
register: MIDI 62..88
degrees: key
lead    : | 8 6 5 3 ' 5 . 3 . |
leadVel : | 7 5 5 4 ' 6 . 5 . |
```
The forró lead is the accordion at speed: a four-note descending run on beat 1, then the fifth and the third on beat 2. The notes are short and even, with no swing, and the run is repeated at every phrase end because the accordion's ornament is what identifies the style.

```pattern
style: forro
card: Brazilian/Lead/forro
genre: Brazilian
subgenre: forro
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 110-150
register: MIDI 62..88
degrees: key
lead    : | 8 6 5 3 ' 5 6 3 5 |
leadVel : | 7 5 5 4 ' 6 5 5 5 |
```
Varies verseCell1 in 2 steps: the 'e' of 2 steps up to the sixth and the last sixteenth answers on the fifth, so the run turns instead of falling.

```pattern
style: forro
card: Brazilian/Lead/forro
genre: Brazilian
subgenre: forro
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 110-150
register: MIDI 62..88
degrees: key
lead    : | 8 6 5 3 ' 5 ~ ~ ~ |
leadVel : | 7 5 5 4 ' 6 . . . |
```
Beat 1 keeps the four-note run. Beat 2 lands the fifth and holds it, the note the chorus starts from.


## 7. mpb

```pattern
style: mpb
card: Brazilian/Lead/mpb
genre: Brazilian
subgenre: mpb
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-100
register: MIDI 52..84
degrees: key
lead    : | 8 ~ ~ ~ ' . . 6 . ' 5 ~ ~ ~ ' . . 2 . |
leadVel : | 6 . . . ' . . 5 . ' 5 . . . ' . . 5 . |
```
The MPB lead is a melodic instrument taking the verse line: a long note on beat 1, a step down on the 'and' of 2, another long note on beat 3 and the second on the 'and' of 4. It is a song line, not a solo, and it breathes exactly where the singer breathes.

```pattern
style: mpb
card: Brazilian/Lead/mpb
genre: Brazilian
subgenre: mpb
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-100
register: MIDI 52..84
degrees: key
lead    : | 8 ~ ~ 6 ' . . 6 . ' 5 ~ ~ 3 ' . . 2 . |
leadVel : | 6 . . 4 ' . . 5 . ' 5 . . 4 ' . . 5 . |
```
Varies verseCell1 in 2 steps: the first long note falls to the sixth before the bar ends and the second rises to the third, the two moves a lyric would force.

```pattern
style: mpb
card: Brazilian/Lead/mpb
genre: Brazilian
subgenre: mpb
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-100
register: MIDI 52..84
degrees: key
lead    : | 8 ~ ~ ~ ' . . 6 . ' 5 ~ ~ ~ ' R ~ ~ ~ |
leadVel : | 6 . . . ' . . 5 . ' 5 . . . ' 4 . . . |
```
Beats 1 to 3 keep the phrase. Beat 4 lands the tonic and holds it, so the bridge begins from a note rather than from a rest.


## 8. samba-funk

```pattern
style: samba-funk
card: Brazilian/Lead/samba-funk
genre: Brazilian
subgenre: samba-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-120
register: MIDI 55..84
degrees: key
lead    : | R . b7 . ' 5 . R 5 ' b7 . 5 . ' R . b7 . |
leadVel : | 7 . 5 . ' 6 . 6 4 ' 5 . 5 . ' 6 . 5 . |
```
The samba-funk lead is a syncopated riff rather than a melody: root, flat seventh and fifth in sixteenths, with the root restated on the 'and' of 2 and the flat seventh as the colour note. It shares the guitar and horn accents and leaves the backbeat empty.

```pattern
style: samba-funk
card: Brazilian/Lead/samba-funk
genre: Brazilian
subgenre: samba-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-120
register: MIDI 55..84
degrees: key
lead    : | R . b7 5 ' 5 . R 5 ' b7 . 5 R ' R . b7 . |
leadVel : | 7 . 5 5 ' 6 . 6 4 ' 5 . 5 5 ' 6 . 5 . |
```
Varies verseCell1 in 2 steps: the 'a' of 1 becomes a fifth and the 'a' of 3 returns to the root, which shortens the riff before the repeat.

```pattern
style: samba-funk
card: Brazilian/Lead/samba-funk
genre: Brazilian
subgenre: samba-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-120
register: MIDI 55..84
degrees: key
lead    : | R . b7 . ' 5 . R 5 ' b7 . 5 . ' R ~ ~ ~ |
leadVel : | 7 . 5 . ' 6 . 6 4 ' 5 . 5 . ' 6 . . . |
```
Beats 1 to 3 keep the riff. Beat 4 lands the root and holds it, the note the horns enter on.

