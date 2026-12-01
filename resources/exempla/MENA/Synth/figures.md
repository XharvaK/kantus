# MENA / Synth: Pattern Figures

Structure-only synth figures for all ten MENA styles. There is no dedicated MENA synth method; the pads, arpeggios and lead lines are a Western synth translation of the oud, qanun and vocal roles. No quarter tones are written; the maqam's lowered degrees are approximated with the bank's 12-tone tokens. Real motion comes from recordings.

## 1. maqsum

```pattern
style: maqsum
card: MENA/Synth/maqsum
genre: MENA
subgenre: maqsum
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-124
register: MIDI 48..84
synth[triad] : | R+3+5 ~ . . ' . . . . ' R+3+5 ~ . . ' R+3+9 ~ . . |
synthVel   : | 7 . . . ' . . . . ' 6 . . . ' 5 . . . |
```
Main maqsum synth cell: a three-note pad. The attacks are voiced exactly as the lane label says, and the rests leave room for the voice.

```pattern
style: maqsum
card: MENA/Synth/maqsum
genre: MENA
subgenre: maqsum
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-124
register: MIDI 48..84
synth[triad] : | R+3+5 ~ . . ' R+5+8 . . . ' R+3+5 ~ . . ' R+3+b7 ~ . . |
synthVel   : | 7 . . . ' 4 . . . ' 6 . . . ' 5 . . . |
```
Varies verseCell1 in two steps: one attack is added or moved and one voicing or pitch changes, with the strong-dum attacks unchanged.

```pattern
style: maqsum
card: MENA/Synth/maqsum
genre: MENA
subgenre: maqsum
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-124
register: MIDI 48..84
synth[triad] : | R+3+5 ~ . . ' . . . . ' R+3+5 ~ 5+8+R ~ ' b7+9+R ~ A+3+5 ~ |
synthVel   : | 7 . . . ' . . . . ' 6 . 5 . ' 5 . 5 . |
```
One full bar: the pad or line holds through beats 1 and 2, then the last two beats (the last group in 2/4 and 6/8) move through 5, 6, b7 and A into the next section.

## 2. baladi

```pattern
style: baladi
card: MENA/Synth/baladi
genre: MENA
subgenre: baladi
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
register: MIDI 48..84
synth[open5] : | R+5 ~ R+5 ~ ' . . . . ' R+5 ~ . . ' . . . . |
synthVel   : | 8 . 6 . ' . . . . ' 7 . . . ' . . . . |
```
Main baladi synth cell: an open-fifth pad. The attacks are voiced exactly as the lane label says, and the rests leave room for the voice.

```pattern
style: baladi
card: MENA/Synth/baladi
genre: MENA
subgenre: baladi
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
register: MIDI 48..84
synth[open5] : | R+5 ~ R+5 ~ ' . . . . ' R+5 ~ . . ' 5+8 ~ . . |
synthVel   : | 8 . 6 . ' . . . . ' 7 . . . ' 5 . . . |
```
Varies verseCell1 in two steps: one attack is added or moved and one voicing or pitch changes, with the strong-dum attacks unchanged.

```pattern
style: baladi
card: MENA/Synth/baladi
genre: MENA
subgenre: baladi
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
register: MIDI 48..84
synth[open5] : | R+5 ~ R+5 ~ ' . . . . ' R+5 ~ 5+8 ~ ' b7+5 ~ A+8 ~ |
synthVel   : | 8 . 6 . ' . . . . ' 7 . 5 . ' 5 . 5 . |
```
One full bar: the pad or line holds through beats 1 and 2, then the last two beats (the last group in 2/4 and 6/8) move through 5, 6, b7 and A into the next section.

## 3. saidi

```pattern
style: saidi
card: MENA/Synth/saidi
genre: MENA
subgenre: saidi
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
register: MIDI 48..84
synth[mono] : | R . 3 . ' 5 . . . ' 5 . 3 . ' 2 . b7 A |
synthVel   : | 8 . 6 . ' 7 . . . ' 7 . 6 . ' 5 . 6 7 |
```
Main saidi synth cell: a single-line lead or arpeggio. The attacks are voiced exactly as the lane label says, and the rests leave room for the voice.

