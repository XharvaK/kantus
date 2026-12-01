# Disco-Dance / Horns: Pattern Figures

Structure-only horn-section figures for all seven Disco-Dance styles. Degrees are chord-relative, the bracket gives the written section voicing, and each lane carries a velocity lane. Disco and Philadelphia write for a live trumpet, tenor and trombone section; hi-NRG, Italo and Eurodance write for a synth brass patch; nu-disco is a live four-piece; French touch is a sampled stab.

```pattern
style: disco
card: Disco-Dance/Horns/disco
genre: Disco-Dance
subgenre: disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 48..79
horns[triad]: | . . . . ' . . . . ' R+3+5 . . R+3+5 ' . . R+3+5 . |
hornsVel    : | . . . . ' . . . . ' 8 . . 7 ' . . 8 . |
```
A three-part answer in the second half of the bar: a stab on beat 3, a stab on the 'a' of 3 and a closing stab on the 'and' of 4, all short and tight with the section breathing together.

```pattern
style: disco
card: Disco-Dance/Horns/disco
genre: Disco-Dance
subgenre: disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 48..79
horns[triad]: | . . . . ' . . . . ' R+3+5 . . R+3+5 ' . R+3+5 . . |
hornsVel    : | . . . . ' . . . . ' 8 . . 7 ' . 8 . . |
```
Varies the answer in two steps: the closing stab moves from the 'and' of 4 to the 'e' of 4, so the phrase stops early and leaves the last 16th to the guitar.

```pattern
style: disco
card: Disco-Dance/Horns/disco
genre: Disco-Dance
subgenre: disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 48..79
horns[triad]: | . . . . ' . . . . ' R+3+5 . R+3+5 . ' R+3+5 R+3+5 . . |
hornsVel    : | . . . . ' . . . . ' 7 . 8 . ' 8 9 . . |
```
Rests through beats 1 and 2, then plays four rising stabs across beats 3 and 4, with the top note accented on the second stroke of beat 4.

```pattern
style: disco
card: Disco-Dance/Horns/disco
genre: Disco-Dance
subgenre: disco
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Am7 | Dm9 | Am7 | Dm9 | Fmaj7 | G7 | Am7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..79
horns[triad]: | . . . . ' . . . . ' R+3+5 . . R+3+5 ' . . R+3+5 . | . . . . ' . . . . ' R+3+5 . . R+3+5 ' . . R+3+5 . | . . . . ' . . . . ' R+3+b7 . . R+3+5 ' . . R+3+5 . | . . . . ' . . . . ' R+3+5 . . R+3+5 ' R+3+5 . R+3+9 . | . . . . ' . . . . ' R+3+5 . . R+3+5 ' . . R+3+5 . | . . . . ' . . . . ' R+3+5 . . R+3+5 ' . . R+3+5 . | . . . . ' . . . . ' R+3+b7 . . R+3+5 ' . . R+3+b7 . | . . . . ' . . . . ' R+3+b7 R+3+5 R+3+b7 . ' R+3+5 R+3+5 R+3+b7 R+3+5 |
hornsVel    : | . . . . ' . . . . ' 8 . . 7 ' . . 8 . | . . . . ' . . . . ' 8 . . 7 ' . . 8 . | . . . . ' . . . . ' 8 . . 7 ' . . 8 . | . . . . ' . . . . ' 8 . . 7 ' 8 . 8 . | . . . . ' . . . . ' 8 . . 7 ' . . 8 . | . . . . ' . . . . ' 8 . . 7 ' . . 8 . | . . . . ' . . . . ' 8 . . 7 ' . . 8 . | . . . . ' . . . . ' 8 7 8 . ' 9 9 9 9 |
```
Bars 1, 2, 5 and 6 hold the three-stab answer; bar 3 opens the beat-3 stab to a flat seventh over Am7; bar 4 fills the last group with a root, third and fifth stab on beat 4 and a ninth chord on the 'and' of 4 over Dm9; bar 7 moves the flat seventh to the first and last stabs; bar 8 answers across the last two groups over E7 with a full dominant seventh.

