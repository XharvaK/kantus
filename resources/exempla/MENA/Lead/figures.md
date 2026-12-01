# MENA / Lead: Pattern Figures

Structure-only lead figures for all ten MENA styles: nay, violin, mizmar, mijwiz, qanun, oud, accordion or synth, written as one melodic line. Every block has a single `lead` lane plus `leadVel`, one degree per attack, `'` between groups and `|` between bars. Each header carries `degrees: key`, so `R` is the key tonic, `b3` the key's minor third and `b7` its minor seventh; `7` is the raised seventh, used only at cadences over the dominant. Held notes are `~`. The figures approximate maqam inflections with 12-tone degrees and claim no exact intonation.

## 1. maqsum

```pattern
style: maqsum
card: MENA/Lead/maqsum
genre: MENA
subgenre: maqsum
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-124
register: MIDI 62..86
degrees: key
lead    : | 5 ~ ~ ~ ' 4 . b3 . ' 5 . 4 . ' R . . . |
leadVel : | 6 . . . ' 5 . 5 . ' 5 . 5 . ' 6 . . . |
```
A nay or violin phrase that starts on the fifth, holds it over the first dum, then steps down through the fourth and minor third to the tonic, ending with an open rest. The line leaves the second half of beat 4 empty for the voice.

```pattern
style: maqsum
card: MENA/Lead/maqsum
genre: MENA
subgenre: maqsum
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-124
register: MIDI 62..86
degrees: key
lead    : | 5 ~ ~ ~ ' 4 . b3 . ' 5 . b7 . ' R . . . |
leadVel : | 6 . . . ' 5 . 5 . ' 5 . 5 . ' 6 . . . |
```
Varies verseCell1 in one step: the descent touches the flat seventh on the 'and' of 3 before falling to the tonic, a darker turn that points at the next chord.

```pattern
style: maqsum
card: MENA/Lead/maqsum
genre: MENA
subgenre: maqsum
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-124
register: MIDI 62..86
degrees: key
lead    : | 5 ~ ~ ~ ' 4 . b3 . ' 2 . b3 . ' R ~ ~ ~ |
leadVel : | 6 . . . ' 5 . 5 . ' 5 . 5 . ' 6 . . . |
```
Beats 1 and 2 keep the fall from the fifth to the third. Beat 3 touches the second and the minor third, and beat 4 lands on the tonic and holds, the phrase that hands the verse back.

```pattern
style: maqsum
card: MENA/Lead/maqsum
genre: MENA
subgenre: maqsum
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-116
progression: | Dm | Dm | Bb | C | Dm | Dm | Gm | A |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 62..86
degrees: key
lead    : | 5 ~ ~ ~ ' 4 . b3 . ' 5 . 4 . ' R . . . | 5 ~ ~ ~ ' 4 . b3 . ' 5 . 4 . ' R . . . | 5 ~ ~ ~ ' 4 . b3 . ' 5 . 4 . ' R . b7 . | 5 ~ ~ ~ ' 4 . b3 . ' 5 . 4 . ' R 2 b3 R | 5 ~ ~ ~ ' 4 . b3 . ' 5 . 4 . ' R . . . | 5 ~ ~ ~ ' 4 . b3 . ' 5 . 4 . ' R . . . | 5 ~ ~ ~ ' 4 . 2 . ' 5 . 4 . ' R . . . | 5 ~ 4 ~ ' 2 . b3 . ' 5 4 b3 2 ' 7 . . . |
leadVel : | 6 . . . ' 5 . 5 . ' 5 . 5 . ' 6 . . . | 6 . . . ' 5 . 5 . ' 5 . 5 . ' 6 . . . | 6 . . . ' 5 . 5 . ' 5 . 5 . ' 6 . 5 . | 6 . . . ' 5 . 5 . ' 5 . 5 . ' 6 5 5 6 | 6 . . . ' 5 . 5 . ' 5 . 5 . ' 6 . . . | 6 . . . ' 5 . 5 . ' 5 . 5 . ' 6 . . . | 6 . . . ' 5 . 5 . ' 5 . 5 . ' 6 . . . | 6 . 5 . ' 5 . 5 . ' 6 5 5 5 ' 7 . . . |
```
Bars 1, 2, 5 and 6 are the fifth-to-tonic descent. Bar 3 adds the flat seventh on the 'and' of 4 (1 step). Bar 4 fills its last group with the second, minor third and tonic on the 'e', 'and' and 'a' of 4 (3 steps). Bar 7 replaces the minor third on the 'and' of 2 with the second (1 step). Bar 8 adds a fourth on the 'and' of 1, moves the beat-2 note to the second, runs fifth, fourth, minor third and second across beat 3, then lands on the raised seventh over the A chord (6 steps).

