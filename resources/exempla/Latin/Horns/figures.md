# Latin / Horns: Pattern Figures

Structure-only idiomatic horn-section figures for all eleven Latin styles. Each block is one chord-relative section lane plus its velocity lane; every held note is written as ~, groups are separated with ' and bars with |. The eight-bar salsa blocks keep the anchor bars third-neutral so the same voicing sits over the minor, major and dominant chords of the chart.

```pattern
style: salsa
card: Latin/Horns/salsa
genre: Latin
subgenre: salsa
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 172-196
register: MIDI 48..79
horns[triad] : | . . . . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . |
hornsVel     : | . . . . ' . . 7 . ' . . 6 . ' . . 7 . |
```
The salsa horn section answers in the gaps: a short triad on the 'and' of 2, another on the 'and' of 3 and a louder one on the 'and' of 4, each cut short so the coro keeps the space.

```pattern
style: salsa
card: Latin/Horns/salsa
genre: Latin
subgenre: salsa
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 172-196
register: MIDI 48..79
horns[triad] : | . . . . ' . . R+5+8 . ' . . R+5+9 . ' . . R+5+8 . |
hornsVel     : | . . . . ' . . 7 . ' . . 6 . ' . . 7 . |
```
Varies verseCell1 in 1 step: the middle stab opens to an add9, so the answer leans into the last chord.

```pattern
style: salsa
card: Latin/Horns/salsa
genre: Latin
subgenre: salsa
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 172-196
register: MIDI 48..79
horns[triad] : | . . . . ' . . R+5+8 . ' R+5+8 . R+5+9 . ' R+5+8 ~ ~ ~ |
hornsVel     : | . . . . ' . . 7 . ' 6 . 6 . ' 8 . . . |
```
Beats 1 and 2 keep the first answer; the last two beats add a stab on beat 3, an add9 on the 'and' of 3 and a triad on beat 4 that holds through the 'a' of 4.

```pattern
style: salsa
card: Latin/Horns/salsa
genre: Latin
subgenre: salsa
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 172-196
progression: | Am | Dm | E7 | Am | F | Dm | E7 | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..79
horns[triad] : | . . . . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . | . . . . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . | . . . . ' . . R+5+8 . ' . . R+5+9 . ' . . R+5+8 . | . . . . ' . . R+5+8 . ' . . R+5+8 . ' . R+5+8 R+5+8 . | . . . . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . | . . . . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . | . . . . ' . . R+4+5 . ' . . R+5+8 . ' . . R+5+9 . | . . . . ' . . R+5+8 . ' . . R+5+8 . ' R+5+8 R+4+5 R+5+9 R+5+8 |
hornsVel     : | . . . . ' . . 7 . ' . . 6 . ' . . 7 . | . . . . ' . . 7 . ' . . 6 . ' . . 7 . | . . . . ' . . 7 . ' . . 7 . ' . . 7 . | . . . . ' . . 7 . ' . . 6 . ' . 6 7 . | . . . . ' . . 7 . ' . . 6 . ' . . 7 . | . . . . ' . . 7 . ' . . 6 . ' . . 7 . | . . . . ' . . 6 . ' . . 6 . ' . . 7 . | . . . . ' . . 7 . ' . . 6 . ' 8 7 8 7 |```
Bars 1, 2, 5 and 6 keep the three stabs. Bar 3 opens the middle stab to an add9 (1 step). Bar 4 answers inside its last beat with a short triad on the 'e' of 4 (1 step). Bar 7 puts a sus shape on the 'and' of 2 and an add9 on the 'and' of 4 (2 steps). Bar 8 fills the last beat with four stabs across that beat (4 attacks). The anchor voicings have no third, so they sit over Am, Dm, F and E7 without a clash.

