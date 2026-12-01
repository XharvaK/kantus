# Latin / Voices: Pattern Figures

Structure-only idiomatic vocal figures for all eleven Latin styles. Each block is one chord-relative voice lane plus its velocity lane; held notes are written as ~, groups are separated with ' and bars with |. The eight-bar salsa blocks keep the anchor voicings third-neutral so the same coro shape sits over the minor, major and dominant chords of the chart.

```pattern
style: salsa
card: Latin/Voices/salsa
genre: Latin
subgenre: salsa
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 172-196
register: MIDI 48..77
voices[triad] : | . . R+5+8 ~ ' ~ ~ . . ' . . R+5+8 ~ ' ~ ~ b3+5+8 . |
voicesVel    : | . . 6 . ' . . . . ' . . 6 . ' . . 5 . |
```
The coro answers the lead line with a three-part chord on the 'and' of 1 and another on the 'and' of 3, both sung on an open 'ah' and cut off before the next line; the last answer adds the minor third for colour.

```pattern
style: salsa
card: Latin/Voices/salsa
genre: Latin
subgenre: salsa
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 172-196
register: MIDI 48..77
voices[triad] : | . . R+5+8 ~ ' ~ ~ . . ' . . R+5+8 ~ ' ~ ~ 4+5+8 . |
voicesVel    : | . . 6 . ' . . . . ' . . 6 . ' . . 5 . |
```
Varies verseCell1 in 1 step: the last answer moves from the minor third to a sus4, so the coro ends on an open vowel rather than a closed chord.

```pattern
style: salsa
card: Latin/Voices/salsa
genre: Latin
subgenre: salsa
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 172-196
register: MIDI 48..77
voices[triad] : | . . R+5+8 ~ ' ~ ~ . . ' R+5+8 ~ ~ ~ ' b3+5+8 ~ ~ ~ |
voicesVel    : | . . 6 . ' . . . . ' 6 . . . ' 6 . . . |
```
Beats 1 and 2 keep the first answer; the last two beats answer twice, a plain triad on beat 3 and a minor triad on beat 4, both held to the barline.

```pattern
style: salsa
card: Latin/Voices/salsa
genre: Latin
subgenre: salsa
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 172-196
progression: | Am | Dm | E7 | Am | F | Dm | E7 | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..77
voices[triad] : | . . R+5+8 ~ ' ~ ~ . . ' . . R+5+8 ~ ' ~ ~ 4+5+8 ~ | . . R+5+8 ~ ' ~ ~ . . ' . . R+5+8 ~ ' ~ ~ 4+5+8 ~ | . . R+5+8 ~ ' ~ ~ . . ' . . R+5+8 ~ ' ~ ~ R+5+9 ~ | . . R+5+8 ~ ' ~ ~ . . ' . . R+5+8 ~ ' ~ b3+5+8 ~ ~ | . . R+5+8 ~ ' ~ ~ . . ' . . R+5+8 ~ ' ~ ~ 4+5+8 ~ | . . R+5+8 ~ ' ~ ~ . . ' . . R+5+8 ~ ' ~ ~ 4+5+8 ~ | . . R+4+5 ~ ' ~ ~ . . ' . . R+5+8 ~ ' ~ ~ 4+5+8 ~ | . . R+5+8 ~ ' ~ ~ . . ' . . R+5+8 ~ ' b3+5+8 R+5+8 b3+5+8 R+5+9 |
voicesVel    : | . . 6 . ' . . . . ' . . 6 . ' . . 5 . | . . 6 . ' . . . . ' . . 6 . ' . . 5 . | . . 6 . ' . . . . ' . . 6 . ' . . 6 . | . . 6 . ' . . . . ' . . 6 . ' . 6 . . | . . 6 . ' . . . . ' . . 6 . ' . . 5 . | . . 6 . ' . . . . ' . . 6 . ' . . 5 . | . . 6 . ' . . . . ' . . 6 . ' . . 5 . | . . 6 . ' . . . . ' . . 6 . ' 7 7 7 7 |```
Bars 1, 2, 5 and 6 hold the coro answers. Bar 3 opens the last answer to an add9 (1 step). Bar 4 answers inside its last beat with a minor chord on the 'e' of 4, held to the barline (2 steps). Bar 7 opens the first answer to a sus4 (1 step). Bar 8 fills the last beat with four chord attacks across that beat (4 steps). The anchor answers have no third, so they sit over Am, Dm, F and E7.

