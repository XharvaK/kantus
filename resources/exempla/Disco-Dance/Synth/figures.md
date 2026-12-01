# Disco-Dance / Synth: Pattern Figures

Structure-only idiomatic synth figures for all seven Disco-Dance styles. Real timing and velocity feel come from recorded performances where available (see `_datasets/` and `sources.md`); these blocks carry rhythm, voicing and register only.

## 1. disco

```pattern
style: disco
card: Disco-Dance/Synth/disco
genre: Disco-Dance
subgenre: disco
part: verseCell1
same_as: African/Synth/mbalax
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 48..88
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel     : | 6 . . . ' . . . . ' 6 . . . ' . . . . |```
The disco string machine: a sustained three-note pad on beats 1 and 3, held across the bar with a slow attack. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: disco
card: Disco-Dance/Synth/disco
genre: Disco-Dance
subgenre: disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 48..88
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' ~ ~ R+3+5 ~ |
synthVel     : | 6 . . . ' . . . . ' 6 . . . ' . . 6 . |
```
Varies verseCell1 in 2 steps: opens the second pad chord to a first inversion and adds a brass answer on the 'and' of 4.

```pattern
style: disco
card: Disco-Dance/Synth/disco
genre: Disco-Dance
subgenre: disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 48..88
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' 3+5+8 ~ R+3+5 ~ |
synthVel     : | 6 . . . ' . . . . ' 6 . . . ' 7 . 6 . |
```
Keeps the pad in beats 1 and 2, then answers with two brass stabs in the last 2 beats, the first an inversion, the second the root position.

```pattern
style: disco
card: Disco-Dance/Synth/disco
genre: Disco-Dance
subgenre: disco
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Am7 | Dm9 | Am7 | Dm9 | Fmaj7 | G7 | Am7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..88
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' ~ ~ R+3+5 ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ 3+5+8 ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ 3+5+8 ' 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ 3+5+8 ' 3+5+9 ~ 3+5+8 ~ ' R+3+5 ~ 3+5+9 ~ |
synthVel     : | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' . . 6 . | 6 . . . ' . . . . ' 6 . . . ' . . 6 . | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . 6 ' 6 . . . ' . . . . | 6 . . . ' . . . 6 ' 7 . 7 . ' 7 . 8 . |```
Bars 1, 2, 5 and 6 hold the string pad; bar 3 opens the second chord to a first inversion and adds a brass answer on the 'and' of 4 (2 steps); bar 4 adds one brass stab in its last beat (1 step); bar 7 adds a stab on the 'a' of 2 and opens the beat-3 chord (2 steps); bar 8 fills the last two beats with brass stabs and a pad chord.

```pattern
style: disco
card: Disco-Dance/Synth/disco
genre: Disco-Dance
subgenre: disco
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Am7 | Fmaj7 | Cmaj7 | G7 | Am7 | Fmaj7 | Dm7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..90
synth[triad] : | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ 3+5+8 | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ 3+5+9 ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 3+5+8 ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' 3+5+8 ~ 3+5+9 ~ ' 3+5+8 ~ 3+5+9 ~ |
synthVel     : | 7 . . . ' 7 . . . ' 7 . . . ' 7 . . . | 7 . . . ' 7 . . . ' 7 . . . ' 7 . . . | 7 . . . ' 7 . . . ' 7 . . . ' 7 . . 8 | 7 . . . ' 7 . . . ' 7 . . . ' 7 . 8 . | 7 . . . ' 7 . . . ' 7 . . . ' 7 . . . | 7 . . . ' 7 . . . ' 7 . . . ' 7 . . . | 7 . . . ' 7 . . . ' 7 7 . . ' 7 . . . | 7 . . . ' 7 . . . ' 8 . 8 . ' 8 . 9 . |```
Chorus8 lifts over verse8 with a pad chord on every beat and higher velocity; bar 3 adds a brass stab on the 'a' of 4 (1 step), bar 4 opens the last chord to an add9 (1 step), bar 7 adds a stab on the 'e' of 3 (1 step), and bar 8 alternates pad and brass chords across beats 3 and 4.

## 2. philly-disco

