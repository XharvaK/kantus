# Rock / Keys: Pattern Figures

Structure-only idiomatic keyboard figures for all ten Rock styles. Real timing and velocity curves are measured separately from real-player performances (see `_datasets/`).

## 1. classic-rock (Kantus id: `rhythmicChords`)

```pattern
style: rhythmicChords
card: Rock/Keys/classic-rock
genre: Rock
subgenre: classic-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
register: MIDI 40..84
keysLH[open5] : | R+5 ~ . . ' . . . . ' R+5 ~ . . ' . . . . |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . R+3+5 . ' . . . . ' R+3+5 ~ . . |
keysRHVel     : | 7 . . . ' . . 6 . ' . . . . ' 7 . . . |
```
Classic rock comping anchor: open-fifth left hand on 1 and 3, right-hand triad stabs on 1, the 'and' of 2 and beat 4, with wide space for the vocal.

```pattern
style: rhythmicChords
card: Rock/Keys/classic-rock
genre: Rock
subgenre: classic-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
register: MIDI 40..84
keysLH[open5] : | R+5 ~ . . ' . . . . ' R+5 ~ . . ' . . . . |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . R+3+5 . ' . . 3+5+8 . ' R+3+5 ~ 3+5+9 . |
keysRHVel     : | 7 . . . ' . . 6 . ' . . 5 . ' 7 . 5 . |
```
Varies verseCell1 in 2 steps: adds a first-inversion stab on the 'and' of 3 and an add9 stab on the 'and' of 4.

```pattern
style: rhythmicChords
card: Rock/Keys/classic-rock
genre: Rock
subgenre: classic-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
register: MIDI 40..84
keysLH[open5] : | R+5 ~ . . ' . . . . ' R+5 ~ . . ' R+5 ~ . . |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' 7 . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . R+3+5 . ' 3+5+8 ~ . . ' 3+5+9 ~ . . |
keysRHVel     : | 7 . . . ' . . 6 . ' 6 . . . ' 7 . . . |
```
Keeps the verse cell in beats 1-2, then lifts through an inversion and an add9 across beats 3-4.

```pattern
style: rhythmicChords
card: Rock/Keys/classic-rock
genre: Rock
subgenre: classic-rock
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-124
progression: | Em | C | G | D | Em | C | Am | B7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
keysLH[open5] : | R+5 ~ . . ' . . . . ' R+5 ~ . . ' . . . . | R+5 ~ . . ' . . . . ' R+5 ~ . . ' . . . . | R+5 ~ . . ' . . . . ' R+5 ~ . . ' . . . . | R+5 ~ . . ' . . . . ' R+5 ~ . . ' . . . . | R+5 ~ . . ' . . . . ' R+5 ~ . . ' . . . . | R+5 ~ . . ' . . . . ' R+5 ~ . . ' . . . . | R+5 ~ . . ' . . . . ' R+5 ~ . . ' R+5 ~ . . | R+5 ~ . . ' . . . . ' R+5 ~ . . ' R+5 ~ . . |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' 7 . . . | 7 . . . ' . . . . ' 6 . . . ' 7 . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . R+3+5 . ' . . . . ' R+3+5 ~ . . | R+3+5 ~ . . ' . . R+3+5 . ' . . . . ' R+3+5 ~ . . | R+3+5 ~ . . ' . . R+3+5 . ' . . 3+5+8 . ' R+3+5 ~ . . | R+3+5 ~ . . ' . . R+3+5 . ' . . . . ' R+3+5 ~ 3+5+9 . | R+3+5 ~ . . ' . . R+3+5 . ' . . . . ' R+3+5 ~ . . | R+3+5 ~ . . ' . . R+3+5 . ' . . . . ' R+3+5 ~ . . | R+3+5 ~ . . ' . . R+3+5 . ' . . . . ' R+3+5 ~ 3+5+8 . | 3+5+8 ~ . . ' . . R+3+5 . ' 3+5+8 ~ 3+5+9 ~ ' 3+5+9 ~ . . |
keysRHVel     : | 7 . . . ' . . 6 . ' . . . . ' 7 . . . | 7 . . . ' . . 6 . ' . . . . ' 7 . . . | 7 . . . ' . . 6 . ' . . 5 . ' 7 . . . | 7 . . . ' . . 6 . ' . . . . ' 7 . 6 . | 7 . . . ' . . 6 . ' . . . . ' 7 . . . | 7 . . . ' . . 6 . ' . . . . ' 7 . . . | 7 . . . ' . . 6 . ' . . . . ' 7 . 6 . | 7 . . . ' . . 6 . ' 7 . 7 . ' 8 . . . |```
Bars 1, 2, 5, and 6 anchor the open-fifth left hand with triad stabs; bar 3 adds a first-inversion stab on the 'and' of 3 (1 step); bar 4 adds an add9 stab on the 'and' of 4 (1 step); bar 7 adds a left-hand re-attack on beat 4 that rings into the 'e' plus an inversion echo (3 steps); bar 8 climbs through 8th-note inversions into the chorus.