```pattern
style: maqsum
card: MENA/Lead/maqsum
genre: MENA
subgenre: maqsum
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-116
progression: | Dm | Bb | C | Dm | Dm | Bb | C | Dm |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 64..88
degrees: key
lead    : | 8 ~ ~ ~ ' 5 . 4 . ' 5 . b7 . ' R . . . | 8 ~ ~ ~ ' 5 . 4 . ' 5 . b7 . ' R . . . | 8 ~ ~ ~ ' 5 . 4 . ' 5 . b7 . ' R . b7 . | 8 ~ ~ ~ ' 5 . 4 . ' 5 . b7 . ' R 2 b3 R | 8 ~ ~ ~ ' 5 . 4 . ' 5 . b7 . ' R . . . | 8 ~ ~ ~ ' 5 . 4 . ' 5 . b7 . ' R . . . | 8 ~ ~ ~ ' 5 . 4 . ' 5 . 4 . ' R . . . | 8 ~ 5 ~ ' 4 . b3 . ' 5 4 b3 2 ' R . . . |
leadVel : | 8 . . . ' 7 . 7 . ' 7 . 7 . ' 8 . . . | 8 . . . ' 7 . 7 . ' 7 . 7 . ' 8 . . . | 8 . . . ' 7 . 7 . ' 7 . 7 . ' 8 . 7 . | 8 . . . ' 7 . 7 . ' 7 . 7 . ' 8 7 7 8 | 8 . . . ' 7 . 7 . ' 7 . 7 . ' 8 . . . | 8 . . . ' 7 . 7 . ' 7 . 7 . ' 8 . . . | 8 . . . ' 7 . 7 . ' 7 . 7 . ' 8 . . . | 8 . 7 . ' 7 . 7 . ' 8 7 7 7 ' 8 . . . |
```
The chorus takes the same shape an octave higher and louder. Bars 1, 2, 5 and 6 are the anchor. Bar 3 adds the flat seventh on the 'and' of 4 (1 step). Bar 4 fills its last group with the second, minor third and tonic (3 steps). Bar 7 replaces the flat seventh on the 'and' of 3 with the fourth (1 step). Bar 8 opens with an octave and a fifth, descends through the fourth and minor third, runs fifth, fourth, minor third and second across beat 3 and lands on the tonic (6 steps).

## 2. baladi

```pattern
style: baladi
card: MENA/Lead/baladi
genre: MENA
subgenre: baladi
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
register: MIDI 55..79
degrees: key
lead    : | . . R . ' b3 ~ ~ ~ ' 4 . b3 . ' 2 . R . |
leadVel : | . . 6 . ' 5 . . . ' 5 . 5 . ' 6 . 6 . |
```
A low violin or oud line that starts after the first dum, holds the minor third through beat 2, touches the fourth and falls back through the second to the tonic. The line leans on the held third instead of running.

```pattern
style: baladi
card: MENA/Lead/baladi
genre: MENA
subgenre: baladi
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
register: MIDI 55..79
degrees: key
lead    : | . . R . ' b3 ~ ~ ~ ' 4 . 4 . ' 2 . R . |
leadVel : | . . 6 . ' 5 . . . ' 5 . 5 . ' 6 . 6 . |
```
Varies verseCell1 in one step: the 'and' of 3 stays on the fourth instead of falling to the third, so the second half of the bar sits open over the doubled dum.

```pattern
style: baladi
card: MENA/Lead/baladi
genre: MENA
subgenre: baladi
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
register: MIDI 55..79
degrees: key
lead    : | . . R . ' b3 ~ ~ ~ ' 4 . 2 . ' b3 . R . |
leadVel : | . . 6 . ' 5 . . . ' 5 . 5 . ' 5 . 6 . |
```
Beats 1 and 2 keep the tonic and the held third. Beats 3 and 4 walk down through the fourth, second, minor third and tonic, the low turn into the next verse.

