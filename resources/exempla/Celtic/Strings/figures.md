# Celtic / Strings: Pattern Figures

Structure-only string-section figures for the eight Celtic dance styles. The section is a small fiddle-family group (two violins, viola and cello, or a chamber string section) playing behind a tune: long bows for the reels and slip jigs, short bows for the polkas and slides, and the Scotch snap in the strathspey. The lead fiddle line belongs in `Celtic/Lead`; these blocks are the section pad and its phrase-end swells.

Pitched lanes use one token per grid step: `.` rest, `~` hold, a degree or `+` stack on an attack. Each block has one `strings[...]` lane and one `stringsVel` lane. Groups are separated by `'` and bars by `|`; every held bow is written with `~`, so no sustain is a row of dots.

```pattern
style: reel
card: Celtic/Strings/reel
genre: Celtic
subgenre: reel
part: verseCell1
meter: 2/2
grouping: 8+8
grid: 16th
tempo: 96-120
register: MIDI 40..84
strings[cluster] : | R+5+8+9 ~ ~ ~ ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ~ ~ ~ ~ |
stringsVel       : | 5 . . . . . . . ' 5 . . . . . . . |
```
A small string section takes the long view: the first violin and viola bow a four-note add9 voicing at the start of the first half-note pulse (step 1) and hold it for eight 16ths; the cello and second violin re-bow on the second pulse with a plain root-fifth-octave (step 9). The section does not play the tune's 8th-note surface.

```pattern
style: reel
card: Celtic/Strings/reel
genre: Celtic
subgenre: reel
part: verseCell2
meter: 2/2
grouping: 8+8
grid: 16th
tempo: 96-120
register: MIDI 40..84
strings[cluster] : | R+3+5+8 ~ ~ ~ ~ ~ ~ ~ ' R+5+8+9 ~ ~ ~ ~ ~ ~ ~ |
stringsVel       : | 5 . . . . . . . ' 5 . . . . . . . |
```
Varies verseCell1 in 2 steps: the first bow opens to a four-note cluster without the ninth and the second bow takes the add9, so the colour changes at the half bar.

```pattern
style: reel
card: Celtic/Strings/reel
genre: Celtic
subgenre: reel
part: turnaround
meter: 2/2
grouping: 8+8
grid: 16th
tempo: 96-120
register: MIDI 40..84
strings[cluster] : | R+5+8+9 ~ ~ ~ ~ ~ ~ ~ ' R+5+8 ~ R+3+9 ~ R+5+8+9 ~ ~ ~ |
stringsVel       : | 5 . . . . . . . ' 5 . 5 . 6 . . . |
```
The first pulse keeps the add9 bow; the second pulse turns around with a short root-fifth-octave, a third-ninth chord and a final four-note add9, a swell into the repeat.

```pattern
style: jig
card: Celtic/Strings/jig
genre: Celtic
subgenre: jig
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 116-138
register: MIDI 40..84
strings[triad] : | R+5+8 ~ ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ~ ~ |
stringsVel     : | 6 . . . . . ' 5 . . . . . |
```
Two bowed chords for the two 6/8 pulses: root-fifth-octave at step 1 held through the first pulse, and a third chord at step 7 held through the second. The bow changes on the pulse, so the section breathes with the jig instead of chopping it.

```pattern
style: jig
card: Celtic/Strings/jig
genre: Celtic
subgenre: jig
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 116-138
register: MIDI 40..84
strings[triad] : | R+3+5 ~ ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ~ ~ |
stringsVel     : | 6 . . . . . ' 5 . . . . . |
```
Varies verseCell1 in 2 steps: the first pulse takes the third chord and the second pulse takes the root-fifth-octave, a colour swap at the half bar.

```pattern
style: jig
card: Celtic/Strings/jig
genre: Celtic
subgenre: jig
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 116-138
register: MIDI 40..84
strings[triad] : | R+5+8 ~ ~ R+3+5 ~ ~ ' R+5+8 ~ ~ R+3+9 ~ ~ |
stringsVel     : | 6 . . 5 . . ' 6 . . 5 . . |
```
The first pulse keeps its bow; the second pulse is divided into two shorter bows with a third chord and a ninth chord, so the section leans into the next part.

