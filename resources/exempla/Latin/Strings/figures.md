# Latin / Strings: Pattern Figures

Structure-only idiomatic string-section figures for all eleven Latin styles. Each block is one chord-relative string lane plus its velocity lane; held notes are written as ~, groups are separated with ' and bars with |. The eight-bar salsa blocks keep the anchor voicings third-neutral so the pad sits over the minor, major and dominant chords of the chart.

```pattern
style: salsa
card: Latin/Strings/salsa
genre: Latin
subgenre: salsa
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 172-196
register: MIDI 55..84
strings[cluster] : | R+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel   : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
The salsa violins hold a cluster pad under the coro: a chord on beat 1 held through the half-bar and a second on beat 3 held through the bar, both bowed softly under the voice.

```pattern
style: salsa
card: Latin/Strings/salsa
genre: Latin
subgenre: salsa
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 172-196
register: MIDI 55..84
strings[cluster] : | R+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+4+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel   : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the second pad moves to a sus4 cluster, so the second half of the bar opens without changing the rhythm.

```pattern
style: salsa
card: Latin/Strings/salsa
genre: Latin
subgenre: salsa
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 172-196
register: MIDI 55..84
strings[cluster] : | R+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' R+4+5+8 ~ ~ ~ |
stringsVel   : | 6 . . . ' . . . . ' 6 . . . ' 6 . . . |
```
The first half keeps the pad; the last two beats split into a cluster on beat 3 and a sus4 cluster on beat 4, both held to the barline.

```pattern
style: salsa
card: Latin/Strings/salsa
genre: Latin
subgenre: salsa
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 172-196
progression: | Am | Dm | E7 | Am | F | Dm | E7 | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..84
strings[cluster] : | R+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ | R+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' ~ ~ R+4+5+8 ~ | R+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ | R+4+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8+9 ~ R+4+5+8 ~ ' R+5+8+9 R+4+5+8 R+5+8+9 R+4+5+8 |
stringsVel   : | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' 6 . . . | 6 . . . ' . . . . ' 6 . . . ' . . 7 . | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 6 . 7 . ' 7 7 8 7 |```
Bars 1, 2, 5 and 6 hold the two half-bar pads. Bar 3 splits the second pad into a shorter cluster and a new one on beat 4 (2 steps). Bar 4 keeps the pad but answers with a sus4 cluster on the 'and' of 4 (1 step). Bar 7 opens the first pad to a sus4 (1 step). Bar 8 breaks the second half into five short clusters from the 'and' of 3 through the last beat (5 steps). No third is written in the anchor, so the pad sits over Am, Dm, F and E7.

```pattern
style: salsa
card: Latin/Strings/salsa
genre: Latin
subgenre: salsa
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 172-196
progression: | Am | F | C | G | Am | F | E7 | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 57..86
strings[cluster] : | R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ | R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ | R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' R+5+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ | R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ R+4+5+8 ~ | R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ | R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ | R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' R+5+9 ~ ~ ~ | R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ R+4+5+8 ~ ' R+5+8+9 R+4+5+8 R+5+8+9 R+4+5+8 |
stringsVel   : | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 7 . . . ' 6 . 7 . | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 7 . . . ' 7 . . . | 7 . . . ' 6 . . . ' 7 . 7 . ' 8 7 8 7 |```
The coro moves the strings to one chord per beat, bowed harder. Bars 1, 2, 5 and 6 are the anchor. Bar 3 opens the beat-3 chord to an add9 cluster (1 step). Bar 4 answers with a sus4 cluster on the 'and' of 4 (1 step). Bar 7 opens the beat-4 chord to an add9 cluster (1 step). Bar 8 breaks the second half into five short clusters from the 'and' of 3 through the last beat (5 steps) and is louder than the verse in every bar.

```pattern
style: son-montuno
card: Latin/Strings/son-montuno
genre: Latin
subgenre: son-montuno
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 55..84
strings[mono] : | R . 5 . ' 8 . 5 . ' R . 5 . ' 8 . 5 . |
stringsVel   : | 5 . 5 . ' 5 . 5 . ' 5 . 5 . ' 5 . 5 . |
```
The son violin plays a counter-line in 8ths, root, fifth and octave, under the voice and above the tres; the bowing is light and the line leaves the guajeo to the guitar.