```pattern
style: salsa
card: Latin/Voices/salsa
genre: Latin
subgenre: salsa
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 172-196
progression: | Am | F | C | G | Am | F | E7 | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 50..79
voices[triad] : | R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+9 ~ ~ ~ | R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+9 ~ ~ ~ | R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+9 ~ ~ ~ ' R+5+9 ~ ~ ~ | R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+9 ~ R+4+5 ~ | R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+9 ~ ~ ~ | R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+9 ~ ~ ~ | R+5+8 ~ ~ ~ ' R+4+5 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+9 ~ ~ ~ | R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' b3+5+8 R+5+8 b3+5+8 R+5+9 |
voicesVel    : | 7 . . . ' 7 . . . ' 7 . . . ' 7 . . . | 7 . . . ' 7 . . . ' 7 . . . ' 7 . . . | 7 . . . ' 7 . . . ' 7 . . . ' 7 . . . | 7 . . . ' 7 . . . ' 7 . . . ' 7 . 7 . | 7 . . . ' 7 . . . ' 7 . . . ' 7 . . . | 7 . . . ' 7 . . . ' 7 . . . ' 7 . . . | 7 . . . ' 7 . . . ' 7 . . . ' 7 . . . | 7 . . . ' 7 . . . ' 7 . . . ' 8 8 8 8 |```
The coro moves to one chord per beat, louder and on a full 'ah'. Bars 1, 2, 5 and 6 are the anchor. Bar 3 opens the beat-3 chord to an add9 (1 step). Bar 4 answers inside its last beat with a sus4 chord on the 'and' of 4 (1 step). Bar 7 opens the beat-2 chord to a sus4 (1 step). Bar 8 fills the last beat with four chord attacks across that beat (4 steps) and is louder than the verse in every bar.

```pattern
style: son-montuno
card: Latin/Voices/son-montuno
genre: Latin
subgenre: son-montuno
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 48..77
voices[triad] : | . . . . ' R+5+8 ~ ~ ~ ' . . . . ' R+5+8 ~ ~ ~ |
voicesVel    : | . . . . ' 5 . . . ' . . . . ' 5 . . . |
```
The son coro enters only in the montuno: two voices on a triad at the start of beat 2 and another at the start of beat 4, sung on a soft 'ay' and held to the end of each half-bar.

```pattern
style: son-montuno
card: Latin/Voices/son-montuno
genre: Latin
subgenre: son-montuno
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 48..77
voices[triad] : | . . . . ' R+5+8 ~ ~ ~ ' . . . . ' R+5+9 ~ ~ ~ |
voicesVel    : | . . . . ' 5 . . . ' . . . . ' 5 . . . |
```
Varies verseCell1 in 1 step: the second answer opens to an add9, a quiet lift into the next coro line.

```pattern
style: son-montuno
card: Latin/Voices/son-montuno
genre: Latin
subgenre: son-montuno
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 48..77
voices[triad] : | . . . . ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+9 ~ ~ ~ |
voicesVel    : | . . . . ' 5 . . . ' 5 . . . ' 5 . . . |
```
Beats 1 and 2 keep the first held answer; the last two beats add a triad on beat 3 and an add9 on beat 4, each held to the barline.

```pattern
style: cha-cha-cha
card: Latin/Voices/cha-cha-cha
genre: Latin
subgenre: cha-cha-cha
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 48..77
voices[triad] : | . . . . ' . . . . ' . . . . ' R+5+8 ~ R+5+8 ~ |
voicesVel    : | . . . . ' . . . . ' . . . . ' 6 . 6 . |
```
The coro answers the three-note cell: a triad on beat 4 held for two steps and another on the 'and' of 4 held to the barline, both on the syllables 'cha-cha-cha'.

