# Latin / Lead: Pattern Figures

Structure-only idiomatic lead figures for all eleven Latin styles. Each block is a single lead lane plus its velocity lane, with degrees relative to the key tonic (A minor) written as degrees: key. One degree per attack, no stacks. Held notes are written as ~, groups are separated with ' and bars with |. The eight-bar salsa lines keep the anchor bars free of b3 and 3 so the same phrase sits over the minor, major and dominant chords of the chart.

```pattern
style: salsa
card: Latin/Lead/salsa
genre: Latin
subgenre: salsa
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 172-196
register: MIDI 55..84
degrees: key
lead         : | . R . 4 ' 5 . b7 . ' 5 . 4 . ' R . 5 . |
leadVel      : | . 6 . 5 ' 6 . 6 . ' 6 . 5 . ' 6 . 5 . |
```
The salsa lead states a short coro melody in A minor pentatonic: a pickup on the 'e' of 1, answers on beats 2, 3 and 4, and the phrase leaves beat 1 to the voice and the piano. The line is barred to the 2-3 clave, so its accents move with the direction.

```pattern
style: salsa
card: Latin/Lead/salsa
genre: Latin
subgenre: salsa
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 172-196
register: MIDI 55..84
degrees: key
lead         : | . R . 4 ' 5 . b7 . ' 5 . 4 . ' R . 8 . |
leadVel      : | . 6 . 5 ' 6 . 6 . ' 6 . 5 . ' 6 . 5 . |
```
Varies verseCell1 in 1 step: the last note climbs from the fifth to the octave, a brighter lead into the coro.

```pattern
style: salsa
card: Latin/Lead/salsa
genre: Latin
subgenre: salsa
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 172-196
register: MIDI 55..84
degrees: key
lead         : | . R . 4 ' 5 . b7 . ' 5 . 4 . ' 8 . R . |
leadVel      : | . 6 . 5 ' 6 . 6 . ' 6 . 5 . ' 6 . 6 . |
```
Beats 1 and 2 keep the pickup and the first answers; the last two beats turn the line around with the octave on beat 4 and the root on the 'and' of 4.

```pattern
style: salsa
card: Latin/Lead/salsa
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
degrees: key
lead         : | . R . 4 ' 5 . b7 . ' 5 . 4 . ' 8 . 5 . | . R . 4 ' 5 . b7 . ' 5 . 4 . ' 8 . 5 . | . R . 4 ' 5 . 4 . ' 5 . 4 . ' 8 . 5 . | . R . 4 ' 5 . b7 . ' 5 . 4 . ' 8 b3 5 . | . R . 4 ' 5 . b7 . ' 5 . 4 . ' 8 . 5 . | . R . 4 ' 5 . b7 . ' 5 . 4 . ' 8 . 5 . | . R . 4 ' 5 . #5 . ' 5 . 4 . ' 8 . 5 . | . R . 4 ' 5 . b7 . ' 5 . 4 . ' 9 b3 5 4 |
leadVel      : | . 6 . 5 ' 6 . 5 . ' 6 . 5 . ' 6 . 5 . | . 6 . 5 ' 6 . 5 . ' 6 . 5 . ' 6 . 5 . | . 6 . 5 ' 6 . 6 . ' 6 . 5 . ' 6 . 5 . | . 6 . 5 ' 6 . 5 . ' 6 . 5 . ' 6 6 5 . | . 6 . 5 ' 6 . 5 . ' 6 . 5 . ' 6 . 5 . | . 6 . 5 ' 6 . 5 . ' 6 . 5 . ' 6 . 5 . | . 6 . 5 ' 6 . 6 . ' 6 . 5 . ' 6 . 5 . | . 6 . 5 ' 6 . 5 . ' 6 . 5 . ' 7 7 5 7 |
```
Bars 1, 2, 5 and 6 keep the A minor pentatonic phrase. Bar 3 replaces the flat seventh with the fourth (1 step), so the line avoids the minor third of E7. Bar 4 answers inside its last beat with a minor third on the 'e' of 4 (1 step) over Am. Bar 7 replaces the flat seventh with the sharp fifth (1 step) over E7. Bar 8 fills the last beat with the ninth, the minor third and the fourth (3 steps). The anchor has no third, so it sits over Am, Dm, F and E7.

