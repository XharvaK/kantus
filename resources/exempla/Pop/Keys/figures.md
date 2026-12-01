# Pop / Keys: Pattern Figures

Structure-only idiomatic keyboard figures for all ten Pop styles. Real timing and velocity curves are measured separately from real-player performances (see `_datasets/`).

## 1. modern-pop (Kantus id: `popStabs`)

```pattern
style: popStabs
card: Pop/Keys/modern-pop
genre: Pop
subgenre: modern-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
register: MIDI 40..79
keysLH[open5] : | R+5 ~ . . ' . . . R+5 ' ~ . . . ' . . . . |
keysLHVel     : | 6 . . . ' . . . 5 ' . . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . R+3+5 . ' . . . . ' R+3+5 . . . |
keysRHVel     : | 6 . . . ' . . 5 . ' . . . . ' 6 . . . |
```
Clean modern pop stab anchor: left-hand open fifth locks to beat 1 and the 'a' of 2 while right-hand triad punctuates beat 1, the 'and' of 2, and beat 4.

```pattern
style: popStabs
card: Pop/Keys/modern-pop
genre: Pop
subgenre: modern-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
register: MIDI 40..79
keysLH[open5] : | R+5 ~ . . ' . . . R+5 ' ~ . . . ' . . . . |
keysLHVel     : | 6 . . . ' . . . 5 ' . . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . R+3+5 . ' . . 3+5+9 . ' R+3+5 . . . |
keysRHVel     : | 6 . . . ' . . 5 . ' . . 5 . ' 6 . . . |
```
Varies verseCell1 in 1 step: adds an airy add9 right-hand stab on the 'and' of 3.

```pattern
style: popStabs
card: Pop/Keys/modern-pop
genre: Pop
subgenre: modern-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
register: MIDI 40..79
keysLH[open5] : | R+5 ~ . . ' . . . R+5 ' R+5 ~ . . ' R+5 ~ . . |
keysLHVel     : | 6 . . . ' . . . 5 ' 6 . . . ' 6 . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . R+3+5 . ' R+3+5 . 3+5+8 . ' 3+5+9 ~ . . |
keysRHVel     : | 6 . . . ' . . 5 . ' 6 . 6 . ' 7 . . . |
```
Holds the pop stab cell in beats 1-2, then climbs upward through inversion and add9 push across beats 3-4.

```pattern
style: popStabs
card: Pop/Keys/modern-pop
genre: Pop
subgenre: modern-pop
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | Am | F | C | G | Am | F | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..79
keysLH[open5] : | R+5 ~ . . ' . . . R+5 ' ~ . . . ' . . . . | R+5 ~ . . ' . . . R+5 ' ~ . . . ' . . . . | R+5 ~ . . ' . . . R+5 ' ~ . . . ' . . . . | R+5 ~ . . ' . . . R+5 ' ~ . . . ' R+5 . . . | R+5 ~ . . ' . . . R+5 ' ~ . . . ' . . . . | R+5 ~ . . ' . . . R+5 ' ~ . . . ' . . . . | R+5 ~ . . ' . . . R+5 ' ~ . . . ' . . . . | R+5 ~ . . ' . . R+5 . ' R+5 . R+5 . ' R+5 ~ . . |
keysLHVel     : | 6 . . . ' . . . 5 ' . . . . ' . . . . | 6 . . . ' . . . 5 ' . . . . ' . . . . | 6 . . . ' . . . 5 ' . . . . ' . . . . | 6 . . . ' . . . 5 ' . . . . ' 6 . . . | 6 . . . ' . . . 5 ' . . . . ' . . . . | 6 . . . ' . . . 5 ' . . . . ' . . . . | 6 . . . ' . . . 5 ' . . . . ' . . . . | 6 . . . ' . . 6 . ' 6 . 6 . ' 7 . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . R+3+5 . ' . . . . ' R+3+5 . . . | R+3+5 ~ . . ' . . R+3+5 . ' . . . . ' R+3+5 . . . | R+3+5 ~ . . ' . . R+3+5 . ' . . 3+5+9 . ' R+3+5 . . . | R+3+5 ~ . . ' . . R+3+5 . ' . . . . ' R+3+5 . 3+5+8 . | R+3+5 ~ . . ' . . R+3+5 . ' . . . . ' R+3+5 . . . | R+3+5 ~ . . ' . . R+3+5 . ' . . . . ' R+3+5 . . . | R+3+5 ~ . . ' . . R+3+5 . ' . . . . ' R+3+5 . 3+5+9 . | R+3+5 ~ . . ' . . R+3+5 . ' R+3+5 . 3+5+8 . ' 3+5+9 ~ . . |
keysRHVel     : | 6 . . . ' . . 5 . ' . . . . ' 6 . . . | 6 . . . ' . . 5 . ' . . . . ' 6 . . . | 6 . . . ' . . 5 . ' . . 5 . ' 6 . . . | 6 . . . ' . . 5 . ' . . . . ' 6 . 6 . | 6 . . . ' . . 5 . ' . . . . ' 6 . . . | 6 . . . ' . . 5 . ' . . . . ' 6 . . . | 6 . . . ' . . 5 . ' . . . . ' 6 . 5 . | 6 . . . ' . . 6 . ' 6 . 7 . ' 8 . . . |```
Bars 1, 2, 5, and 6 anchor the sparse verse stab figure; bar 3 adds an add9 stab on the 'and' of 3 (1 step); bar 4 adds a beat-4 inversion lift; bar 7 adds an add9 echo on the 'and' of 4 (1 step); bar 8 pushes upward in 8th-note chord stabs into the chorus.