```pattern
style: salsa
card: Latin/Horns/salsa
genre: Latin
subgenre: salsa
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 172-196
progression: | Am | F | C | G | Am | F | E7 | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 50..81
horns[triad] : | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+9 . ' R+5+8 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 R+5+9 R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . | R+5+8 . R+4+5 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 . R+5+8 . | R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+9 R+5+8 R+5+9 R+5+8 |
hornsVel     : | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 8 . 6 . | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 8 . 6 . | 7 . 6 . ' 7 . 6 . ' 7 . 7 . ' 8 . 6 . | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 8 7 6 . | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 8 . 6 . | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 8 . 6 . | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 8 . 6 . | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 8 7 8 7 |```
The coro moves the section to 8th-note stabs with accents on 1 and 3. Bars 1, 2, 5 and 6 are the anchor. Bar 3 opens the 'and' of 3 to an add9 (1 step). Bar 4 closes its last beat with an extra add9 on the 'e' of 4 (1 step). Bar 7 puts a sus shape on the 'and' of 1 and an add9 on beat 4 (2 steps). Bar 8 answers with four stabs across the last beat (4 attacks), louder than the verse in every bar.

```pattern
style: son-montuno
card: Latin/Horns/son-montuno
genre: Latin
subgenre: son-montuno
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 50..77
horns[triad] : | . . . . ' R+5+8 ~ ~ ~ ' . . . . ' R+5+8 ~ ~ ~ |
hornsVel     : | . . . . ' 6 . . . ' . . . . ' 6 . . . |
```
The son horns answer in two-bar phrases: a triad on beat 2 held through the bar and another on beat 4, both soft and open, with the trumpet on top and the sax an octave below.

```pattern
style: son-montuno
card: Latin/Horns/son-montuno
genre: Latin
subgenre: son-montuno
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 50..77
horns[triad] : | . . . . ' R+5+8 ~ ~ ~ ' . . . . ' R+5+9 ~ ~ ~ |
hornsVel     : | . . . . ' 6 . . . ' . . . . ' 6 . . . |
```
Varies verseCell1 in 1 step: the second chord moves from the plain triad to an add9, a small lift at the end of the two-bar answer.

```pattern
style: son-montuno
card: Latin/Horns/son-montuno
genre: Latin
subgenre: son-montuno
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 50..77
horns[triad] : | . . . . ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+9 ~ ~ ~ |
hornsVel     : | . . . . ' 6 . . . ' 5 . . . ' 6 . . . |
```
Beats 1 and 2 keep the first held chord; the last two beats add a triad on beat 3 held through the beat, and an add9 on beat 4 held to the barline.

```pattern
style: cha-cha-cha
card: Latin/Horns/cha-cha-cha
genre: Latin
subgenre: cha-cha-cha
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 50..77
horns[triad] : | . . . . ' . . . . ' . . . . ' R+5+8 . R+5+8 R+5+8 |
hornsVel     : | . . . . ' . . . . ' . . . . ' 6 . 5 5 |
```
The horns leave the melody to the flute and answer only at the barline: three short triads on beat 4, the 'and' of 4 and the 'a' of 4, which is the cha-cha-cha cell voiced for the section.

```pattern
style: cha-cha-cha
card: Latin/Horns/cha-cha-cha
genre: Latin
subgenre: cha-cha-cha
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 50..77
horns[triad] : | . . . . ' . . . . ' . . . . ' R+5+8 . R+5+8 R+5+9 |
hornsVel     : | . . . . ' . . . . ' . . . . ' 6 . 5 5 |
```
Varies verseCell1 in 1 step: the last stab of the cell opens to an add9, so the answer points into the next bar.

```pattern
style: cha-cha-cha
card: Latin/Horns/cha-cha-cha
genre: Latin
subgenre: cha-cha-cha
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 50..77
horns[triad] : | R+5+8 ~ ~ ~ ' R+5+8 . . . ' R+5+8 . . . ' R+5+8 . R+5+9 R+5+8 |
hornsVel     : | 6 . . . ' 5 . . . ' 6 . . . ' 6 . 5 5 |
```
Beat 1 holds a triad through the beat and beat 2 answers with a short stab; the last two beats restate the three-note cell with an add9 in the middle.