```pattern
style: salsa
card: Latin/Lead/salsa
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
degrees: key
lead         : | . R . 5 ' 4 . 5 . ' 9 . 5 . ' 8 . 5 . | . R . 5 ' 4 . 5 . ' 9 . 5 . ' 8 . 5 . | . R . 5 ' 4 . 5 . ' 9 . 4 . ' 8 . 5 . | . R . 5 ' 4 . 5 . ' 9 . 5 . ' 8 4 5 . | . R . 5 ' 4 . 5 . ' 9 . 5 . ' 8 . 5 . | . R . 5 ' 4 . 5 . ' 9 . 5 . ' 8 . 5 . | . R . 5 ' 4 . 6 . ' 9 . 5 . ' 8 . 5 . | . R . 5 ' 4 . 5 . ' 9 . 5 . ' 9 b3 5 4 |
leadVel      : | . 7 . 6 ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . | . 7 . 6 ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . | . 7 . 6 ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . | . 7 . 6 ' 7 . 6 . ' 7 . 6 . ' 7 6 6 . | . 7 . 6 ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . | . 7 . 6 ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . | . 7 . 6 ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . | . 7 . 6 ' 7 . 6 . ' 7 . 6 . ' 8 8 6 8 |
```
The coro lead climbs into a higher register on the same pentatonic shape. Bars 1, 2, 5 and 6 are the anchor. Bar 3 moves the answer on the 'and' of 3 to the fourth (1 step) over C. Bar 4 answers inside its last beat with the fourth on the 'e' of 4 (1 step) over G. Bar 7 replaces the fifth with the sharp fifth (1 step) over E7. Bar 8 fills the last beat with the ninth, the minor third and the fourth (3 steps) over Am, and the whole line is louder than the verse.

```pattern
style: son-montuno
card: Latin/Lead/son-montuno
genre: Latin
subgenre: son-montuno
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 55..84
degrees: key
lead         : | R ~ ~ . ' 5 ~ ~ . ' b3 ~ ~ . ' 5 ~ ~ . |
leadVel      : | 5 . . . ' 5 . . . ' 5 . . . ' 5 . . . |
```
The son lead is a sparse descending phrase: a held root, a fifth, a minor third and a fifth, one note per beat, with the rests left for the voice and the tres.

```pattern
style: son-montuno
card: Latin/Lead/son-montuno
genre: Latin
subgenre: son-montuno
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 55..84
degrees: key
lead         : | R ~ ~ . ' 5 ~ ~ . ' b3 ~ ~ . ' 2 ~ ~ . |
leadVel      : | 5 . . . ' 5 . . . ' 5 . . . ' 5 . . . |
```
Varies verseCell1 in 1 step: the last note drops from the fifth to the second, a softer end to the phrase.

```pattern
style: son-montuno
card: Latin/Lead/son-montuno
genre: Latin
subgenre: son-montuno
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 55..84
degrees: key
lead         : | R ~ ~ . ' 5 ~ ~ . ' b3 ~ ~ . ' R ~ ~ ~ |
leadVel      : | 5 . . . ' 5 . . . ' 5 . . . ' 6 . . . |
```
Beats 1 and 2 keep the first two held notes; the last two beats hold the minor third and the root through the barline, so the phrase closes on the tonic.

```pattern
style: cha-cha-cha
card: Latin/Lead/cha-cha-cha
genre: Latin
subgenre: cha-cha-cha
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 60..88
degrees: key
lead         : | R 5 b3 . ' 4 . 5 . ' 8 . 5 . ' b3 . R . |
leadVel      : | 6 4 5 . ' 5 . 6 . ' 6 . 5 . ' 5 . 6 . |
```
The cha-cha-cha lead is a flute line: an ornamented pickup on the 'e' of 1, a turn on beat 2, a run up to the octave on beat 3 and the three-note cell at the end of the bar.