```pattern
style: popStabs
card: Pop/Keys/modern-pop
genre: Pop
subgenre: modern-pop
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | C | G | Am | F | C | G | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..84
keysLH[unison+12] : | R+8 ~ . . ' . . . R+8 ' ~ . R+8 ~ ' . . . . | R+8 ~ . . ' . . . R+8 ' ~ . R+8 ~ ' . . . . | R+8 ~ . . ' . . . R+8 ' ~ . R+8 ~ ' . . . . | R+8 ~ . . ' . . . R+8 ' ~ . R+8 ~ ' R+8 . . . | R+8 ~ . . ' . . . R+8 ' ~ . R+8 ~ ' . . . . | R+8 ~ . . ' . . . R+8 ' ~ . R+8 ~ ' . . . . | R+8 ~ . . ' . . . R+8 ' ~ . R+8 ~ ' . . R+8 . | R+8 ~ . . ' . . R+8 . ' R+8 . R+8 . ' R+8 ~ . . |
keysLHVel         : | 8 . . . ' . . . 7 ' . . 7 . ' . . . . | 8 . . . ' . . . 7 ' . . 7 . ' . . . . | 8 . . . ' . . . 7 ' . . 7 . ' . . . . | 8 . . . ' . . . 7 ' . . 7 . ' 7 . . . | 8 . . . ' . . . 7 ' . . 7 . ' . . . . | 8 . . . ' . . . 7 ' . . 7 . ' . . . . | 8 . . . ' . . . 7 ' . . 7 . ' . . 7 . | 8 . . . ' . . 7 . ' 7 . 8 . ' 8 . . . |
keysRH[triad]     : | 3+5+8 ~ . . ' . . 3+5+8 . ' . . 3+5+9 . ' 3+5+8 . . . | 3+5+8 ~ . . ' . . 3+5+8 . ' . . 3+5+9 . ' 3+5+8 . . . | 3+5+8 ~ . . ' . . 3+5+8 . ' . . 3+5+9 . ' 3+5+8 . 3+5+9 . | 3+5+8 ~ . . ' . . 3+5+8 . ' . . 3+5+9 . ' 3+5+8 . 5+8+9 . | 3+5+8 ~ . . ' . . 3+5+8 . ' . . 3+5+9 . ' 3+5+8 . . . | 3+5+8 ~ . . ' . . 3+5+8 . ' . . 3+5+9 . ' 3+5+8 . . . | 3+5+8 ~ . . ' . . 3+5+8 . ' 3+5+8 . 3+5+9 . ' 3+5+8 . . . | 3+5+8 ~ . . ' . . 3+5+8 . ' 3+5+8 . 3+5+9 . ' 5+8+9 ~ . . |
keysRHVel         : | 8 . . . ' . . 7 . ' . . 7 . ' 8 . . . | 8 . . . ' . . 7 . ' . . 7 . ' 8 . . . | 8 . . . ' . . 7 . ' . . 7 . ' 8 . 7 . | 8 . . . ' . . 7 . ' . . 7 . ' 8 . 8 . | 8 . . . ' . . 7 . ' . . 7 . ' 8 . . . | 8 . . . ' . . 7 . ' . . 7 . ' 8 . . . | 8 . . . ' . . 7 . ' 7 . 7 . ' 8 . . . | 8 . . . ' . . 7 . ' 8 . 8 . ' 9 . . . |```
Chorus8 lifts over verse8 with wider left-hand octaves, brighter upper inversions, higher velocity, and added beat-3 syncopation; bar 3 adds an 'and'-of-4 add9 echo (1 step), bar 4 adds a high beat-4 turnaround, bar 7 adds a beat-3 RH hit and 'and'-of-4 LH push (2 steps), and bar 8 builds strongly to the top voicing.

## 2. 80s-pop (Kantus id: `blockChords`)

```pattern
style: blockChords
card: Pop/Keys/80s-pop
genre: Pop
subgenre: 80s-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
register: MIDI 43..81
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ |
keysRHVel     : | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . . |
```
Classic 80s pop steady quarter-note block chords over warm half-note open fifths.

```pattern
style: blockChords
card: Pop/Keys/80s-pop
genre: Pop
subgenre: 80s-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
register: MIDI 43..81
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+4+5 ~ ~ ~ ' R+3+5 ~ R+3+5 ~ |
keysRHVel     : | 7 . . . ' 6 . . . ' 7 . . . ' 6 . 6 . |
```
Varies verseCell1 in 2 steps: inserts a signature 80s sus4 suspension on beat 3 resolving back to the triad on beat 4 with an 'and'-of-4 push.

```pattern
style: blockChords
card: Pop/Keys/80s-pop
genre: Pop
subgenre: 80s-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
register: MIDI 43..81
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ R+5 ~ |
keysLHVel     : | 7 . . . ' . . . . ' 7 . . . ' 7 . 7 . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+4+5 ~ 3+5+8 ~ ' 3+5+9 ~ 3+5+8 ~ |
keysRHVel     : | 7 . . . ' 6 . . . ' 7 . 7 . ' 8 . 7 . |
```
Holds steady block chords in beats 1-2, then lifts through a sus4-to-add9 8th-note cadence in beats 3-4.

```pattern
style: blockChords
card: Pop/Keys/80s-pop
genre: Pop
subgenre: 80s-pop
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 114-120
progression: | Am | F | C | G | Am | F | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 43..81
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ |
keysLHVel     : | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' 6 . . . | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' 6 . 7 . ' 7 . 8 . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+4+5 ~ ~ ~ ' R+3+5 ~ R+3+5 ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+4+5 ~ R+3+5 ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ 3+5+8 ~ | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+4+5 ~ 3+5+8 ~ ' 3+5+9 ~ 3+5+8 ~ |
keysRHVel     : | 6 . . . ' 5 . . . ' 6 . . . ' 5 . . . | 6 . . . ' 5 . . . ' 6 . . . ' 5 . . . | 6 . . . ' 5 . . . ' 6 . . . ' 5 . 6 . | 6 . . . ' 5 . . . ' 6 . . . ' 6 . 7 . | 6 . . . ' 5 . . . ' 6 . . . ' 5 . . . | 6 . . . ' 5 . . . ' 6 . . . ' 5 . . . | 6 . . . ' 5 . . . ' 6 . . . ' 5 . 6 . | 6 . . . ' 6 . . . ' 7 . 7 . ' 8 . 8 . |```
Bars 1, 2, 5, and 6 anchor the steady 80s quarter-note block chords; bar 3 adds a beat-3 sus4 and 'and'-of-4 push (2 steps); bar 4 plays a 1-beat sus4 resolution; bar 7 adds an 'and'-of-4 upper inversion pickup (1 step); bar 8 drives 8th-note chords into the chorus.