```pattern
style: mambo
card: Latin/Horns/mambo
genre: Latin
subgenre: mambo
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 176-202
register: MIDI 46..82
horns[cluster] : | . . . . ' R+5+8 . . . ' R+5+8+9 . . . ' . . . . | R+5+8+9 . . . ' . . R+5+8 . ' . . . . ' R+5+8+9 . . . |
hornsVel      : | . . . . ' 7 . . . ' 8 . . . ' . . . . | 8 . . . ' . . 7 . ' . . . . ' 8 . . . |
```
Mambo brass writes interlocking riffs rather than a shared punch: the saxes take the low root-fifth-octave triad on beat 2 of bar 1 and the 'and' of 2 in bar 2, and the trumpets answer high on beat 3, beat 1 and beat 4, so the two sections trade the clave strokes. Every note is short and phrased against the bell.

```pattern
style: mambo
card: Latin/Horns/mambo
genre: Latin
subgenre: mambo
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 176-202
register: MIDI 46..82
horns[cluster] : | . . . . ' R+5+8 . . . ' R+4+5+9 . . . ' . . . . | R+4+5+9 . . . ' . . R+5+8 . ' . . . . ' R+4+5+9 . . . |
hornsVel      : | . . . . ' 7 . . . ' 8 . . . ' . . . . | 8 . . . ' . . 7 . ' . . . . ' 8 . . . |
```
Varies verseCell1 in 1 step: the trumpet answers move to a sus4 add9, the colour the section uses on the last bar of a phrase.

```pattern
style: mambo
card: Latin/Horns/mambo
genre: Latin
subgenre: mambo
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 176-202
register: MIDI 46..82
horns[cluster] : | . . R+5+8+9 . ' . . R+5+8+9 . ' R+5+8+9 . . . ' R+5+8+9 ~ ~ ~ |
hornsVel     : | . . 7 . ' . . 7 . ' 8 . . . ' 8 . . . |
```
Beats 1 and 2 keep the first two punches; the last two beats put a punch on beat 3 and a chord on beat 4 that holds through the 'a' of 4, so the section lands with the band.

```pattern
style: bolero
card: Latin/Horns/bolero
genre: Latin
subgenre: bolero
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 62-74
register: MIDI 50..77
horns[triad] : | R+5+8 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
hornsVel     : | 5 . . . . . ' . . . . . . ' 5 . . . . . ' . . . . . . |
```
The bolero horns are a pad, not a riff: a soft triad under the first half of the bar and another under the second, the trumpet muted and the sax an octave below, both held through the triplet grid.

```pattern
style: bolero
card: Latin/Horns/bolero
genre: Latin
subgenre: bolero
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 62-74
register: MIDI 50..77
horns[triad] : | R+5+8 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
hornsVel     : | 5 . . . . . ' . . . . . . ' 5 . . . . . ' . . . . . . |
```
Varies verseCell1 in 1 step: the second pad moves from the plain triad to an add9, a quiet colour change under the voice.

```pattern
style: bolero
card: Latin/Horns/bolero
genre: Latin
subgenre: bolero
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 62-74
register: MIDI 50..77
horns[triad] : | R+5+8 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ~ ~ |
hornsVel     : | 5 . . . . . ' . . . . . . ' 5 . . . . . ' 5 . . . . . |
```
The first half keeps the pad; the last two beats split into an add9 on beat 3 and a plain triad on beat 4, each held to the end of the bar.

```pattern
style: cumbia
card: Latin/Horns/cumbia
genre: Latin
subgenre: cumbia
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-106
register: MIDI 50..77
horns[triad] : | . . R+5+8 . ' . . R+5+8 . |
hornsVel     : | . . 5 . ' . . 6 . |
```
The cumbia horns answer the vocal in the gaps: a short triad on the 'and' of 1 and another on the 'and' of 2, both over the two-beat bass, with the trumpet on top.