```pattern
style: slip-jig
card: Celtic/Strings/slip-jig
genre: Celtic
subgenre: slip-jig
part: verseCell1
meter: 9/8
grouping: 6+6+6
grid: 16th
tempo: 108-126
register: MIDI 40..84
strings[cluster] : | R+5+8+9 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ~ ~ |
stringsVel       : | 5 . . . . . ' . . . . . . ' 4 . . . . . |
```
One long bow across the first two pulses (step 1, held for twelve 16ths) and a shorter re-bow for the third pulse (step 13). That is the 9/8 shape: a long line, not three equal waltz beats.

```pattern
style: slip-jig
card: Celtic/Strings/slip-jig
genre: Celtic
subgenre: slip-jig
part: verseCell2
meter: 9/8
grouping: 6+6+6
grid: 16th
tempo: 108-126
register: MIDI 40..84
strings[cluster] : | R+3+5+8 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+5+8+9 ~ ~ ~ ~ ~ |
stringsVel       : | 5 . . . . . ' . . . . . . ' 4 . . . . . |
```
Varies verseCell1 in 2 steps: the long bow changes from an add9 cluster to a plain four-note cluster and the third-pulse bow takes the add9.

```pattern
style: slip-jig
card: Celtic/Strings/slip-jig
genre: Celtic
subgenre: slip-jig
part: turnaround
meter: 9/8
grouping: 6+6+6
grid: 16th
tempo: 108-126
register: MIDI 40..84
strings[cluster] : | R+5+8+9 ~ ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ~ ~ ' R+5+8+9 ~ ~ ~ ~ ~ |
stringsVel       : | 5 . . . . . ' 5 . . . . . ' 6 . . . . . |
```
The first pulse keeps the long bow; the second and third pulses are re-bowed separately with a shifting cluster, so the cadence has two swells.

```pattern
style: slide
card: Celtic/Strings/slide
genre: Celtic
subgenre: slide
part: verseCell1
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 128-148
register: MIDI 40..84
strings[triad] : | R+5+8 ~ . ' R+3+5 ~ . ' R+5+8 ~ . ' R+3+5 ~ . |
stringsVel     : | 6 . . ' 5 . . ' 6 . . ' 5 . . |
```
A short bowed chord on each of the four beats (steps 1, 4, 7 and 10), each held for two of the beat's three 8ths, with the third 8th left silent. The section marks the beat and stays out of the melody's fast 8ths.

```pattern
style: slide
card: Celtic/Strings/slide
genre: Celtic
subgenre: slide
part: verseCell2
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 128-148
register: MIDI 40..84
strings[triad] : | R+5+8 ~ . ' R+3+9 ~ . ' R+5+8 ~ . ' 5+8+R ~ . |
stringsVel     : | 6 . . ' 5 . . ' 6 . . ' 5 . . |
```
Varies verseCell1 in 2 steps: beat 2's chord opens to a third-ninth voicing and beat 4's chord inverts to fifth-octave-root.

```pattern
style: slide
card: Celtic/Strings/slide
genre: Celtic
subgenre: slide
part: turnaround
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 128-148
register: MIDI 40..84
strings[triad] : | R+5+8 ~ . ' R+3+5 ~ . ' R+5+8 R+3+5 R+5+8 ' R+3+9 R+5+8 R+3+5 |
stringsVel     : | 6 . . ' 5 . . ' 6 5 6 ' 5 6 5 |
```
Beats 1 and 2 keep their short bows; beats 3 and 4 divide into eight 8th-note bows, a light run that hands the phrase to the next tune.