```pattern
style: blockChords
card: Pop/Keys/80s-pop
genre: Pop
subgenre: 80s-pop
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 114-120
progression: | C | G | Am | F | C | G | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..84
keysLH[unison+12] : | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ R+8 ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ R+8 ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ R+8 ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' R+8 ~ R+8 ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ R+8 ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ R+8 ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ R+8 ~ | R+8 ~ ~ ~ ' ~ ~ R+8 ~ ' R+8 ~ R+8 ~ ' R+8 ~ R+8 ~ |
keysLHVel         : | 8 . . . ' . . . . ' 7 . . . ' . . 7 . | 8 . . . ' . . . . ' 7 . . . ' . . 7 . | 8 . . . ' . . . . ' 7 . . . ' . . 7 . | 8 . . . ' . . . . ' 7 . . . ' 7 . 8 . | 8 . . . ' . . . . ' 7 . . . ' . . 7 . | 8 . . . ' . . . . ' 7 . . . ' . . 7 . | 8 . . . ' . . . . ' 7 . . . ' . . 7 . | 8 . . . ' . . 7 . ' 8 . 8 . ' 8 . 9 . |
keysRH[triad]     : | 3+5+8 ~ ~ ~ ' 3+5+8 ~ 3+5+8 ~ ' 3+5+9 ~ ~ ~ ' 3+5+8 ~ 3+5+8 ~ | 3+5+8 ~ ~ ~ ' 3+5+8 ~ 3+5+8 ~ ' 3+5+9 ~ ~ ~ ' 3+5+8 ~ 3+5+8 ~ | 3+5+8 ~ ~ ~ ' 3+5+8 ~ 3+5+8 ~ ' 3+5+9 ~ 3+5+8 ~ ' 3+5+8 ~ 3+5+8 ~ | 3+5+8 ~ ~ ~ ' 3+5+8 ~ 3+5+8 ~ ' 3+5+9 ~ ~ ~ ' 5+8+9 ~ 3+5+8 ~ | 3+5+8 ~ ~ ~ ' 3+5+8 ~ 3+5+8 ~ ' 3+5+9 ~ ~ ~ ' 3+5+8 ~ 3+5+8 ~ | 3+5+8 ~ ~ ~ ' 3+5+8 ~ 3+5+8 ~ ' 3+5+9 ~ ~ ~ ' 3+5+8 ~ 3+5+8 ~ | 3+5+8 ~ ~ ~ ' 3+5+8 ~ 3+5+8 ~ ' 3+5+9 ~ ~ ~ ' 3+5+8 ~ 5+8+9 ~ | 3+5+8 ~ ~ ~ ' 3+5+8 ~ 3+5+8 ~ ' 3+5+9 ~ 5+8+9 ~ ' 5+8+9 ~ 3+5+8 ~ |
keysRHVel         : | 8 . . . ' 7 . 7 . ' 8 . . . ' 7 . 7 . | 8 . . . ' 7 . 7 . ' 8 . . . ' 7 . 7 . | 8 . . . ' 7 . 7 . ' 8 . 7 . ' 7 . 7 . | 8 . . . ' 7 . 7 . ' 8 . . . ' 8 . 8 . | 8 . . . ' 7 . 7 . ' 8 . . . ' 7 . 7 . | 8 . . . ' 7 . 7 . ' 8 . . . ' 7 . 7 . | 8 . . . ' 7 . 7 . ' 8 . . . ' 7 . 8 . | 8 . . . ' 7 . 7 . ' 8 . 8 . ' 9 . 8 . |```
Chorus8 lifts over verse8 with fuller left-hand octaves, upbeat 8th-note chord pushes, bright add9 voicings, and louder velocity; bar 3 adds an 'and'-of-3 chord bounce (1 step), bar 4 lifts beat 4 to an upper add9, bar 7 lifts the 'and' of 4 (1 step), and bar 8 builds energetically in driving 8th-note blocks.

## 3. dance-pop (Kantus id: `rhythmicChords`)

```pattern
style: rhythmicChords
card: Pop/Keys/dance-pop
genre: Pop
subgenre: dance-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
register: MIDI 48..84
keysLH[mono]  : | R ~ . R ' . . R . ' . . . R ' . . . . |
keysLHVel     : | 7 . . 6 ' . . 7 . ' . . . 6 ' . . . . |
keysRH[triad] : | R+3+5 ~ . R+3+5 ' . . R+3+5 . ' . . . R+3+5 ' . . . . |
keysRHVel     : | 8 . . 7 ' . . 8 . ' . . . 7 ' . . . . |
```
Classic dance-pop 3+3+2-derived syncopated club piano rhythm hitting beat 1, 'a' of 1, 'and' of 2, and 'a' of 3.

```pattern
style: rhythmicChords
card: Pop/Keys/dance-pop
genre: Pop
subgenre: dance-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
register: MIDI 48..84
keysLH[mono]  : | R ~ . R ' . . R . ' . . . R ' . . R . |
keysLHVel     : | 7 . . 6 ' . . 7 . ' . . . 6 ' . . 7 . |
keysRH[triad] : | R+3+5 ~ . R+3+5 ' . . R+3+5 . ' . . . R+3+5 ' . . 3+5+8 . |
keysRHVel     : | 8 . . 7 ' . . 8 . ' . . . 7 ' . . 8 . |
```
Varies verseCell1 in 1 step: adds an energetic upbeat chord anticipation on the 'and' of 4.

```pattern
style: rhythmicChords
card: Pop/Keys/dance-pop
genre: Pop
subgenre: dance-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
register: MIDI 48..84
keysLH[mono]  : | R ~ . R ' . . R . ' R . R . ' . . . . |
keysLHVel     : | 7 . . 6 ' . . 7 . ' 7 . 8 . ' . . . . |
keysRH[triad] : | R+3+5 ~ . R+3+5 ' . . R+3+5 . ' R+3+5 . 3+5+8 . ' . . . . |
keysRHVel     : | 8 . . 7 ' . . 8 . ' 8 . 9 . ' . . . . |
```
Holds the syncopated club rhythm in beats 1-2, fires two rising beat-3 punches, and cuts silent on beat 4 before the drop.