```pattern
style: philly-disco
card: Disco-Dance/Synth/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
register: MIDI 48..88
synth[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel       : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
The Philly string pad: a four-note voicing with the octave on top, sustained for half a bar and voiced smoothly.

```pattern
style: philly-disco
card: Disco-Dance/Synth/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
register: MIDI 48..88
synth[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ 3+5+8+9 ~ ' R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel       : | 5 . . . ' . . 5 . ' 5 . . . ' . . . . |
```
Varies verseCell1 in 2 steps: adds a ninth swell on the 'and' of 2 and opens the beat-3 chord to a ninth voicing.

```pattern
style: philly-disco
card: Disco-Dance/Synth/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
register: MIDI 48..88
synth[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ 3+5+8+9 ~ ' ~ ~ R+3+5+8 ~ |
synthVel       : | 5 . . . ' . . . . ' 5 . 5 . ' . . 5 . |
```
Holds the pad in beats 1 and 2, then swells through a ninth voicing and a final root chord in the last 2 beats.

## 3. hi-nrg

```pattern
style: hi-nrg
card: Disco-Dance/Synth/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
register: MIDI 48..92
synth[triad] : | R+3+5 . . . ' . . R+3+5 . ' R+3+5 . . . ' . . R+3+5 . |
synthVel     : | 8 . . . ' . . 8 . ' 8 . . . ' . . 8 . |
```
Hi-NRG synth brass: short triads on beat 1, the 'and' of 2, beat 3 and the 'and' of 4, doubling the piano stabs.

```pattern
style: hi-nrg
card: Disco-Dance/Synth/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
register: MIDI 48..92
synth[triad] : | R+3+5 . 3+5+8 . ' . . R+3+5 . ' R+3+5 . 3+5+8 . ' . . R+3+5 . |
synthVel     : | 8 . 7 . ' . . 8 . ' 8 . 7 . ' . . 8 . |
```
Varies verseCell1 in 2 steps: adds a 16th stab on the 'e' of 1 and on the 'a' of 3, the second in first inversion.

```pattern
style: hi-nrg
card: Disco-Dance/Synth/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
register: MIDI 48..92
synth[triad] : | R+3+5 . . . ' . . R+3+5 . ' R+3+5 . 3+5+8 . ' 3+5+9 . R+3+5 . |
synthVel     : | 8 . . . ' . . 8 . ' 8 . 7 . ' 8 . 8 . |
```
Holds the brass pattern in beats 1 and 2, then runs an inversion and an add9 through the last 2 beats into the chorus.

## 4. italo-disco

```pattern
style: italo-disco
card: Disco-Dance/Synth/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 48..96
synth[mono] : | R 3 5 8 ' 5 3 R 3 ' 5 8 5 3 ' R 3 5 8 |
synthVel    : | 7 6 6 7 ' 6 6 7 6 ' 6 7 6 6 ' 7 6 6 8 |
```
The Italo arpeggio: an unbroken 16th pattern through root, third, fifth and octave, rising and falling without a rest.

```pattern
style: italo-disco
card: Disco-Dance/Synth/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 48..96
synth[mono] : | R 3 5 8 ' 5 3 R 3 ' 5 5 5 3 ' R 3 5 A |
synthVel    : | 7 6 6 7 ' 6 6 7 6 ' 6 7 6 6 ' 7 6 6 8 |
```
Varies verseCell1 in 2 steps: repeats the fifth instead of the octave on beat 3 and turns the last note into a chromatic approach.

```pattern
style: italo-disco
card: Disco-Dance/Synth/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 48..96
synth[mono] : | R 3 5 8 ' 5 3 R 3 ' R 3 5 8 ' 3 5 8 A |
synthVel    : | 7 6 6 7 ' 6 6 7 6 ' 7 6 6 7 ' 7 7 8 8 |
```
Keeps the arpeggio rising and falling in beats 1 and 2, then runs straight up the chord in the last 2 beats with a chromatic approach.

## 5. eurodance

```pattern
style: eurodance
card: Disco-Dance/Synth/eurodance
genre: Disco-Dance
subgenre: eurodance
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
register: MIDI 55..92
degrees: key
synth[mono] : | R . 5 b3 ' . 4 . 5 ' 8 . 5 b3 ' . 4 5 . | R . 5 b3 ' . 4 . 5 ' 8 . 5 b3 ' . 4 b3 . |
synthVel    : | 9 . 7 7 ' . 7 . 8 ' 9 . 7 7 ' . 8 8 . | 9 . 7 7 ' . 7 . 8 ' 9 . 7 7 ' . 8 7 . |
```
The Eurodance synth hook is a melodic 16th-note riff in a minor key: root, b3, 4, 5 and octave in a syncopated pattern, with rests that leave room for the piano stabs. The b3 gives the minor colour; the hook states the chorus melody and answers the vocal in the verse.

```pattern
style: eurodance
card: Disco-Dance/Synth/eurodance
genre: Disco-Dance
subgenre: eurodance
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
register: MIDI 55..92
degrees: key
synth[mono] : | R . 5 4 ' . 4 . 5 ' 8 . 5 5 ' . 4 5 . | R . 5 b3 ' . 4 . 5 ' 8 . 5 b3 ' . 4 b3 . |
synthVel    : | 9 . 7 7 ' . 7 . 8 ' 9 . 7 7 ' . 8 8 . | 9 . 7 7 ' . 7 . 8 ' 9 . 7 7 ' . 8 7 . |
```
Varies verseCell1 in 2 steps: the b3 moves to 4 and 5 in the middle of the bar, the colour change the lead uses before the chorus.

```pattern
style: eurodance
card: Disco-Dance/Synth/eurodance
genre: Disco-Dance
subgenre: eurodance
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
register: MIDI 55..92
degrees: key
synth[mono] : | R . 5 . ' 8 . 5 . ' 5 . 6 . ' b7 . 8 A |
synthVel    : | 8 . 7 . ' 9 . 7 . ' 7 . 7 . ' 8 . 9 8 |
```
Keeps the hook in beats 1 and 2, then climbs 5-6-b7-8-A in the last 2 beats into the chorus.

## 6. nu-disco

```pattern
style: nu-disco
card: Disco-Dance/Synth/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 48..92
synth[mono] : | R . . 5 ' . . 8 . ' . 3 . . ' 5 . . . |
synthVel    : | 7 . . 6 ' . . 7 . ' . 6 . . ' 6 . . . |
```
The nu-disco cosmic arp: a sparse eighth-note figure with rests, left to a delay to fill the gaps.

```pattern
style: nu-disco
card: Disco-Dance/Synth/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 48..92
synth[mono] : | R . . 5 ' 8 . 8 . ' . 3 . . ' 5 . 3 . |
synthVel    : | 7 . . 6 ' 7 . 7 . ' . 6 . . ' 6 . 6 . |
```
Varies verseCell1 in 2 steps: adds the octave on beat 2 and the third on the 'a' of 4.

```pattern
style: nu-disco
card: Disco-Dance/Synth/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 48..92
synth[mono] : | R . . 5 ' . . 8 . ' 5 . 8 . ' 3 . 5 A |
synthVel    : | 7 . . 6 ' . . 7 . ' 6 . 7 . ' 6 . 7 8 |
```
Keeps the sparse arp in beats 1 and 2, then runs a delayed eighth-note figure up to the octave in the last 2 beats.

## 7. french-touch

```pattern
style: french-touch
card: Disco-Dance/Synth/french-touch
genre: Disco-Dance
subgenre: french-touch
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 48..88
synth[cluster] : | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel       : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
The French touch filter pad: a four-note chord on the downbeat and on beat 3, held while the filter opens across the section.

```pattern
style: french-touch
card: Disco-Dance/Synth/french-touch
genre: Disco-Dance
subgenre: french-touch
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 48..88
synth[cluster] : | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ 3+b7+9 ~ ' ~ ~ R+3+5+8 ~ |
synthVel       : | 5 . . . ' . . . . ' 5 . 5 . ' . . 5 . |
```
Varies verseCell1 in 2 steps: adds a seventh chord on the 'a' of 3 and an octave chord on the 'and' of 4.

```pattern
style: french-touch
card: Disco-Dance/Synth/french-touch
genre: Disco-Dance
subgenre: french-touch
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 48..88
synth[cluster] : | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' ~ ~ R+3+5+9 ~ |
synthVel       : | 5 . . . ' . . . . ' 5 . . . ' . . 5 . |
```
Holds the pad in beats 1 and 2, then swells once more on the 'and' of 4 and lets the release carry into the next section.
