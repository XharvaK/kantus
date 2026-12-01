# Gospel / Keys: Pattern Figures

Structure-only idiomatic keyboard figures for all six Gospel styles. No open dataset covers gospel keys (see `sources.md`); timing and velocity feel must come from recordings.

## 1. traditional-gospel (Kantus id: `gospelSoul`)

```pattern
style: gospelSoul
card: Gospel/Keys/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-84
register: MIDI 36..84
keysLH[open5]   : | R+5 . . . ' . . . . ' R+5 . . . ' . . . . |
keysLHVel       : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[cluster] : | R+3+5 . . . ' . . 3+5+9 . ' R+3+5 . . . ' . . 3+5+9 . |
keysRHVel       : | 7 . . . ' . . 5 . ' 6 . . . ' . . 5 . |
```
Traditional gospel comp: left hand holds the root and fifth on 1 and 3, right hand plays a triad on 1 and 3 with a ninth-colour push on the 'and' of 2 and the 'and' of 4.

```pattern
style: gospelSoul
card: Gospel/Keys/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-84
register: MIDI 36..84
keysLH[open5]   : | R+5 . . . ' . . . . ' R+5 . . . ' . . . . |
keysLHVel       : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[cluster] : | R+3+5 . . . ' . . 3+5+9 . ' R+3+b7+9 . . . ' . . 4+6+9 . |
keysRHVel       : | 7 . . . ' . . 5 . ' 7 . . . ' . . 6 . |
```
Varies verseCell1 in 2 steps: the beat-3 chord opens to a four-note dominant cluster and the last push becomes a fourth-based passing chord.

```pattern
style: gospelSoul
card: Gospel/Keys/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-84
register: MIDI 36..84
keysLH[open5]   : | R+5 . . . ' . . . . ' R+5 . . . ' R+5 . . . |
keysLHVel       : | 6 . . . ' . . . . ' 5 . . . ' 6 . . . |
keysRH[cluster] : | R+3+5 . . . ' . . 3+5+9 . ' R+3+5 . . 3+5+9 ' . . 4+6+9 . |
keysRHVel       : | 7 . . . ' . . 5 . ' 6 . . 6 ' . . 7 . |
```
Keeps the comp on beats 1 and 2, then walks the right hand up through the ninth and a fourth-based passing chord across beats 3 and 4.

```pattern
style: gospelSoul
card: Gospel/Keys/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
progression: | Eb | Cm7 | Fm7 | Bb7 | Eb | Ab | Eb | Bb7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..84
keysLH[open5] : | R+5 . . . ' . . . . ' R+5 . . . ' . . . . | R+5 . . . ' . . . . ' R+5 . . . ' . . . . | R+5 . . . ' . . . . ' R+5 . . . ' . . . . | R+5 . . . ' . . . . ' R+5 . . . ' . . . . | R+5 . . . ' . . . . ' R+5 . . . ' . . . . | R+5 . . . ' . . . . ' R+5 . . . ' . . . . | R+5 . . . ' . . . . ' R+5 . . . ' . . . . | R+5 . . . ' . . . . ' R+5 . . . ' . . . . |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[triad] : | R+3+5 . . . ' . . 3+5+9 . ' R+3+5 . . . ' . . 3+5+9 . | R+3+5 . . . ' . . 3+5+9 . ' R+3+5 . . . ' . . 3+5+9 . | R+3+5 . . . ' . . 4+6+9 . ' R+3+5 . . . ' . . 3+5+9 . | R+3+5 . . . ' . . 3+5+9 . ' R+3+5 . . . ' 4+6+9 . 3+5+9 . | R+3+5 . . . ' . . 3+5+9 . ' R+3+5 . . . ' . . 3+5+9 . | R+3+5 . . . ' . . 3+5+9 . ' R+3+5 . . . ' . . 3+5+9 . | R+3+5 . . . ' . . 4+6+9 . ' R+3+5 . . . ' . . 3+5+9 . | R+3+5 . . . ' . . 3+5+9 . ' R+3+5 . 3+5+9 . ' 4+6+9 . 5+b7+9 . |
keysRHVel     : | 7 . . . ' . . 5 . ' 6 . . . ' . . 5 . | 7 . . . ' . . 5 . ' 6 . . . ' . . 5 . | 7 . . . ' . . 6 . ' 6 . . . ' . . 5 . | 7 . . . ' . . 5 . ' 6 . . . ' 6 . 6 . | 7 . . . ' . . 5 . ' 6 . . . ' . . 5 . | 7 . . . ' . . 5 . ' 6 . . . ' . . 5 . | 7 . . . ' . . 6 . ' 6 . . . ' . . 5 . | 7 . . . ' . . 6 . ' 7 . 6 . ' 7 . 8 . |```
Bars 1, 2, 5 and 6 hold the organ comp; bar 3 turns the push into a fourth-based passing chord (1 step); bar 4 adds a fourth chord in its last beat; bar 7 repeats the passing chord (1 step); bar 8 walks up through the ninth to a V7 stack into the chorus.