```pattern
style: cha-cha-cha
card: Latin/Lead/cha-cha-cha
genre: Latin
subgenre: cha-cha-cha
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 60..88
degrees: key
lead         : | R 5 b3 . ' 4 . 5 . ' 8 . 5 . ' 2 . R . |
leadVel      : | 6 4 5 . ' 5 . 6 . ' 6 . 5 . ' 5 . 6 . |
```
Varies verseCell1 in 1 step: the last answer moves from the minor third to the second, so the cell resolves more softly.

```pattern
style: cha-cha-cha
card: Latin/Lead/cha-cha-cha
genre: Latin
subgenre: cha-cha-cha
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 60..88
degrees: key
lead         : | R 5 b3 . ' 4 . 5 . ' 8 . 5 . ' 4 . R . |
leadVel      : | 6 4 5 . ' 5 . 6 . ' 6 . 5 . ' 5 . 6 . |
```
Beats 1 and 2 keep the pickup and the turn; the last two beats turn the line around with the fourth on beat 4 and the root on the 'and' of 4.

```pattern
style: mambo
card: Latin/Lead/mambo
genre: Latin
subgenre: mambo
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 176-202
register: MIDI 58..86
degrees: key
lead         : | R 5 b3 . ' 4 . 5 . ' 8 . 5 . ' b7 . R . |
leadVel      : | 7 6 6 . ' 6 . 7 . ' 7 . 6 . ' 6 . 7 . |
```
The mambo trumpet lead is a riff: root, fifth and minor third on the first three beats, a fourth and fifth in the middle, an octave on beat 3 and a flat seventh on beat 4 that falls back to the root.

```pattern
style: mambo
card: Latin/Lead/mambo
genre: Latin
subgenre: mambo
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 176-202
register: MIDI 58..86
degrees: key
lead         : | R 5 b3 . ' 4 . 5 . ' 8 . 5 . ' b7 . 5 . |
leadVel      : | 7 6 6 . ' 6 . 7 . ' 7 . 6 . ' 6 . 7 . |
```
Varies verseCell1 in 1 step: the last note rises from the root to the fifth, so the riff repeats a fourth higher in the next bar.

```pattern
style: mambo
card: Latin/Lead/mambo
genre: Latin
subgenre: mambo
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 176-202
register: MIDI 58..86
degrees: key
lead         : | R 5 b3 . ' 4 . 5 . ' 8 . 5 . ' b7 . R . |
leadVel      : | 7 6 6 . ' 6 . 7 . ' 7 . 6 . ' 6 . 7 . |
```
Beats 1 and 2 keep the first two notes; the last two beats restate the riff from the octave and close on the root, ready for the brass answer.

```pattern
style: bolero
card: Latin/Lead/bolero
genre: Latin
subgenre: bolero
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 62-74
register: MIDI 55..84
degrees: key
lead         : | R ~ ~ ~ ~ ~ ' b3 ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' 8 ~ ~ ~ ~ ~ |
leadVel      : | 5 . . . . . ' 5 . . . . . ' 5 . . . . . ' 5 . . . . . |
```
The bolero lead is a voice-like line: one long note per two beats on the triplet grid, root, minor third, fifth and octave, each held to the end of its half-bar with no ornament.

```pattern
style: bolero
card: Latin/Lead/bolero
genre: Latin
subgenre: bolero
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 62-74
register: MIDI 55..84
degrees: key
lead         : | R ~ ~ ~ ~ ~ ' b3 ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' 9 ~ ~ ~ ~ ~ |
leadVel      : | 5 . . . . . ' 5 . . . . . ' 5 . . . . . ' 5 . . . . . |
```
Varies verseCell1 in 1 step: the last note opens from the octave to the ninth, a quiet lift into the coda.

```pattern
style: bolero
card: Latin/Lead/bolero
genre: Latin
subgenre: bolero
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 62-74
register: MIDI 55..84
degrees: key
lead         : | R ~ ~ ~ ~ ~ ' b3 ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' 9 ~ ~ ~ ~ ~ |
leadVel      : | 5 . . . . . ' 5 . . . . . ' 6 . . . . . ' 5 . . . . . |
```
The first half keeps the root and the minor third; the last two beats hold the fifth and the ninth, so the phrase turns without a rhythmic fill.

