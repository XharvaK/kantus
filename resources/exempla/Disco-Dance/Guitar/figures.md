# Disco-Dance / Guitar: Pattern Figures

Structure-only guitar figures for all seven Disco-Dance styles. Degrees are chord-relative, the bracket gives the written voicing, and every lane has its own velocity lane. All seven styles are 4/4 on the straight 16th grid. Disco and French touch hold chords with ~; the chank, funk and Eurodance figures are short attacks with no sustain.

```pattern
style: disco
card: Disco-Dance/Guitar/disco
genre: Disco-Dance
subgenre: disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 55..84
guitar[triad]: | . . R+3+9 . ' . R+3+9 . . ' . . R+3+9 . ' . R+3+9 . . |
guitarVel    : | . . 7 . ' . 6 . . ' . . 7 . ' . 8 . . |
```
The disco chank: three-note root, third and ninth fragments on the 'and' of 1, the 'e' of 2, the 'and' of 3 and the 'e' of 4, each one short and left-hand muted so the chord reads as a scratch.

```pattern
style: disco
card: Disco-Dance/Guitar/disco
genre: Disco-Dance
subgenre: disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 55..84
guitar[triad]: | . . R+3+9 . ' . R+3+9 . R+3+9 ' . . R+3+9 . ' . R+3+5 . . |
guitarVel    : | . . 7 . ' . 6 . 5 ' . . 7 . ' . 8 . . |
```
Varies the chank in two steps: a muted double on the 'a' of 2 and a root, third and fifth fragment on the 'e' of 4, where the phrase hands over to the horns.

```pattern
style: disco
card: Disco-Dance/Guitar/disco
genre: Disco-Dance
subgenre: disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 55..84
guitar[triad]: | . . R+3+9 . ' . R+3+9 . . ' R+3+9 . R+3+9 . ' . R+3+9 R+3+9 . |
guitarVel    : | . . 7 . ' . 6 . . ' 7 . 7 . ' . 8 7 . |
```
Keeps the chank through beat 2, then doubles the chops in beats 3 and 4 and ends on a two-stroke push on the 'e' and 'and' of 4.

```pattern
style: disco
card: Disco-Dance/Guitar/disco
genre: Disco-Dance
subgenre: disco
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Am7 | Dm9 | Am7 | Dm9 | Fmaj7 | G7 | Am7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..84
guitar[triad]: | . . R+3+9 . ' . R+3+9 . . ' . . R+3+9 . ' . R+3+9 . . | . . R+3+9 . ' . R+3+9 . . ' . . R+3+9 . ' . R+3+9 . . | . . R+3+9 . ' . R+3+9 . R+3+9 ' . . R+3+b7 . ' . R+3+9 . . | . . R+3+9 . ' . R+3+9 . . ' . . R+3+9 . ' . R+3+9 R+3+9 . | . . R+3+9 . ' . R+3+9 . . ' . . R+3+9 . ' . R+3+9 . . | . . R+3+9 . ' . R+3+9 . . ' . . R+3+9 . ' . R+3+9 . . | . . R+3+9 . ' . R+3+9 . . ' . . R+3+9 . ' R+3+b7 . R+3+9 . | . . R+3+9 . ' . R+3+9 . . ' R+3+b7 . R+3+9 . ' R+3+9 . R+3+b7 R+3+9 |
guitarVel    : | . . 7 . ' . 6 . . ' . . 7 . ' . 8 . . | . . 7 . ' . 6 . . ' . . 7 . ' . 8 . . | . . 7 . ' . 6 . 5 ' . . 7 . ' . 8 . . | . . 7 . ' . 6 . . ' . . 7 . ' . 8 7 . | . . 7 . ' . 6 . . ' . . 7 . ' . 8 . . | . . 7 . ' . 6 . . ' . . 7 . ' . 8 . . | . . 7 . ' . 6 . . ' . . 7 . ' 7 . 8 . | . . 7 . ' . 6 . . ' 7 . 8 . ' 9 . 8 9 |
```
Bars 1, 2, 5 and 6 hold the chank; bar 3 adds a double on the 'a' of 2 and opens the 'and' of 3 chop to root, third and flat seventh; bar 4 adds a second chop on the 'and' of 4; bar 7 moves the 'e' of 4 chop back to beat 4 with the flat seventh and adds a ninth chop on the 'and' of 4; bar 8 answers across beats 3 and 4 with the flat seventh over the E7.