```pattern
style: rhythmicChords
card: Rock/Keys/classic-rock
genre: Rock
subgenre: classic-rock
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-124
progression: | G | D | Em | C | G | D | C | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..84
keysLH[unison+12] : | R+8 ~ . . ' . . . . ' R+8 ~ . . ' . . . . | R+8 ~ . . ' . . . . ' R+8 ~ . . ' . . . . | R+8 ~ . . ' . . . . ' R+8 ~ . . ' . . . . | R+8 ~ . . ' . . . . ' R+8 ~ . . ' . . . . | R+8 ~ . . ' . . . . ' R+8 ~ . . ' . . . . | R+8 ~ . . ' . . . . ' R+8 ~ . . ' . . . . | R+8 ~ . . ' . . . . ' R+8 ~ R+8 ~ ' . . . . | R+8 ~ . . ' . . . . ' R+8 ~ R+8 ~ ' R+8 ~ R+8 ~ |
keysLHVel         : | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . 6 . ' . . . . | 8 . . . ' . . . . ' 7 . 6 . ' 7 . 8 . |
keysRH[triad]     : | 3+5+8 ~ . . ' . . 3+5+9 . ' . . 3+5+8 . ' 3+5+9 ~ . . | 3+5+8 ~ . . ' . . 3+5+9 . ' . . 3+5+8 . ' 3+5+9 ~ . . | 3+5+8 ~ . . ' . . 3+5+9 . ' . . 3+5+8 . ' 3+5+9 ~ 5+8+9 ~ | 3+5+8 ~ . . ' . . 3+5+9 . ' . . 3+5+8 . ' 3+5+8 . 5+8+9 . | 3+5+8 ~ . . ' . . 3+5+9 . ' . . 3+5+8 . ' 3+5+9 ~ . . | 3+5+8 ~ . . ' . . 3+5+9 . ' . . 3+5+8 . ' 3+5+9 ~ . . | 3+5+8 ~ . . ' . . 3+5+9 . ' . . 3+5+8 . ' 3+5+9 ~ . . | 3+5+8 ~ . . ' . . 3+5+9 . ' 3+5+8 ~ 3+5+8 ~ ' 5+8+9 ~ . . |
keysRHVel         : | 8 . . . ' . . 7 . ' . . 7 . ' 8 . . . | 8 . . . ' . . 7 . ' . . 7 . ' 8 . . . | 8 . . . ' . . 7 . ' . . 7 . ' 8 . 7 . | 8 . . . ' . . 7 . ' . . 7 . ' 8 . 7 . | 8 . . . ' . . 7 . ' . . 7 . ' 8 . . . | 8 . . . ' . . 7 . ' . . 7 . ' 8 . . . | 8 . . . ' . . 7 . ' . . 7 . ' 8 . . . | 8 . . . ' . . 7 . ' 8 . 8 . ' 8 . . . |```
Chorus lifts over verse8 with octave left-hand unisons, higher right-hand inversions, a brighter add9 on beat 3 and higher velocity; bar 3 lifts the last stab to a 5+8+9 shape, bar 4 adds a beat-4 inversion and a last-group echo, bar 7 adds a left-hand push on the 'and' of 3, and bar 8 drives 8th-note chords into the next section.

## 2. hard-rock (Kantus id: `blockChords`)

```pattern
style: blockChords
card: Rock/Keys/hard-rock
genre: Rock
subgenre: hard-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-140
register: MIDI 40..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 8 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ R+3+5 ~ ' ~ ~ ~ ~ |
keysRHVel     : | 8 . . . ' . . . . ' 8 . 7 . ' . . . . |
```
Hard rock block-chord anchor: open-fifth left hand on 1 and 3, full triads on 1 and a push on the 'and' of 3, matched to the riff accents.