```pattern
style: cumbia
card: Latin/Lead/cumbia
genre: Latin
subgenre: cumbia
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-106
register: MIDI 55..84
degrees: key
lead         : | R 5 b3 . ' 4 . 5 . |
leadVel      : | 6 4 5 . ' 5 . 6 . |
```
The cumbia lead is an accordion or organ riff: root, fifth and minor third over the two beats, with a fourth and fifth answering on beat 2 and a short rest before the next bar.

```pattern
style: cumbia
card: Latin/Lead/cumbia
genre: Latin
subgenre: cumbia
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-106
register: MIDI 55..84
degrees: key
lead         : | R 5 b3 . ' 5 . 5 . |
leadVel      : | 6 4 5 . ' 5 . 6 . |
```
Varies verseCell1 in 1 step: the fourth on beat 2 becomes the fifth, so the riff rises instead of turning back.

```pattern
style: cumbia
card: Latin/Lead/cumbia
genre: Latin
subgenre: cumbia
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-106
register: MIDI 55..84
degrees: key
lead         : | R . b3 . ' 5 ~ ~ ~ |
leadVel      : | 6 . 5 . ' 6 . . . |
```
Beat 1 keeps the root and the minor third; beat 2 holds the fifth through the bar, ready for the next riff.

```pattern
style: merengue
card: Latin/Lead/merengue
genre: Latin
subgenre: merengue
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 138-160
register: MIDI 58..84
degrees: key
lead         : | R . 5 . ' b3 . 4 . |
leadVel      : | 6 . 6 . ' 6 . 5 . |
```
The merengue lead is a sax riff: four short notes on the 8th grid, root, fifth, minor third and fourth, all clipped so the tambora stays audible.

```pattern
style: merengue
card: Latin/Lead/merengue
genre: Latin
subgenre: merengue
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 138-160
register: MIDI 58..84
degrees: key
lead         : | R . 5 . ' b3 . 5 . |
leadVel      : | 6 . 6 . ' 6 . 5 . |
```
Varies verseCell1 in 1 step: the last note rises from the fourth to the fifth, so the riff points into the next bar.

```pattern
style: merengue
card: Latin/Lead/merengue
genre: Latin
subgenre: merengue
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 138-160
register: MIDI 58..84
degrees: key
lead         : | R . 5 . ' b3 . R . |
leadVel      : | 6 . 6 . ' 5 . 6 . |
```
Beat 1 keeps the root and the fifth; beat 2 turns around with the minor third and the root, ready for the jaleo.

```pattern
style: bachata
card: Latin/Lead/bachata
genre: Latin
subgenre: bachata
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-136
register: MIDI 60..88
degrees: key
lead         : | R . b3 . ' 5 . 6 . ' 5 . b3 . ' 8 . 5 . |
leadVel      : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 5 . |
```
The bachata requinto plays an arpeggiated melody around the voice: root, minor third, fifth, sixth, fifth and minor third in the first half, then an octave and fifth in the second, all single notes with a light tremolo.

```pattern
style: bachata
card: Latin/Lead/bachata
genre: Latin
subgenre: bachata
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-136
register: MIDI 60..88
degrees: key
lead         : | R . b3 . ' 5 . 6 . ' 5 . b3 . ' 9 . 5 . |
leadVel      : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 5 . |
```
Varies verseCell1 in 1 step: the octave on beat 4 becomes the ninth, a brighter turn into the majao.

```pattern
style: bachata
card: Latin/Lead/bachata
genre: Latin
subgenre: bachata
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-136
register: MIDI 60..88
degrees: key
lead         : | R . b3 . ' 5 . 6 . ' 5 . b3 . ' 9 . R . |
leadVel      : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 6 . |
```
Beats 1 and 2 keep the arpeggio; the last two beats turn around with the ninth on beat 4 and the root on the 'and' of 4.

```pattern
style: reggaeton
card: Latin/Lead/reggaeton
genre: Latin
subgenre: reggaeton
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-98
register: MIDI 57..84
degrees: key
lead         : | R . R . ' b3 . 4 . ' 5 . 4 . ' b3 . R . |
leadVel      : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 5 . |
```
The reggaeton lead is a synth hook: a repeated root on beats 1 and 2, a minor third on beat 2, a fourth and fifth in the middle and a fall back through the minor third to the root.