```pattern
style: cha-cha-cha
card: Latin/Voices/cha-cha-cha
genre: Latin
subgenre: cha-cha-cha
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 48..77
voices[triad] : | . . . . ' . . . . ' . . . . ' R+5+8 ~ R+5+9 ~ |
voicesVel    : | . . . . ' . . . . ' . . . . ' 6 . 6 . |
```
Varies verseCell1 in 1 step: the second answer opens to an add9, so the cell points into the next bar.

```pattern
style: cha-cha-cha
card: Latin/Voices/cha-cha-cha
genre: Latin
subgenre: cha-cha-cha
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 48..77
voices[triad] : | R+5+8 ~ ~ ~ ' R+5+8 . . . ' R+5+8 ~ ~ ~ ' R+5+8 ~ R+5+9 ~ |
voicesVel    : | 6 . . . ' 5 . . . ' 6 . . . ' 6 . 6 . |
```
Beat 1 holds a triad through the beat and beat 2 answers with a short chord; the last two beats restate the cell with an add9 in the middle.

```pattern
style: mambo
card: Latin/Voices/mambo
genre: Latin
subgenre: mambo
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 176-202
register: MIDI 48..79
voices[cluster] : | R+5+8+9 ~ . . ' R+5+8+9 ~ . . ' R+5+8+9 . . . ' R+5+8+9 ~ . . |
voicesVel    : | 7 . . . ' 7 . . . ' 8 . . . ' 7 . . . |
```
The mambo coro shouts: a four-part cluster on beat 1, another on beat 2, a louder one on beat 3 and the last on beat 4, each on a short 'hey' and cut off before the brass answers.

```pattern
style: mambo
card: Latin/Voices/mambo
genre: Latin
subgenre: mambo
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 176-202
register: MIDI 48..79
voices[cluster] : | R+5+8+9 ~ . . ' R+5+8+9 ~ . . ' R+5+8+9 . . . ' R+4+5+8 ~ . . |
voicesVel    : | 7 . . . ' 7 . . . ' 8 . . . ' 7 . . . |
```
Varies verseCell1 in 1 step: the last shout moves to a sus4 cluster, a harder answer into the next bar.

```pattern
style: mambo
card: Latin/Voices/mambo
genre: Latin
subgenre: mambo
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 176-202
register: MIDI 48..79
voices[cluster] : | R+5+8+9 ~ . . ' R+5+8+9 ~ . . ' R+5+8+9 ~ . . ' R+4+5+8 ~ ~ ~ |
voicesVel    : | 7 . . . ' 7 . . . ' 8 . . . ' 7 . . . |
```
Beats 1 and 2 keep the first two shouts; the last two beats add a shout on beat 3 and a held sus4 chord on beat 4 that carries into the next section.

```pattern
style: bolero
card: Latin/Voices/bolero
genre: Latin
subgenre: bolero
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 62-74
register: MIDI 48..77
voices[triad] : | R+5+8 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
voicesVel    : | 5 . . . . . ' . . . . . . ' 5 . . . . . ' . . . . . . |
```
The trio sings close harmony on long vowels: a triad on beat 1 held through the first half of the bar and another on beat 3 held through the second, with no vibrato on the inner voices.

```pattern
style: bolero
card: Latin/Voices/bolero
genre: Latin
subgenre: bolero
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 62-74
register: MIDI 48..77
voices[triad] : | R+5+8 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
voicesVel    : | 5 . . . . . ' . . . . . . ' 5 . . . . . ' . . . . . . |
```
Varies verseCell1 in 1 step: the second chord opens to an add9, a quiet colour change under the last line of the verse.

```pattern
style: bolero
card: Latin/Voices/bolero
genre: Latin
subgenre: bolero
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 62-74
register: MIDI 48..77
voices[triad] : | R+5+8 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ~ ~ ' b3+5+8 ~ ~ ~ ~ ~ |
voicesVel    : | 5 . . . . . ' . . . . . . ' 5 . . . . . ' 5 . . . . . |
```
The first half keeps the chord; the last two beats split into a triad on beat 3 and a minor triad on beat 4, both held to the barline.

