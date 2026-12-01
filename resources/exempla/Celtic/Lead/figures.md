# Celtic / Lead: Pattern Figures

Structure-only melodic figures for the eight Celtic dance styles, written as a single line for fiddle, flute, whistle or pipes. Degrees are relative to the key tonic (`degrees: key`), and the key is D major: `R` is D, `3` is F sharp, `5` is A and `7` is C sharp. The line is monophonic; no token is a stack. Ornaments are written as fast repeated or neighboring notes, never as a chord.

Pitched lanes use one token per grid step: `.` rest, `~` hold, a degree on an attack. Each block has one `lead` lane and one `leadVel` lane. Groups are separated by `'` and bars by `|`; every held note is written with `~`, and a roll or turn is a run of separate attacks.

```pattern
style: reel
card: Celtic/Lead/reel
genre: Celtic
subgenre: reel
part: verseCell1
meter: 2/2
grouping: 8+8
grid: 16th
tempo: 96-120
degrees: key
register: MIDI 55..88
lead    : | 5 ~ 6 ~ 5 ~ 3 ~ ' 2 ~ 3 ~ 5 6 5 R |
leadVel : | 6 . 5 . 6 . 5 . ' 6 . 5 . 4 5 6 7 |
```
The reel line is an 8th-note stream in D with a four-note turn at the cadence (steps 13 to 16: 5, 6, 5, R). The second half of the bar answers the first; the last note is held into the next bar. No note is longer than an 8th until the cadence.

```pattern
style: reel
card: Celtic/Lead/reel
genre: Celtic
subgenre: reel
part: verseCell2
meter: 2/2
grouping: 8+8
grid: 16th
tempo: 96-120
degrees: key
register: MIDI 55..88
lead    : | 5 ~ 6 ~ 5 ~ 2 ~ ' 2 ~ 5 ~ 5 6 5 R |
leadVel : | 6 . 5 . 6 . 5 . ' 6 . 5 . 4 5 6 7 |
```
Varies verseCell1 in 2 steps: step 7 drops from 3 to 2 and step 11 rises from 3 to 5, so the second half answers higher.

```pattern
style: reel
card: Celtic/Lead/reel
genre: Celtic
subgenre: reel
part: turnaround
meter: 2/2
grouping: 8+8
grid: 16th
tempo: 96-120
degrees: key
register: MIDI 55..88
lead    : | 5 ~ 6 ~ 5 ~ 3 ~ ' 2 ~ 3 5 6 5 3 2 |
leadVel : | 6 . 5 . 6 . 5 . ' 6 . 5 5 6 6 5 6 |
```
The first half keeps the 8th-note stream; the second half turns around with a six-note run (steps 11 to 16) that lands on 2 and hands the phrase to the repeat.

```pattern
style: jig
card: Celtic/Lead/jig
genre: Celtic
subgenre: jig
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 116-138
degrees: key
register: MIDI 55..88
lead    : | 5 ~ 6 5 3 ~ ' 2 3 5 ~ 6 ~ |
leadVel : | 6 . 5 4 5 . ' 5 4 6 . 5 . |
```
The jig line places an 8th on each of the six 8ths (steps 1, 3, 5, 7, 9 and 11), with a 16th neighbor at steps 4 and 8 as the roll. The first pulse rises 5-6-3; the second answers 2-3-5-6. The last 8th of each phrase is left free for the next phrase.

```pattern
style: jig
card: Celtic/Lead/jig
genre: Celtic
subgenre: jig
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 116-138
degrees: key
register: MIDI 55..88
lead    : | 5 ~ 6 5 2 ~ ' 2 3 5 ~ 5 ~ |
leadVel : | 6 . 5 4 5 . ' 5 4 6 . 5 . |
```
Varies verseCell1 in 2 steps: the middle note of the first pulse drops from 3 to 2 and the final note of the bar drops from 6 to 5.

