# Disco-Dance / Keys: Pattern Figures

Structure-only idiomatic keyboard figures for all seven Disco-Dance styles. Real timing and velocity feel come from recorded performances where available (see `_datasets/` and `sources.md`); these blocks carry voicing, rhythm and register only.

## 1. disco (Kantus id: `rhythmicChords`)

```pattern
style: rhythmicChords
card: Disco-Dance/Keys/disco
genre: Disco-Dance
subgenre: disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 40..84
keysLH[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]   : | . . 3+5+8 . ' . . 3+5+8 . ' . . 3+5+8 . ' . . 3+5+8 . |
keysRHVel       : | . . 7 . ' . . 7 . ' . . 7 . ' . . 7 . |
```
The disco split: the left hand holds an octave-doubled string chord on beats 1 and 3 while the right hand plays piano and electric piano stabs on every offbeat.

```pattern
style: rhythmicChords
card: Disco-Dance/Keys/disco
genre: Disco-Dance
subgenre: disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 40..84
keysLH[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' ~ R+3+5+8 ~ ~ |
keysLHVel       : | 6 . . . ' . . . . ' 6 . . . ' . 6 . . |
keysRH[triad]   : | . . 3+5+8 . ' . . 3+5+8 . ' . . 3+5+8 . ' . . 3+5+9 . |
keysRHVel       : | . . 7 . ' . . 7 . ' . . 7 . ' . . 8 . |
```
Varies verseCell1 in 2 steps: adds a left-hand pad push on the 'e' of 4 and opens the last right-hand stab to an add9.

```pattern
style: rhythmicChords
card: Disco-Dance/Keys/disco
genre: Disco-Dance
subgenre: disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 40..84
keysLH[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ |
keysLHVel       : | 6 . . . ' . . . . ' 6 . . . ' 7 . . . |
keysRH[triad]   : | . . 3+5+8 . ' . . 3+5+8 . ' 3+5+8 . 3+5+9 . ' 3+5+8 . 3+5+8 . |
keysRHVel       : | . . 7 . ' . . 7 . ' 7 . 8 . ' 7 . 7 . |
```
Keeps the same comp in beats 1 and 2, then pushes chords on beats 3 and 4 with an add9 and a final stab into the next section.

```pattern
style: rhythmicChords
card: Disco-Dance/Keys/disco
genre: Disco-Dance
subgenre: disco
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Am7 | Dm9 | Am7 | Dm9 | Fmaj7 | G7 | Am7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
keysLH[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' ~ R+3+5+8 ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ R+3+5+8 ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ |
keysLHVel       : | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' . 6 . . | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . 6 ' . . . . | 6 . . . ' . . . . ' 6 . . . ' 7 . . . |
keysRH[triad]   : | . . 3+5+8 . ' . . 3+5+8 . ' . . 3+5+8 . ' . . 3+5+8 . | . . 3+5+8 . ' . . 3+5+8 . ' . . 3+5+8 . ' . . 3+5+8 . | . . 3+5+8 . ' . . 3+5+8 . ' . . 3+5+8 . ' . . 3+5+9 . | . . 3+5+8 . ' . . 3+5+8 . ' . . 3+5+8 . ' . . 3+5+9 . | . . 3+5+8 . ' . . 3+5+8 . ' . . 3+5+8 . ' . . 3+5+8 . | . . 3+5+8 . ' . . 3+5+8 . ' . . 3+5+8 . ' . . 3+5+8 . | . . 3+5+8 . ' . . 3+5+8 . ' . . 3+5+9 . ' . . 3+5+8 . | 3+5+8 . 3+5+8 . ' 3+5+8 . 3+5+9 . ' 3+5+8 . 3+5+9 . ' 3+5+8 . 3+5+8 . |
keysRHVel       : | . . 7 . ' . . 7 . ' . . 7 . ' . . 7 . | . . 7 . ' . . 7 . ' . . 7 . ' . . 7 . | . . 7 . ' . . 7 . ' . . 7 . ' . . 8 . | . . 7 . ' . . 7 . ' . . 7 . ' . . 8 . | . . 7 . ' . . 7 . ' . . 7 . ' . . 7 . | . . 7 . ' . . 7 . ' . . 7 . ' . . 7 . | . . 7 . ' . . 7 . ' . . 8 . ' . . 7 . | 7 . 7 . ' 7 . 8 . ' 7 . 8 . ' 7 . 7 . |```
Bars 1, 2, 5 and 6 hold the string pad and offbeat stabs; bar 3 adds a pad push on the 'e' of 4 and an add9 stab (2 steps); bar 4 opens the last stab to an add9 (1 step); bar 7 moves the add9 to the 'and' of 3 and adds a pad push on the 'a' of 3 (2 steps); bar 8 turns the right hand into quarter-note chord pushes with an add9 and a final pad chord.