```pattern
style: cumbia
card: Latin/Voices/cumbia
genre: Latin
subgenre: cumbia
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-106
register: MIDI 48..77
voices[triad] : | . . R+5+8 ~ ' . . R+5+8 ~ |
voicesVel    : | . . 5 . ' . . 6 . |
```
The cumbia coro answers the vocal in the gaps: a triad on the 'and' of 1 and another on the 'and' of 2, both on a short 'ay' over the two-beat bass.

```pattern
style: cumbia
card: Latin/Voices/cumbia
genre: Latin
subgenre: cumbia
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-106
register: MIDI 48..77
voices[triad] : | . . R+5+8 ~ ' . . R+5+9 ~ |
voicesVel    : | . . 5 . ' . . 6 . |
```
Varies verseCell1 in 1 step: the second answer opens to an add9, so the coro leans into the next bar.

```pattern
style: cumbia
card: Latin/Voices/cumbia
genre: Latin
subgenre: cumbia
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-106
register: MIDI 48..77
voices[triad] : | R+5+8 ~ ~ ~ ' R+5+9 ~ ~ ~ |
voicesVel    : | 6 . . . ' 5 . . . |
```
Beat 1 holds a triad through the beat; beat 2 turns around with an add9 held through the bar.

```pattern
style: merengue
card: Latin/Voices/merengue
genre: Latin
subgenre: merengue
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 138-160
register: MIDI 48..79
voices[triad] : | R+5+8 . R+5+8 . ' R+5+9 . R+5+8 . |
voicesVel    : | 6 . 6 . ' 6 . 6 . |
```
The merengue coro answers the jaleo with four short chords on the 8th grid, the voices in a tight triad and the syllables clipped so the tambora stays audible.

```pattern
style: merengue
card: Latin/Voices/merengue
genre: Latin
subgenre: merengue
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 138-160
register: MIDI 48..79
voices[triad] : | R+5+8 . . R+5+8 ' R+5+9 . R+5+8 . |
voicesVel    : | 6 . . 6 ' 6 . 6 . |
```
Varies verseCell1 in 2 steps: the second answer moves from the 'and' of 1 to the 'a' of 1, so the coro leans later into beat 2.

```pattern
style: merengue
card: Latin/Voices/merengue
genre: Latin
subgenre: merengue
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 138-160
register: MIDI 48..79
voices[triad] : | R+5+8 . R+5+9 . ' R+5+8 ~ ~ ~ |
voicesVel    : | 6 . 5 . ' 6 . . . |
```
Beat 1 keeps the first answer and the add9 on the 'and' of 1; beat 2 holds a triad through the bar, ready for the next jaleo line.

```pattern
style: bachata
card: Latin/Voices/bachata
genre: Latin
subgenre: bachata
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-136
register: MIDI 48..77
voices[triad] : | R+5+8 ~ ~ ~ ' . . . . ' R+5+9 ~ ~ ~ ' . . . . |
voicesVel    : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
The bachata backing chorus answers in the majao: a triad on beat 1 held for a beat and an add9 on beat 3 held for a beat, soft under the lead and the requinto.

```pattern
style: bachata
card: Latin/Voices/bachata
genre: Latin
subgenre: bachata
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-136
register: MIDI 48..77
voices[triad] : | R+5+8 ~ ~ ~ ' . . . . ' R+5+8 ~ ~ ~ ' . . . . |
voicesVel    : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the second answer drops the ninth and holds a plain triad, a drier sound for the derecho.