```pattern
style: gospelSoul
card: Gospel/Keys/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
progression: | Ab | Bb | Eb | Cm7 | Fm7 | Bb7 | Eb | Bb7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..84
keysLH[open5]   : | R+5 . . . ' R+5 . . . ' R+5 . . . ' R+5 . . . | R+5 . . . ' R+5 . . . ' R+5 . . . ' R+5 . . . | R+5 . . . ' R+5 . . . ' R+5 . . . ' R+5 . . . | R+5 . . . ' R+5 . . . ' R+5 . . . ' R+5 . . . | R+5 . . . ' R+5 . . . ' R+5 . . . ' R+5 . . . | R+5 . . . ' R+5 . . . ' R+5 . . . ' R+5 . . . | R+5 . . . ' R+5 . . . ' R+5 . . . ' R+5 . . . | R+5 . . . ' R+5 . . . ' R+5 . . . ' R+5 . . . |
keysLHVel       : | 8 . . . ' 7 . . . ' 7 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 7 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 7 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 7 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 7 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 7 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 7 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 7 . . . ' 7 . . . |
keysRH[cluster] : | R+3+b7+9 . . . ' R+3+5+b7 . . . ' 3+5+b7+9 . . . ' R+3+5+b7 . . . | R+3+b7+9 . . . ' R+3+5+b7 . . . ' 3+5+b7+9 . . . ' R+3+5+b7 . . . | R+3+b7+9 . . . ' R+3+5+b7 . . . ' 3+5+9+13 . . . ' R+3+5+b7 . . . | R+3+b7+9 . . . ' R+3+5+b7 . . . ' 3+5+b7+9 . . . ' R+3+5+9 . . . | R+3+b7+9 . . . ' R+3+5+b7 . . . ' 3+5+b7+9 . . . ' R+3+5+b7 . . . | R+3+b7+9 . . . ' R+3+5+b7 . . . ' 3+5+b7+9 . . . ' R+3+5+b7 . . . | R+3+b7+9 . . . ' 3+5+b7+9 . . . ' 3+5+b7+9 . . . ' R+3+5+b7 . . . | R+3+b7+9 . . . ' R+3+5+b7 . . . ' R+3+5 . 3+5+9 . ' 4+6+9 . 5+b7+9 . |
keysRHVel       : | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 8 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . | 8 . . . ' 8 . . . ' 8 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 7 . 7 . ' 8 . 9 . |```
Chorus lifts with a fuller Leslie registration, a four-note right-hand cluster on every beat and a left hand that pumps the root and fifth on all four beats; bar 3 opens the beat-3 chord to a 13th (1 step); bar 4 lifts its last chord to a 9 (1 step); bar 7 opens the beat-2 push (1 step); bar 8 walks 3-4-5 across the last 2 beats into the next section.

## 2. quartet

```pattern
style: quartet
card: Gospel/Keys/quartet
genre: Gospel
subgenre: quartet
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-112
register: MIDI 40..84
keysLH[open5] : | R+5 . . . ' . . . . ' R+5 . . . ' . . . . |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | . . . . ' R+3+5 . . . ' . . . . ' R+3+5 . 3+5+9 . |
keysRHVel     : | . . . . ' 7 . . . ' . . . . ' 7 . 5 . |
```
Quartet piano boom-chuck: left hand root and fifth on 1 and 3, right hand a triad on 2 and 4 with a ninth-colour pickup on the last 'and'.

```pattern
style: quartet
card: Gospel/Keys/quartet
genre: Gospel
subgenre: quartet
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-112
register: MIDI 40..84
keysLH[open5] : | R+5 . . . ' . . . . ' R+5 . . . ' . . . . |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | . . . . ' R+3+5 . . . ' . . 3+5+9 . ' 3+5+9 . . . |
keysRHVel     : | . . . . ' 7 . . . ' . . 5 . ' 7 . . . |
```
Varies verseCell1 in 2 steps: moves the pickup to the 'and' of 3 and lifts the beat-4 chord to the ninth.