```pattern
style: saidi
card: MENA/Synth/saidi
genre: MENA
subgenre: saidi
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
register: MIDI 48..84
synth[mono] : | R . 3 4 ' 5 . . . ' 5 . 3 . ' 2 . b7 A |
synthVel   : | 8 . 6 6 ' 7 . . . ' 7 . 6 . ' 5 . 6 7 |
```
Varies verseCell1 in two steps: one attack is added or moved and one voicing or pitch changes, with the strong-dum attacks unchanged.

```pattern
style: saidi
card: MENA/Synth/saidi
genre: MENA
subgenre: saidi
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
register: MIDI 48..84
synth[mono] : | R . 3 . ' 5 . . . ' 5 6 b7 6 ' 5 4 3 A |
synthVel   : | 8 . 6 . ' 7 . . . ' 8 6 6 5 ' 5 4 5 7 |
```
One full bar: the pad or line holds through beats 1 and 2, then the last two beats (the last group in 2/4 and 6/8) move through 5, 6, b7 and A into the next section.

## 4. malfuf

```pattern
style: malfuf
card: MENA/Synth/malfuf
genre: MENA
subgenre: malfuf
part: verseCell1
meter: 2/4
grouping: 3+3+2
grid: 16th
tempo: 112-148
register: MIDI 48..84
synth[triad] : | R+3+5 . . ' 5+R+3 . . ' R+3+5 . |
synthVel   : | 7 . . ' 6 . . ' 5 . |
```
Main malfuf synth cell: a three-note comp that follows the cycle, with the triad on the dum, a second inversion on the first tek and the plain triad on the second tek. The stabs are short and leave the voice its space.

```pattern
style: malfuf
card: MENA/Synth/malfuf
genre: MENA
subgenre: malfuf
part: verseCell2
meter: 2/4
grouping: 3+3+2
grid: 16th
tempo: 112-148
register: MIDI 48..84
synth[triad] : | R+3+5 . . ' 5+R+3 . . ' R+3+8 . |
synthVel   : | 7 . . ' 6 . . ' 5 . |
```
Varies verseCell1 in one step: the second tek changes from the plain triad to R+3+8, with the dum and first tek unchanged.

```pattern
style: malfuf
card: MENA/Synth/malfuf
genre: MENA
subgenre: malfuf
part: turnaround
meter: 2/4
grouping: 3+3+2
grid: 16th
tempo: 112-148
register: MIDI 48..84
synth[triad] : | R+3+5 . . ' 5+R+3 . . ' b7+9+R A+3+5 |
synthVel   : | 7 . . ' 6 . . ' 5 5 |
```
One full bar: the dum and the first tek keep the comp, the second tek opens to b7+9+R, and the last 16th walks A+3+5 into the next bar.

## 5. ayoub

```pattern
style: ayoub
card: MENA/Synth/ayoub
genre: MENA
subgenre: ayoub
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-144
register: MIDI 48..84
synth[open5] : | R+5 ~ . R+5 ' R+5 ~ . . |
synthVel   : | 8 . . 7 ' 6 . . . |
```
Main ayoub synth cell: an open-fifth pad on the first dum, the second dum at the 'a' of 1 and the tek at beat 2. The light kas stay open for the voice.

```pattern
style: ayoub
card: MENA/Synth/ayoub
genre: MENA
subgenre: ayoub
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-144
register: MIDI 48..84
synth[open5] : | R+5 ~ 5+8 R+5 ' R+5 ~ . 5+8 |
synthVel   : | 8 . 5 7 ' 6 . . 4 |
```
Varies verseCell1 in two steps: a soft 5+8 on the 'and' of 1 and another 5+8 on the last 16th, with the dum attacks unchanged.

```pattern
style: ayoub
card: MENA/Synth/ayoub
genre: MENA
subgenre: ayoub
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-144
register: MIDI 48..84
synth[open5] : | R+5 ~ . R+5 ' R+5 ~ 5+8 A+5 |
synthVel   : | 8 . . 7 ' 6 . 5 6 |
```
One full bar: the fifth holds on both dums and the tek, then 5+8 and A+5 move into the next section.

## 6. masmoudi