```pattern
style: rhythmicChords
card: Disco-Dance/Keys/disco
genre: Disco-Dance
subgenre: disco
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Am7 | Fmaj7 | Cmaj7 | G7 | Am7 | Fmaj7 | Dm7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..86
keysLH[cluster] : | R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+3+5+8 R+3+5+8 ~ ~ | R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ R+3+5+8 ~ ' R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+3+5+8 R+3+5+8 ~ ~ |
keysLHVel       : | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 7 7 . . | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . | 8 . . . ' 7 . 7 . ' 8 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 7 7 . . |
keysRH[triad]   : | . . 3+5+8 . ' . . 3+5+8 . ' . . 3+5+9 . ' . . 3+5+8 . | . . 3+5+8 . ' . . 3+5+8 . ' . . 3+5+9 . ' . . 3+5+8 . | . . 3+5+8 . ' . . 3+5+8 . ' . . 3+5+9 . ' . . 3+5+8 . | . . 3+5+8 . ' . . 3+5+8 . ' . . 3+5+9 . ' . . 3+5+8 3+5+9 | . . 3+5+8 . ' . . 3+5+8 . ' . . 3+5+9 . ' . . 3+5+8 . | . . 3+5+8 . ' . . 3+5+8 . ' . . 3+5+9 . ' . . 3+5+8 . | . . 3+5+8 . ' . . 3+5+8 . ' 5+8+9 . . . ' . . 3+5+8 . | 3+5+8 . 3+5+8 . ' 3+5+8 . 3+5+9 . ' 3+5+8 . 3+5+9 . ' 3+5+8 3+5+9 3+5+8 . |
keysRHVel       : | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 8 | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . | . . 8 . ' . . 8 . ' 8 . . . ' . . 8 . | 8 . 8 . ' 8 . 8 . ' 8 . 8 . ' 8 9 8 . |```
Chorus8 lifts over verse8 with a pad chord on every beat, brighter add9 stabs, wider register and higher velocity; bar 3 adds a pad chord on the 'e' of 4 (1 step), bar 4 adds an add9 push on the 'a' of 4 (1 step), bar 7 adds a pad chord on the 'e' of 2 and moves the beat-3 stab to a high inversion (3 steps), and bar 8 pushes chords on every beat with a final add9 at the top.

## 2. philly-disco

