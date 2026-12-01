# MENA / Strings: Pattern Figures

Structure-only kamanja and string-section figures for all ten MENA styles. Each block is one `strings[...]` lane plus its velocity lane, with `'` between groups and `|` between bars. Every held note is written as `~`, and every attack carries a velocity token. Voicings are chord-relative: `3` is the chord's own third, `b7` its minor seventh, and `[triad]`, `[shell]`, `[cluster]`, `[open5]`, `[mono]` and `[unison+12]` describe the number of notes actually sounding. The 2/4 cells run on 8 steps, the 6/8 cells on 12, and the 4/4 cells on 16. No microtonal intonation is claimed: the maqam inflections are approximated by 12-tone degrees.

## 1. maqsum

```pattern
style: maqsum
card: MENA/Strings/maqsum
genre: MENA
subgenre: maqsum
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-124
register: MIDI 55..84
strings[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
The section bows a three-part root, third and fifth and re-attacks it on beat 3, so the pad breathes twice a bar without ever becoming a rhythm part. Nothing plays between the two attacks.

```pattern
style: maqsum
card: MENA/Strings/maqsum
genre: MENA
subgenre: maqsum
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-124
register: MIDI 55..84
strings[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
Varies verseCell1 in one step: the beat-3 attack opens to root, fifth and octave, a brighter voicing for the second half of the bar.

```pattern
style: maqsum
card: MENA/Strings/maqsum
genre: MENA
subgenre: maqsum
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-124
register: MIDI 55..84
strings[shell] : | R+3 ~ ~ ~ ' ~ ~ ~ ~ ' b7+3 ~ ~ ~ ' ~ ~ R+5 ~ |
stringsVel     : | 6 . . . ' . . . . ' 5 . . . ' . . 6 . |
```
Beats 1 and 2 hold a root and third. On beat 3 the section moves to a flat seventh and third suspension, then resolves to root and fifth on the 'and' of 4, handing the phrase back to the voice.

```pattern
style: maqsum
card: MENA/Strings/maqsum
genre: MENA
subgenre: maqsum
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-116
progression: | Dm | Dm | Bb | C | Dm | Dm | Gm | A |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..84
strings[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+5+8 ~ 3+5+8 ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ 3+5+8 ~ R+3+5 | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ R+3+5 ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ 3+5+8 ~ ' R+3+8 ~ ~ 3+5+8 ' R+3+5 ~ 3+5+8 ~ ' ~ 3+5+8 ~ R+3+5 |
stringsVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' 6 . 5 . | 6 . . . ' . . . . ' 5 . . . ' . 6 . 5 | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' . 5 . . ' . . . . | 6 . 5 . ' 5 . . 5 ' 6 . 5 . ' . 5 . 6 |
```
Bars 1, 2, 5 and 6 are the two-attack pad. Bar 3 adds a fifth and octave on beat 4 and a third, fifth and octave on the 'and' of 4 (2 steps). Bar 4 fills its last group with a third, fifth and octave on the 'e' of 4 and a root, third and fifth on the 'a' of 4 (2 steps). Bar 7 moves the second pad from beat 3 to the 'e' of 3 (2 steps). Bar 8 climbs through the bar with six added attacks, from the 'and' of 1 to the 'a' of 4 (6 steps).

```pattern
style: maqsum
card: MENA/Strings/maqsum
genre: MENA
subgenre: maqsum
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-116
progression: | Dm | Bb | C | Dm | Dm | Bb | C | Dm |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 58..86
strings[triad] : | R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ | R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ | R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ 3+5+8 ~ | R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ 3+5+8 ~ R+5+8 | R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ | R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ | R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ R+3+8 ~ ' R+5+8 ~ ~ ~ | R+5+8 ~ 3+5+8 ~ ' R+5+8 ~ R+3+8 ~ ' R+5+8 ~ 3+5+8 ~ ' ~ 3+5+8 ~ R+5+8 |
stringsVel     : | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 7 . . . ' 6 . 5 . | 7 . . . ' 6 . . . ' 7 . . . ' . 6 . 5 | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 7 . 5 . ' 6 . . . | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' . 5 . 7 |
```
The chorus doubles the attacks to every beat and moves the top voice to the octave. Bars 1, 2, 5 and 6 are the anchor. Bar 3 adds a third, fifth and octave on the 'and' of 4 (1 step). Bar 4 takes the beat-4 attack out, answers with the same voicing on the 'e' of 4 and closes with root, fifth and octave on the 'a' of 4 (3 steps). Bar 7 inserts a root, third and octave on the 'and' of 3 (1 step). Bar 8 makes six changes: it adds the 'and' of 1, the 'and' of 2, the 'and' of 3, and the 'e' and 'a' of 4, and it drops the beat-4 attack. The whole section is louder than the verse.

## 2. baladi

```pattern
style: baladi
card: MENA/Strings/baladi
genre: MENA
subgenre: baladi
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
register: MIDI 43..76
strings[shell] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ |
stringsVel     : | 7 . . . ' . . . . ' . . . . ' 6 . . . |
```
Cellos and violas hold a low root and fifth from beat 1 and re-attack it on beat 4, so the pad leans into the next bar instead of marking beat 3. The violins stay out of this cell.

```pattern
style: baladi
card: MENA/Strings/baladi
genre: MENA
subgenre: baladi
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
register: MIDI 43..76
strings[shell] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ R+5 ~ |
stringsVel     : | 7 . . . ' . . . . ' . . . . ' . . 6 . |
```
Varies verseCell1 in two steps: the beat-4 attack moves to the 'and' of 4, pulling the pad later and heavier into the doubled dum of the next bar.

```pattern
style: baladi
card: MENA/Strings/baladi
genre: MENA
subgenre: baladi
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
register: MIDI 43..76
strings[shell] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' b7+4 ~ ~ ~ ' ~ ~ R+3 ~ |
stringsVel     : | 7 . . . ' . . . . ' 6 . . . ' . . 5 . |
```
Beats 1 and 2 hold the low fifth. Beat 3 moves to a flat seventh and fourth, an open suspension, and the 'and' of 4 resolves down to root and third under the voice.

## 3. saidi

```pattern
style: saidi
card: MENA/Strings/saidi
genre: MENA
subgenre: saidi
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
register: MIDI 55..86
strings[shell] : | R+5 ~ ~ ~ ' ~ ~ R+5 ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel     : | 7 . . . ' . . 6 . ' 6 . . . ' . . . . |
```
The section holds a root and fifth drone and re-attacks it on the 'and' of 2 and on beat 3, so the string weight lands with the middle dum pair of the saidi cycle. The mizmar keeps the melody.

```pattern
style: saidi
card: MENA/Strings/saidi
genre: MENA
subgenre: saidi
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
register: MIDI 55..86
strings[shell] : | R+5 ~ ~ ~ ' ~ ~ R+5 ~ ' R+5 ~ ~ ~ ' ~ ~ R+5 ~ |
stringsVel     : | 7 . . . ' . . 6 . ' 6 . . . ' . . 5 . |
```
Varies verseCell1 in one step: a fifth drone attack on the 'and' of 4 doubles the drum's pickup and keeps the pad alive across the bar line.

```pattern
style: saidi
card: MENA/Strings/saidi
genre: MENA
subgenre: saidi
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
register: MIDI 55..86
strings[shell] : | R+5 ~ ~ ~ ' ~ ~ R+5 ~ ' 3+5 ~ ~ ~ ' ~ ~ R+5 ~ |
stringsVel     : | 7 . . . ' . . 6 . ' 6 . . . ' . . 5 . |
```
Beats 1 and 2 keep the drone and its middle-pair attack. Beat 3 adds the third above the fifth, a short brightening for the tahtib answer, and the 'and' of 4 returns to the open fifth.

## 4. malfuf

```pattern
style: malfuf
card: MENA/Strings/malfuf
genre: MENA
subgenre: malfuf
part: verseCell1
meter: 2/4
grouping: 3+3+2
grid: 16th
tempo: 112-148
register: MIDI 55..79
strings[mono] : | 5 . . ' 3 . . ' R . |
stringsVel    : | 6 . . ' 5 . . ' 6 . |
```
A single violin line drops a short stroke on each of the three malfuf positions: the fifth on the dum, the third on the first tek and the root on the second tek. Short bow strokes, no sustain.

```pattern
style: malfuf
card: MENA/Strings/malfuf
genre: MENA
subgenre: malfuf
part: verseCell2
meter: 2/4
grouping: 3+3+2
grid: 16th
tempo: 112-148
register: MIDI 55..79
strings[mono] : | 5 . . ' 3 . . ' R 4 |
stringsVel    : | 6 . . ' 5 . . ' 6 5 |
```
Varies verseCell1 in one step: the last sixteenth gains a passing fourth, a pickup into the next cycle instead of a bare rest.

```pattern
style: malfuf
card: MENA/Strings/malfuf
genre: MENA
subgenre: malfuf
part: turnaround
meter: 2/4
grouping: 3+3+2
grid: 16th
tempo: 112-148
register: MIDI 55..79
strings[mono] : | 5 . . ' 3 . 4 ' 5 R |
stringsVel    : | 6 . . ' 5 . 5 ' 6 6 |
```
In 2/4 the turnaround fills the whole second beat: the middle group keeps the third and adds a fourth on its last sixteenth, then fifth and root land across the last group, so the violin turns the cell around without a sustain.

## 5. ayoub

```pattern
style: ayoub
card: MENA/Strings/ayoub
genre: MENA
subgenre: ayoub
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-144
register: MIDI 45..79
strings[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel       : | 6 . . . ' . . . . |
```
A four-note cluster on root, third, fifth and octave, bowed once a bar and held through both dums. In a trance loop the strings are a fixed colour, not a rhythm: one bow change per bar.

```pattern
style: ayoub
card: MENA/Strings/ayoub
genre: MENA
subgenre: ayoub
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-144
register: MIDI 45..79
strings[cluster] : | R+3+5+b7 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel       : | 6 . . . ' . . . . |
```
Varies verseCell1 in one step: the top voice drops from the octave to the flat seventh, a darker cluster that sits under a chant and avoids a bright edge.

```pattern
style: ayoub
card: MENA/Strings/ayoub
genre: MENA
subgenre: ayoub
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-144
register: MIDI 45..79
strings[cluster] : | R+3+5+8 ~ ~ ~ ' ~ 4+5+8 ~ ~ |
stringsVel       : | 6 . . . ' . 5 . . |
```
In 2/4 the turnaround is the whole second beat: the cluster re-attacks on the 'e' of 2 as a fourth, fifth and octave, a small lift before the loop restarts.

## 6. masmoudi

```pattern
style: masmoudi
card: MENA/Strings/masmoudi
genre: MENA
subgenre: masmoudi
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-108
register: MIDI 48..84
strings[mono] : | 5 ~ ~ ~ ' ~ ~ 4 ~ ' 3 ~ ~ ~ ' ~ ~ R ~ |
stringsVel    : | 6 . . . ' . . 5 . ' 6 . . . ' . . 5 . |
```
A single sweeping line in the violins: fifth on beat 1, a fourth on the 'and' of 2, the third on beat 3 and the root on the 'and' of 4, each held. The line phrases across the cycle rather than bar by bar.

```pattern
style: masmoudi
card: MENA/Strings/masmoudi
genre: MENA
subgenre: masmoudi
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-108
register: MIDI 48..84
strings[mono] : | 5 ~ ~ ~ ' ~ ~ 5 ~ ' 3 ~ ~ ~ ' ~ ~ R ~ |
stringsVel    : | 6 . . . ' . . 5 . ' 6 . . . ' . . 5 . |
```
Varies verseCell1 in one step: the 'and' of 2 stays on the fifth instead of falling to the fourth, so the first half of the bar holds one colour over the slow dums.

```pattern
style: masmoudi
card: MENA/Strings/masmoudi
genre: MENA
subgenre: masmoudi
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-108
register: MIDI 48..84
strings[mono] : | 3 ~ ~ ~ ' ~ ~ 2 ~ ' R ~ ~ ~ ' ~ ~ 5 ~ |
stringsVel    : | 6 . . . ' . . 5 . ' 6 . . . ' . . 5 . |
```
Beats 1 and 2 descend from the third to the second; beat 3 lands on the tonic and the 'and' of 4 leaps to the fifth, the long-breathed turn into the next section.

## 7. chaabi

```pattern
style: chaabi
card: MENA/Strings/chaabi
genre: MENA
subgenre: chaabi
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-128
register: MIDI 55..81
strings[mono] : | . . 5 . ' 6 . 5 . ' . . 3 . ' 5 . 4 . |
stringsVel    : | . . 5 . ' 6 . 5 . ' . . 6 . ' 6 . 5 . |
```
The violin answers the voice only in the gaps: a fifth on the 'and' of 1, then a sixth, fifth, third, fifth and fourth across the rest of the bar. Around each note is a fast turn, written here as single degrees.

```pattern
style: chaabi
card: MENA/Strings/chaabi
genre: MENA
subgenre: chaabi
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-128
register: MIDI 55..81
strings[mono] : | . . 5 . ' 6 . 5 . ' . . 3 . ' 6 . 5 . |
stringsVel    : | . . 5 . ' 6 . 5 . ' . . 6 . ' 6 . 5 . |
```
Varies verseCell1 in two steps: the last two answers rise to the sixth and settle on the fifth, a brighter end to the phrase over the shifted chaabi accents.

```pattern
style: chaabi
card: MENA/Strings/chaabi
genre: MENA
subgenre: chaabi
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-128
register: MIDI 55..81
strings[mono] : | . . 5 . ' 6 . 5 . ' 6 . 7 . ' 5 . 4 . |
stringsVel    : | . . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 5 . |
```
Beats 1 and 2 keep the answer. Beats 3 and 4 climb through the sixth and seventh before falling to the fifth and fourth, the violin's turn back to the verse.

## 8. khaleeji

```pattern
style: khaleeji
card: MENA/Strings/khaleeji
genre: MENA
subgenre: khaleeji
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 80-126
register: MIDI 55..84
strings[shell] : | R+5 ~ ~ ~ ~ ~ ' R+3 ~ ~ ~ ~ ~ |
stringsVel     : | 6 . . . . . ' 5 . . . . . |
```
Two double stops, one per 6/16 group: root and fifth on the first dum, root and third on the second. The section is a pad under the oud and the voice, with one bow change per group.

```pattern
style: khaleeji
card: MENA/Strings/khaleeji
genre: MENA
subgenre: khaleeji
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 80-126
register: MIDI 55..84
strings[shell] : | R+5 ~ ~ ~ ~ ~ ' R+3+8 ~ ~ ~ ~ ~ |
stringsVel     : | 6 . . . . . ' 5 . . . . . |
```
Varies verseCell1 in one step: the second double stop gains the octave, a brighter answer for the claps in the second group.

```pattern
style: khaleeji
card: MENA/Strings/khaleeji
genre: MENA
subgenre: khaleeji
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 80-126
register: MIDI 55..84
strings[shell] : | R+5 ~ ~ ~ ~ ~ ' b7+3 ~ ~ ~ ~ ~ |
stringsVel     : | 6 . . . . . ' 5 . . . . . |
```
The first group holds root and fifth; the second moves to the flat seventh and third, an open suspension that hangs under the tawshih line before the next verse.

## 9. rai

```pattern
style: rai
card: MENA/Strings/rai
genre: MENA
subgenre: rai
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
register: MIDI 48..79
strings[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ R+3+5+8 ~ ' ~ ~ ~ ~ |
stringsVel       : | 6 . . . ' . . . . ' . . 6 . ' . . . . |
```
A synth-string or small section pad with four notes: root, third, fifth and octave on beat 1, then the same cluster on the 'and' of 3. It is a straight pop pad, not a maqam ornament.

```pattern
style: rai
card: MENA/Strings/rai
genre: MENA
subgenre: rai
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
register: MIDI 48..79
strings[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ |
stringsVel       : | 6 . . . ' . . . . ' . . . . ' 6 . . . |
```
Varies verseCell1 in two steps: the second cluster moves from the 'and' of 3 to beat 4, so the pad lands with the backbeat instead of ahead of it.

```pattern
style: rai
card: MENA/Strings/rai
genre: MENA
subgenre: rai
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
register: MIDI 48..79
strings[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' b7+3+5+8 ~ ~ ~ ' ~ ~ 3+5+8 ~ |
stringsVel       : | 6 . . . ' . . . . ' 6 . . . ' . . 5 . |
```
Beats 1 and 2 hold the tonic cluster. Beat 3 moves to a flat seventh cluster and the 'and' of 4 answers with a third, fifth and octave, a two-chord turnaround under the hook.

## 10. dabke

```pattern
style: dabke
card: MENA/Strings/dabke
genre: MENA
subgenre: dabke
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 112-146
register: MIDI 55..86
strings[unison+12] : | R ~ . . 4 ~ ' 5 ~ . . 3 ~ |
stringsVel         : | 6 . . . 5 . ' 6 . . . 5 . |
```
The violins double the mijwiz in octaves on four short strokes: root and fourth in the first group, fifth and third in the second. Two players on the same line, no harmony.

```pattern
style: dabke
card: MENA/Strings/dabke
genre: MENA
subgenre: dabke
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 112-146
register: MIDI 55..86
strings[unison+12] : | R ~ . . 4 ~ ' 5 ~ . . 4 ~ |
stringsVel         : | 6 . . . 5 . ' 6 . . . 5 . |
```
Varies verseCell1 in one step: the last stroke rises from the third to the fourth, pushing the line up into the next stomp.

```pattern
style: dabke
card: MENA/Strings/dabke
genre: MENA
subgenre: dabke
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 112-146
register: MIDI 55..86
strings[unison+12] : | R ~ . . 4 ~ ' 5 ~ 4 . 3 ~ |
stringsVel         : | 6 . . . 5 . ' 6 . 5 . 5 . |
```
The first group stays on root and fourth. The second group turns down through the fifth, fourth and third, the short call that sets up the next line of the dance.