```pattern
style: jig
card: Celtic/Lead/jig
genre: Celtic
subgenre: jig
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 116-138
degrees: key
register: MIDI 55..88
lead    : | 5 ~ 6 5 3 ~ ' 2 3 5 6 5 3 |
leadVel : | 6 . 5 4 5 . ' 5 4 5 5 5 5 |
```
The first pulse keeps its roll; the second pulse turns around with four 16ths (steps 9 to 12) that descend 5-6-5-3 into the repeat.

```pattern
style: slip-jig
card: Celtic/Lead/slip-jig
genre: Celtic
subgenre: slip-jig
part: verseCell1
meter: 9/8
grouping: 6+6+6
grid: 16th
tempo: 108-126
degrees: key
register: MIDI 55..88
lead    : | 5 ~ 6 ~ 8 ~ ' 6 ~ 5 ~ 3 ~ ' 2 ~ 3 ~ 5 ~ |
leadVel : | 6 . 5 . 6 . ' 5 . 6 . 5 . ' 5 . 5 . 6 . |
```
A nine-note line across the three pulses: each 8th position gets a note (steps 1, 3, 5, 7, 9, 11, 13, 15 and 17), and the melody peaks on 8 at step 5. The third pulse sinks to 2 and climbs back to 5, so the 9/8 reads as one long phrase.

```pattern
style: slip-jig
card: Celtic/Lead/slip-jig
genre: Celtic
subgenre: slip-jig
part: verseCell2
meter: 9/8
grouping: 6+6+6
grid: 16th
tempo: 108-126
degrees: key
register: MIDI 55..88
lead    : | 5 ~ 6 ~ 9 ~ ' 6 ~ 5 ~ 3 ~ ' 2 ~ 2 ~ 5 ~ |
leadVel : | 6 . 5 . 6 . ' 5 . 6 . 5 . ' 5 . 5 . 6 . |
```
Varies verseCell1 in 2 steps: the peak at step 5 rises from 8 to 9 and step 15 drops from 3 to 2.

```pattern
style: slip-jig
card: Celtic/Lead/slip-jig
genre: Celtic
subgenre: slip-jig
part: turnaround
meter: 9/8
grouping: 6+6+6
grid: 16th
tempo: 108-126
degrees: key
register: MIDI 55..88
lead    : | 5 ~ 6 ~ 8 ~ ' 6 ~ 5 ~ 3 ~ ' 2 3 5 6 5 3 |
leadVel : | 6 . 5 . 6 . ' 5 . 6 . 5 . ' 5 5 5 5 6 5 |
```
The first two pulses keep the long line; the third pulse turns around with six 16ths (steps 13 to 18) that climb 2-3-5-6-5-3.

```pattern
style: slide
card: Celtic/Lead/slide
genre: Celtic
subgenre: slide
part: verseCell1
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 128-148
degrees: key
register: MIDI 55..88
lead    : | 5 6 5 ' 3 2 3 ' 5 6 5 ' 3 2 R |
leadVel : | 6 5 6 ' 5 4 5 ' 6 5 6 ' 5 4 5 |
```
On the 8th grid each step is an 8th, so the slide line is a running twelve-note phrase: 5-6-5-3 over the first two beats, 2-3-5-6 over the next, then 5-3-2-R. The line is continuous and light; the fourth beat falls to the tonic.

```pattern
style: slide
card: Celtic/Lead/slide
genre: Celtic
subgenre: slide
part: verseCell2
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 128-148
degrees: key
register: MIDI 55..88
lead    : | 5 6 5 ' 3 3 3 ' 5 6 5 ' 3 3 R |
leadVel : | 6 5 6 ' 5 4 5 ' 6 5 6 ' 5 4 5 |
```
Varies verseCell1 in 2 steps: the two low 2s in beats 2 and 4 rise to 3, so the second half answers a step higher.