```pattern
style: disco
card: Disco-Dance/Horns/disco
genre: Disco-Dance
subgenre: disco
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Am7 | Fmaj7 | Cmaj7 | G7 | Am7 | Fmaj7 | Dm7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..79
horns[triad]: | . . . . ' . . . . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . | . . . . ' . . . . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . | . . . . ' . . . . ' R+3+7 . R+3+5 . ' R+3+7 . R+3+5 . | . . . . ' . . . . ' R+3+5 . R+3+5 . ' R+3+b7 . R+3+5 R+3+b7 | . . . . ' . . . . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . | . . . . ' . . . . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . | . . . . ' . . . . ' R+3+b7 . R+3+5 . ' R+3+5 . R+3+b7 . | . . . . ' . . . . ' R+3+b7 R+3+5 R+3+b7 . ' R+3+5 R+3+b7 R+3+5 R+3+b7 |
hornsVel    : | . . . . ' . . . . ' 9 . 8 . ' 8 . 9 . | . . . . ' . . . . ' 9 . 8 . ' 8 . 9 . | . . . . ' . . . . ' 8 . 8 . ' 9 . 8 . | . . . . ' . . . . ' 8 . 8 . ' 9 . 8 9 | . . . . ' . . . . ' 9 . 8 . ' 8 . 9 . | . . . . ' . . . . ' 9 . 8 . ' 8 . 9 . | . . . . ' . . . . ' 8 . 8 . ' 9 . 8 . | . . . . ' . . . . ' 8 7 8 . ' 9 9 9 9 |
```
Chorus8 lifts over verse8 with four stabs instead of three and higher velocities; bar 3 moves two stabs to the major seventh over Cmaj7; bar 4 moves the beat-4 stab to the flat seventh and adds a final flat seventh on the 'a' of 4 over G7; bar 7 opens the beat-3 stab to the flat seventh over Dm7; bar 8 answers across the last two groups over E7.