```pattern
style: hornpipe
card: Celtic/Strings/hornpipe
genre: Celtic
subgenre: hornpipe
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 80-100
register: MIDI 40..84
strings[triad] : | R+5+8 ~ ~ ~ R+3+5 ~ ' R+5+8 ~ ~ ~ R+3+9 ~ ' R+5+8 ~ ~ ~ R+3+5 ~ ' R+5+8 ~ ~ ~ 5+8+R ~ |
stringsVel     : | 7 . . . 5 . ' 6 . . . 5 . ' 7 . . . 5 . ' 6 . . . 5 . |
```
The section bows the hornpipe's long-short pair: four triplet steps on the beat (steps 1, 7, 13 and 19) and two on the offbeat (steps 5, 11, 17 and 23). The bow speed carries the swing; no 16th-note tremolo.

```pattern
style: hornpipe
card: Celtic/Strings/hornpipe
genre: Celtic
subgenre: hornpipe
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 80-100
register: MIDI 40..84
strings[triad] : | R+5+8 ~ ~ ~ R+3+5 ~ ' R+5+8 ~ ~ ~ R+3+5 ~ ' R+5+8 ~ ~ ~ R+3+5 ~ ' R+5+8 ~ ~ ~ R+3+9 ~ |
stringsVel     : | 7 . . . 5 . ' 6 . . . 5 . ' 7 . . . 5 . ' 6 . . . 5 . |
```
Varies verseCell1 in 2 steps: the offbeat on beat 2 drops its ninth and the last offbeat opens to a third-ninth chord.

```pattern
style: hornpipe
card: Celtic/Strings/hornpipe
genre: Celtic
subgenre: hornpipe
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 80-100
register: MIDI 40..84
strings[triad] : | R+5+8 ~ ~ ~ R+3+5 ~ ' R+5+8 ~ ~ ~ R+3+9 ~ ' R+5+8 ~ R+3+5 ~ R+5+8 ~ ' R+3+5 ~ R+3+9 ~ R+5+8 ~ |
stringsVel     : | 7 . . . 5 . ' 6 . . . 5 . ' 6 . 5 . 6 . ' 5 . 5 . 6 . |
```
Beats 1 and 2 keep the swung bows; beats 3 and 4 turn around with six short bows that climb through the chord and close on a root-fifth-octave.

```pattern
style: polka
card: Celtic/Strings/polka
genre: Celtic
subgenre: polka
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 118-138
register: MIDI 40..84
strings[triad] : | R+5+8 ~ R+3+5 . ' R+5+8 ~ R+3+5 . |
stringsVel     : | 6 . 5 . ' 6 . 5 . |
```
A two-beat polka bow: root-fifth-octave on beat 1 (steps 1 to 2), a short third chord on the 'and' (step 3), the same pair on beat 2. The last 16th of each beat is silent, so the section bounces with the tune instead of sustaining through it.

```pattern
style: polka
card: Celtic/Strings/polka
genre: Celtic
subgenre: polka
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 118-138
register: MIDI 40..84
strings[triad] : | R+5+8 ~ R+3+9 . ' R+5+8 ~ 5+8+R . |
stringsVel     : | 6 . 5 . ' 6 . 5 . |
```
Varies verseCell1 in 2 steps: the first offbeat opens to a third-ninth chord and the second inverts to fifth-octave-root.

```pattern
style: polka
card: Celtic/Strings/polka
genre: Celtic
subgenre: polka
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 118-138
register: MIDI 40..84
strings[triad] : | R+5+8 ~ R+3+5 R+5+8 ' R+3+5 R+5+8 R+3+9 R+5+8 |
stringsVel     : | 6 . 5 5 ' 5 5 5 6 |
```
Beat 1 keeps its grip and offbeat; beat 2 turns around with four short bows and a closing root-fifth-octave, a lift into the next polka.

```pattern
style: strathspey
card: Celtic/Strings/strathspey
genre: Celtic
subgenre: strathspey
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
register: MIDI 40..84
strings[cluster] : | R+5+8 ~ ~ ~ ' R+3+5 R+5+8 ~ ~ ' R+5+8 ~ ~ ~ ' R+3+5 R+5+8 ~ ~ |
stringsVel       : | 6 . . . ' 6 5 . . ' 6 . . . ' 6 5 . . |
```
The Scotch snap in the section: a short third chord on beats 2 and 4 (steps 5 and 13), then a long root-fifth-octave on the next 16th (steps 6 and 14). Beats 1 and 3 are broad root-fifth-octave holds. The short chord carries the accent; the bow does not accent the long note, and the snap is short-long.