```pattern
style: son-montuno
card: Latin/Strings/son-montuno
genre: Latin
subgenre: son-montuno
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 55..84
strings[mono] : | R . 5 . ' 8 . 5 . ' R . 5 . ' 9 . 5 . |
stringsVel   : | 5 . 5 . ' 5 . 5 . ' 5 . 5 . ' 5 . 5 . |
```
Varies verseCell1 in 1 step: the octave on beat 4 moves to the ninth, a quiet lift into the montuno.

```pattern
style: son-montuno
card: Latin/Strings/son-montuno
genre: Latin
subgenre: son-montuno
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 55..84
strings[mono] : | R . 5 . ' 8 . 5 . ' 5 . 8 . ' 9 . R . |
stringsVel   : | 5 . 5 . ' 5 . 5 . ' 5 . 6 . ' 5 . 6 . |
```
Beats 1 and 2 keep the counter-line; the last two beats turn it around with the fifth on beat 3, the octave on the 'and' of 3, the ninth on beat 4 and the root on the 'and' of 4.

```pattern
style: cha-cha-cha
card: Latin/Strings/cha-cha-cha
genre: Latin
subgenre: cha-cha-cha
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 55..84
strings[mono] : | R . b3 . ' 5 . 8 . ' 6 . 5 . ' b3 . R . |
stringsVel   : | 6 . 5 . ' 6 . 5 . ' 5 . 5 . ' 5 . 6 . |
```
The charanga violins play in unison with the flute: a light 8th-note line that states the three-note cell at the end of the bar and answers the voice in the gaps.

```pattern
style: cha-cha-cha
card: Latin/Strings/cha-cha-cha
genre: Latin
subgenre: cha-cha-cha
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 55..84
strings[mono] : | R . b3 . ' 5 . 8 . ' 6 . 5 . ' b3 . 5 . |
stringsVel   : | 6 . 5 . ' 6 . 5 . ' 5 . 5 . ' 5 . 5 . |
```
Varies verseCell1 in 1 step: the last note moves from the root to the fifth, so the line points into the next bar.

```pattern
style: cha-cha-cha
card: Latin/Strings/cha-cha-cha
genre: Latin
subgenre: cha-cha-cha
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 55..84
strings[mono] : | R . b3 . ' 5 . 8 . ' 6 . 5 . ' 8 . R . |
stringsVel   : | 6 . 5 . ' 6 . 5 . ' 5 . 5 . ' 5 . 6 . |
```
Beats 1 and 2 keep the line; the last two beats turn it around with the sixth on beat 3, the fifth on the 'and' of 3, the octave on beat 4 and the root on the 'and' of 4.

```pattern
style: mambo
card: Latin/Strings/mambo
genre: Latin
subgenre: mambo
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 176-202
register: MIDI 55..84
strings[cluster] : | R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ |
stringsVel   : | 6 . . . ' 6 . . . ' 6 . . . ' 6 . . . |
```
The mambo strings are a pad under the brass: one cluster chord per beat, bowed short and even, with no counter-line while the brass riffs.

```pattern
style: mambo
card: Latin/Strings/mambo
genre: Latin
subgenre: mambo
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 176-202
register: MIDI 55..84
strings[cluster] : | R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' R+4+5+8 ~ ~ ~ |
stringsVel   : | 6 . . . ' 6 . . . ' 6 . . . ' 6 . . . |
```
Varies verseCell1 in 1 step: the beat-4 chord moves to a sus4 cluster, so the pad opens into the next bar.

```pattern
style: mambo
card: Latin/Strings/mambo
genre: Latin
subgenre: mambo
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 176-202
register: MIDI 55..84
strings[cluster] : | R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' R+4+5+8 ~ ~ ~ |
stringsVel   : | 6 . . . ' 6 . . . ' 7 . . . ' 7 . . . |
```
Beats 1 and 2 keep the pad; the last two beats put a cluster on beat 3 and a sus4 cluster on beat 4, both louder and held to the barline.

```pattern
style: bolero
card: Latin/Strings/bolero
genre: Latin
subgenre: bolero
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 62-74
register: MIDI 48..84
strings[triad] : | R+5+8 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
stringsVel   : | 5 . . . . . ' . . . . . . ' 5 . . . . . ' . . . . . . |
```
The bolero strings swell under the voice: a soft triad on beat 1 held through the first half and another on beat 3 held through the second, both bowed with a slow attack and no vibrato on the low notes.

