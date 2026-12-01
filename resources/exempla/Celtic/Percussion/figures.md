# Celtic / Percussion: Pattern Figures

Structure-only bodhran, shaker and tambourine figures for the eight Celtic dance styles. Each block is one instrument layer over the tune, not a drum-kit part. Reels use 2/2 with two half-note pulses; jigs, slip jigs, slides and hornpipes use their own meters and grids, and polkas and marches keep their two-beat 2/4 frame. No block has a backbeat.

Percussion lanes use one character per grid step: `.` rest, 1-3 ghost, 4-6 normal, 7-9 accent. Groups are separated by `'` and bars by `|`. The bodhran lane carries dum, te and tek as different velocities on one drum; the shaker and tambourine lanes carry the second player.

```pattern
style: reel
card: Celtic/Percussion/reel
genre: Celtic
subgenre: reel
part: grooveA
meter: 2/2
grouping: 8+8
grid: 16th
tempo: 96-120
bodhran : | 9.5.2.4.'7.5.2.4. |
shaker  : | 5.3.3.3.'6.3.3.3. |
```
Bodhran dum on the two half-note pulses (steps 1 and 9), tek on the offbeat 8ths (steps 3, 7, 11 and 15), and a lighter answer on the second quarter of each pulse (steps 5 and 13). The shaker keeps even 8ths and leans on the second pulse. No backbeat.

```pattern
style: reel
card: Celtic/Percussion/reel
genre: Celtic
subgenre: reel
part: grooveB
meter: 2/2
grouping: 8+8
grid: 16th
tempo: 96-120
bodhran : | 9.5.2.43'7.5.2.45 |
shaker  : | 5.3.3.3.'6.3.3.3. |
```
Varies grooveA in 2 steps: a ghost tek on the last 16th of the first pulse (step 8) and a dum pickup on the last 16th of the bar (step 16), the join into a repeat.

```pattern
style: reel
card: Celtic/Percussion/reel
genre: Celtic
subgenre: reel
part: fill1Bar
meter: 2/2
grouping: 8+8
grid: 16th
tempo: 96-120
bodhran : | 9.5.2.4.'7.5.5678 | 9 |
shaker  : | 5.3.3.3.'6.3.3456 | . |
```
Holds the reel cell through the first quarter of the second pulse, plays a four-stroke tek roll across the last beat (steps 13 to 16), and lands on a single dum.

```pattern
style: jig
card: Celtic/Percussion/jig
genre: Celtic
subgenre: jig
part: grooveA
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 116-138
bodhran    : | 9.4.5.'8.4.5. |
tambourine : | 6.3.3.'5.3.3. |
```
Dum on the first 8th of each pulse (steps 1 and 7), te on the second 8th (steps 3 and 9) and tek on the third (steps 5 and 11). The tambourine marks the two pulses and stays light on the inner 8ths. The second pulse is softer, the 3+3 grouping is clear.

```pattern
style: jig
card: Celtic/Percussion/jig
genre: Celtic
subgenre: jig
part: grooveB
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 116-138
bodhran    : | 9.4.53'8.4.55 |
tambourine : | 6.3.3.'5.3.3. |
```
Varies grooveA in 2 steps: a ghost tek on the last 16th of the first pulse (step 6) and a tek pickup on the last 16th of the bar (step 12).

```pattern
style: jig
card: Celtic/Percussion/jig
genre: Celtic
subgenre: jig
part: fill1Bar
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 116-138
bodhran    : | 9.4.5.'8.5678 | 9 |
tambourine : | 6.3.3.'5.3.45 | . |
```
Holds the first pulse, then turns the second pulse into a four-stroke roll (steps 9 to 12) and lands on a single dum.

```pattern
style: slip-jig
card: Celtic/Percussion/slip-jig
genre: Celtic
subgenre: slip-jig
part: grooveA
meter: 9/8
grouping: 6+6+6
grid: 16th
tempo: 108-126
bodhran : | 9.4.2.'7.4.2.'8.4.2. |
shaker  : | 5.3.3.'4.3.3.'5.3.3. |
```
Dum on the first 8th of each of the three pulses (steps 1, 7 and 13), te on the second 8th (3, 9 and 15) and a ghost tek on the third (5, 11 and 17). The shaker follows the three pulses. The third dum is the strongest, so the 9/8 reads as one long line.

```pattern
style: slip-jig
card: Celtic/Percussion/slip-jig
genre: Celtic
subgenre: slip-jig
part: grooveB
meter: 9/8
grouping: 6+6+6
grid: 16th
tempo: 108-126
bodhran : | 9.4.23'7.4.2.'8.4.24 |
shaker  : | 5.3.3.'4.3.3.'5.3.3. |
```
Varies grooveA in 2 steps: a ghost tek at the end of the first pulse (step 6) and a soft dum on the last 8th of the bar (step 18).