## 3. saidi

```pattern
style: saidi
card: MENA/Lead/saidi
genre: MENA
subgenre: saidi
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
register: MIDI 67..88
degrees: key
lead    : | 5 ~ ~ ~ ' ~ ~ 4 . ' 5 ~ ~ ~ ' b7 . 5 . |
leadVel : | 7 . . . ' . . 6 . ' 6 . . . ' 5 . 6 . |
```
A mizmar cry: the fifth is held across the first dum and most of the first half, then a short fourth, another held fifth and a flat seventh falling back to the fifth. The long holds are where the reed's vibrato lives.

```pattern
style: saidi
card: MENA/Lead/saidi
genre: MENA
subgenre: saidi
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
register: MIDI 67..88
degrees: key
lead    : | 5 ~ ~ ~ ' ~ ~ 4 . ' 4 ~ ~ ~ ' 7 . 5 . |
leadVel : | 7 . . . ' . . 6 . ' 6 . . . ' 5 . 6 . |
```
Varies verseCell1 in one step: the second half starts on the fourth instead of the fifth and the last note before beat 4 becomes the raised seventh, so the answer points at the dominant instead of falling to the flat seventh.

```pattern
style: saidi
card: MENA/Lead/saidi
genre: MENA
subgenre: saidi
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
register: MIDI 67..88
degrees: key
lead    : | 5 ~ ~ ~ ' ~ ~ 4 . ' b3 ~ ~ ~ ' 2 . R . |
leadVel : | 7 . . . ' . . 6 . ' 6 . . . ' 5 . 6 . |
```
Beats 1 and 2 keep the cry and the fourth. The second half falls from the minor third through the second to the tonic, the tahtib cadence that meets the middle dum pair.

## 4. malfuf

```pattern
style: malfuf
card: MENA/Lead/malfuf
genre: MENA
subgenre: malfuf
part: verseCell1
meter: 2/4
grouping: 3+3+2
grid: 16th
tempo: 112-148
register: MIDI 62..84
degrees: key
lead    : | 5 . 4 ' . b3 . ' R . |
leadVel : | 6 . 5 ' . 5 . ' 6 . |
```
A three-note cell that answers the drum: fifth and fourth in the first group, minor third in the second and the tonic on the last stroke. The last sixteenth is a rest, so the cell stays short.

```pattern
style: malfuf
card: MENA/Lead/malfuf
genre: MENA
subgenre: malfuf
part: verseCell2
meter: 2/4
grouping: 3+3+2
grid: 16th
tempo: 112-148
register: MIDI 62..84
degrees: key
lead    : | 5 . 4 ' . b3 . ' R 2 |
leadVel : | 6 . 5 ' . 5 . ' 6 5 |
```
Varies verseCell1 in one step: a passing second on the last sixteenth lifts the cell into the next cycle instead of stopping on the tonic.

```pattern
style: malfuf
card: MENA/Lead/malfuf
genre: MENA
subgenre: malfuf
part: turnaround
meter: 2/4
grouping: 3+3+2
grid: 16th
tempo: 112-148
register: MIDI 62..84
degrees: key
lead    : | 5 . 4 ' b3 . 4 ' 5 R |
leadVel : | 6 . 5 ' 5 . 5 ' 6 6 |
```
In 2/4 the turnaround fills the whole bar: the cell turns up through the minor third and fourth and lands on fifth and tonic, a short tag before the loop restarts.

## 5. ayoub

```pattern
style: ayoub
card: MENA/Lead/ayoub
genre: MENA
subgenre: ayoub
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-144
register: MIDI 55..79
degrees: key
lead    : | R . 2 . ' b3 ~ ~ ~ |
leadVel : | 6 . 5 . ' 5 . . . |
```
A chant cell: tonic, a second, then the minor third held through the second dum. The leader repeats it until the group's response changes, and the line never fills both beats.

```pattern
style: ayoub
card: MENA/Lead/ayoub
genre: MENA
subgenre: ayoub
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-144
register: MIDI 55..79
degrees: key
lead    : | R . 2 . ' 2 ~ ~ ~ |
leadVel : | 6 . 5 . ' 5 . . . |
```
Varies verseCell1 in one step: the held note is the second instead of the minor third, an open ending that lets the group answer on the dums.