```pattern
style: blockChords
card: Rock/Keys/hard-rock
genre: Rock
subgenre: hard-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-140
register: MIDI 40..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 8 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ R+4+5 ~ ' ~ ~ R+3+5 . |
keysRHVel     : | 8 . . . ' . . . . ' 8 . 7 . ' . . 6 . |
```
Varies verseCell1 in 2 steps: turns the 'and'-of-3 push into a sus4 and adds a low triad stab on beat 4.

```pattern
style: blockChords
card: Rock/Keys/hard-rock
genre: Rock
subgenre: hard-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-140
register: MIDI 40..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
keysLHVel     : | 8 . . . ' . . . . ' 7 . . . ' 8 . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ R+4+5 ~ ' R+3+5 ~ R+3+5 ~ |
keysRHVel     : | 8 . . . ' . . . . ' 8 . 7 . ' 8 . 7 . |
```
Block chords through beat 2, then a sus4 to triad cadence across beats 3-4.

```pattern
style: blockChords
card: Rock/Keys/hard-rock
genre: Rock
subgenre: hard-rock
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-136
progression: | Em | C | G | D | Em | C | Am | B7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
keysLHVel     : | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' 8 . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' 8 . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ R+3+5 ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ R+3+5 ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ R+3+5 ~ ' ~ ~ ~ R+3+5 | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ R+3+5 ~ ' ~ ~ R+3+5 ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ R+3+5 ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ R+3+5 ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ R+4+5 ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ R+3+5 ~ R+3+5 ' R+3+5 ~ R+3+5 ~ ' R+3+5 ~ ~ ~ |
keysRHVel     : | 8 . . . ' . . . . ' 8 . 7 . ' . . . . | 8 . . . ' . . . . ' 8 . 7 . ' . . . . | 8 . . . ' . . . . ' 8 . 7 . ' . . . 7 | 8 . . . ' . . . . ' 8 . 7 . ' . . 6 . | 8 . . . ' . . . . ' 8 . 7 . ' . . . . | 8 . . . ' . . . . ' 8 . 7 . ' . . . . | 8 . . . ' . . . . ' 8 . 7 . ' . . . . | 8 . . . ' . 6 . 6 ' 8 . 8 . ' 9 . . . |```
Bars 1, 2, 5, and 6 anchor the block-chord figure; bar 3 adds a right-hand triad on the last 16th (1 step); bar 4 adds a left-hand re-attack on beat 4 and a right-hand stab on the 'and' of 4 (2 steps); bar 7 turns the push into a sus4 (1 step); bar 8 plays 8th-note chords across beats 3-4 into the chorus.