```pattern
style: bolero
card: Latin/Strings/bolero
genre: Latin
subgenre: bolero
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 62-74
register: MIDI 48..84
strings[triad] : | R+5+8 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
stringsVel   : | 5 . . . . . ' . . . . . . ' 5 . . . . . ' . . . . . . |
```
Varies verseCell1 in 1 step: the second pad opens to an add9, a quiet colour change under the last line of the verse.

```pattern
style: bolero
card: Latin/Strings/bolero
genre: Latin
subgenre: bolero
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 62-74
register: MIDI 48..84
strings[triad] : | R+5+8 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ~ ~ ' b3+5+8 ~ ~ ~ ~ ~ |
stringsVel   : | 5 . . . . . ' . . . . . . ' 5 . . . . . ' 5 . . . . . |
```
The first half keeps the pad; the last two beats split into a triad on beat 3 and a minor triad on beat 4, both held to the barline.

```pattern
style: cumbia
card: Latin/Strings/cumbia
genre: Latin
subgenre: cumbia
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-106
register: MIDI 48..79
strings[triad] : | R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ |
stringsVel   : | 5 . . . ' 5 . . . |
```
The cumbia strings are a synth pad or a small section: one triad on beat 1 held through the beat and another on beat 2, both soft over the two-beat bass.

```pattern
style: cumbia
card: Latin/Strings/cumbia
genre: Latin
subgenre: cumbia
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-106
register: MIDI 48..79
strings[triad] : | R+5+8 ~ ~ ~ ' R+5+9 ~ ~ ~ |
stringsVel   : | 5 . . . ' 5 . . . |
```
Varies verseCell1 in 1 step: the second pad opens to an add9, a small lift into the next bar.

```pattern
style: cumbia
card: Latin/Strings/cumbia
genre: Latin
subgenre: cumbia
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-106
register: MIDI 48..79
strings[triad] : | R+5+8 ~ ~ ~ ' R+5+9 ~ R+5+8 . |
stringsVel   : | 6 . . . ' 5 . 5 . |
```
Beat 1 keeps the held triad; beat 2 turns around with an add9 on the beat and a short triad on the 'and' of 2.

```pattern
style: merengue
card: Latin/Strings/merengue
genre: Latin
subgenre: merengue
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 138-160
register: MIDI 55..84
strings[triad] : | . . R+5+8 . ' R+5+8 . R+5+9 . |
stringsVel   : | . . 5 . ' 6 . 5 . |
```
The merengue strings play short bowed chords on the offbeats, under the brass and over the guira, with the bow stopping between strokes.

```pattern
style: merengue
card: Latin/Strings/merengue
genre: Latin
subgenre: merengue
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 138-160
register: MIDI 55..84
strings[triad] : | . . . R+5+8 ' R+5+8 . R+5+9 . |
stringsVel   : | . . . 5 ' 6 . 5 . |
```
Varies verseCell1 in 2 steps: the first chord moves from the 'and' of 1 to the 'a' of 1, so the section leans later into beat 2.

```pattern
style: merengue
card: Latin/Strings/merengue
genre: Latin
subgenre: merengue
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 138-160
register: MIDI 55..84
strings[triad] : | R+5+8 . R+5+9 . ' R+5+8 ~ ~ ~ |
stringsVel   : | 6 . 5 . ' 6 . . . |
```
Beat 1 puts a short chord on the beat and the add9 on the 'and' of 1; beat 2 holds a triad through the bar, ready for the jaleo.

```pattern
style: bachata
card: Latin/Strings/bachata
genre: Latin
subgenre: bachata
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-136
register: MIDI 48..79
strings[triad] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel   : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
The bachata strings are a modern pad: a long triad under the first half of the bar and an add9 under the second, soft under the requinto and the voice.

```pattern
style: bachata
card: Latin/Strings/bachata
genre: Latin
subgenre: bachata
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-136
register: MIDI 48..79
strings[triad] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel   : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the second pad drops the ninth and holds a plain triad, a drier sound for the derecho.