```pattern
style: rhythmicChords
card: Pop/Keys/dance-pop
genre: Pop
subgenre: dance-pop
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-124
progression: | Am | F | C | G | Am | F | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..84
keysLH[mono]  : | R ~ . . ' . . R . ' . . . R ' . . . . | R ~ . . ' . . R . ' . . . R ' . . . . | R ~ . R ' . . R . ' . . . R ' . . . . | R ~ . . ' . . R . ' . . . R ' . . R . | R ~ . . ' . . R . ' . . . R ' . . . . | R ~ . . ' . . R . ' . . . R ' . . . . | R ~ . . ' . . R . ' . . . R ' . . R . | R ~ . . ' . . R . ' R . R . ' . . . . |
keysLHVel     : | 6 . . . ' . . 6 . ' . . . 5 ' . . . . | 6 . . . ' . . 6 . ' . . . 5 ' . . . . | 6 . . 5 ' . . 6 . ' . . . 5 ' . . . . | 6 . . . ' . . 6 . ' . . . 5 ' . . 6 . | 6 . . . ' . . 6 . ' . . . 5 ' . . . . | 6 . . . ' . . 6 . ' . . . 5 ' . . . . | 6 . . . ' . . 6 . ' . . . 5 ' . . 6 . | 6 . . . ' . . 6 . ' 7 . 8 . ' . . . . |
keysRH[triad] : | R+3+5 ~ . . ' . . R+3+5 . ' . . . R+3+5 ' . . . . | R+3+5 ~ . . ' . . R+3+5 . ' . . . R+3+5 ' . . . . | R+3+5 ~ . R+3+5 ' . . R+3+5 . ' . . . R+3+5 ' . . . . | R+3+5 ~ . . ' . . R+3+5 . ' . . . R+3+5 ' . . 3+5+8 . | R+3+5 ~ . . ' . . R+3+5 . ' . . . R+3+5 ' . . . . | R+3+5 ~ . . ' . . R+3+5 . ' . . . R+3+5 ' . . . . | R+3+5 ~ . . ' . . R+3+5 . ' . . . R+3+5 ' . . 3+5+9 . | R+3+5 ~ . . ' . . R+3+5 . ' R+3+5 . 3+5+8 . ' . . . . |
keysRHVel     : | 6 . . . ' . . 6 . ' . . . 6 ' . . . . | 6 . . . ' . . 6 . ' . . . 6 ' . . . . | 6 . . 6 ' . . 6 . ' . . . 6 ' . . . . | 6 . . . ' . . 6 . ' . . . 6 ' . . 7 . | 6 . . . ' . . 6 . ' . . . 6 ' . . . . | 6 . . . ' . . 6 . ' . . . 6 ' . . . . | 6 . . . ' . . 6 . ' . . . 6 ' . . 7 . | 6 . . . ' . . 6 . ' 8 . 8 . ' . . . . |```
Bars 1, 2, 5, and 6 keep a sleek, restrained dance-pop verse comp; bar 3 adds the 'a'-of-1 syncopated push (1 step); bar 4 adds an 'and'-of-4 turnaround; bar 7 adds an add9 anticipation on the 'and' of 4 (1 step); bar 8 hits two rising beat-3 stabs and drops silent on beat 4 before the chorus drop.

```pattern
style: rhythmicChords
card: Pop/Keys/dance-pop
genre: Pop
subgenre: dance-pop
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-124
progression: | C | G | Am | F | C | G | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..88
keysLH[unison+12] : | R+8 ~ . R+8 ' . . R+8 . ' . . . R+8 ' . . R+8 . | R+8 ~ . R+8 ' . . R+8 . ' . . . R+8 ' . . R+8 . | R+8 ~ . R+8 ' . . R+8 . ' . . R+8 R+8 ' . . R+8 . | R+8 ~ . R+8 ' . . R+8 . ' . . . R+8 ' R+8 . R+8 . | R+8 ~ . R+8 ' . . R+8 . ' . . . R+8 ' . . R+8 . | R+8 ~ . R+8 ' . . R+8 . ' . . . R+8 ' . . R+8 . | R+8 ~ . R+8 ' . . R+8 . ' R+8 . . R+8 ' . . R+8 . | R+8 ~ . R+8 ' . . R+8 . ' R+8 . R+8 . ' R+8 . . . |
keysLHVel         : | 8 . . 7 ' . . 8 . ' . . . 7 ' . . 8 . | 8 . . 7 ' . . 8 . ' . . . 7 ' . . 8 . | 8 . . 7 ' . . 8 . ' . . 7 7 ' . . 8 . | 8 . . 7 ' . . 8 . ' . . . 7 ' 8 . 8 . | 8 . . 7 ' . . 8 . ' . . . 7 ' . . 8 . | 8 . . 7 ' . . 8 . ' . . . 7 ' . . 8 . | 8 . . 7 ' . . 8 . ' 8 . . 7 ' . . 8 . | 8 . . 7 ' . . 8 . ' 8 . 8 . ' 9 . . . |
keysRH[triad]     : | 3+5+8 ~ . 3+5+8 ' . . 3+5+8 . ' . . . 3+5+9 ' . . 3+5+8 . | 3+5+8 ~ . 3+5+8 ' . . 3+5+8 . ' . . . 3+5+9 ' . . 3+5+8 . | 3+5+8 ~ . 3+5+8 ' . . 3+5+8 . ' . . 3+5+8 3+5+9 ' . . 3+5+8 . | 3+5+8 ~ . 3+5+8 ' . . 3+5+8 . ' . . . 3+5+9 ' 5+8+9 . 3+5+8 . | 3+5+8 ~ . 3+5+8 ' . . 3+5+8 . ' . . . 3+5+9 ' . . 3+5+8 . | 3+5+8 ~ . 3+5+8 ' . . 3+5+8 . ' . . . 3+5+9 ' . . 3+5+8 . | 3+5+8 ~ . 3+5+8 ' . . 3+5+8 . ' 3+5+8 . . 3+5+9 ' . . 3+5+8 . | 3+5+8 ~ . 3+5+8 ' . . 3+5+8 . ' 3+5+8 . 3+5+9 . ' 5+8+9 . . . |
keysRHVel         : | 8 . . 7 ' . . 8 . ' . . . 8 ' . . 8 . | 8 . . 7 ' . . 8 . ' . . . 8 ' . . 8 . | 8 . . 7 ' . . 8 . ' . . 7 8 ' . . 8 . | 8 . . 7 ' . . 8 . ' . . . 8 ' 8 . 8 . | 8 . . 7 ' . . 8 . ' . . . 8 ' . . 8 . | 8 . . 7 ' . . 8 . ' . . . 8 ' . . 8 . | 8 . . 7 ' . . 8 . ' 8 . . 8 ' . . 8 . | 8 . . 7 ' . . 8 . ' 8 . 9 . ' 9 . . . |```
Chorus8 lifts over verse8 with octave left hand, denser 5-hit club-piano syncopation, brighter upper inversions, and stronger velocity; bar 3 adds a 16th double stab on the 'and' of 3 (1 step), bar 4 lifts beat 4, bar 7 adds a beat-3 accent (1 step), and bar 8 punches up to beat 4 before clearing the air.