```pattern
style: reggaeton
card: Latin/Lead/reggaeton
genre: Latin
subgenre: reggaeton
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-98
register: MIDI 57..84
degrees: key
lead         : | R . R . ' b3 . 4 . ' 5 . 4 . ' b3 . 5 . |
leadVel      : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 5 . |
```
Varies verseCell1 in 1 step: the last note rises from the root to the fifth, so the hook opens out before the chorus.

```pattern
style: reggaeton
card: Latin/Lead/reggaeton
genre: Latin
subgenre: reggaeton
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-98
register: MIDI 57..84
degrees: key
lead         : | R . R . ' b3 . 4 . ' 5 . 4 . ' b7 . R . |
leadVel      : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 6 . |
```
Beats 1 and 2 keep the repeated root; the last two beats turn the hook around with the flat seventh on beat 4 and the root on the 'and' of 4.

```pattern
style: tango
card: Latin/Lead/tango
genre: Latin
subgenre: tango
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 55..84
degrees: key
lead         : | R ~ b3 . ' 5 . 6 . ' 5 . 4 . ' b3 . R ~ |
leadVel      : | 7 . 5 . ' 6 . 5 . ' 6 . 5 . ' 5 . 6 . |
```
The tango bandoneon lead is a marcato line: a held root on beat 1, a minor third, fifth and sixth across the bar, a fourth on the 'and' of 3 and a minor third that falls back to the root at the chan-chan.

```pattern
style: tango
card: Latin/Lead/tango
genre: Latin
subgenre: tango
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 55..84
degrees: key
lead         : | R ~ b3 . ' 5 . b7 . ' 5 . 4 . ' b3 . R ~ |
leadVel      : | 7 . 5 . ' 6 . 5 . ' 6 . 5 . ' 5 . 6 . |
```
Varies verseCell1 in 1 step: the sixth on the 'and' of 2 becomes the flat seventh, a darker turn in the B section.

```pattern
style: tango
card: Latin/Lead/tango
genre: Latin
subgenre: tango
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 55..84
degrees: key
lead         : | R ~ b3 . ' 5 . 6 . ' 5 . 4 . ' b3 . R ~ |
leadVel      : | 7 . 5 . ' 6 . 5 . ' 6 . 5 . ' 5 . 6 . |
```
Beats 1 and 2 keep the marcato line; the last two beats restate the minor third and hold the root through the chan-chan.

```pattern
style: latin-pop
card: Latin/Lead/latin-pop
genre: Latin
subgenre: latin-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 55..84
degrees: key
lead         : | R 5 4 . ' 5 . b7 . ' 8 . 5 . ' 4 . R . |
leadVel      : | 6 4 5 . ' 5 . 5 . ' 6 . 5 . ' 5 . 6 . |
```
The Latin pop lead is a vocal hook: root, fifth, fourth and fifth in the first half, a flat seventh and octave in the second, then back through the fourth to the root, all stepwise and easy to sing.

```pattern
style: latin-pop
card: Latin/Lead/latin-pop
genre: Latin
subgenre: latin-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 55..84
degrees: key
lead         : | R 5 4 . ' 5 . 6 . ' 8 . 5 . ' 4 . R . |
leadVel      : | 6 4 5 . ' 5 . 5 . ' 6 . 5 . ' 5 . 6 . |
```
Varies verseCell1 in 1 step: the flat seventh becomes the sixth, a brighter turn at the end of the hook.

```pattern
style: latin-pop
card: Latin/Lead/latin-pop
genre: Latin
subgenre: latin-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 55..84
degrees: key
lead         : | R 5 4 . ' 5 . b7 . ' 8 . 5 . ' R . 4 . |
leadVel      : | 6 4 5 . ' 5 . 5 . ' 6 . 5 . ' 5 . 5 . |
```
Beats 1 and 2 keep the first half of the hook; the last two beats turn it around with the root on beat 4 and the fourth on the 'and' of 4.