```pattern
style: cumbia
card: Latin/Horns/cumbia
genre: Latin
subgenre: cumbia
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-106
register: MIDI 50..77
horns[triad] : | . . R+5+8 . ' . . R+5+9 . |
hornsVel     : | . . 5 . ' . . 6 . |
```
Varies verseCell1 in 1 step: the second answer opens to an add9, so the riff leans into the next bar.

```pattern
style: cumbia
card: Latin/Horns/cumbia
genre: Latin
subgenre: cumbia
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-106
register: MIDI 50..77
horns[triad] : | R+5+8 ~ ~ ~ ' R+5+9 . R+5+8 . |
hornsVel     : | 6 . . . ' 5 . 6 . |
```
Beat 1 holds a triad through the beat; beat 2 turns around with an add9 on the beat and a plain triad on the 'and' of 2.

```pattern
style: merengue
card: Latin/Horns/merengue
genre: Latin
subgenre: merengue
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 138-160
register: MIDI 50..79
horns[triad] : | R+5+8 . R+5+8 . ' R+5+9 . R+5+8 . |
hornsVel     : | 6 . 6 . ' 6 . 6 . |
```
The merengue brass answers with four short punches on the 8th grid, the trumpet and sax in unison and the trombone on the bottom of the triad, all cut short over the tambora.

```pattern
style: merengue
card: Latin/Horns/merengue
genre: Latin
subgenre: merengue
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 138-160
register: MIDI 50..79
horns[triad] : | R+5+8 . . R+5+8 ' R+5+9 . R+5+8 . |
hornsVel     : | 6 . . 6 ' 6 . 6 . |
```
Varies verseCell1 in 2 steps: the second punch moves from the 'and' of 1 to the 'a' of 1, so the riff leans later into beat 2.

```pattern
style: merengue
card: Latin/Horns/merengue
genre: Latin
subgenre: merengue
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 138-160
register: MIDI 50..79
horns[triad] : | R+5+8 . R+5+9 . ' R+5+8 ~ ~ ~ |
hornsVel     : | 6 . 5 . ' 6 . . . |
```
Beat 1 keeps the first punch and the add9 on the 'and' of 1; beat 2 holds a triad through the bar, ready for the jaleo.

```pattern
style: bachata
card: Latin/Horns/bachata
genre: Latin
subgenre: bachata
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-136
register: MIDI 50..77
horns[triad] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
hornsVel     : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
The bachata horn line is a modern overdub: a long triad under the first half of the bar and another under the second, soft enough to sit under the requinto and the voice.

```pattern
style: bachata
card: Latin/Horns/bachata
genre: Latin
subgenre: bachata
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-136
register: MIDI 50..77
horns[triad] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
hornsVel     : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the second pad opens to an add9, a small lift into the chorus.