```pattern
style: masmoudi
card: MENA/Synth/masmoudi
genre: MENA
subgenre: masmoudi
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-108
register: MIDI 48..84
synth[shell] : | R+5 ~ R+5 ~ ' . . . . ' R+5 ~ . . ' . . . . |
synthVel   : | 7 . 6 . ' . . . . ' 7 . . . ' . . . . |
```
Main masmoudi synth cell: a shell pad. The attacks are voiced exactly as the lane label says, and the rests leave room for the voice.

```pattern
style: masmoudi
card: MENA/Synth/masmoudi
genre: MENA
subgenre: masmoudi
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-108
register: MIDI 48..84
synth[shell] : | R+5 ~ R+5 ~ ' . . . . ' R+5 ~ . . ' 5+R . R+5+b7 . |
synthVel   : | 7 . 6 . ' . . . . ' 7 . . . ' 5 . 5 . |
```
Varies verseCell1 in two steps: one attack is added or moved and one voicing or pitch changes, with the strong-dum attacks unchanged.

```pattern
style: masmoudi
card: MENA/Synth/masmoudi
genre: MENA
subgenre: masmoudi
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-108
register: MIDI 48..84
synth[shell] : | R+5 ~ R+5 ~ ' . . . . ' R+5 ~ 5+R ~ ' b7+5 ~ A+5 ~ |
synthVel   : | 7 . 6 . ' . . . . ' 7 . 5 . ' 5 . 5 . |
```
One full bar: the pad or line holds through beats 1 and 2, then the last two beats (the last group in 2/4 and 6/8) move through 5, 6, b7 and A into the next section.

## 7. chaabi

```pattern
style: chaabi
card: MENA/Synth/chaabi
genre: MENA
subgenre: chaabi
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-128
register: MIDI 48..84
synth[mono] : | R . 3 . ' 5 . 4 . ' 3 2 R . ' 5 . 6 A |
synthVel   : | 8 . 6 . ' 7 . 5 . ' 5 4 6 . ' 7 . 6 7 |
```
Main chaabi synth cell: a single-line lead or arpeggio. The attacks are voiced exactly as the lane label says, and the rests leave room for the voice.

```pattern
style: chaabi
card: MENA/Synth/chaabi
genre: MENA
subgenre: chaabi
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-128
register: MIDI 48..84
synth[mono] : | R . 3 4 ' 5 . 4 . ' 3 2 R . ' 5 . b3 A |
synthVel   : | 8 . 6 5 ' 7 . 5 . ' 5 4 6 . ' 7 . 5 7 |
```
Varies verseCell1 in two steps: one attack is added or moved and one voicing or pitch changes, with the strong-dum attacks unchanged.

```pattern
style: chaabi
card: MENA/Synth/chaabi
genre: MENA
subgenre: chaabi
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-128
register: MIDI 48..84
synth[mono] : | R . 3 . ' 5 . 4 . ' 5 6 b7 6 ' 5 4 3 A |
synthVel   : | 8 . 6 . ' 7 . 5 . ' 7 6 6 5 ' 5 4 4 7 |
```
One full bar: the pad or line holds through beats 1 and 2, then the last two beats (the last group in 2/4 and 6/8) move through 5, 6, b7 and A into the next section.

## 8. khaleeji

```pattern
style: khaleeji
card: MENA/Synth/khaleeji
genre: MENA
subgenre: khaleeji
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 80-126
register: MIDI 48..84
synth[triad] : | R+3+5 ~ R+3+5 ~ 5+8+R ~ ' R+3+5 ~ R+3+5 ~ 5+8+R ~ |
synthVel   : | 7 . 5 . 5 . ' 6 . 5 . 4 . |
```
Main khaleeji synth cell: a three-note pad. The attacks are voiced exactly as the lane label says, and the rests leave room for the voice.

```pattern
style: khaleeji
card: MENA/Synth/khaleeji
genre: MENA
subgenre: khaleeji
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 80-126
register: MIDI 48..84
synth[triad] : | R+3+5 ~ 4+5+R ~ 5+8+R ~ ' R+3+5 ~ R+3+5 ~ R+3+8 ~ |
synthVel   : | 7 . 5 . 5 . ' 6 . 5 . 4 . |
```
Varies verseCell1 in two steps: one attack is added or moved and one voicing or pitch changes, with the strong-dum attacks unchanged.