```pattern
style: philly-disco
card: Disco-Dance/Horns/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
register: MIDI 48..79
horns[cluster]: | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' 9+5+3+R ~ ~ ~ ' ~ ~ ~ ~ |
hornsVel      : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
A four-part written chord held for half a bar and re-voiced in an inversion for the second half, with a soft attack and no stab, so the horns sing under the vocal rather than punctuate it.

```pattern
style: philly-disco
card: Disco-Dance/Horns/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
register: MIDI 48..79
horns[cluster]: | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ 9+5+3+R ~ ' ~ ~ ~ ~ |
hornsVel      : | 6 . . . ' . . . . ' . . 5 . ' . . . . |
```
Varies the chorale in two steps: the second chord arrives on the 'and' of 3 instead of beat 3, so the two halves overlap for one beat before the bar line.

```pattern
style: philly-disco
card: Disco-Dance/Horns/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
register: MIDI 48..79
horns[cluster]: | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+9+R ~ ~ ~ ' 5+9+R+3 ~ ~ ~ |
hornsVel      : | 6 . . . ' . . . . ' 6 . . . ' 7 . . . |
```
Holds the written chord through beats 1 and 2, then rises through two inversions in beats 3 and 4, the second one louder, to hand the phrase to the strings.

```pattern
style: hi-nrg
card: Disco-Dance/Horns/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
register: MIDI 50..80
horns[triad]: | R+3+5 . . . ' . R+3+5 . . ' R+3+5 . . . ' . R+3+5 . . |
hornsVel    : | 8 . . . ' . 8 . . ' 8 . . . ' . 8 . . |
```
Synth brass stabs on beat 1, the 'and' of 2, beat 3 and the 'and' of 4, each one short and hard, doubling the piano rhythm and answering the vocal.

```pattern
style: hi-nrg
card: Disco-Dance/Horns/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
register: MIDI 50..80
horns[triad]: | R+3+5 R+3+5 . . ' . R+3+5 . . ' R+3+5 . . . ' . R+3+5 R+3+5 . |
hornsVel    : | 8 7 . . ' . 8 . . ' 8 . . . ' . 8 7 . |
```
Varies the stab pattern in two steps: a softer double on the 'e' of 1 and another on the 'a' of 4, pushing into the pre-chorus.

```pattern
style: hi-nrg
card: Disco-Dance/Horns/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
register: MIDI 50..80
horns[triad]: | R+3+5 . . . ' . R+3+5 . . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . |
hornsVel    : | 8 . . . ' . 8 . . ' 8 . 8 . ' 8 . 9 . |
```
Keeps the stabs through beat 2, then moves to eighth-note pushes in beats 3 and 4 and accents the last stab into the chorus.

```pattern
style: italo-disco
card: Disco-Dance/Horns/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 50..82
horns[triad]: | R+3+5 ~ ~ ~ ' . . . . ' R+3+5 ~ ~ ~ ' . . R+3+5 . |
hornsVel    : | 7 . . . ' . . . . ' 7 . . . ' . . 7 . |
```
A synth brass fanfare: a quarter-note chord on beat 1, the same on beat 3, and a short answer on the 'and' of 4, all held for a quarter note rather than stabbed.

```pattern
style: italo-disco
card: Disco-Dance/Horns/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 50..82
horns[triad]: | R+3+5 ~ ~ ~ ' . . . R+3+8 ' R+3+5 ~ ~ ~ ' . . R+3+8 . |
hornsVel    : | 7 . . . ' . . . 6 ' 7 . . . ' . . 7 . |
```
Varies the fanfare in two steps: an octave answer on the 'a' of 2 and the closing stab raised to the octave, so the phrase opens upward before the chorus.

```pattern
style: italo-disco
card: Disco-Dance/Horns/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 50..82
horns[triad]: | R+3+5 ~ ~ ~ ' . . . . ' R+3+5 ~ ~ ~ ' R+3+5 ~ R+3+8 . |
hornsVel    : | 7 . . . ' . . . . ' 7 . . . ' 8 . 8 . |
```
Holds the fanfare through beat 2, then plays long chords on beat 3, beat 4 and the 'and' of 4, the last one an octave up, ringing into the chorus.

```pattern
style: eurodance
card: Disco-Dance/Horns/eurodance
genre: Disco-Dance
subgenre: eurodance
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
register: MIDI 50..82
horns[cluster]: | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 R+3+5 |
hornsVel      : | . . 8 . ' . . 8 . ' . . 8 . ' . . 9 7 |
```
Short synth brass stabs on every offbeat 8th with a softer double on the 'a' of 4, doubling the piano and the offbeat bass pump; the last offbeat of the bar is the strongest.

```pattern
style: eurodance
card: Disco-Dance/Horns/eurodance
genre: Disco-Dance
subgenre: eurodance
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
register: MIDI 50..82
horns[cluster]: | . . R+3+5 R+3+5 ' . . R+3+5 . ' . . R+3+5+9 . ' . . R+3+5 R+3+5 |
hornsVel      : | . . 8 7 ' . . 8 . ' . . 8 . ' . . 9 7 |
```
Varies the stabs in two steps: a softer double on the 'a' of 1 and a ninth chord on the beat-3 offbeat, adding weight before the chorus.

```pattern
style: eurodance
card: Disco-Dance/Horns/eurodance
genre: Disco-Dance
subgenre: eurodance
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
register: MIDI 50..82
horns[triad]: | . . R+3+5 . ' . . R+3+5 . ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 . |
hornsVel    : | . . 8 . ' . . 8 . ' 8 . 8 . ' 8 . 9 . |
```
Holds the offbeat stabs through beat 2, then moves to eighth-note pushes in beats 3 and 4, with the last offbeat accented into the chorus.

```pattern
style: nu-disco
card: Disco-Dance/Horns/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 48..78
horns[cluster]: | . R+3+b7 . . ' . . R+3+9 . ' . R+3+b7 . . ' . . R+3+9 . |
hornsVel      : | . 7 . . ' . . 7 . ' . 7 . . ' . . 7 . |
```
A live four-piece funk answer: a shell stab on the 'e' of 1, a ninth chord on the 'and' of 2, another shell on the 'e' of 3 and a ninth on the 'and' of 4, with holes where the vocal sits.

```pattern
style: nu-disco
card: Disco-Dance/Horns/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 48..78
horns[cluster]: | . R+3+9 . . ' . . R+3+9 . ' . R+3+b7 . . ' . . R+3+b7 . |
hornsVel      : | . 8 . . ' . . 7 . ' . 7 . . ' . . 7 . |
```
Varies the answer in two steps: the first and last stabs open from the flat seventh to the ninth, so the phrase brightens at both ends.

```pattern
style: nu-disco
card: Disco-Dance/Horns/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 48..78
horns[cluster]: | . R+3+b7 . . ' . . R+3+9 . ' R+3+b7 . R+3+9 . ' R+3+9 . R+3+b7 . |
hornsVel      : | . 7 . . ' . . 7 . ' 7 . 8 . ' 8 . 7 . |
```
Keeps the first two beats, then doubles the stabs in beats 3 and 4 with the ninth on top and ends on a shell that rings into the new section.

```pattern
style: french-touch
card: Disco-Dance/Horns/french-touch
genre: Disco-Dance
subgenre: french-touch
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 48..78
horns[cluster]: | . . R+3+5+9 ~ ' ~ ~ ~ ~ ' . . R+3+5+9 ~ ' ~ ~ ~ ~ |
hornsVel      : | . . 6 . ' . . . . ' . . 6 . ' . . . . |
```
A sampled horn stab loop: two four-note chords per bar, struck on the 'and' of 1 and the 'and' of 3 and left to ring under the filter, with the downbeats empty.

```pattern
style: french-touch
card: Disco-Dance/Horns/french-touch
genre: Disco-Dance
subgenre: french-touch
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 48..78
horns[cluster]: | . . R+3+5+9 ~ ' ~ ~ ~ ~ ' . . . R+3+5+9 ' ~ ~ ~ ~ |
hornsVel      : | . . 6 . ' . . . . ' . . . 6 ' . . . . |
```
Varies the loop in two steps: the second stab moves from the 'and' of 3 to the 'a' of 3, so the tail lands later and the filter opens on the new position.

```pattern
style: french-touch
card: Disco-Dance/Horns/french-touch
genre: Disco-Dance
subgenre: french-touch
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 48..78
horns[cluster]: | . . R+3+5+9 ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
hornsVel      : | . . 6 . ' . . . . ' 6 . . . ' . . . . |
```
Holds the first stab through beats 1 and 2, then moves the second stab to beat 3 and lets it ring across beat 4 into the filter opening.