```pattern
style: strathspey
card: Celtic/Strings/strathspey
genre: Celtic
subgenre: strathspey
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
register: MIDI 40..84
strings[cluster] : | R+5+8 ~ ~ ~ ' R+3+5 R+5+8+9 ~ ~ ' R+5+8 ~ ~ ~ ' R+3+5 R+3+5+9 ~ ~ |
stringsVel       : | 6 . . . ' 6 5 . . ' 6 . . . ' 6 5 . . |
```
Varies verseCell1 in 2 steps: the first snapped long note adds the ninth and the second snapped long note becomes a third-ninth cluster.

```pattern
style: strathspey
card: Celtic/Strings/strathspey
genre: Celtic
subgenre: strathspey
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
register: MIDI 40..84
strings[cluster] : | R+5+8 ~ ~ ~ ' R+3+5 R+5+8 ~ ~ ' R+5+8 R+3+5 R+5+8 ~ ' R+3+5 R+5+8 R+3+9 R+5+8 |
stringsVel       : | 6 . . . ' 6 5 . . ' 5 5 6 . ' 6 5 5 6 |
```
Beats 1 and 2 keep the snap pair; beats 3 and 4 turn around with a broken chord across steps 9 to 16 that keeps the short-long shape at the front of each beat and closes on a root-fifth-octave.

```pattern
style: march
card: Celtic/Strings/march
genre: Celtic
subgenre: march
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 88-108
register: MIDI 40..84
strings[cluster] : | R+5+8+9 ~ ~ R+3+5 ' R+5+8+9 ~ R+3+5 . |
stringsVel       : | 6 . . 5 ' 6 . 4 . |
```
A broad march bow: the four-note add9 cluster held for three 16ths on beat 1 (steps 1 to 3), a short third chord at step 4, the cluster on beat 2 (steps 5 to 6) and a short answer at step 7. The first beat is heavier; the second is a lift.

```pattern
style: march
card: Celtic/Strings/march
genre: Celtic
subgenre: march
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 88-108
register: MIDI 40..84
strings[cluster] : | R+5+8+9 ~ ~ R+3+9 ' R+5+8+9 ~ . R+5+8 |
stringsVel       : | 6 . . 5 ' 6 . . 5 |
```
Varies verseCell1 in 2 steps: the step-4 chord opens to a third-ninth voicing and step 7 moves to a root-fifth-octave on step 8.

```pattern
style: march
card: Celtic/Strings/march
genre: Celtic
subgenre: march
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 88-108
register: MIDI 40..84
strings[cluster] : | R+5+8+9 ~ ~ R+3+5 ' R+5+8+9 R+3+5 R+5+8 R+3+9 |
stringsVel       : | 6 . . 5 ' 5 5 6 6 |
```
Beat 1 keeps its cluster and step-4 chord; beat 2 turns around with four short bows that climb to the ninth and close on a root-fifth.