```pattern
style: slide
card: Celtic/Lead/slide
genre: Celtic
subgenre: slide
part: turnaround
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 128-148
degrees: key
register: MIDI 55..88
lead    : | 5 6 5 ' 3 2 3 ' 5 6 5 ' 6 5 3 |
leadVel : | 6 5 6 ' 5 4 5 ' 6 5 6 ' 5 6 6 |
```
The first two beats keep the run; the third and fourth beats turn around with 5-6-5-6-5-3, a rising cadence into the next tune.

```pattern
style: hornpipe
card: Celtic/Lead/hornpipe
genre: Celtic
subgenre: hornpipe
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 80-100
degrees: key
register: MIDI 55..88
lead    : | 5 ~ ~ ~ 6 ~ ' 5 ~ ~ ~ 3 ~ ' 2 ~ ~ ~ 3 ~ ' 5 ~ ~ ~ R ~ |
leadVel : | 7 . . . 5 . ' 6 . . . 5 . ' 6 . . . 5 . ' 7 . . . 5 . |
```
The hornpipe is written as four long-short pairs on the triplet grid: a note held for four triplet steps on each beat (steps 1, 7, 13 and 19) and a two-step answer off the beat (steps 5, 11, 17 and 23). The pair is the lilt; do not straighten it.

```pattern
style: hornpipe
card: Celtic/Lead/hornpipe
genre: Celtic
subgenre: hornpipe
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 80-100
degrees: key
register: MIDI 55..88
lead    : | 5 ~ ~ ~ 5 ~ ' 5 ~ ~ ~ 3 ~ ' 2 ~ ~ ~ 2 ~ ' 5 ~ ~ ~ R ~ |
leadVel : | 7 . . . 5 . ' 6 . . . 5 . ' 6 . . . 5 . ' 7 . . . 5 . |
```
Varies verseCell1 in 2 steps: the answer on beat 1 drops from 6 to 5 and the answer on beat 3 drops from 3 to 2.

```pattern
style: hornpipe
card: Celtic/Lead/hornpipe
genre: Celtic
subgenre: hornpipe
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 80-100
degrees: key
register: MIDI 55..88
lead    : | 5 ~ ~ ~ 6 ~ ' 5 ~ ~ ~ 3 ~ ' 2 3 5 3 2 3 ' 5 ~ ~ ~ R ~ |
leadVel : | 7 . . . 5 . ' 6 . . . 5 . ' 6 5 5 5 5 5 ' 7 . . . 5 . |
```
Beats 1 and 2 keep their pairs; beat 3 turns into a six-note roll (steps 13 to 18) before beat 4 lands on 5 and holds.

```pattern
style: polka
card: Celtic/Lead/polka
genre: Celtic
subgenre: polka
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 118-138
degrees: key
register: MIDI 55..88
lead    : | 5 6 5 3 ' 2 3 5 R |
leadVel : | 6 5 6 5 ' 5 4 6 5 |
```
A two-beat polka line: 5-6-5-3 across beat 1, then 2-3-5-R across beat 2. Every note is an 8th and the phrase is continuous; the last note of the bar is the breath before the next bar.

```pattern
style: polka
card: Celtic/Lead/polka
genre: Celtic
subgenre: polka
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 118-138
degrees: key
register: MIDI 55..88
lead    : | 5 6 6 3 ' 2 5 5 R |
leadVel : | 6 5 6 5 ' 5 4 6 5 |
```
Varies verseCell1 in 2 steps: the middle of beat 1 rises from 5 to 6 and the middle of beat 2 rises from 3 to 5.

```pattern
style: polka
card: Celtic/Lead/polka
genre: Celtic
subgenre: polka
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 118-138
degrees: key
register: MIDI 55..88
lead    : | 5 6 5 3 ' 5 6 5 3 |
leadVel : | 6 5 6 5 ' 5 5 6 6 |
```
Beat 1 keeps its run; beat 2 turns around with 5-6-5-3, a small rising figure into the repeat.