```pattern
style: ayoub
card: MENA/Lead/ayoub
genre: MENA
subgenre: ayoub
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-144
register: MIDI 55..79
degrees: key
lead    : | R . 2 . ' b3 . 2 . |
leadVel : | 6 . 5 . ' 5 . 5 . |
```
In 2/4 the turnaround is the whole second beat: minor third and second, two short notes that turn the chant back to the tonic without a sustain.

## 6. masmoudi

```pattern
style: masmoudi
card: MENA/Lead/masmoudi
genre: MENA
subgenre: masmoudi
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-108
register: MIDI 57..81
degrees: key
lead    : | b3 ~ ~ ~ ' ~ ~ 4 ~ ' 5 ~ ~ ~ ' ~ ~ 4 ~ |
leadVel : | 6 . . . ' . . 5 . ' 6 . . . ' . . 5 . |
```
A long tarab line: the minor third is held over the first dum, the fourth moves on the 'and' of 2, the fifth arrives on beat 3 and the fourth returns on the 'and' of 4. Four notes in a bar, each one given its full length.

```pattern
style: masmoudi
card: MENA/Lead/masmoudi
genre: MENA
subgenre: masmoudi
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-108
register: MIDI 57..81
degrees: key
lead    : | b3 ~ ~ ~ ' ~ ~ 5 ~ ' 5 ~ ~ ~ ' ~ ~ 4 ~ |
leadVel : | 6 . . . ' . . 5 . ' 6 . . . ' . . 5 . |
```
Varies verseCell1 in one step: the 'and' of 2 rises to the fifth instead of the fourth, so the first half of the bar stays high before the line falls back.

```pattern
style: masmoudi
card: MENA/Lead/masmoudi
genre: MENA
subgenre: masmoudi
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-108
register: MIDI 57..81
degrees: key
lead    : | b3 ~ ~ ~ ' ~ ~ 2 ~ ' R ~ ~ ~ ' ~ ~ 5 ~ |
leadVel : | 6 . . . ' . . 5 . ' 6 . . . ' . . 5 . |
```
Beats 1 and 2 descend from the minor third to the second; beat 3 lands on the tonic and the 'and' of 4 leaps to the fifth, the long-breathed turn into the next section.

## 7. chaabi

```pattern
style: chaabi
card: MENA/Lead/chaabi
genre: MENA
subgenre: chaabi
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-128
register: MIDI 62..86
degrees: key
lead    : | . 5 b3 2 ' b3 . 4 . ' 5 . 4 . ' b3 . R . |
leadVel : | . 5 5 5 ' 5 . 5 . ' 5 . 5 . ' 5 . 6 . |
```
A violin answer that starts with a fast turn: fifth, minor third and second inside beat 1, then a held third, fourth, fifth and a descent to the tonic. The turn is the ornament, not a separate scale run.

```pattern
style: chaabi
card: MENA/Lead/chaabi
genre: MENA
subgenre: chaabi
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-128
register: MIDI 62..86
degrees: key
lead    : | . 5 b3 2 ' b3 . 4 . ' 5 . 4 . ' 2 . b3 . |
leadVel : | . 5 5 5 ' 5 . 5 . ' 5 . 5 . ' 5 . 5 . |
```
Varies verseCell1 in two steps: the last two notes fall to the second and minor third instead of the third and tonic, so the phrase hangs unresolved over the next bar.

```pattern
style: chaabi
card: MENA/Lead/chaabi
genre: MENA
subgenre: chaabi
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-128
register: MIDI 62..86
degrees: key
lead    : | . 5 b3 2 ' b3 . 4 . ' 5 . b7 . ' 5 . R . |
leadVel : | . 5 5 5 ' 5 . 5 . ' 5 . 5 . ' 5 . 6 . |
```
Beats 1 and 2 keep the turn and the held third. Beats 3 and 4 touch the flat seventh before the fifth and the tonic, the violin's turn back into the refrain.

## 8. khaleeji

```pattern
style: khaleeji
card: MENA/Lead/khaleeji
genre: MENA
subgenre: khaleeji
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 80-126
register: MIDI 60..84
degrees: key
lead    : | 5 ~ ~ . 4 ~ ' b3 ~ . . R ~ |
leadVel : | 6 . . . 5 . ' 5 . . . 6 . |
```
An oud or violin phrase in 6/8: fifth held over the first group, a fourth at its end, then the minor third and tonic in the second group. One note per group boundary, so the line sits inside the sway.