```pattern
style: blockChords
card: Rock/Keys/hard-rock
genre: Rock
subgenre: hard-rock
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-136
progression: | G | D | Em | C | G | D | C | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..84
keysLH[unison+12] : | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ R+8 ~ ' R+8 ~ ~ ~ |
keysLHVel         : | 9 . . . ' . . . . ' 8 . . . ' . . . . | 9 . . . ' . . . . ' 8 . . . ' . . . . | 9 . . . ' . . . . ' 8 . . . ' . . . . | 9 . . . ' . . . . ' 8 . . . ' . . . . | 9 . . . ' . . . . ' 8 . . . ' . . . . | 9 . . . ' . . . . ' 8 . . . ' . . . . | 9 . . . ' . . . . ' 8 . . . ' . . . . | 9 . . . ' . . . . ' 8 . 7 . ' 8 . . . |
keysRH[triad]     : | R+3+5 ~ ~ ~ ' ~ ~ R+3+5 . ' R+3+5 ~ ~ ~ ' ~ ~ R+3+5 . | R+3+5 ~ ~ ~ ' ~ ~ R+3+5 . ' R+3+5 ~ ~ ~ ' ~ ~ R+3+5 . | R+3+5 ~ ~ ~ ' ~ ~ R+3+5 . ' R+3+5 ~ R+3+5 ~ ' ~ ~ R+3+5 . | R+3+5 ~ ~ ~ ' ~ ~ R+3+5 . ' R+3+5 ~ ~ ~ ' ~ R+3+5 R+3+5 . | R+3+5 ~ ~ ~ ' ~ ~ R+3+5 . ' R+3+5 ~ ~ ~ ' ~ ~ R+3+5 . | R+3+5 ~ ~ ~ ' ~ ~ R+3+5 . ' R+3+5 ~ ~ ~ ' ~ ~ R+3+5 . | R+3+5 ~ ~ ~ ' ~ ~ R+3+5 . ' R+3+5 ~ R+4+5 ~ ' ~ ~ R+3+5 . | R+3+5 ~ ~ ~ ' ~ R+3+5 ~ R+3+5 ' R+3+5 ~ R+3+5 ~ ' R+3+5 ~ ~ ~ |
keysRHVel         : | 8 . . . ' . . 7 . ' 8 . . . ' . . 7 . | 8 . . . ' . . 7 . ' 8 . . . ' . . 7 . | 8 . . . ' . . 7 . ' 8 . 7 . ' . . 7 . | 8 . . . ' . . 7 . ' 8 . . . ' . 7 6 . | 8 . . . ' . . 7 . ' 8 . . . ' . . 7 . | 8 . . . ' . . 7 . ' 8 . . . ' . . 7 . | 8 . . . ' . . 7 . ' 8 . 7 . ' . . 7 . | 8 . . . ' . 7 . 7 ' 8 . 8 . ' 9 . . . |```
Chorus lifts over verse8 with octave unisons in the left hand, triads on every beat-1 push and the 'and' of 2, brighter register and higher velocity; bar 3 adds a push on the 'and' of 3, bar 4 adds a late right-hand stab in its last group, bar 7 turns the push into a sus4, and bar 8 plays 8th-note chords into the next section.

## 3. garage-rock

```pattern
style: garage-rock
card: Rock/Keys/garage-rock
genre: Rock
subgenre: garage-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-144
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | . . . . ' R+3+5 ~ . . ' . . . . ' R+3+5 ~ . . |
keysRHVel     : | . . . . ' 7 . . . ' . . . . ' 7 . . . |
```
Plain garage organ cell: root-fifth left hand on 1 and 3, single triad stabs on beats 2 and 4.

```pattern
style: garage-rock
card: Rock/Keys/garage-rock
genre: Rock
subgenre: garage-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-144
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | . . . . ' R+3+5 ~ . . ' . . R+3+5 . ' R+3+5 ~ . . |
keysRHVel     : | . . . . ' 7 . . . ' . . 6 . ' 7 . . . |
```
Varies verseCell1 in 2 steps: adds a stab on the 'and' of 3 and doubles the beat-4 stab on the last beat.

```pattern
style: garage-rock
card: Rock/Keys/garage-rock
genre: Rock
subgenre: garage-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-144
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' 7 . . . |
keysRH[triad] : | . . . . ' R+3+5 ~ . . ' . . R+3+5 . ' R+3+5 ~ . . |
keysRHVel     : | . . . . ' 7 . . . ' . . 6 . ' 7 . . . |
```
Holds the garage stabs in beats 1-2, then a plain 1 and 3 cadence in the last two beats.

## 4. punk

```pattern
style: punk
card: Rock/Keys/punk
genre: Rock
subgenre: punk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-192
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 8 . . . ' . . . . ' 8 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel     : | 8 . . . ' . . . . ' 8 . . . ' . . . . |
```
Punk doubling cell: root-fifth left hand and full triad on 1 and 3, no fills and no pad.

```pattern
style: punk
card: Rock/Keys/punk
genre: Rock
subgenre: punk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-192
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 8 . . . ' . . . . ' 8 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ R+3+5 ~ ' ~ ~ R+3+5 ~ |
keysRHVel     : | 8 . . . ' . . . . ' 8 . 7 . ' . . 7 . |
```
Varies verseCell1 in 2 steps: adds an 8th doubling on the 'and' of 3 and a triad on beat 4.

```pattern
style: punk
card: Rock/Keys/punk
genre: Rock
subgenre: punk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-192
register: MIDI 40..79
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
keysLHVel     : | 8 . . . ' . . . . ' 8 . . . ' 8 . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ R+3+5 ~ ' R+3+5 ~ . . |
keysRHVel     : | 8 . . . ' . . . . ' 8 . 7 . ' 8 . . . |
```
Holds the doubling through beat 2, then three quarter-note chords into the final stop.

## 5. pop-punk