```pattern
style: khaleeji
card: MENA/Synth/khaleeji
genre: MENA
subgenre: khaleeji
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 80-126
register: MIDI 48..84
synth[triad] : | R+3+5 ~ 5+8+R ~ b7+9+R ~ ' R+3+5 ~ 5+8+R ~ A+3+5 ~ |
synthVel   : | 7 . 5 . 5 . ' 6 . 5 . 5 . |
```
One full bar: the pad or line holds through beats 1 and 2, then the last two beats (the last group in 2/4 and 6/8) move through 5, 6, b7 and A into the next section.

## 9. rai

```pattern
style: rai
card: MENA/Synth/rai
genre: MENA
subgenre: rai
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
register: MIDI 48..84
synth[mono] : | R . b3 . ' 4 . 5 . ' R . b7 . ' 6 . A . |
synthVel   : | 8 . 6 . ' 6 . 7 . ' 7 . 6 . ' 5 . 6 . |
```
Main rai synth cell: a single-line lead or arpeggio. The attacks are voiced exactly as the lane label says, and the rests leave room for the voice.

```pattern
style: rai
card: MENA/Synth/rai
genre: MENA
subgenre: rai
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
register: MIDI 48..84
synth[mono] : | R . b3 . ' 4 3 5 . ' R . b7 . ' 6 5 A . |
synthVel   : | 8 . 6 . ' 6 5 7 . ' 7 . 6 . ' 5 5 6 . |
```
Varies verseCell1 in two steps: one attack is added or moved and one voicing or pitch changes, with the strong-dum attacks unchanged.

```pattern
style: rai
card: MENA/Synth/rai
genre: MENA
subgenre: rai
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
register: MIDI 48..84
synth[mono] : | R . b3 . ' 4 . 5 . ' R b3 4 5 ' b7 6 5 A |
synthVel   : | 8 . 6 . ' 6 . 7 . ' 7 5 5 6 ' 6 5 5 7 |
```
One full bar: the pad or line holds through beats 1 and 2, then the last two beats (the last group in 2/4 and 6/8) move through 5, 6, b7 and A into the next section.

## 10. dabke

```pattern
style: dabke
card: MENA/Synth/dabke
genre: MENA
subgenre: dabke
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 112-146
register: MIDI 48..84
synth[mono] : | R . 3 . 5 . ' R . 5 . b7 A |
synthVel   : | 8 . 6 . 7 . ' 7 . 6 . 5 7 |
```
Main dabke synth cell: a single-line lead or arpeggio. The attacks are voiced exactly as the lane label says, and the rests leave room for the voice.

```pattern
style: dabke
card: MENA/Synth/dabke
genre: MENA
subgenre: dabke
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 112-146
register: MIDI 48..84
synth[mono] : | R . 3 4 5 . ' R . 5 2 b7 A |
synthVel   : | 8 . 6 4 7 . ' 7 . 6 3 5 7 |
```
Varies verseCell1 in two steps: one attack is added or moved and one voicing or pitch changes, with the strong-dum attacks unchanged.

```pattern
style: dabke
card: MENA/Synth/dabke
genre: MENA
subgenre: dabke
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 112-146
register: MIDI 48..84
synth[mono] : | R . 3 . R . ' 5 6 b7 6 5 A |
synthVel   : | 8 . 6 . 7 . ' 6 5 5 5 5 7 |
```
One full bar: the pad or line holds through beats 1 and 2, then the last two beats (the last group in 2/4 and 6/8) move through 5, 6, b7 and A into the next section.