```pattern
style: khaleeji
card: MENA/Lead/khaleeji
genre: MENA
subgenre: khaleeji
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 80-126
register: MIDI 60..84
degrees: key
lead    : | 5 ~ ~ . 4 ~ ' 4 ~ . . R ~ |
leadVel : | 6 . . . 5 . ' 5 . . . 6 . |
```
Varies verseCell1 in one step: the second group holds the fourth instead of falling to the minor third, a lighter answer for the tawshih line.

```pattern
style: khaleeji
card: MENA/Lead/khaleeji
genre: MENA
subgenre: khaleeji
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 80-126
register: MIDI 60..84
degrees: key
lead    : | 5 ~ ~ . 4 ~ ' b3 ~ 4 . R ~ |
leadVel : | 6 . . . 5 . ' 5 . 5 . 6 . |
```
The first group keeps the fifth and fourth. The second turns through the minor third and fourth to the tonic, a two-step close that lines up with the last clap.

## 9. rai

```pattern
style: rai
card: MENA/Lead/rai
genre: MENA
subgenre: rai
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
register: MIDI 64..88
degrees: key
lead    : | R . b3 . ' 4 . 5 . ' R . b3 4 ' 5 ~ ~ ~ |
leadVel : | 6 . 5 . ' 6 . 6 . ' 6 . 5 5 ' 6 . . . |
```
An accordion or synth hook built on a short cell: tonic, minor third, fourth and fifth on the offbeats, then the same cell again from the tonic with the fifth held at the end. The phrase is syncopated against the bendir's 2 and 4.

```pattern
style: rai
card: MENA/Lead/rai
genre: MENA
subgenre: rai
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
register: MIDI 64..88
degrees: key
lead    : | R . b3 . ' 4 . 5 . ' 5 . b3 4 ' 5 ~ ~ ~ |
leadVel : | 6 . 5 . ' 6 . 6 . ' 6 . 5 5 ' 6 . . . |
```
Varies verseCell1 in two steps: the repeat starts on the fifth and falls to the minor third, a wider cell that answers the first one.

```pattern
style: rai
card: MENA/Lead/rai
genre: MENA
subgenre: rai
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
register: MIDI 64..88
degrees: key
lead    : | R . b3 . ' 4 . 5 . ' b7 . 5 4 ' R ~ ~ ~ |
leadVel : | 6 . 5 . ' 6 . 6 . ' 6 . 5 5 ' 6 . . . |
```
Beats 1 and 2 keep the cell. Beats 3 and 4 touch the flat seventh, then fall through the fifth and fourth to the tonic, the hook's cadence before the chorus.

## 10. dabke

```pattern
style: dabke
card: MENA/Lead/dabke
genre: MENA
subgenre: dabke
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 112-146
register: MIDI 67..88
degrees: key
lead    : | 5 . 4 5 . 4 ' . 5 4 . b3 . |
leadVel : | 7 . 6 6 . 5 ' . 6 5 . 5 . |
```
A mijwiz call: fifth and fourth repeated inside the first group, then an answer on the fifth, fourth and minor third in the second. Short repeating strokes, the way a double reed ornaments a dance line.

```pattern
style: dabke
card: MENA/Lead/dabke
genre: MENA
subgenre: dabke
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 112-146
register: MIDI 67..88
degrees: key
lead    : | 5 . 4 5 . 4 ' . 5 4 . 5 . |
leadVel : | 7 . 6 6 . 5 ' . 6 5 . 5 . |
```
Varies verseCell1 in one step: the last stroke rises from the minor third to the fifth, pushing the call up into the next stomp.

```pattern
style: dabke
card: MENA/Lead/dabke
genre: MENA
subgenre: dabke
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 112-146
register: MIDI 67..88
degrees: key
lead    : | 5 . 4 5 . 4 ' 5 4 b3 . R . |
leadVel : | 7 . 6 6 . 5 ' 6 5 5 . 6 . |
```
The first group keeps the repeated fifth and fourth. The second turns down through the fifth, fourth and minor third to the tonic, the short close that sets up the next line.