```pattern
style: slip-jig
card: Celtic/Percussion/slip-jig
genre: Celtic
subgenre: slip-jig
part: fill1Bar
meter: 9/8
grouping: 6+6+6
grid: 16th
tempo: 108-126
bodhran : | 9.4.2.'7.4.2.'856789 | 9 |
shaker  : | 5.3.3.'4.3.3.'5.4567 | . |
```
Holds the first two pulses, turns the third pulse into a six-stroke roll (steps 13 to 18) and lands on a single dum.

```pattern
style: slide
card: Celtic/Percussion/slide
genre: Celtic
subgenre: slide
part: grooveA
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 128-148
bodhran    : | 953'742'842'742 |
tambourine : | 63.'53.'63.'53. |
```
Each of the four beats is dum, te, te: dum on the beat (steps 1, 4, 7 and 10), a light te on the second 8th of the beat (2, 5, 8 and 11) and a ghost on the third (3, 6, 9 and 12). The tambourine marks beats 1 and 3. The last two beats lean forward without getting heavier.

```pattern
style: slide
card: Celtic/Percussion/slide
genre: Celtic
subgenre: slide
part: grooveB
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 128-148
bodhran    : | 954'742'842'745 |
tambourine : | 63.'53.'63.'53. |
```
Varies grooveA in 2 steps: the third 8th of beat 1 becomes a normal te (step 3) and the last 8th of the bar becomes a dum (step 12), a lift into the next slide.

```pattern
style: slide
card: Celtic/Percussion/slide
genre: Celtic
subgenre: slide
part: fill1Bar
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 128-148
bodhran    : | 953'742'842'567 | 9 |
tambourine : | 63.'53.'63.'456 | . |
```
Holds the first three beats, rolls the last beat (steps 10 to 12) and lands on a single dum.

```pattern
style: hornpipe
card: Celtic/Percussion/hornpipe
genre: Celtic
subgenre: hornpipe
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 80-100
bodhran : | 9...53'....42'8...53'....42 |
shaker  : | 5...3.'4...3.'5...3.'4...3. |
```
On the 16th-triplet grid: dum on beats 1 and 3 (steps 1 and 13), a swung offbeat tek four triplet steps later (steps 5 and 17), and a ghost on the last triplet of each beat. The shaker plays the same long-short pairs. Beats 2 and 4 carry only the offbeat, which is the hornpipe lilt.

```pattern
style: hornpipe
card: Celtic/Percussion/hornpipe
genre: Celtic
subgenre: hornpipe
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 80-100
bodhran : | 9...53'...242'8...53'...242 |
shaker  : | 5...3.'4...3.'5...3.'4...3. |
```
Varies grooveA in 2 steps: a ghost before the offbeat of beat 2 (step 10) and a ghost before the offbeat of beat 4 (step 22), so the swing broadens at the phrase join.

```pattern
style: hornpipe
card: Celtic/Percussion/hornpipe
genre: Celtic
subgenre: hornpipe
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 80-100
bodhran : | 9...53'....42'8...53'456789 | 9 |
shaker  : | 5...3.'4...3.'5...3.'345678 | . |
```
Holds the first three beats, turns beat 4 into a six-stroke roll (steps 19 to 24) and lands on a single dum.

```pattern
style: polka
card: Celtic/Percussion/polka
genre: Celtic
subgenre: polka
part: grooveA
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 118-138
bodhran    : | 9.5.'8.5. |
tambourine : | 6.3.'5.3. |
```
Dum on beat 1 (step 1) and beat 2 (step 5), tek on the 'and' of each beat (steps 3 and 7). The tambourine doubles the dums and keeps the offbeats light. The second beat pushes; there is no backbeat.

```pattern
style: polka
card: Celtic/Percussion/polka
genre: Celtic
subgenre: polka
part: grooveB
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 118-138
bodhran    : | 925.'8.54 |
tambourine : | 6.3.'5.3. |
```
Varies grooveA in 2 steps: a ghost on the 'e' of 1 (step 2) and a tek pickup on the last 16th (step 8), the Sliabh Luachra bounce into the next bar.

```pattern
style: polka
card: Celtic/Percussion/polka
genre: Celtic
subgenre: polka
part: fill1Bar
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 118-138
bodhran    : | 9.5.'8567 | 9 |
tambourine : | 6.3.'5456 | . |
```
Holds beat 1, rolls beat 2 (steps 6 to 8) and lands on a single dum.

```pattern
style: strathspey
card: Celtic/Percussion/strathspey
genre: Celtic
subgenre: strathspey
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
bodhran : | 9.3.'73..'8.3.'73.. |
shaker  : | 4.3.'63..'4.3.'63.. |
```
Dum on beats 1 and 3 (steps 1 and 9), a light tick on the 'and' of each (steps 3 and 11), and the Scotch snap on beats 2 and 4 (steps 5 and 13) with a ghost release on the next 16th (steps 6 and 14). The snap is short-long; the shaker follows it rather than playing through it.