```pattern
style: bachata
card: Latin/Strings/bachata
genre: Latin
subgenre: bachata
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-136
register: MIDI 48..79
strings[triad] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+9 ~ ~ ~ |
stringsVel   : | 5 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
The first half keeps the pad; the last two beats hold a triad through beat 3 and an add9 through beat 4, handing the majao a sustained chord.

```pattern
style: reggaeton
card: Latin/Strings/reggaeton
genre: Latin
subgenre: reggaeton
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-98
register: MIDI 55..84
strings[cluster] : | R+5+8+9 ~ . . ' R+5+8+9 ~ . . ' R+5+8+9 ~ . . ' R+5+8+9 ~ . . |
stringsVel   : | 6 . . . ' 6 . . . ' 6 . . . ' 6 . . . |
```
The reggaeton strings are a synth-string patch: short cluster stabs on the beat and the 'and' of 2, on the 'a' of 3 and on the 'and' of 4, doubling the synth hook and never the kick.

```pattern
style: reggaeton
card: Latin/Strings/reggaeton
genre: Latin
subgenre: reggaeton
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-98
register: MIDI 55..84
strings[cluster] : | R+5+8+9 ~ . . ' R+5+8+9 ~ . . ' R+5+9 ~ . . ' R+5+8+9 ~ . . |
stringsVel   : | 6 . . . ' 6 . . . ' 6 . . . ' 6 . . . |
```
Varies verseCell1 in 1 step: the third stab drops to a plain add9 cluster, a darker colour for the verse.

```pattern
style: reggaeton
card: Latin/Strings/reggaeton
genre: Latin
subgenre: reggaeton
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-98
register: MIDI 55..84
strings[cluster] : | R+5+8+9 ~ . . ' R+5+8+9 ~ . . ' . . R+5+8+9 ~ ' R+5+9 ~ ~ ~ |
stringsVel   : | 6 . . . ' 6 . . . ' . . 6 . ' 6 . . . |
```
Beats 1 and 2 keep the first two stabs; the last two beats add a stab on the 'and' of 3 and an add9 on beat 4 held through the bar.

```pattern
style: tango
card: Latin/Strings/tango
genre: Latin
subgenre: tango
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 55..84
strings[cluster] : | R+5+8+9 . . . ' . . . . ' R+5+8+9 . . . ' R+5+8+9 . R+5+9 . |
stringsVel   : | 7 . . . ' . . . . ' 7 . . . ' 6 . 7 . |
```
The tango violins play the marcato with the bandoneon: hard chords on beats 1 and 3 and the chan-chan on beat 4 and the 'and' of 4, with a short down-bow on each stroke and no vibrato.

```pattern
style: tango
card: Latin/Strings/tango
genre: Latin
subgenre: tango
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 55..84
strings[cluster] : | R+5+8+9 . . . ' . . . . ' R+5+8+9 . . . ' R+5+8+9 . R+4+5+8 . |
stringsVel   : | 7 . . . ' . . . . ' 7 . . . ' 6 . 7 . |
```
Varies verseCell1 in 1 step: the last chan-chan moves to a sus4 voicing, a drier end to the phrase.

```pattern
style: tango
card: Latin/Strings/tango
genre: Latin
subgenre: tango
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 55..84
strings[cluster] : | R+5+8+9 . . . ' R+5+8 . . . ' R+5+8+9 . . . ' R+5+8+9 . R+5+9 . |
stringsVel   : | 7 . . . ' 4 . . . ' 7 . . . ' 6 . 7 . |
```
Beats 1 and 2 keep the marcato and add a soft chord on beat 2; the last two beats restate the marcato and the chan-chan.

```pattern
style: latin-pop
card: Latin/Strings/latin-pop
genre: Latin
subgenre: latin-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 50..84
strings[cluster] : | R+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel   : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
The Latin pop strings are a chorus pad: a long cluster under the first half of the bar and an add9 under the second, mixed under the vocal and the synth.

```pattern
style: latin-pop
card: Latin/Strings/latin-pop
genre: Latin
subgenre: latin-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 50..84
strings[cluster] : | R+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel   : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the second pad widens from an add9 to a full cluster, a small lift into the chorus.

```pattern
style: latin-pop
card: Latin/Strings/latin-pop
genre: Latin
subgenre: latin-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 50..84
strings[cluster] : | R+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' R+5+9 ~ ~ ~ |
stringsVel   : | 5 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
The first half keeps the pad; the last two beats hold a cluster through beat 3 and an add9 through beat 4, ready for the final chorus.