```pattern
style: maqsum
card: MENA/Synth/maqsum
genre: MENA
subgenre: maqsum
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-116
progression: | Dm | Dm | Bb | C | Dm | Dm | Gm | A |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..84
synth[triad] : | R+3+5 ~ . . ' . . . . ' R+3+5 ~ . . ' R+3+9 ~ . . | R+3+5 ~ . . ' . . . . ' R+3+5 ~ . . ' R+3+9 ~ . . | R+3+5 ~ . . ' R+5+8 . . . ' R+3+5 ~ . . ' R+3+b7 ~ . . | R+3+5 ~ . . ' . . . . ' R+3+5 ~ . . ' R+3+9 5+8+R b7+9+R A+3+5 | R+3+5 ~ . . ' . . . . ' R+3+5 ~ . . ' R+3+9 ~ . . | R+3+5 ~ . . ' . . . . ' R+3+5 ~ . . ' R+3+9 ~ . . | R+3+5 ~ . . ' . 5+8+R . . ' R+3+5 ~ . 5+8+R ' R+3+9 ~ . . | R+3+5 ~ . . ' . . . . ' R+3+5 ~ R+3+5 5+8+R ' b7+9+R 6+9+R A+3+5 R+3+9 |
synthVel   : | 7 . . . ' . . . . ' 6 . . . ' 5 . . . | 7 . . . ' . . . . ' 6 . . . ' 5 . . . | 7 . . . ' 4 . . . ' 6 . . . ' 5 . . . | 7 . . . ' . . . . ' 6 . . . ' 5 5 5 7 | 7 . . . ' . . . . ' 6 . . . ' 5 . . . | 7 . . . ' . . . . ' 6 . . . ' 5 . . . | 7 . . . ' . 4 . . ' 6 . . 5 ' 5 . . . | 7 . . . ' . . . . ' 6 . 5 5 ' 5 5 5 7 |```
Bars 1, 2, 5 and 6 hold the triadic pad anchor. Bar 3 adds a 5+8 stack on the 'a' of 1 and changes the last stack to R+3+b7. Bar 4 plays a 5+8, b7+9, A+3+5 lift in its last group. Bar 7 adds a 5+8 stack on the 'and' of 2 and another on the 'a' of 3. Bar 8 opens into a six-step stack run from R+3+5 to R+3+9.

```pattern
style: maqsum
card: MENA/Synth/maqsum
genre: MENA
subgenre: maqsum
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-116
progression: | Dm | Bb | C | Dm | Dm | Bb | C | Dm |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..90
synth[mono] : | R 3 5 8 ' 5 3 2 R ' 5 8 5 3 ' 4 5 6 A | R 3 5 8 ' 5 3 2 R ' 5 8 5 3 ' 4 5 6 A | R 3 5 8 ' 5 3 2 4 ' 5 8 5 3 ' 4 5 6 A | R 3 5 8 ' 5 3 2 R ' 5 8 5 3 ' 5 6 b7 A | R 3 5 8 ' 5 3 2 R ' 5 8 5 3 ' 4 5 6 A | R 3 5 8 ' 5 3 2 R ' 5 8 5 3 ' 4 5 6 A | R 3 5 8 ' 5 3 2 R ' 5 3 5 3 ' 4 5 6 A | R 3 5 8 ' 5 3 2 R ' 5 8 5 4 ' 3 2 b7 A |
synthVel   : | 8 6 7 6 ' 6 5 5 6 ' 7 6 6 5 ' 5 6 7 8 | 8 6 7 6 ' 6 5 5 6 ' 7 6 6 5 ' 5 6 7 8 | 8 6 7 6 ' 6 5 5 5 ' 7 6 6 5 ' 5 6 7 8 | 8 6 7 6 ' 6 5 5 6 ' 7 6 6 5 ' 5 6 7 8 | 8 6 7 6 ' 6 5 5 6 ' 7 6 6 5 ' 5 6 7 8 | 8 6 7 6 ' 6 5 5 6 ' 7 6 6 5 ' 5 6 7 8 | 8 5 7 6 ' 6 5 5 6 ' 7 6 6 5 ' 5 6 7 8 | 8 6 7 6 ' 6 5 5 6 ' 7 6 6 5 ' 5 5 5 8 |```
Chorus lifts over verse8 with a 16th single-line arpeggio instead of a pad and a higher velocity sum. Bar 3 changes the eighth 16th to a 4 and the fourteenth to a b3. Bar 4 plays a 5-6-b7-A lift in its last group. Bar 7 changes the second 16th to a 5 and the tenth to a 3. Bar 8 descends 5-4-3-2-b7-A into the next section.