```pattern
style: bachata
card: Latin/Voices/bachata
genre: Latin
subgenre: bachata
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-136
register: MIDI 48..77
voices[triad] : | R+5+8 ~ ~ ~ ' . . . . ' R+5+8 ~ ~ ~ ' R+5+9 ~ ~ ~ |
voicesVel    : | 5 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
The first half keeps the two answers; the last two beats hold a triad through beat 3 and an add9 through beat 4.

```pattern
style: reggaeton
card: Latin/Voices/reggaeton
genre: Latin
subgenre: reggaeton
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-98
register: MIDI 48..77
voices[cluster] : | . . . R+5+8+9 ' . . R+5+8+9 . ' . . . R+5+8+9 ' . . R+5+8+9 . |
voicesVel    : | . . . 6 ' . . 7 . ' . . . 6 ' . . 7 . |
```
The reggaeton hook is a gang vocal: a short four-part shout on the 'a' of 1, the 'and' of 2, the 'a' of 3 and the 'and' of 4, doubling the dembow snare and never the kick.

```pattern
style: reggaeton
card: Latin/Voices/reggaeton
genre: Latin
subgenre: reggaeton
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-98
register: MIDI 48..77
voices[cluster] : | . . . R+5+8+9 ' . . R+5+8+9 . ' . . . R+5+8+9 ' . . R+5+9 . |
voicesVel    : | . . . 6 ' . . 7 . ' . . . 6 ' . . 7 . |
```
Varies verseCell1 in 1 step: the last shout drops to a three-note cluster, a darker end to the hook.

```pattern
style: reggaeton
card: Latin/Voices/reggaeton
genre: Latin
subgenre: reggaeton
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-98
register: MIDI 48..77
voices[cluster] : | . . . R+5+8+9 ' . . R+5+8+9 . ' . . R+5+8+9 . ' R+5+9 ~ . . |
voicesVel    : | . . . 6 ' . . 7 . ' . . 6 . ' 6 . . . |
```
Beats 1 and 2 keep the first two shouts; the last two beats add a shout on the 'and' of 3 and a held chord on beat 4.

```pattern
style: tango
card: Latin/Voices/tango
genre: Latin
subgenre: tango
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 48..77
voices[triad] : | R+5+8 ~ . . ' . . . . ' R+5+8 ~ . . ' R+5+8 . R+5+9 . |
voicesVel    : | 7 . . . ' . . . . ' 7 . . . ' 6 . 7 . |
```
The tango vocal group is a modern overdub: it doubles the marcato on beats 1 and 3 and the chan-chan on beat 4 and the 'and' of 4, short and dry, with no vibrato.

```pattern
style: tango
card: Latin/Voices/tango
genre: Latin
subgenre: tango
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 48..77
voices[triad] : | R+5+8 ~ . . ' . . . . ' R+5+8 ~ . . ' R+5+8 . R+5+8 . |
voicesVel    : | 7 . . . ' . . . . ' 7 . . . ' 6 . 7 . |
```
Varies verseCell1 in 1 step: the last chan-chan drops the ninth and closes on a plain triad.

```pattern
style: tango
card: Latin/Voices/tango
genre: Latin
subgenre: tango
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 48..77
voices[triad] : | R+5+8 ~ . . ' R+5+8 . . . ' R+5+8 ~ . . ' R+5+9 ~ . . |
voicesVel    : | 7 . . . ' 4 . . . ' 7 . . . ' 7 . . . |
```
Beats 1 and 2 keep the marcato and add a soft chord on beat 2; the last two beats restate the marcato and hold the final chan-chan.

```pattern
style: latin-pop
card: Latin/Voices/latin-pop
genre: Latin
subgenre: latin-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 48..79
voices[cluster] : | R+5+8+9 ~ ~ ~ ' . . . . ' R+5+9 ~ ~ ~ ' . . . . |
voicesVel    : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
The Latin pop backing stack doubles the hook in the chorus: a cluster on beat 1 held for a beat and an add9 on beat 3 held for a beat, mixed under the lead vocal.

```pattern
style: latin-pop
card: Latin/Voices/latin-pop
genre: Latin
subgenre: latin-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 48..79
voices[cluster] : | R+5+8+9 ~ ~ ~ ' . . . . ' R+5+8+9 ~ ~ ~ ' . . . . |
voicesVel    : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the second answer widens from an add9 to a full cluster, a small lift into the final chorus.

```pattern
style: latin-pop
card: Latin/Voices/latin-pop
genre: Latin
subgenre: latin-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 48..79
voices[cluster] : | R+5+8+9 ~ ~ ~ ' . . . . ' R+5+8+9 ~ ~ ~ ' R+5+9 ~ ~ ~ |
voicesVel    : | 5 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
The first half keeps the two answers; the last two beats hold a cluster through beat 3 and an add9 through beat 4.