```pattern
style: disco
card: Disco-Dance/Guitar/disco
genre: Disco-Dance
subgenre: disco
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Am7 | Fmaj7 | Cmaj7 | G7 | Am7 | Fmaj7 | Dm7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..84
guitar[triad]: | . R+3+9 R+3+9 . ' . R+3+9 . . ' . R+3+9 R+3+9 . ' . R+3+9 . . | . R+3+9 R+3+9 . ' . R+3+9 . . ' . R+3+9 R+3+9 . ' . R+3+9 . . | . R+3+9 R+3+9 . ' . R+3+7 . . ' . R+3+7 R+3+9 . ' . R+3+9 . . | . R+3+9 R+3+9 . ' . R+3+9 . . ' . R+3+9 R+3+9 . ' R+3+b7 . R+3+b7 . | . R+3+9 R+3+9 . ' . R+3+9 . . ' . R+3+9 R+3+9 . ' . R+3+9 . . | . R+3+9 R+3+9 . ' . R+3+9 . . ' . R+3+9 R+3+9 . ' . R+3+9 . . | . R+3+9 R+3+9 . ' . R+3+b7 . . ' . R+3+9 R+3+9 . ' . R+3+9 . R+3+9 | . R+3+9 R+3+9 . ' . R+3+b7 . . ' R+3+b7 R+3+9 R+3+9 . ' R+3+9 R+3+b7 R+3+9 R+3+9 |
guitarVel    : | . 6 8 . ' . 7 . . ' . 6 8 . ' . 9 . . | . 6 8 . ' . 7 . . ' . 6 8 . ' . 9 . . | . 6 8 . ' . 6 . . ' . 7 8 . ' . 9 . . | . 6 8 . ' . 7 . . ' . 6 8 . ' 8 . 8 . | . 6 8 . ' . 7 . . ' . 6 8 . ' . 9 . . | . 6 8 . ' . 7 . . ' . 6 8 . ' . 9 . . | . 6 8 . ' . 7 . . ' . 6 8 . ' . 9 . 7 | . 6 8 . ' . 7 . . ' 7 6 8 . ' 9 8 9 8 |
```
Chorus8 lifts over verse8 with a denser chank on every beat and higher velocities; bar 3 moves two chops to the major seventh over Cmaj7; bar 4 fills the last beat with a flat seventh push on G7; bar 7 opens the 'e' of 2 to the flat seventh and adds a chop on the 'a' of 4 over Dm7; bar 8 runs the chank through the last two groups and lands on the E7 flat seventh.

```pattern
style: philly-disco
card: Disco-Dance/Guitar/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
register: MIDI 52..80
guitar[mono]: | R . 3 . ' 5 . 9 . ' 5 . 3 . ' 5 . 9 . |
guitarVel   : | 6 . 5 . ' 5 . 6 . ' 5 . 5 . ' 5 . 6 . |
```
A clean eighth-note broken chord that doubles the Rhodes in the upper middle register: root, third, fifth and ninth, with the ninth touched on the top of each half bar.

```pattern
style: philly-disco
card: Disco-Dance/Guitar/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
register: MIDI 52..80
guitar[mono]: | R . 3 . ' 5 . 9 . ' 5 . 3 . ' 3 . 8 . |
guitarVel   : | 6 . 5 . ' 5 . 6 . ' 5 . 5 . ' 4 . 7 . |
```
Varies the broken chord in two steps: the last bar of the figure falls from the fifth to the third on the 'e' of 4 and closes on the octave instead of the ninth.