```pattern
style: strathspey
card: Celtic/Percussion/strathspey
genre: Celtic
subgenre: strathspey
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
bodhran : | 923.'73..'823.'73.. |
shaker  : | 4.3.'63..'4.3.'63.. |
```
Varies grooveA in 2 steps: a ghost before the first snap (step 2) and a ghost before the third beat (step 10), the dance-band lift at the 4-bar join.

```pattern
style: strathspey
card: Celtic/Percussion/strathspey
genre: Celtic
subgenre: strathspey
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
bodhran : | 9.3.'73..'8.3.'7567 | 9 |
shaker  : | 4.3.'63..'4.3.'6456 | . |
```
Holds the snap figure to beat 3, rolls beat 4 after the snap (steps 14 to 16) and lands on a single dum.

```pattern
style: march
card: Celtic/Percussion/march
genre: Celtic
subgenre: march
part: grooveA
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 88-108
bodhran    : | 9.4.'6.4. |
tambourine : | 7.3.'5.3. |
```
A strong dum on beat 1 (step 1), a lighter dum on beat 2 (step 5), and teks on the 'and' of each beat (steps 3 and 7). The tambourine accents beat 1 and answers on beat 2. Steady, no swing.

```pattern
style: march
card: Celtic/Percussion/march
genre: Celtic
subgenre: march
part: grooveB
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 88-108
bodhran    : | 924.'6.45 |
tambourine : | 7.3.'5.3. |
```
Varies grooveA in 2 steps: a ghost on the 'e' of 1 (step 2) and a dum pickup on the last 16th (step 8), the roll into the second strain.

```pattern
style: march
card: Celtic/Percussion/march
genre: Celtic
subgenre: march
part: fill1Bar
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 88-108
bodhran    : | 9.4.'6567 | 9 |
tambourine : | 7.3.'5456 | . |
```
Holds beat 1, rolls beat 2 (steps 6 to 8) and lands on a single dum.

```pattern
style: reel
card: Celtic/Percussion/reel
genre: Celtic
subgenre: reel
part: verse8
meter: 2/2
grouping: 8+8
grid: 16th
tempo: 96-120
progression: | D | D | G | D | D | G | A | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
bodhran : | 9.5.2.4.'7.5.2.4. | 9.5.2.4.'7.5.2.4. | 9.5.2.43'7.5.254. | 9.5.2.4.'7.5.2.67 | 9.5.2.4.'7.5.2.4. | 9.5.2.4.'7.5.2.4. | 9.5.2.4.'7.53254. | 9.5.2.4.'7.5.5678 |
shaker  : | 5.3.3.3.'6.3.3.3. | 5.3.3.3.'6.3.3.3. | 5.3.3.3.'6.3.3.3. | 5.3.3.3.'6.3.3.3. | 5.3.3.3.'6.3.3.3. | 5.3.3.3.'6.3.3.3. | 5.3.3.3.'6.3.3.3. | 5.3.3.3.'6.3.3.3. |
```
Tune A part over 8 bars: bars 1, 2, 5 and 6 hold the anchor; bar 3 adds a ghost tek on step 8 and a dum on the second quarter of the second pulse (step 14); bar 4 closes the first 4-bar phrase with a tek on step 15 and a ghost on step 16; bar 7 adds a ghost on step 12 and a dum on step 14; bar 8 closes the part with a four-stroke roll from step 13 and a dum landing.

```pattern
style: reel
card: Celtic/Percussion/reel
genre: Celtic
subgenre: reel
part: chorus8
meter: 2/2
grouping: 8+8
grid: 16th
tempo: 96-120
progression: | G | D | G | A | D | G | A | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
bodhran : | 9.6.3.6.'8.6.3.6. | 9.6.3.6.'8.6.3.6. | 9.6.3.63'8.643.6. | 9.6.3.6.'8.6.3.76 | 9.6.3.6.'8.6.3.6. | 9.6.3.6.'8.6.3.6. | 9.6.346.'8.6.356. | 9.6.3.6.'8.6.5678 |
shaker  : | 6.4.4.4.'7.4.4.4. | 6.4.4.4.'7.4.4.4. | 6.4.4.4.'7.4.4.4. | 6.4.4.4.'7.4.4.4. | 6.4.4.4.'7.4.4.4. | 6.4.4.4.'7.4.4.4. | 6.4.4.4.'7.4.4.4. | 6.4.4.4.'7.4.4.4. |
```
Tune B part, 8 bars: bars 1, 2, 5 and 6 hold the chorus anchor, which lifts over verse8 with a harder dum on both pulses, a ghost on the second quarter of each pulse and a stronger shaker. Bar 3 adds a ghost tek on step 8 and a normal tek on step 12; bar 4 answers with an accent on step 15 and a ghost on step 16; bar 7 adds a normal tek on step 6 and a dum on step 14; bar 8 closes with the four-stroke roll from step 13 and a dum landing.