```pattern
style: philly-disco
card: Disco-Dance/Keys/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
register: MIDI 36..84
keysLH[shell]   : | R+3+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+b7 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[cluster] : | 3+b7+9 ~ ~ ~ ' ~ ~ ~ ~ ' 3+b7+9 ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel       : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
The Philly comp: a shell chord in the left hand and a ninth above it in the right, both sustained for half a bar, with no stabs.

```pattern
style: philly-disco
card: Disco-Dance/Keys/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
register: MIDI 36..84
keysLH[shell]   : | R+3+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+b7 ~ ~ ~ ' ~ ~ R+3+b7 ~ |
keysLHVel       : | 7 . . . ' . . . . ' 7 . . . ' . . 6 . |
keysRH[cluster] : | 3+b7+9 ~ ~ ~ ' ~ ~ 3+5+9 ~ ' 3+b7+9 ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel       : | 6 . . . ' . . 6 . ' 6 . . . ' . . . . |
```
Varies verseCell1 in 2 steps: adds a ninth chord on the 'and' of 2 and a left-hand push on the 'and' of 4.

```pattern
style: philly-disco
card: Disco-Dance/Keys/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
register: MIDI 36..84
keysLH[shell]   : | R+3+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+b7 ~ R+3+b7 ~ ' ~ ~ R+3+b7 ~ |
keysLHVel       : | 7 . . . ' . . . . ' 7 . 6 . ' . . 6 . |
keysRH[cluster] : | 3+b7+9 ~ ~ ~ ' ~ ~ ~ ~ ' 3+b7+9 ~ 3+5+9 ~ ' ~ ~ 3+b7+9 ~ |
keysRHVel       : | 6 . . . ' . . . . ' 6 . 6 . ' . . 6 . |
```
Holds the sustained comp in beats 1 and 2, then re-voices the chord on beats 3 and 4 with a ninth and a final push into the next section.

## 3. hi-nrg

```pattern
style: hi-nrg
card: Disco-Dance/Keys/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
register: MIDI 40..84
keysLH[unison+12] : | R+8 ~ . . ' R+8 ~ . . ' R+8 ~ . . ' R+8 ~ . . |
keysLHVel         : | 8 . . . ' 8 . . . ' 8 . . . ' 8 . . . |
keysRH[triad]     : | R+3+5 . . . ' . . R+3+5 . ' R+3+5 . . . ' . . R+3+5 . |
keysRHVel         : | 8 . . . ' . . 8 . ' 8 . . . ' . . 8 . |
```
Bright hi-NRG piano: octave roots in the left hand and short triads on beat 1, the 'and' of 2, beat 3 and the 'and' of 4.

```pattern
style: hi-nrg
card: Disco-Dance/Keys/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
register: MIDI 40..84
keysLH[unison+12] : | R+8 ~ . . ' R+8 ~ . . ' R+8 ~ . . ' R+8 ~ . . |
keysLHVel         : | 8 . . . ' 8 . . . ' 8 . . . ' 8 . . . |
keysRH[triad]     : | R+3+5 . R+3+5 . ' . . R+3+5 . ' R+3+5 . 3+5+9 . ' . . R+3+5 . |
keysRHVel         : | 8 . 7 . ' . . 8 . ' 8 . 8 . ' . . 8 . |
```
Varies verseCell1 in 2 steps: adds a 16th piano push on the 'e' of 1 and an add9 stab on the 'a' of 3.

```pattern
style: hi-nrg
card: Disco-Dance/Keys/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
register: MIDI 40..84
keysLH[unison+12] : | R+8 ~ . . ' R+8 ~ . . ' R+8 ~ . . ' R+8 ~ . . |
keysLHVel         : | 8 . . . ' 8 . . . ' 8 . . . ' 8 . . . |
keysRH[triad]     : | R+3+5 . . . ' . . R+3+5 . ' R+3+5 . 3+5+8 . ' R+3+5 . 3+5+9 . |
keysRHVel         : | 8 . . . ' . . 8 . ' 8 . 8 . ' 8 . 8 . |
```
Holds the stab pattern in beats 1 and 2, then climbs through an inversion and an add9 in the last 2 beats into the chorus.

## 4. italo-disco

```pattern
style: italo-disco
card: Disco-Dance/Keys/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 40..88
keysLH[mono] : | R ~ . . ' R ~ . . ' R ~ . . ' R ~ . . |
keysLHVel   : | 7 . . . ' 7 . . . ' 7 . . . ' 7 . . . |
keysRH[mono] : | R . 3 . ' 5 . 8 . ' 5 . 3 . ' R . 3 . |
keysRHVel   : | 7 . 6 . ' 7 . 8 . ' 7 . 6 . ' 7 . 6 . |
```
The Italo piano arpeggio: a root on each beat in the left hand and an eighth-note arpeggio up to the octave and back in the right.

```pattern
style: italo-disco
card: Disco-Dance/Keys/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 40..88
keysLH[mono] : | R ~ . . ' R ~ . . ' R ~ . . ' R ~ . . |
keysLHVel   : | 7 . . . ' 7 . . . ' 7 . . . ' 7 . . . |
keysRH[mono] : | R . 3 . ' 5 . 8 . ' 5 . 3 . ' R . 5 8 |
keysRHVel   : | 7 . 6 . ' 7 . 8 . ' 7 . 6 . ' 7 . 6 8 |
```
Varies verseCell1 in 2 steps: adds a fifth and an octave in the last two 16ths as a pickup into the next bar.

```pattern
style: italo-disco
card: Disco-Dance/Keys/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 40..88
keysLH[mono] : | R ~ . . ' R ~ . . ' R ~ . . ' R ~ . . |
keysLHVel   : | 7 . . . ' 7 . . . ' 7 . . . ' 7 . . . |
keysRH[mono] : | R . 3 . ' 5 . 8 . ' 3 5 8 5 ' 3 5 8 A |
keysRHVel   : | 7 . 6 . ' 7 . 8 . ' 6 7 8 7 ' 6 7 8 8 |
```
Keeps the eighth-note arpeggio in beats 1 and 2, then runs sixteenths up the chord with a chromatic approach in the last 2 beats.

## 5. eurodance

```pattern
style: eurodance
card: Disco-Dance/Keys/eurodance
genre: Disco-Dance
subgenre: eurodance
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
register: MIDI 40..88
keysLH[unison+12] : | R+8 ~ . . ' R+8 ~ . . ' R+8 ~ . . ' R+8 ~ . . |
keysLHVel         : | 8 . . . ' 8 . . . ' 8 . . . ' 8 . . . |
keysRH[triad]     : | . . R+3+5 . ' . . R+3+5 . ' . . R+3+8 . ' . . R+3+5 . |
keysRHVel         : | . . 8 . ' . . 8 . ' . . 8 . ' . . 8 . |
```
The Eurodance piano stab: octave roots in the left hand and short triads on every offbeat, with a first inversion on beat 3.

```pattern
style: eurodance
card: Disco-Dance/Keys/eurodance
genre: Disco-Dance
subgenre: eurodance
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
register: MIDI 40..88
keysLH[unison+12] : | R+8 ~ . . ' R+8 ~ . . ' R+8 ~ . . ' R+8 ~ . . |
keysLHVel         : | 8 . . . ' 8 . . . ' 8 . . . ' 8 . . . |
keysRH[triad]     : | . . R+3+5 . ' . . R+3+5 3+5+9 ' . . R+3+8 . ' . 3+5+9 R+3+5 . |
keysRHVel         : | . . 8 . ' . . 8 7 ' . . 8 . ' . 7 8 . |
```
Varies verseCell1 in 2 steps: adds a 16th add9 push before the beat-3 stab and another on the 'e' of 4.

```pattern
style: eurodance
card: Disco-Dance/Keys/eurodance
genre: Disco-Dance
subgenre: eurodance
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
register: MIDI 40..88
keysLH[unison+12] : | R+8 ~ . . ' R+8 ~ . . ' R+8 ~ . . ' R+8 ~ . . |
keysLHVel         : | 8 . . . ' 8 . . . ' 8 . . . ' 8 . . . |
keysRH[triad]     : | . . R+3+5 . ' . . R+3+5 . ' R+3+5 . 3+5+8 . ' 3+5+9 . R+3+5 . |
keysRHVel         : | . . 8 . ' . . 8 . ' 8 . 8 . ' 8 . 8 . |
```
Holds the offbeat stabs in beats 1 and 2, then pushes a rising inversion and an add9 through the last 2 beats into the chorus.

## 6. nu-disco

```pattern
style: nu-disco
card: Disco-Dance/Keys/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 36..84
keysLH[shell]   : | R+3+b7 ~ . . ' . R+3+b7 . . ' . . R+3+b7 . ' . R+3+b7 . . |
keysLHVel       : | 8 . . . ' . 7 . . ' . . 7 . ' . 7 . . |
keysRH[cluster] : | . 3+b7+9 . . ' . . 3+5+9 . ' . 3+b7+9 . . ' . . 3+5+9 . |
keysRHVel       : | . 7 . . ' . . 7 . ' . 7 . . ' . . 7 . |
```
A played nu-disco comp: shell chords on a syncopated 16th grid in the left hand and ninth clusters off the beat in the right, with holes for the bass and percussion.

```pattern
style: nu-disco
card: Disco-Dance/Keys/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 36..84
keysLH[shell]   : | R+3+b7 ~ . . ' . R+3+b7 . . ' R+3+b7 . R+3+b7 . ' . R+3+b7 . . |
keysLHVel       : | 8 . . . ' . 7 . . ' 7 . 7 . ' . 7 . . |
keysRH[cluster] : | . 3+b7+9 . . ' . . 3+5+9 . ' . 3+b7+9 3+5+8 . ' . . 3+5+9 . |
keysRHVel       : | . 7 . . ' . . 7 . ' . 7 7 . ' . . 7 . |
```
Varies verseCell1 in 2 steps: adds a left-hand chord on beat 3 and a sixth cluster on the 'a' of 3.

```pattern
style: nu-disco
card: Disco-Dance/Keys/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 36..84
keysLH[shell]   : | R+3+b7 ~ . . ' . R+3+b7 . . ' R+3+b7 . R+3+b7 . ' R+3+b7 . R+3+b7 . |
keysLHVel       : | 8 . . . ' . 7 . . ' 7 . 7 . ' 7 . 6 . |
keysRH[cluster] : | . 3+b7+9 . . ' . . 3+5+9 . ' 3+b7+9 . 3+5+8 . ' 3+b7+9 . 3+5+9 . |
keysRHVel       : | . 7 . . ' . . 7 . ' 7 . 7 . ' 7 . 7 . |
```
Keeps the interlocked comp in beats 1 and 2, then doubles the chord hits in the last 2 beats with a sixth and a ninth to lift into the chorus.

## 7. french-touch

```pattern
style: french-touch
card: Disco-Dance/Keys/french-touch
genre: Disco-Dance
subgenre: french-touch
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 36..84
keysLH[shell]   : | R+3+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+b7 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[cluster] : | . . 3+5+9 ~ ' ~ ~ ~ ~ ' . . 3+5+9 ~ ' ~ ~ ~ ~ |
keysRHVel       : | . . 6 . ' . . . . ' . . 6 . ' . . . . |
```
The filtered chord loop: two long chords per bar, struck on the offbeat and left to ring so the filter tail is part of the groove.

```pattern
style: french-touch
card: Disco-Dance/Keys/french-touch
genre: Disco-Dance
subgenre: french-touch
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 36..84
keysLH[shell]   : | R+3+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+b7 ~ ~ ~ ' ~ R+3+b7 ~ ~ |
keysLHVel       : | 7 . . . ' . . . . ' 7 . . . ' . 6 . . |
keysRH[cluster] : | . . 3+5+9 ~ ' ~ ~ ~ ~ ' . . 3+5+9 ~ ' ~ ~ 3+b7+9 ~ |
keysRHVel       : | . . 6 . ' . . . . ' . . 6 . ' . . 6 . |
```
Varies verseCell1 in 2 steps: adds a left-hand push on the 'e' of 4 and a seventh cluster in the last 16th.

```pattern
style: french-touch
card: Disco-Dance/Keys/french-touch
genre: Disco-Dance
subgenre: french-touch
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 36..84
keysLH[shell]   : | R+3+b7 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+b7 ~ ~ ~ ' ~ ~ R+3+b7 ~ |
keysLHVel       : | 7 . . . ' . . . . ' 7 . . . ' . . 6 . |
keysRH[cluster] : | . . 3+5+9 ~ ' ~ ~ ~ ~ ' . . 3+5+9 ~ ' . . 3+5+9 ~ |
keysRHVel       : | . . 6 . ' . . . . ' . . 6 . ' . . 6 . |
```
Holds the filtered loop in beats 1 and 2, then hits two spaced chords in the last 2 beats and leaves the tail to ring into the new section.