```pattern
style: pop-punk
card: Rock/Keys/pop-punk
genre: Rock
subgenre: pop-punk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 158-180
register: MIDI 45..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel     : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
```
Pop-punk hook layer: root-fifth left hand and a high triad on 1 and 3, doubled by the guitar.

```pattern
style: pop-punk
card: Rock/Keys/pop-punk
genre: Rock
subgenre: pop-punk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 158-180
register: MIDI 45..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ 3+5+8 ~ ' ~ ~ 3+5+9 ~ |
keysRHVel     : | 7 . . . ' . . . . ' 7 . 6 . ' . . 7 . |
```
Varies verseCell1 in 2 steps: adds an 8th push on the 'and' of 3 and an add9 on beat 4.

```pattern
style: pop-punk
card: Rock/Keys/pop-punk
genre: Rock
subgenre: pop-punk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 158-180
register: MIDI 45..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' 7 . . . |
keysRH[triad] : | 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ 3+5+8 ~ ' 3+5+9 ~ . . |
keysRHVel     : | 7 . . . ' . . . . ' 7 . 6 . ' 7 . . . |
```
Keeps the hook on 1 and 3, then an add9 to triad cadence before the final chorus.

## 6. grunge

```pattern
style: grunge
card: Rock/Keys/grunge
genre: Rock
subgenre: grunge
part: verseCell1
same_as: Cinematic/Keys/ambient-score
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-124
register: MIDI 36..79
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 5 . . . ' . . . . ' . . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel     : | 5 . . . ' . . . . ' . . . . ' . . . . |```
Grunge texture: one low open fifth and one triad held for the whole bar, no rhythm, no fill. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: grunge
card: Rock/Keys/grunge
genre: Rock
subgenre: grunge
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-124
register: MIDI 36..79
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 5 . . . ' . . . . ' . . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+b3+5 ~ ~ ~ ' ~ ~ R+3+5 ~ |
keysRHVel     : | 5 . . . ' . . . . ' 4 . . . ' . . 4 . |
```
Varies verseCell1 in 2 steps: moves to a minor triad on beat 3 and adds a low triad on beat 4.

```pattern
style: grunge
card: Rock/Keys/grunge
genre: Rock
subgenre: grunge
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-124
register: MIDI 36..79
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+b3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ |
keysRHVel     : | 5 . . . ' . . . . ' 4 . . . ' 4 . . . |
```
Holds the dark chord through beat 2, then a minor triad and a major triad across beats 3-4.

## 7. alt-indie-rock

```pattern
style: alt-indie-rock
card: Rock/Keys/alt-indie-rock
genre: Rock
subgenre: alt-indie-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-148
register: MIDI 45..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | . . . . ' . . R+3+5 . ' . . . . ' R+3+5 ~ . . |
keysRHVel     : | . . . . ' . . 6 . ' . . . . ' 6 . . . |
```
Dry alt-indie answers: open-fifth left hand on 1 and 3, short right-hand triads on the 'and' of 2 and beat 4.

```pattern
style: alt-indie-rock
card: Rock/Keys/alt-indie-rock
genre: Rock
subgenre: alt-indie-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-148
register: MIDI 45..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | . . . . ' . . R+3+5 . ' . . 3+5+9 . ' R+3+5 ~ 3+5+8 . |
keysRHVel     : | . . . . ' . . 6 . ' . . 5 . ' 6 . 5 . |
```
Varies verseCell1 in 2 steps: adds an add9 answer on the 'and' of 3 and an inversion on the 'and' of 4.

```pattern
style: alt-indie-rock
card: Rock/Keys/alt-indie-rock
genre: Rock
subgenre: alt-indie-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-148
register: MIDI 45..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' 6 . . . ' 6 . . . |
keysRH[triad] : | . . . . ' R+3+5 ~ . . ' . . R+3+5 . ' R+3+5 ~ . . |
keysRHVel     : | . . . . ' 6 . . . ' . . 6 . ' 6 . . . |
```
Keeps the dry answers through beat 2, then a first-inversion lift on the last two beats.

## 8. halftime-rock

```pattern
style: halftime-rock
card: Rock/Keys/halftime-rock
genre: Rock
subgenre: halftime-rock
part: verseCell1
same_as: Cinematic/Keys/ambient-score
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-88
register: MIDI 36..79
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' . . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel     : | 7 . . . ' . . . . ' . . . . ' . . . . |```
Half-time bed: one wide open fifth and one triad held for the whole bar, leaving the riff and the vocal exposed. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: halftime-rock
card: Rock/Keys/halftime-rock
genre: Rock
subgenre: halftime-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-88
register: MIDI 36..79
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ |
keysRHVel     : | 7 . . . ' . . . . ' . . . . ' 6 . . . |
```
Varies verseCell1 in 2 steps: re-attacks the left hand on beat 3 and adds a low triad on beat 4.