```pattern
style: philly-disco
card: Disco-Dance/Guitar/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
register: MIDI 52..80
guitar[mono]: | R . 3 . ' 5 . 9 . ' 3 . 5 . ' 8 . A . |
guitarVel   : | 6 . 5 . ' 5 . 6 . ' 5 . 6 . ' 7 . 8 . |
```
Keeps the broken chord through beat 2, then climbs third, fifth, octave and a chromatic approach in the last two beats, handing the phrase to the strings.

```pattern
style: hi-nrg
card: Disco-Dance/Guitar/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
register: MIDI 52..84
guitar[open5]: | R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . |
guitarVel    : | 8 . 8 . ' 8 . 8 . ' 8 . 8 . ' 8 . 8 . |
```
Straight eighth-note downstrokes on a two-note root and fifth, machine even and hard, doubling the synth bass pulse an octave above the bass guitar.

```pattern
style: hi-nrg
card: Disco-Dance/Guitar/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
register: MIDI 52..84
guitar[open5]: | R+5 . R+5 . ' R+5 . R+5 R+5 ' R+5 . R+5 . ' R+5 . x . |
guitarVel    : | 8 . 8 . ' 8 . 8 7 ' 8 . 8 . ' 8 . 7 . |
```
Varies the downstroke pattern in two steps: a muted eighth on the 'a' of 2 and a dead scratch on the 'and' of 4, the only looseness in the part.

```pattern
style: hi-nrg
card: Disco-Dance/Guitar/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
register: MIDI 52..84
guitar[open5]: | R+5 . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . ' R+5 R+5 R+5 . |
guitarVel    : | 8 . 8 . ' 8 . 8 . ' 7 . 7 . ' 8 9 8 . |
```
Holds the machine eighths through beat 2, then pushes three chords on beat 4 into the chorus with the last one left to ring.

```pattern
style: italo-disco
card: Disco-Dance/Guitar/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 55..86
guitar[mono]: | R 3 5 8 ' 5 3 R 3 ' 5 8 5 3 ' R 3 5 8 |
guitarVel   : | 6 5 6 7 ' 6 5 6 5 ' 6 7 6 5 ' 6 5 6 7 |
```
A continuous 16th arpeggio up to the octave and back, thin and bright, doubling the synth arpeggio an octave below so the machine line sounds doubled rather than solo.

```pattern
style: italo-disco
card: Disco-Dance/Guitar/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 55..86
guitar[mono]: | R 3 5 8 ' 5 3 R 5 ' 5 8 5 3 ' R 3 5 5 |
guitarVel   : | 6 5 6 7 ' 6 5 6 6 ' 6 7 6 5 ' 6 5 6 6 |
```
Varies the arpeggio in two steps: the top note of the second group moves up to the fifth and the last octave falls back to the fifth, so the line turns over before the bar ends.

```pattern
style: italo-disco
card: Disco-Dance/Guitar/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 55..86
guitar[mono]: | R 3 5 8 ' 5 3 R 3 ' 3 5 8 5 ' 5 8 A 8 |
guitarVel   : | 6 5 6 7 ' 6 5 6 5 ' 6 7 8 7 ' 7 8 8 7 |
```
Keeps the arpeggio through beat 2, then runs 16ths up the chord in beats 3 and 4 with a chromatic approach on the 'and' of 4.

```pattern
style: eurodance
card: Disco-Dance/Guitar/eurodance
genre: Disco-Dance
subgenre: eurodance
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
register: MIDI 50..82
guitar[open5]: | . . R+5 . ' . . R+5 . ' . . R+5 . ' . . R+5 . |
guitarVel    : | . . 8 . ' . . 8 . ' . . 8 . ' . . 9 . |
```
Short root-and-fifth stabs on every offbeat 8th, doubling the piano and the bass pump; the guitar adds weight to the offbeat without taking the step away from the keys.