```pattern
style: quartet
card: Gospel/Keys/quartet
genre: Gospel
subgenre: quartet
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-112
register: MIDI 40..84
keysLH[open5] : | R+5 . . . ' . . . . ' R+5 . . . ' R+5 . . . |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' 6 . . . |
keysRH[triad] : | . . . . ' R+3+5 . . . ' R+3+5 . . 3+5+9 ' . . 4+6+9 . |
keysRHVel     : | . . . . ' 7 . . . ' 6 . . 6 ' . . 7 . |
```
Keeps the boom-chuck on beats 1 and 2, then walks the right hand up through the ninth and a fourth chord in the last 2 beats.

## 3. contemporary-gospel

```pattern
style: contemporary-gospel
card: Gospel/Keys/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 36..88
keysLH[shell]   : | R+b7 . . R+3+b7 ' . . . . ' R+b7 . . R+3+b7 ' . . . . |
keysLHVel       : | 7 . . 5 ' . . . . ' 7 . . 5 ' . . . . |
keysRH[cluster] : | 3+5+9 . . . ' . . 3+5+9 . ' 3+b7+9 . . . ' . . 3+5+9 . |
keysRHVel       : | 7 . . . ' . . 6 . ' 7 . . . ' . . 6 . |
```
Contemporary Rhodes comp: left hand plays a root and flat seventh shell on 1 and 3 with a third on the 'a' of 1 and the 'a' of 3; right hand answers the vocal with ninth clusters on 1, the 'and' of 2, 3 and the 'and' of 4.

```pattern
style: contemporary-gospel
card: Gospel/Keys/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 36..88
keysLH[shell]   : | R+b7 . . R+3+b7 ' . . . . ' R+b7 . . R+3+b7 ' . . . . |
keysLHVel       : | 7 . . 5 ' . . . . ' 7 . . 5 ' . . . . |
keysRH[cluster] : | 3+5+9 . . . ' . . 2+5+9 . ' 3+b7+9 . . . ' . . 5+9+13 . |
keysRHVel       : | 7 . . . ' . . 6 . ' 7 . . . ' . . 6 . |
```
Varies verseCell1 in 2 steps: the 'and' of 2 becomes a suspended 2 chord and the last push opens to a 13th voicing.

```pattern
style: contemporary-gospel
card: Gospel/Keys/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 36..88
keysLH[shell]   : | R+b7 . . R+3+b7 ' . . . . ' R+b7 . . . ' 5+b7 . . . |
keysLHVel       : | 7 . . 5 ' . . . . ' 7 . . . ' 6 . . . |
keysRH[cluster] : | 3+5+9 . . . ' . . 3+5+9 . ' 3+5+9 . 4+6+9 . ' 5+b7+9 . 3+5+9 . |
keysRHVel       : | 7 . . . ' . . 6 . ' 6 . 6 . ' 7 . 7 . |
```
Keeps the comp on beats 1 and 2, then walks the right hand 3-4-5 through the last 2 beats over a fifth and flat seventh in the left hand.

## 4. praise-break

```pattern
style: praise-break
card: Gospel/Keys/praise-break
genre: Gospel
subgenre: praise-break
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-158
register: MIDI 40..88
keysLH[open5] : | R+5 . . . ' R+5 . . . ' R+5 . . . ' R+5 . . . |
keysLHVel     : | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . |
keysRH[mono]  : | 5 6 R 3 ' 5 6 R 8 ' ~ ~ ~ ~ ' . . . . |
keysRHVel     : | 7 6 6 6 ' 7 7 7 8 ' . . . . ' . . . . |
```
Organ shout: left hand pumps the root and fifth on every beat, right hand plays an 8-note pentatonic run from the fifth up to the octave and holds it.

```pattern
style: praise-break
card: Gospel/Keys/praise-break
genre: Gospel
subgenre: praise-break
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-158
register: MIDI 40..88
keysLH[open5] : | R+5 . . . ' R+5 . . . ' R+5 . . . ' R+5 . . . |
keysLHVel     : | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . |
keysRH[mono]  : | 5 6 R 2 ' 5 6 R 9 ' ~ ~ ~ ~ ' . . . . |
keysRHVel     : | 7 6 6 6 ' 7 7 7 8 ' . . . . ' . . . . |
```
Varies verseCell1 in 2 steps: the run bends through the 2 and tops out on the 9 instead of the octave, pushing higher into the shout.