```pattern
style: strathspey
card: Celtic/Lead/strathspey
genre: Celtic
subgenre: strathspey
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
degrees: key
register: MIDI 55..88
lead    : | 5 ~ ~ ~ ' 3 5 ~ ~ ' 6 ~ ~ ~ ' 5 3 ~ ~ |
leadVel : | 6 . . . ' 6 5 . . ' 6 . . . ' 6 5 . . |
```
The Scotch snap is the melodic cell: a short note on beats 2 and 4 (steps 5 and 13) followed by a long note on the next 16th (steps 6 and 14), with broad holds on beats 1 and 3. The short note carries the accent; the snap is short-long, not a dotted long-short.

```pattern
style: strathspey
card: Celtic/Lead/strathspey
genre: Celtic
subgenre: strathspey
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
degrees: key
register: MIDI 55..88
lead    : | 5 ~ ~ ~ ' 3 6 ~ ~ ' 6 ~ ~ ~ ' 5 2 ~ ~ |
leadVel : | 6 . . . ' 6 5 . . ' 6 . . . ' 6 5 . . |
```
Varies verseCell1 in 2 steps: the first snapped long note rises from 5 to 6 and the second falls from 3 to 2.

```pattern
style: strathspey
card: Celtic/Lead/strathspey
genre: Celtic
subgenre: strathspey
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
degrees: key
register: MIDI 55..88
lead    : | 5 ~ ~ ~ ' 3 5 ~ ~ ' 6 5 6 8 ' 6 5 3 2 |
leadVel : | 6 . . . ' 6 5 . . ' 6 5 6 6 ' 6 5 5 6 |
```
The first two beats keep the snap pair; beats 3 and 4 turn around with a broken run 6-5-6-8-6-5-3-2 across steps 9 to 16.

```pattern
style: march
card: Celtic/Lead/march
genre: Celtic
subgenre: march
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 88-108
degrees: key
register: MIDI 55..88
lead    : | 5 ~ ~ 6 ' 5 ~ 3 R |
leadVel : | 6 . . 5 ' 6 . 5 4 |
```
A dotted march phrase: 5 held for three 16ths on beat 1, a 16th 6 at step 4, 5 held for two 16ths on beat 2, then 3 and a rest. The first beat is heavier; the second is a lift.

```pattern
style: march
card: Celtic/Lead/march
genre: Celtic
subgenre: march
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 88-108
degrees: key
register: MIDI 55..88
lead    : | 5 ~ ~ 5 ' 5 ~ 2 R |
leadVel : | 6 . . 5 ' 6 . 5 4 |
```
Varies verseCell1 in 2 steps: the 16th at step 4 drops from 6 to 5 and step 7 drops from 3 to 2.

```pattern
style: march
card: Celtic/Lead/march
genre: Celtic
subgenre: march
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 88-108
degrees: key
register: MIDI 55..88
lead    : | 5 6 5 3 ' 5 ~ 6 5 |
leadVel : | 6 5 6 5 ' 6 . 5 6 |
```
Beat 1 turns into a four-note pickup 5-6-5-3; beat 2 holds 5 and answers with 6-5, a broad cadence.