```pattern
style: eurodance
card: Disco-Dance/Guitar/eurodance
genre: Disco-Dance
subgenre: eurodance
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
register: MIDI 50..82
guitar[open5]: | . . R+5 . ' . . R+5 R+5 ' . . R+5 . ' . . R+5 R+5 |
guitarVel    : | . . 8 . ' . . 8 7 ' . . 8 . ' . . 9 7 |
```
Varies the offbeat stabs in two steps: a softer double on the 'a' of 2 and another on the 'a' of 4, pushing into the pre-chorus.

```pattern
style: eurodance
card: Disco-Dance/Guitar/eurodance
genre: Disco-Dance
subgenre: eurodance
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
register: MIDI 50..82
guitar[open5]: | . . R+5 . ' . . R+5 . ' R+5 . R+5 . ' R+5 . R+5 . |
guitarVel    : | . . 8 . ' . . 8 . ' 8 . 8 . ' 8 . 9 . |
```
Holds the offbeat stabs through beat 2, then moves to eighth-note pushes in beats 3 and 4 and accents the last offbeat into the chorus.

```pattern
style: nu-disco
card: Disco-Dance/Guitar/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 48..82
guitar[shell]: | . R+3+b7 . x ' . R+3+b7 x . ' . R+3+b7 . x ' . R+3+b7 . x |
guitarVel    : | . 7 . 3 ' . 6 3 . ' . 7 . 3 ' . 7 . 3 |
```
A played funk chank: shell fragments on the 'e' of each beat with dead scratches between them, and a hole on the downbeat where the bass lands.

```pattern
style: nu-disco
card: Disco-Dance/Guitar/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 48..82
guitar[shell]: | . R+3+b7 . x ' . R+3+b7 x . ' . R+3+9 . x ' . R+3+9 . x |
guitarVel    : | . 7 . 3 ' . 6 3 . ' . 8 . 3 ' . 8 . 3 |
```
Varies the chank in two steps: the 'e' of 3 and the 'e' of 4 fragments open from the flat seventh to the ninth, brightening the second half of the bar.

```pattern
style: nu-disco
card: Disco-Dance/Guitar/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 48..82
guitar[shell]: | . R+3+b7 . x ' . R+3+b7 x . ' R+3+b7 . R+3+9 . ' R+3+b7 . R+3+9 x |
guitarVel    : | . 7 . 3 ' . 6 3 . ' 7 . 8 . ' 7 . 7 3 |
```
Keeps the chank through beat 2, then doubles the chord hits in beats 3 and 4 with the ninth and ends on a dead scratch that cuts into the next section.

```pattern
style: french-touch
card: Disco-Dance/Guitar/french-touch
genre: Disco-Dance
subgenre: french-touch
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 52..82
guitar[triad]: | . . R+3+9 ~ ' ~ ~ ~ ~ ' . . R+3+9 ~ ' ~ ~ ~ ~ |
guitarVel    : | . . 6 . ' . . . . ' . . 6 . ' . . . . |
```
The filtered guitar loop: two three-note chords per bar, struck on the offbeat and held so the filter tail is part of the groove, with the downbeats left open.

```pattern
style: french-touch
card: Disco-Dance/Guitar/french-touch
genre: Disco-Dance
subgenre: french-touch
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 52..82
guitar[triad]: | . . R+3+9 ~ ' ~ ~ ~ ~ ' . . . R+5+9 ' ~ ~ ~ ~ |
guitarVel    : | . . 6 . ' . . . . ' . . . 6 ' . . . . |
```
Varies the loop in two steps: the second chord moves from the 'and' of 3 to the 'a' of 3 and opens from root, third and ninth to root, fifth and ninth, so the tail lands later.

```pattern
style: french-touch
card: Disco-Dance/Guitar/french-touch
genre: Disco-Dance
subgenre: french-touch
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 52..82
guitar[triad]: | . . R+3+9 ~ ' ~ ~ ~ ~ ' R+3+9 ~ ~ ~ ' ~ ~ ~ ~ |
guitarVel    : | . . 6 . ' . . . . ' 6 . . . ' . . . . |
```
Holds the first chord through beats 1 and 2, then moves the second chord to beat 3 and lets it ring across beat 4 into the filter opening.