```pattern
style: halftime-rock
card: Rock/Keys/halftime-rock
genre: Rock
subgenre: halftime-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-88
register: MIDI 36..79
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ |
keysRHVel     : | 7 . . . ' . . . . ' 6 . . . ' 6 . . . |
```
Holds the bed through beat 2, then re-attacks the chord on beats 3 and 4 into the next section.

## 9. southern-rock

```pattern
style: southern-rock
card: Rock/Keys/southern-rock
genre: Rock
subgenre: southern-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-112
register: MIDI 36..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad] : | . . . . ' R+3+6 ~ . . ' . . . . ' R+3+6 ~ . . |
keysRHVel     : | . . . . ' 7 . . . ' . . . . ' 7 . . . |
```
Southern piano cell: open-fifth left hand on 1 and 3, right-hand sixth-colour triads on beats 2 and 4.

```pattern
style: southern-rock
card: Rock/Keys/southern-rock
genre: Rock
subgenre: southern-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-112
register: MIDI 36..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad] : | . . . . ' R+3+6 ~ . . ' . . R+3+b7 . ' R+3+5 ~ . . |
keysRHVel     : | . . . . ' 7 . . . ' . . 6 . ' 6 . . . |
```
Varies verseCell1 in 2 steps: adds a b7-colour stab on the 'and' of 3 and a plain triad on beat 4.

```pattern
style: southern-rock
card: Rock/Keys/southern-rock
genre: Rock
subgenre: southern-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-112
register: MIDI 36..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . ' 7 . . . |
keysRH[triad] : | . . . . ' R+3+6 ~ . . ' . . R+3+b7 . ' R+3+6 ~ . . |
keysRHVel     : | . . . . ' 7 . . . ' . . 6 . ' 6 . . . |
```
Holds the sixth-colour stabs through beat 2, then a b7 to sixth cadence across beats 3-4.

## 10. post-rock

```pattern
style: post-rock
card: Rock/Keys/post-rock
genre: Rock
subgenre: post-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-116
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 4 . . . ' . . . . ' . . . . ' . . . . |
keysRH[triad] : | . . . . ' 3+5+8 ~ ~ ~ ' . . . . ' 3+5+8 ~ ~ ~ |
keysRHVel     : | . . . . ' 4 . . . ' . . . . ' 4 . . . |
```
Post-rock quiet layer: one held open fifth and a high triad motif on the 'and' of 2 and beat 4, no rhythm between them.

```pattern
style: post-rock
card: Rock/Keys/post-rock
genre: Rock
subgenre: post-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-116
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 4 . . . ' . . . . ' 4 . . . ' . . . . |
keysRH[triad] : | . . . . ' 3+5+8 ~ ~ ~ ' . . . . ' 3+5+8 ~ 3+5+9 ~ |
keysRHVel     : | . . . . ' 4 . . . ' . . . . ' 4 . 4 . |
```
Varies verseCell1 in 2 steps: re-attacks the open fifth on beat 3 and lifts the last statement to an add9.

```pattern
style: post-rock
card: Rock/Keys/post-rock
genre: Rock
subgenre: post-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-116
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 4 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[triad] : | . . . . ' 3+5+8 ~ ~ ~ ' 3+5+8 ~ ~ ~ ' 3+5+9 ~ ~ ~ |
keysRHVel     : | . . . . ' 4 . . . ' 5 . . . ' 5 . . . |
```
Adds weight through beats 3-4 with a re-attacked fifth and a rising motif, still without a rhythmic comp.

### Note on the 6/8 variant

For the 6/8 sections of this style, read the same voicings with `meter: 6/8`, `grouping: 6+6`, `grid: 16th` and 12 steps per bar: one left-hand attack on step 1, one right-hand motif on step 7, both held to the end of the bar.