```pattern
style: praise-break
card: Gospel/Keys/praise-break
genre: Gospel
subgenre: praise-break
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-158
register: MIDI 40..88
keysLH[open5] : | R+5 . . . ' R+5 . . . ' R+5 . . . ' R+5 . . . |
keysLHVel     : | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . |
keysRH[mono]  : | 5 6 R 3 ' . . . . ' 8 R 6 5 ' 3 R 6 5 |
keysRHVel     : | 7 6 6 6 ' . . . . ' 8 7 7 6 ' 7 6 7 6 |
```
Keeps the opening run on beats 1 and 2, then turns the last 2 beats into a descending shout lick from the octave back to the fifth.

## 5. gospel-shuffle (Kantus id: `gospelSoul`)

```pattern
style: gospel-shuffle
card: Gospel/Keys/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: verseCell1
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 84-112
register: MIDI 36..84
keysLH[open5] : | R+5 . . ' . . . ' R+5 . . ' . . . |
keysLHVel     : | 7 . . ' . . . ' 6 . . ' . . . |
keysRH[triad] : | R+3+5 . . ' . . 3+5+9 ' . . . ' R+3+5 . . |
keysRHVel     : | 7 . . ' . . 5 ' . . . ' 6 . . |
```
12/8 gospel piano: left hand root and fifth on beats 1 and 3, right hand a triad on 1, a ninth on the third triplet of 2 and the triad again on 4.

```pattern
style: gospel-shuffle
card: Gospel/Keys/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: verseCell2
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 84-112
register: MIDI 36..84
keysLH[open5] : | R+5 . . ' . . . ' R+5 . . ' . . . |
keysLHVel     : | 7 . . ' . . . ' 6 . . ' . . . |
keysRH[triad] : | R+3+5 . . ' . . 3+5+8 ' . . . ' R+3+9 . . |
keysRHVel     : | 7 . . ' . . 6 ' . . . ' 7 . . |
```
Varies verseCell1 in 2 steps: the third-triplet chord becomes a suspended fourth shape and the beat-4 chord opens to the ninth.

```pattern
style: gospel-shuffle
card: Gospel/Keys/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: turnaround
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 84-112
register: MIDI 36..84
keysLH[open5] : | R+5 . . ' . . . ' R+5 . . ' . . . |
keysLHVel     : | 7 . . ' . . . ' 6 . . ' . . . |
keysRH[triad] : | R+3+5 . . ' 3+5+9 . . ' R+3+5 . 3+5+9 ' . 4+6+9 . |
keysRHVel     : | 7 . . ' 6 . . ' 6 . 6 ' . 7 . |
```
Keeps the shuffle on beats 1 and 2, then walks the right hand up through the ninth and a fourth chord across the last 2 beats.

## 6. worship

```pattern
style: worship
card: Gospel/Keys/worship
genre: Gospel
subgenre: worship
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-74
register: MIDI 36..84
keysLH[open5] : | R+5 . . . ' . . . . ' . . . . ' . . . . |
keysLHVel     : | 5 . . . ' . . . . ' . . . . ' . . . . |
keysRH[triad] : | R+3+5 . . . ' . . . . ' 3+5+9 . . . ' . . . . |
keysRHVel     : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Worship keys: left hand holds the root and fifth for the whole bar, right hand a soft triad on 1 and a ninth on 3, both sustained.

```pattern
style: worship
card: Gospel/Keys/worship
genre: Gospel
subgenre: worship
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-74
register: MIDI 36..84
keysLH[open5] : | R+5 . . . ' . . . . ' . . . . ' . . . . |
keysLHVel     : | 5 . . . ' . . . . ' . . . . ' . . . . |
keysRH[triad] : | R+3+5 . . . ' . . . . ' R+3+5 . . . ' . . . . |
keysRHVel     : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the beat-3 ninth settles back to the plain triad, leaving the bar static for the congregation.

```pattern
style: worship
card: Gospel/Keys/worship
genre: Gospel
subgenre: worship
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-74
register: MIDI 36..84
keysLH[open5] : | R+5 . . . ' . . . . ' R+5 . . . ' R+5 . . . |
keysLHVel     : | 5 . . . ' . . . . ' 4 . . . ' 4 . . . |
keysRH[triad] : | R+3+5 . . . ' . . . . ' 3+5+9 . . . ' 4+6+9 . . . |
keysRHVel     : | 5 . . . ' . . . . ' 4 . . . ' 5 . . . |
```
Holds the pad on beats 1 and 2, then moves to a fourth chord on beat 4 to lead into the bridge.