## 4. synth-pop

```pattern
style: synth-pop
card: Pop/Keys/synth-pop
genre: Pop
subgenre: synth-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-124
register: MIDI 48..81
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' . . . . ' . . . . |
keysRH[triad] : | R+2+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel     : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
Minimalist airy synth-pop keyboard figure pairing a sustained open fifth with a clean sus2-to-triad half-note shimmer.

```pattern
style: synth-pop
card: Pop/Keys/synth-pop
genre: Pop
subgenre: synth-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-124
register: MIDI 48..81
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' . . . . ' . . . . |
keysRH[triad] : | R+2+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ R+3+5 ~ |
keysRHVel     : | 6 . . . ' . . . . ' 6 . . . ' . . 5 . |
```
Varies verseCell1 in 1 step: adds a gentle upbeat anticipation on the 'and' of 4.

```pattern
style: synth-pop
card: Pop/Keys/synth-pop
genre: Pop
subgenre: synth-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-124
register: MIDI 48..81
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ . . |
keysLHVel     : | 6 . . . ' . . . . ' 6 . . . ' 7 . . . |
keysRH[triad] : | R+2+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ 3+5+8 ~ ' 3+5+9 ~ . . |
keysRHVel     : | 6 . . . ' . . . . ' 6 . 7 . ' 7 . . . |
```
Holds the minimal synth-pop bed in beats 1-2, then chimes cleanly upward across beats 3 and 4.

## 5. indie-pop

```pattern
style: indie-pop
card: Pop/Keys/indie-pop
genre: Pop
subgenre: indie-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-136
register: MIDI 45..84
keysLH[mono]  : | R . . . ' . . 5 . ' R . . . ' . . . . |
keysLHVel     : | 6 . . . ' . . 5 . ' 6 . . . ' . . . . |
keysRH[triad] : | R+3+5 . . . ' R+3+5 . R+3+5 . ' . . R+3+5 . ' R+3+5 . . . |
keysRHVel     : | 7 . . . ' 6 . 6 . ' . . 7 . ' 6 . . . |
```
Playful, dry staccato upright/Wurlitzer indie-pop comp with buoyant offbeat bounces.

```pattern
style: indie-pop
card: Pop/Keys/indie-pop
genre: Pop
subgenre: indie-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-136
register: MIDI 45..84
keysLH[mono]  : | R . . . ' . . 5 . ' R . . . ' . . 5 . |
keysLHVel     : | 6 . . . ' . . 5 . ' 6 . . . ' . . 5 . |
keysRH[triad] : | R+3+5 . . . ' R+3+5 . R+3+5 . ' . . R+3+5 . ' R+3+5 . 3+5+8 . |
keysRHVel     : | 7 . . . ' 6 . 6 . ' . . 7 . ' 6 . 7 . |
```
Varies verseCell1 in 1 step: adds an upbeat bass-and-chord bounce on the 'and' of 4.

```pattern
style: indie-pop
card: Pop/Keys/indie-pop
genre: Pop
subgenre: indie-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-136
register: MIDI 45..84
keysLH[mono]  : | R . . . ' . . 5 . ' 5 . 6 . ' 7 . . . |
keysLHVel     : | 6 . . . ' . . 5 . ' 6 . 6 . ' 7 . . . |
keysRH[triad] : | R+3+5 . . . ' R+3+5 . R+3+5 . ' R+3+5 . 3+5+8 . ' 3+5+9 . 3+5+8 . |
keysRHVel     : | 7 . . . ' 6 . 6 . ' 7 . 7 . ' 8 . 7 . |
```
Maintains the bouncy staccato groove in beats 1-2, then walks briskly upward in beats 3-4.

## 6. acoustic-pop (Kantus id: `brokenChords`)

```pattern
style: brokenChords
card: Pop/Keys/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-112
register: MIDI 36..81
keysLH[mono] : | R ~ ~ ~ ' 5 ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' 4 . . . ' 5 . . . ' . . . . |
keysRH[mono]  : | 3 ~ 5 ~ ' 8 ~ 5 ~ ' 3 ~ 5 ~ ' 8 ~ 5 ~ |
keysRHVel     : | 5 . 4 . ' 6 . 4 . ' 5 . 4 . ' 6 . 4 . |
```
Warm flowing acoustic-pop broken-chord arpeggio over a gentle broken root-fifth left hand.

```pattern
style: brokenChords
card: Pop/Keys/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-112
register: MIDI 36..81
keysLH[mono] : | R ~ ~ ~ ' 5 ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' 4 . . . ' 5 . . . ' . . . . |
keysRH[mono]  : | 3 ~ 5 ~ ' 8 ~ 5 ~ ' 9 ~ 5 ~ ' 8 ~ 5 ~ |
keysRHVel     : | 5 . 4 . ' 6 . 4 . ' 6 . 4 . ' 6 . 4 . |
```
Varies verseCell1 in 1 step: colors beat 3 with a warm lyrical 9th peak.

```pattern
style: brokenChords
card: Pop/Keys/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-112
register: MIDI 36..81
keysLH[mono] : | R ~ ~ ~ ' 5 ~ ~ ~ ' R ~ ~ ~ ' 5 ~ ~ ~ |
keysLHVel     : | 6 . . . ' 4 . . . ' 5 . . . ' 5 . . . |
keysRH[mono]  : | 3 ~ 5 ~ ' 8 ~ 5 ~ ' 3 ~ 5 ~ ' 9 ~ 8 ~ |
keysRHVel     : | 5 . 4 . ' 6 . 4 . ' 5 . 4 . ' 6 . 6 . |
```
Continues the warm arpeggio in beats 1-2, then resolves with a gentle 9-to-8 top-voice singing turnaround in beat 4.

```pattern
style: brokenChords
card: Pop/Keys/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-108
progression: | Am | F | C | G | Am | F | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..81
keysLH[mono] : | R ~ ~ ~ ' 5 ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' 5 ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' 5 ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' 5 ~ ~ ~ ' R ~ ~ ~ ' 5 ~ ~ ~ | R ~ ~ ~ ' 5 ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' 5 ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' 5 ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' 5 ~ ~ ~ ' R ~ ~ ~ ' 5 ~ R ~ |
keysLHVel     : | 5 . . . ' 4 . . . ' 5 . . . ' . . . . | 5 . . . ' 4 . . . ' 5 . . . ' . . . . | 5 . . . ' 4 . . . ' 5 . . . ' . . . . | 5 . . . ' 4 . . . ' 5 . . . ' 5 . . . | 5 . . . ' 4 . . . ' 5 . . . ' . . . . | 5 . . . ' 4 . . . ' 5 . . . ' . . . . | 5 . . . ' 4 . . . ' 5 . . . ' . . . . | 5 . . . ' 4 . . . ' 5 . . . ' 6 . 6 . |
keysRH[mono]  : | 3 ~ 5 ~ ' 8 ~ 5 ~ ' 3 ~ 5 ~ ' 8 ~ 5 ~ | 3 ~ 5 ~ ' 8 ~ 5 ~ ' 3 ~ 5 ~ ' 8 ~ 5 ~ | 3 ~ 5 ~ ' 8 ~ 5 ~ ' 9 ~ 5 ~ ' 8 ~ 5 ~ | 3 ~ 5 ~ ' 8 ~ 5 ~ ' 3 ~ 5 ~ ' 9 ~ 8 ~ | 3 ~ 5 ~ ' 8 ~ 5 ~ ' 3 ~ 5 ~ ' 8 ~ 5 ~ | 3 ~ 5 ~ ' 8 ~ 5 ~ ' 3 ~ 5 ~ ' 8 ~ 5 ~ | 3 ~ 5 ~ ' 8 ~ 5 ~ ' 3 ~ 5 ~ ' 9 ~ 5 ~ | 3 ~ 5 ~ ' 8 ~ 5 ~ ' 5 ~ 8 ~ ' 9 ~ 8 ~ |
keysRHVel     : | 5 . 4 . ' 6 . 4 . ' 5 . 4 . ' 6 . 4 . | 5 . 4 . ' 6 . 4 . ' 5 . 4 . ' 6 . 4 . | 5 . 4 . ' 6 . 4 . ' 6 . 4 . ' 6 . 4 . | 5 . 4 . ' 6 . 4 . ' 5 . 4 . ' 6 . 6 . | 5 . 4 . ' 6 . 4 . ' 5 . 4 . ' 6 . 4 . | 5 . 4 . ' 6 . 4 . ' 5 . 4 . ' 6 . 4 . | 5 . 4 . ' 6 . 4 . ' 5 . 4 . ' 6 . 4 . | 5 . 4 . ' 6 . 4 . ' 6 . 6 . ' 7 . 7 . |```
Bars 1, 2, 5, and 6 sustain the flowing acoustic-pop arpeggio; bar 3 colors beat 3 with a 9th (1 step); bar 4 plays a gentle 9-8 cadence; bar 7 touches the 9th on beat 4 (1 step); bar 8 rises smoothly 5-8-9-8 with left-hand momentum into the chorus.

```pattern
style: brokenChords
card: Pop/Keys/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-108
progression: | C | G | Am | F | C | G | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..84
keysLH[unison+12] : | R+8 ~ ~ ~ ' 5 ~ ~ ~ ' R+8 ~ ~ ~ ' 5 ~ ~ ~ | R+8 ~ ~ ~ ' 5 ~ ~ ~ ' R+8 ~ ~ ~ ' 5 ~ ~ ~ | R+8 ~ ~ ~ ' 5 ~ ~ ~ ' R+8 ~ ~ ~ ' 5 ~ ~ ~ | R+8 ~ ~ ~ ' 5 ~ ~ ~ ' R+8 ~ ~ ~ ' 5 ~ R+8 ~ | R+8 ~ ~ ~ ' 5 ~ ~ ~ ' R+8 ~ ~ ~ ' 5 ~ ~ ~ | R+8 ~ ~ ~ ' 5 ~ ~ ~ ' R+8 ~ ~ ~ ' 5 ~ ~ ~ | R+8 ~ ~ ~ ' 5 ~ ~ ~ ' R+8 ~ ~ ~ ' 5 ~ ~ ~ | R+8 ~ ~ ~ ' 5 ~ ~ ~ ' R+8 ~ 5 ~ ' R+8 ~ R+8 ~ |
keysLHVel         : | 7 . . . ' 5 . . . ' 7 . . . ' 5 . . . | 7 . . . ' 5 . . . ' 7 . . . ' 5 . . . | 7 . . . ' 5 . . . ' 7 . . . ' 5 . . . | 7 . . . ' 5 . . . ' 7 . . . ' 6 . 7 . | 7 . . . ' 5 . . . ' 7 . . . ' 5 . . . | 7 . . . ' 5 . . . ' 7 . . . ' 5 . . . | 7 . . . ' 5 . . . ' 7 . . . ' 5 . . . | 7 . . . ' 5 . . . ' 7 . 6 . ' 7 . 8 . |
keysRH[triad]     : | 3+5+8 ~ 3+5+8 ~ ' 3+5+8 ~ 3+5+8 ~ ' 3+5+9 ~ 3+5+8 ~ ' 3+5+8 ~ 3+5+8 ~ | 3+5+8 ~ 3+5+8 ~ ' 3+5+8 ~ 3+5+8 ~ ' 3+5+9 ~ 3+5+8 ~ ' 3+5+8 ~ 3+5+8 ~ | 3+5+8 ~ 3+5+8 ~ ' 3+5+8 ~ 3+5+8 ~ ' 3+5+9 ~ 5+8+9 ~ ' 3+5+8 ~ 3+5+8 ~ | 3+5+8 ~ 3+5+8 ~ ' 3+5+8 ~ 3+5+8 ~ ' 3+5+9 ~ 3+5+8 ~ ' 5+8+9 ~ 3+5+8 ~ | 3+5+8 ~ 3+5+8 ~ ' 3+5+8 ~ 3+5+8 ~ ' 3+5+9 ~ 3+5+8 ~ ' 3+5+8 ~ 3+5+8 ~ | 3+5+8 ~ 3+5+8 ~ ' 3+5+8 ~ 3+5+8 ~ ' 3+5+9 ~ 3+5+8 ~ ' 3+5+8 ~ 3+5+8 ~ | 3+5+8 ~ 3+5+8 ~ ' 3+5+8 ~ 3+5+8 ~ ' 3+5+9 ~ 3+5+8 ~ ' 3+5+8 ~ 5+8+9 ~ | 3+5+8 ~ 3+5+8 ~ ' 3+5+8 ~ 3+5+8 ~ ' 3+5+9 ~ 5+8+9 ~ ' 5+8+9 ~ 3+5+8 ~ |
keysRHVel         : | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 7 . 6 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 7 . 7 . | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 5 . | 7 . 5 . ' 6 . 5 . ' 7 . 5 . ' 6 . 6 . | 7 . 5 . ' 6 . 5 . ' 7 . 7 . ' 8 . 8 . |```
Chorus8 lifts over verse8 with warm left-hand octaves and fuller right-hand chord pulses; bar 3 pops the 'and' of 3 to an upper chord (1 step), bar 4 lifts beat 4 to an upper add9, bar 7 lifts the 'and' of 4 (1 step), and bar 8 swells cleanly through beats 3-4.

## 7. power-ballad

```pattern
style: power-ballad
card: Pop/Keys/power-ballad
genre: Pop
subgenre: power-ballad
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 33..86
keysLH[unison+12] : | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel         : | 8 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad]     : | R+3+5 ~ R+3+5 ~ ' R+3+5 ~ R+3+5 ~ ' R+3+5 ~ R+3+5 ~ ' R+3+5 ~ R+3+5 ~ |
keysRHVel         : | 8 . 5 . ' 7 . 5 . ' 8 . 5 . ' 7 . 5 . |
```
Sweeping concert-grand power-ballad chorus accompaniment combining deep left-hand octaves with pulsing right-hand chords and soft chord echoes.

```pattern
style: power-ballad
card: Pop/Keys/power-ballad
genre: Pop
subgenre: power-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 33..86
keysLH[unison+12] : | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel         : | 8 . . . ' . . . . ' 7 . . . ' . . . . |
keysRH[triad]     : | R+3+5 ~ R+3+5 ~ ' R+3+5 ~ R+3+5 ~ ' R+4+5 ~ R+4+5 ~ ' R+3+5 ~ R+3+5 ~ |
keysRHVel         : | 8 . 5 . ' 7 . 5 . ' 8 . 5 . ' 7 . 6 . |
```
Varies verseCell1 in 2 steps: adds a dramatic beat-3 sus4 swell and a singing chord pickup on the 'and' of 4.

```pattern
style: power-ballad
card: Pop/Keys/power-ballad
genre: Pop
subgenre: power-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 33..86
keysLH[unison+12] : | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' R+8 ~ R+8 ~ |
keysLHVel         : | 8 . . . ' . . . . ' 8 . . . ' 8 . 9 . |
keysRH[triad]     : | R+3+5 ~ R+3+5 ~ ' R+3+5 ~ R+3+5 ~ ' R+4+5 ~ 3+5+8 ~ ' 3+5+9 ~ 5+8+9 ~ |
keysRHVel         : | 8 . 5 . ' 7 . 5 . ' 8 . 8 . ' 9 . 9 . |
```
Sustains the grand ballad motion in beats 1-2, then swells upward across beats 3-4 into the next big downbeat.

## 8. k-pop

```pattern
style: k-pop
card: Pop/Keys/k-pop
genre: Pop
subgenre: k-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 45..84
keysLH[shell] : | R+7 ~ . . ' . . . R+7 ' . . R+7 . ' . . . . |
keysLHVel     : | 7 . . . ' . . . 6 ' . . 7 . ' . . . . |
keysRH[triad] : | 3+5+9 ~ . . ' . . . 3+5+9 ' . . 3+5+9 . ' . . . . |
keysRHVel     : | 8 . . . ' . . . 7 ' . . 8 . ' . . . . |
```
Sharp, glossy K-pop extended-chord stabs (maj9/m9) locking to beat 1, the 'a' of 2, and 'and' of 3 with a crisp silent beat 4.

```pattern
style: k-pop
card: Pop/Keys/k-pop
genre: Pop
subgenre: k-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 45..84
keysLH[shell] : | R+7 ~ . . ' . . . R+7 ' . . R+7 . ' . . R+7 . |
keysLHVel     : | 7 . . . ' . . . 6 ' . . 7 . ' . . 6 . |
keysRH[triad] : | 3+5+9 ~ . . ' . . . 3+5+9 ' . . 3+5+9 . ' . . 5+9+13 . |
keysRHVel     : | 8 . . . ' . . . 7 ' . . 8 . ' . . 7 . |
```
Varies verseCell1 in 1 step: adds a sparkling 13th chord stab on the 'and' of 4.

```pattern
style: k-pop
card: Pop/Keys/k-pop
genre: Pop
subgenre: k-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 45..84
keysLH[shell] : | R+7 ~ . . ' . . . R+7 ' R+7 . R+7 . ' . . . . |
keysLHVel     : | 7 . . . ' . . . 6 ' 8 . 8 . ' . . . . |
keysRH[triad] : | 3+5+9 ~ . . ' . . . 3+5+9 ' 3+5+9 . 5+9+13 . ' . . . . |
keysRHVel     : | 8 . . . ' . . . 7 ' 8 . 9 . ' . . . . |
```
Syncopates through beat 2, hits two crisp rising upper-extension punches on beat 3, and executes a hard beat-4 stop into the chorus.

## 9. j-pop

```pattern
style: j-pop
card: Pop/Keys/j-pop
genre: Pop
subgenre: j-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 45..91
keysLH[mono] : | R . . . ' . . R . ' R . . . ' . . 5 . |
keysLHVel     : | 7 . . . ' . . 6 . ' 7 . . . ' . . 6 . |
keysRH[triad] : | 3+5+8 . 3+5+8 . ' . . 3+5+9 . ' 3+5+8 . 3+5+8 . ' . . 3+5+9 . |
keysRHVel     : | 8 . 6 . ' . . 7 . ' 8 . 6 . ' . . 7 . |
```
Bright, sparkling J-pop piano comping with crisp upbeat add9 pushes and nimble root-fifth left-hand bounce.

```pattern
style: j-pop
card: Pop/Keys/j-pop
genre: Pop
subgenre: j-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 45..91
keysLH[mono] : | R . . . ' . . R . ' R . . . ' . . 5 . |
keysLHVel     : | 7 . . . ' . . 6 . ' 7 . . . ' . . 6 . |
keysRH[triad] : | 3+5+8 . 3+5+8 . ' . . 3+5+9 . ' 3+5+8 . 5+8+9 . ' 3+5+8 . 3+5+9 . |
keysRHVel     : | 8 . 6 . ' . . 7 . ' 8 . 7 . ' 7 . 8 . |
```
Varies verseCell1 in 2 steps: lifts the 'and' of 3 to an upper add9 and fills beat 4 with a brisk rhythmic push.

```pattern
style: j-pop
card: Pop/Keys/j-pop
genre: Pop
subgenre: j-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 45..91
keysLH[mono] : | R . . . ' . . R . ' R . R . ' R . . . |
keysLHVel     : | 7 . . . ' . . 6 . ' 7 . 8 . ' 8 . . . |
keysRH[triad] : | 3+5+8 . 3+5+8 . ' . . 3+5+9 . ' 3+5+8 . 5+8+9 . ' 5+8+9 . 5+8+9 . |
keysRHVel     : | 8 . 6 . ' . . 7 . ' 8 . 8 . ' 9 . 8 . |
```
Drives the bright comping through beat 2, then sparkles upward into a high beat-4 B-Melo/Sabi pickup.

## 10. city-pop

```pattern
style: city-pop
card: Pop/Keys/city-pop
genre: Pop
subgenre: city-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-116
register: MIDI 48..84
keysLH[shell] : | 3+7 ~ ~ ~ ' ~ ~ 3+7 ~ ' ~ ~ ~ ~ ' ~ ~ 3+7 ~ |
keysLHVel     : | 6 . . . ' . . 5 . ' . . . . ' . . 5 . |
keysRH[triad] : | 5+9+13 ~ ~ ~ ' ~ ~ 5+9+13 ~ ' ~ ~ ~ ~ ' . . 5+9+13 ~ |
keysRHVel     : | 6 . . . ' . . 6 . ' . . . . ' . . 6 . |
```
Breezy Tokyo city-pop Rhodes/DX7 comping using smooth rootless left-hand 3+7 shells and silky right-hand 5+9+13 extensions on beat 1, the 'and' of 2, and the 'and' of 4.

```pattern
style: city-pop
card: Pop/Keys/city-pop
genre: Pop
subgenre: city-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-116
register: MIDI 48..84
keysLH[shell] : | 3+7 ~ ~ ~ ' ~ ~ 3+7 ~ ' ~ ~ ~ ~ ' ~ ~ 3+7 ~ |
keysLHVel     : | 6 . . . ' . . 5 . ' . . . . ' . . 5 . |
keysRH[triad] : | 5+9+13 ~ ~ ~ ' ~ ~ 5+9+13 ~ ' ~ ~ . 5+9+11 ' . . 5+9+13 ~ |
keysRHVel     : | 6 . . . ' . . 6 . ' . . . 5 ' . . 6 . |
```
Varies verseCell1 in 1 step: adds a gentle 16th-note 11th color anticipation on the 'a' of 3.

```pattern
style: city-pop
card: Pop/Keys/city-pop
genre: Pop
subgenre: city-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-116
register: MIDI 48..84
keysLH[shell] : | 3+7 ~ ~ ~ ' ~ ~ 3+7 ~ ' 3+b7 ~ ~ ~ ' 3+b7 ~ . . |
keysLHVel     : | 6 . . . ' . . 5 . ' 6 . . . ' 6 . . . |
keysRH[triad] : | 5+9+13 ~ ~ ~ ' ~ ~ 5+9+13 ~ ' 5+9+11 ~ 5+9+13 ~ ' 5+9+13 ~ . . |
keysRHVel     : | 6 . . . ' . . 6 . ' 6 . 7 . ' 7 . . . |
```
Glides on the silky shell comp in beats 1-2, then executes a smooth V11-to-V13 jazz-pop turnaround in beats 3-4.