```pattern
style: reel
card: Celtic/Lead/reel
genre: Celtic
subgenre: reel
part: verse8
meter: 2/2
grouping: 8+8
grid: 16th
tempo: 96-120
progression: | D | D | G | D | D | G | A | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
degrees: key
register: MIDI 55..88
lead    : | 5 ~ 6 ~ 5 ~ 3 ~ ' 2 ~ 3 ~ 5 6 5 R | 5 ~ 6 ~ 5 ~ 3 ~ ' 2 ~ 3 ~ 5 6 5 R | 5 ~ 6 ~ 6 ~ 3 ~ ' 2 ~ 5 ~ 5 6 5 R | 5 ~ 6 ~ 5 ~ 3 ~ ' 2 ~ 3 ~ 5 6 6 5 | 5 ~ 6 ~ 5 ~ 3 ~ ' 2 ~ 3 ~ 5 6 5 R | 5 ~ 6 ~ 5 ~ 3 ~ ' 2 ~ 3 ~ 5 6 5 R | 5 ~ 8 ~ 5 ~ 3 ~ ' 3 ~ 3 ~ 5 6 5 R | 5 ~ 6 ~ 5 ~ 3 ~ ' 2 ~ 3 ~ 6 5 3 2 |
leadVel : | 6 . 5 . 6 . 5 . ' 6 . 5 . 4 5 6 7 | 6 . 5 . 6 . 5 . ' 6 . 5 . 4 5 6 7 | 6 . 5 . 6 . 5 . ' 6 . 5 . 4 5 6 7 | 6 . 5 . 6 . 5 . ' 6 . 5 . 4 5 6 7 | 6 . 5 . 6 . 5 . ' 6 . 5 . 4 5 6 7 | 6 . 5 . 6 . 5 . ' 6 . 5 . 4 5 6 7 | 6 . 5 . 6 . 5 . ' 6 . 5 . 4 5 6 7 | 6 . 5 . 6 . 5 . ' 6 . 5 . 6 6 6 7 |
```
Tune A part over 8 bars: bars 1, 2, 5 and 6 hold the reel line; bar 3 raises step 5 from 5 to 6 and step 11 from 3 to 5 (2 steps); bar 4 closes the first 4-bar phrase by moving the cadence turn up a step, 6-5 on steps 15 and 16 (2 steps); bar 7 raises step 3 from 6 to 8 and step 9 from 2 to 3 (2 steps); bar 8 ends the part with a descending turn 6-5-3-2 on steps 13 to 16 (4 steps).

```pattern
style: reel
card: Celtic/Lead/reel
genre: Celtic
subgenre: reel
part: chorus8
meter: 2/2
grouping: 8+8
grid: 16th
tempo: 96-120
progression: | G | D | G | A | D | G | A | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
degrees: key
register: MIDI 55..88
lead    : | 8 ~ 6 ~ 5 ~ 6 ~ ' 8 ~ 9 ~ 8 ~ 6 ~ | 8 ~ 6 ~ 5 ~ 6 ~ ' 8 ~ 9 ~ 8 ~ 6 ~ | 8 ~ 6 ~ 6 ~ 6 ~ ' 8 ~ 9 ~ 9 ~ 6 ~ | 8 ~ 6 ~ 5 ~ 6 ~ ' 8 ~ 9 ~ 8 9 8 6 | 8 ~ 6 ~ 5 ~ 6 ~ ' 8 ~ 9 ~ 8 ~ 6 ~ | 8 ~ 6 ~ 5 ~ 6 ~ ' 8 ~ 9 ~ 8 ~ 6 ~ | 8 ~ 5 ~ 5 ~ 6 ~ ' 8 ~ 8 ~ 8 ~ 6 ~ | 8 ~ 6 ~ 5 ~ 6 ~ ' 8 ~ 9 ~ 9 8 3 2 |
leadVel : | 7 . 7 . 7 . 7 . ' 8 . 7 . 7 . 7 . | 7 . 7 . 7 . 7 . ' 8 . 7 . 7 . 7 . | 7 . 7 . 7 . 7 . ' 8 . 7 . 7 . 7 . | 7 . 7 . 7 . 7 . ' 8 . 7 . 7 7 7 7 | 7 . 7 . 7 . 7 . ' 8 . 7 . 7 . 7 . | 7 . 7 . 7 . 7 . ' 8 . 7 . 7 . 7 . | 7 . 7 . 7 . 7 . ' 8 . 7 . 7 . 7 . | 7 . 7 . 7 . 7 . ' 8 . 7 . 8 7 7 8 |
```
Tune B part, 8 bars: bars 1, 2, 5 and 6 play the chorus line an octave above the verse, with more velocity and a higher peak on 9 at step 11. Bar 3 raises step 5 to 6 and step 13 to 9 (2 steps); bar 4 replaces the second half with a four-note turn 8-9-8-6 in its last group (3 steps); bar 7 drops step 3 to 5 and step 11 to 8 (2 steps); bar 8 ends with a four-note fall 9-8-3-2 across steps 13 to 16 (4 steps).