```pattern
style: bachata
card: Latin/Horns/bachata
genre: Latin
subgenre: bachata
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-136
register: MIDI 50..77
horns[triad] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+9 ~ ~ ~ |
hornsVel     : | 5 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
The first half keeps the pad; the last two beats hold a triad through beat 3 and an add9 through beat 4, so the section hands the majao a sustained chord.

```pattern
style: reggaeton
card: Latin/Horns/reggaeton
genre: Latin
subgenre: reggaeton
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-98
register: MIDI 50..79
horns[cluster] : | . . . R+5+8+9 ' . . R+5+8+9 . ' . . . R+5+8+9 ' . . R+5+8+9 . |
hornsVel     : | . . . 6 ' . . 7 . ' . . . 6 ' . . 7 . |
```
The reggaeton brass is a synth overdub: short cluster stabs on the 'a' of 1, the 'and' of 2, the 'a' of 3 and the 'and' of 4, doubling the dembow snare and never the kick.

```pattern
style: reggaeton
card: Latin/Horns/reggaeton
genre: Latin
subgenre: reggaeton
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-98
register: MIDI 50..79
horns[cluster] : | . . . R+5+8+9 ' . . R+5+8+9 . ' . . R+5+8+9 . ' . . R+5+8+9 . |
hornsVel     : | . . . 6 ' . . 7 . ' . . 6 . ' . . 7 . |
```
Varies verseCell1 in 2 steps: the third stab moves from the 'a' of 3 to the 'and' of 3, so the hook leans earlier into beat 4.

```pattern
style: reggaeton
card: Latin/Horns/reggaeton
genre: Latin
subgenre: reggaeton
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-98
register: MIDI 50..79
horns[cluster] : | . . . R+5+8+9 ' . . R+5+8+9 . ' . . R+5+8+9 . ' R+5+9 ~ R+5+8+9 . |
hornsVel     : | . . . 6 ' . . 7 . ' . . 6 . ' 6 . 7 . |
```
Beats 1 and 2 keep the first two stabs; the last two beats add a stab on the 'and' of 3 and a held add9 on beat 4, which carries into the chorus.

```pattern
style: tango
card: Latin/Horns/tango
genre: Latin
subgenre: tango
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 50..79
horns[cluster] : | R+5+8+9 . . . ' . . . . ' R+5+8+9 . . . ' R+5+8+9 . R+5+8+9 . |
hornsVel     : | 7 . . . ' . . . . ' 7 . . . ' 6 . 7 . |
```
The tango horn section copies the bandoneon: a hard marcato on beats 1 and 3 and the chan-chan on beat 4 and the 'and' of 4, all short and dry with no vibrato.

```pattern
style: tango
card: Latin/Horns/tango
genre: Latin
subgenre: tango
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 50..79
horns[cluster] : | R+5+8+9 . . . ' . . . . ' R+5+8+9 . . . ' R+5+8+9 . R+4+5+8 . |
hornsVel     : | 7 . . . ' . . . . ' 7 . . . ' 6 . 7 . |
```
Varies verseCell1 in 1 step: the last chan-chan moves to a sus4 voicing, a drier end to the phrase.

```pattern
style: tango
card: Latin/Horns/tango
genre: Latin
subgenre: tango
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 50..79
horns[cluster] : | R+5+8+9 . . . ' x . . . ' R+5+8+9 . . . ' R+5+8+9 ~ ~ ~ |
hornsVel     : | 7 . . . ' 3 . . . ' 7 . . . ' 7 . . . |
```
Beats 1 and 2 keep the marcato and add a breath stroke on beat 2; the last two beats restate the marcato and hold the final chord through the 'a' of 4.

```pattern
style: latin-pop
card: Latin/Horns/latin-pop
genre: Latin
subgenre: latin-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 50..79
horns[triad] : | . . R+5+8 . ' . . R+5+8 . ' . . R+5+9 . ' . . R+5+8 . |
hornsVel     : | . . 5 . ' . . 6 . ' . . 6 . ' . . 5 . |
```
The Latin pop horn section is a chorus colour: short triads on the 'and' of 1, the 'and' of 2, the 'and' of 3 and the 'and' of 4, mixed under the vocal and doubled by a synth.

```pattern
style: latin-pop
card: Latin/Horns/latin-pop
genre: Latin
subgenre: latin-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 50..79
horns[triad] : | . . R+5+8 . ' . . R+5+8 . ' . . . R+5+9 ' . . R+5+8 . |
hornsVel     : | . . 5 . ' . . 6 . ' . . . 6 ' . . 5 . |
```
Varies verseCell1 in 2 steps: the add9 moves from the 'and' of 3 to the 'a' of 3, so the stab lands later before the barline.

```pattern
style: latin-pop
card: Latin/Horns/latin-pop
genre: Latin
subgenre: latin-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 50..79
horns[triad] : | . . R+5+8 . ' . . R+5+8 . ' R+5+8 . R+5+9 . ' R+5+8 ~ ~ ~ |
hornsVel     : | . . 5 . ' . . 6 . ' 6 . 6 . ' 6 . . . |
```
Beats 1 and 2 keep the first two stabs; the last two beats add a triad on beat 3, an add9 on the 'and' of 3 and a triad on beat 4 that holds through the bar.