```pattern
style: reel
card: Celtic/Strings/reel
genre: Celtic
subgenre: reel
part: verse8
meter: 2/2
grouping: 8+8
grid: 16th
tempo: 96-120
progression: | D | D | G | D | D | G | A | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
strings[cluster] : | R+5+8+9 ~ ~ ~ ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ~ ~ ~ ~ | R+5+8+9 ~ ~ ~ ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ~ ~ ~ ~ | R+5+8+9 ~ ~ ~ ~ ~ ~ ~ ' R+5+8 ~ R+3+9 ~ R+5+8+9 ~ ~ ~ | R+5+8+9 ~ ~ ~ ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ~ ~ ~ ~ | R+5+8+9 ~ ~ ~ ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ~ ~ ~ ~ | R+3+5+9 ~ ~ ~ ~ ~ ~ ~ ' R+5+8+9 ~ ~ ~ ~ ~ ~ ~ | R+5+8+9 ~ ~ ~ ~ ~ ~ ~ ' R+5+8 . R+3+5 . R+5+8+9 . R+3+9 . |
stringsVel       : | 5 . . . . . . . ' 5 . . . . . . . | 5 . . . . . . . ' 5 . . . . . . . | 5 . . . . . . . ' 5 . . . . . . . | 5 . . . . . . . ' 5 . 5 . 6 . . . | 5 . . . . . . . ' 5 . . . . . . . | 5 . . . . . . . ' 5 . . . . . . . | 5 . . . . . . . ' 5 . . . . . . . | 5 . . . . . . . ' 6 . 6 . 7 . 7 . |
```
Tune A part over 8 bars: bars 1, 2, 5 and 6 hold the add9 bow; bar 3 changes the first bow to a plain cluster and the second to the add9 (2 steps); bar 4 closes the first 4-bar phrase with a short root-fifth-octave, a third-ninth chord and a final add9 in its last group (2 steps); bar 7 changes the first bow to a third-ninth cluster and returns the second bow to the add9 (2 steps); bar 8 ends the part with four short bows at steps 9, 11, 13 and 15.

```pattern
style: reel
card: Celtic/Strings/reel
genre: Celtic
subgenre: reel
part: chorus8
meter: 2/2
grouping: 8+8
grid: 16th
tempo: 96-120
progression: | G | D | G | A | D | G | A | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
strings[cluster] : | R+5+8+9 ~ ~ ~ R+3+5+8 ~ ~ ~ ' R+5+8+9 ~ ~ ~ R+3+5+8 ~ ~ ~ | R+5+8+9 ~ ~ ~ R+3+5+8 ~ ~ ~ ' R+5+8+9 ~ ~ ~ R+3+5+8 ~ ~ ~ | R+5+8+9 ~ ~ ~ R+3+5+9 ~ ~ ~ ' R+5+8+9 ~ ~ ~ R+5+8+9 ~ ~ ~ | R+5+8+9 ~ ~ ~ R+3+5+8 ~ ~ ~ ' R+5+8+9 ~ ~ ~ R+3+9 ~ R+5+8 ~ | R+5+8+9 ~ ~ ~ R+3+5+8 ~ ~ ~ ' R+5+8+9 ~ ~ ~ R+3+5+8 ~ ~ ~ | R+5+8+9 ~ ~ ~ R+3+5+8 ~ ~ ~ ' R+5+8+9 ~ ~ ~ R+3+5+8 ~ ~ ~ | R+3+5+8 ~ ~ ~ R+3+5+8 ~ ~ ~ ' R+3+5+9 ~ ~ ~ R+3+5+8 ~ ~ ~ | R+5+8+9 ~ ~ ~ R+3+5+8 ~ ~ ~ ' R+5+8 . R+3+5 . R+5+8+9 . R+3+5+8 . |
stringsVel       : | 7 . . . 6 . . . ' 7 . . . 6 . . . | 7 . . . 6 . . . ' 7 . . . 6 . . . | 7 . . . 7 . . . ' 7 . . . 6 . . . | 7 . . . 6 . . . ' 7 . . . 7 . 7 . | 7 . . . 6 . . . ' 7 . . . 6 . . . | 7 . . . 6 . . . ' 7 . . . 6 . . . | 7 . . . 6 . . . ' 7 . . . 6 . . . | 7 . . . 6 . . . ' 7 . 7 . 8 . 8 . |
```
Tune B part, 8 bars: bars 1, 2, 5 and 6 bow the chorus anchor on every half-note pulse, four bows per bar, which lifts over verse8 with a fuller voicing and higher velocities. Bar 3 opens the second and fourth bows to a third-ninth and add9 (2 steps); bar 4 replaces the last two bows with a short third-ninth and root-fifth-octave in its last group (4 steps); bar 7 changes the first bow to a plain cluster and the third bow to the ninth cluster (2 steps); bar 8 divides the second half into four short bows at steps 9, 11, 13 and 15, the biggest lift in the part.
