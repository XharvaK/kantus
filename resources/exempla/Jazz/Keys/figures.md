# Jazz / Keys: Pattern Figures

Structure-only idiomatic keyboard figures for all fourteen Jazz styles: shell voicings in the left hand, rootless clusters or quartal stacks in the right, and comping placed in the gaps of the soloist's line. Real timing and velocity curves come from recorded players (see `_datasets/`).

## 1. swing (Kantus id: `jazzComp`)

```pattern
style: jazzComp
card: Jazz/Keys/swing
genre: Jazz
subgenre: swing
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
register: MIDI 40..84
keysLH[shell]   : | R+b7 . . . . . ' . . . . . . ' b3+b7 . . . . . ' . . . . . . |
keysLHVel       : | 6 . . . . . ' . . . . . . ' 5 . . . . . ' . . . . . . |
keysRH[cluster] : | . . . . . . ' . . . . b3+5+b7+9 . ' . . . . 5+b7+9+b3 . ' . . . . . . |
keysRHVel       : | . . . . . . ' . . . . 5 . ' . . . . 4 . ' . . . . . . |
```
Swing comping anchor: a left-hand shell on beats 1 and 3 and two right-hand rootless clusters on the swung 'and' of 2 and the swung 'and' of 3, leaving the soloist's line clear.

```pattern
style: jazzComp
card: Jazz/Keys/swing
genre: Jazz
subgenre: swing
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
register: MIDI 40..84
keysLH[shell]   : | R+b7 . . . . . ' . . . . . . ' b3+b7 . . . . . ' . . . . . . |
keysLHVel       : | 6 . . . . . ' . . . . . . ' 5 . . . . . ' . . . . . . |
keysRH[cluster] : | . . . . . . ' . . . . b3+5+b7+9 . ' . . . . 5+b7+9+b3 . ' . . 9+b7+5+b3 . . . |
keysRHVel       : | . . . . . . ' . . . . 5 . ' . . . . 4 . ' . . 4 . . . |
```
Varies the anchor in 1 step: beat 4, second triplet: adds RH.

```pattern
style: jazzComp
card: Jazz/Keys/swing
genre: Jazz
subgenre: swing
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
register: MIDI 40..84
keysLH[shell]   : | R+b7 . . . . . ' . . . . . . ' b3+b7 . . . . . ' . . . . . . |
keysLHVel       : | 6 . . . . . ' . . . . . . ' 5 . . . . . ' . . . . . . |
keysRH[cluster] : | . . . . . . ' . . . . b3+5+b7+9 . ' . . . . 5+b7+9+b3 . ' b3+5+b7 . . . b3+b7+9 . |
keysRHVel       : | . . . . . . ' . . . . 5 . ' . . . . 4 . ' 4 . . . 5 . |
```
Same bar: the shell holds beats 1 and 2, then the last two beats turn around with a rootless cluster and a chromatic upper structure.

```pattern
style: jazzComp
card: Jazz/Keys/swing
genre: Jazz
subgenre: swing
part: verse8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
progression: | Cm7 | Cm7 | Fm7 | Fm7 | Cm7 | Cm7 | Ab7 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..88
keysLH[shell]   : | R+b7 . . . . . ' . . . . . . ' b3+b7 . . . . . ' . . . . . . | R+b7 . . . . . ' . . . . . . ' b3+b7 . . . . . ' . . . . . . | R+b7 . . . . . ' . . . . . . ' b3+b7 . . . . . ' . . . . . . | R+b7 . . . . . ' . . . . . . ' b3+b7 . . . . . ' . . . . R+b7 . | R+b7 . . . . . ' . . . . . . ' b3+b7 . . . . . ' . . . . . . | R+b7 . . . . . ' . . . . . . ' b3+b7 . . . . . ' . . . . . . | R+b7 . . . . . ' . . . . . . ' b3+b7 . . . . . ' . . . . . . | R+b7 . . . . . ' . . . . . . ' b3+b7 . . . . . ' R+b7 . . . . . |
keysLHVel       : | 6 . . . . . ' . . . . . . ' 5 . . . . . ' . . . . . . | 6 . . . . . ' . . . . . . ' 5 . . . . . ' . . . . . . | 6 . . . . . ' . . . . . . ' 5 . . . . . ' . . . . . . | 6 . . . . . ' . . . . . . ' 5 . . . . . ' . . . . 4 . | 6 . . . . . ' . . . . . . ' 5 . . . . . ' . . . . . . | 6 . . . . . ' . . . . . . ' 5 . . . . . ' . . . . . . | 6 . . . . . ' . . . . . . ' 5 . . . . . ' . . . . . . | 6 . . . . . ' . . . . . . ' 5 . . . . . ' 5 . . . . . |
keysRH[cluster] : | . . . . . . ' . . . . b3+5+b7+9 . ' . . . . 5+b7+9+b3 . ' . . . . . . | . . . . . . ' . . . . b3+5+b7+9 . ' . . . . 5+b7+9+b3 . ' . . . . . . | . . . . . . ' . . . . b3+5+b7+9 . ' . . . . b3+5+b7+9 . ' . . . . . . | . . . . . . ' . . . . b3+5+b7+9 . ' . . . . 5+b7+9+b3 . ' . . b3+5+b7+9 . . . | . . . . . . ' . . . . b3+5+b7+9 . ' . . . . 5+b7+9+b3 . ' . . . . . . | . . . . . . ' . . . . b3+5+b7+9 . ' . . . . 5+b7+9+b3 . ' . . . . . . | . . . . . . ' . . . . 9+b7+b3+5 . ' . . . . 5+b7+9+b3 . ' . . . . . . | . . . . . . ' . . . . b3+5+b7+9 . ' b3+5+b7 . 5+b7+9 . b3+5+b7+9 . ' 9+b7+b3 . b3+5+b7 . . . |
keysRHVel       : | . . . . . . ' . . . . 5 . ' . . . . 4 . ' . . . . . . | . . . . . . ' . . . . 5 . ' . . . . 4 . ' . . . . . . | . . . . . . ' . . . . 5 . ' . . . . 4 . ' . . . . . . | . . . . . . ' . . . . 5 . ' . . . . 4 . ' . . 4 . . . | . . . . . . ' . . . . 5 . ' . . . . 4 . ' . . . . . . | . . . . . . ' . . . . 5 . ' . . . . 4 . ' . . . . . . | . . . . . . ' . . . . 5 . ' . . . . 4 . ' . . . . . . | . . . . . . ' . . . . 5 . ' 4 . 4 . 5 . ' 5 . 4 . . . |```
Bars 1, 2, 5 and 6 hold the rootless shell-and-cluster comping anchor; bar 3 re-voices the beat-3 swung stab (1 step); bar 4 adds a two-step beat-4 turnaround push; bar 7 inverts the beat-2 swung right-hand cluster (1 step); bar 8 increases comping density across beats 3 and 4 into the chorus. The b3 is a deliberate blue note against the major or dominant chord.

```pattern
style: jazzComp
card: Jazz/Keys/swing
genre: Jazz
subgenre: swing
part: chorus8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
progression: | Fm7 | Fm7 | Bb7 | Bb7 | Ebmaj7 | Ebmaj7 | Dm7b5 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..88
keysLH[unison+12]: R+8 . . . . . ' . . . . . . ' 3+8 . . . . . ' . . . . . . | R+8 . . . . . ' . . . . . . ' 3+8 . . . . . ' . . . . . . | R+8 . . . . . ' . . . . . . ' 3+8 . . . . . ' . . . . . . | R+8 . . . . . ' . . . . . . ' 3+8 . . . . . ' . . . . R+8 . | R+8 . . . . . ' . . . . . . ' 3+8 . . . . . ' . . . . . . | R+8 . . . . . ' . . . . . . ' 3+8 . . . . . ' . . . . . . | R+8 . . . . . ' . . . . . . ' b3+8 . . . . . ' . . . . . . | R+8 . . . . . ' . . . . . . ' 3+8 . . . . . ' R+8 . . . . . |
keysLHVel: 8 . . . . . ' . . . . . . ' 7 . . . . . ' . . . . . . | 8 . . . . . ' . . . . . . ' 7 . . . . . ' . . . . . . | 8 . . . . . ' . . . . . . ' 7 . . . . . ' . . . . . . | 8 . . . . . ' . . . . . . ' 7 . . . . . ' . . . . 6 . | 8 . . . . . ' . . . . . . ' 7 . . . . . ' . . . . . . | 8 . . . . . ' . . . . . . ' 7 . . . . . ' . . . . . . | 8 . . . . . ' . . . . . . ' 7 . . . . . ' . . . . . . | 8 . . . . . ' . . . . . . ' 7 . . . . . ' 7 . . . . . |
keysRH[cluster]: . . . . . . ' . . . . 3+5+b7+9 . ' . . . . 5+3+9+b7+11 . ' . . . . . . | . . . . . . ' . . . . 3+5+b7+9 . ' . . . . 5+3+9+b7+11 . ' . . . . . . | . . . . . . ' . . . . 3+5+b7+9 . ' . . . . 3+5+b7+9+11 . ' . . . . . . | . . . . . . ' . . . . 3+5+b7+9 . ' . . . . 5+b7+9+3+11 . ' . . 3+5+b7+9 . . . | . . . . . . ' . . . . 3+5+7+9 . ' . . . . 5+3+9+7+11 . ' . . . . . . | . . . . . . ' . . . . 3+5+7+9 . ' . . . . 5+3+9+7+11 . ' . . . . . . | . . . . . . ' . . . . 9+b7+b3+b5+11 . ' . . . . b5+b7+9+b3+11 . ' . . . . . . | . . . . . . ' . . . . 3+5+b7+9 . ' 3+5+b7 . 5+b7+9 . 3+5+b7+9+11 . ' 9+b7+3 . 3+5+b7+9 . . . |
keysRHVel: . . . . . . ' . . . . 8 . ' . . . . 7 . ' . . . . . . | . . . . . . ' . . . . 8 . ' . . . . 7 . ' . . . . . . | . . . . . . ' . . . . 8 . ' . . . . 7 . ' . . . . . . | . . . . . . ' . . . . 8 . ' . . . . 7 . ' . . 7 . . . | . . . . . . ' . . . . 8 . ' . . . . 7 . ' . . . . . . | . . . . . . ' . . . . 8 . ' . . . . 7 . ' . . . . . . | . . . . . . ' . . . . 8 . ' . . . . 7 . ' . . . . . . | . . . . . . ' . . . . 8 . ' 6 . 6 . 8 . ' 7 . 7 . . . |```
Chorus lifts over the verse with fuller left-hand shells, five-note right-hand clusters and higher velocities; bars 1, 2, 5 and 6 hold the lifted anchor, bar 3 re-voices the beat-3 swung stab (1 step), bar 4 adds a beat-4 pickup, bar 7 inverts the beat-2 swung cluster (1 step), and bar 8 pushes with dense rhythmic stabs across beats 3 and 4. The b3 is a deliberate blue note against the major or dominant chord.

## 2. bebop

```pattern
style: bebop
card: Jazz/Keys/bebop
genre: Jazz
subgenre: bebop
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 200-300
register: MIDI 40..84
keysLH[shell]   : | b3+b7 . . . . . ' . . . . b7+b3 . ' . . . . . . ' . . . . . . |
keysLHVel       : | 6 . . . . . ' . . . . 5 . ' . . . . . . ' . . . . . . |
keysRH[cluster] : | . . . . . . ' b3+5+b7+9 . . . . . ' . . . . 9+b7+b3+5 . ' . . . . . . |
keysRHVel       : | . . . . . . ' 5 . . . . . ' . . . . 5 . ' . . . . . . |
```
Bebop comping anchor: rootless two-note shells in the left hand, short right-hand clusters on the swung 'and' of 2 and the swung 'and' of 3, all released quickly.

```pattern
style: bebop
card: Jazz/Keys/bebop
genre: Jazz
subgenre: bebop
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 200-300
register: MIDI 40..84
keysLH[shell]   : | b3+b7 . . . . . ' . . . . b7+b3 . ' . . . . . . ' . . . . . . |
keysLHVel       : | 6 . . . . . ' . . . . 5 . ' . . . . . . ' . . . . . . |
keysRH[cluster] : | . . . . . . ' b3+5+b7+9 . . . . . ' . . . . 9+b7+b3+5 . ' . . . b3+5+b7 . . |
keysRHVel       : | . . . . . . ' 5 . . . . . ' . . . . 5 . ' . . . 4 . . |
```
Varies the anchor in 1 step: beat 4, straight 'and': adds RH.

```pattern
style: bebop
card: Jazz/Keys/bebop
genre: Jazz
subgenre: bebop
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 200-300
register: MIDI 40..84
keysLH[shell]   : | b3+b7 . . . . . ' . . . . . . ' b7+b3 . . . . . ' . . . . . . |
keysLHVel       : | 6 . . . . . ' . . . . . . ' 5 . . . . . ' . . . . . . |
keysRH[cluster] : | . . . . . . ' . . . . . . ' b3+5+b7 . . . 9+b7+b3+5 . ' b3+5+b7+9 . . . b3+b7+9 . |
keysRHVel       : | . . . . . . ' . . . . . . ' 5 . . . 5 . ' 4 . . . 5 . |
```
Same bar: the shells mark beats 1 and 3, then the last two beats answer with a cluster and a chromatic upper structure.

## 3. two-feel

```pattern
style: two-feel
card: Jazz/Keys/two-feel
genre: Jazz
subgenre: two-feel
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
register: MIDI 40..84
keysLH[shell]   : | R+b7 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
keysLHVel       : | 5 . . . . . ' . . . . . . ' . . . . . . ' . . . . . . |
keysRH[cluster] : | . . . . . . ' . . . . . . ' b3+5+b7+9 ~ ~ ~ ~ ~ ' . . . . . . |
keysRHVel       : | . . . . . . ' . . . . . . ' 5 . . . . . ' . . . . . . |
```
Two-feel comping anchor: one sustained left-hand shell for the whole bar and one right-hand cluster on beat 3, leaving the space that two-feel depends on.

```pattern
style: two-feel
card: Jazz/Keys/two-feel
genre: Jazz
subgenre: two-feel
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
register: MIDI 40..84
keysLH[shell]   : | R+b7 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
keysLHVel       : | 5 . . . . . ' . . . . . . ' . . . . . . ' . . . . . . |
keysRH[cluster] : | . . . . . . ' . . . . . . ' 5+b7+9+b3 ~ ~ ~ ~ ~ ' . . . . . . |
keysRHVel       : | . . . . . . ' . . . . . . ' 5 . . . . . ' . . . . . . |
```
Varies the anchor in 1 step: beat 3: RH b3+5+b7+9 to 5+b7+9+b3.

```pattern
style: two-feel
card: Jazz/Keys/two-feel
genre: Jazz
subgenre: two-feel
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
register: MIDI 40..84
keysLH[shell]   : | R+b7 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' b3+b7 ~ ~ ~ ~ ~ ' R+b7 ~ ~ ~ ~ ~ |
keysLHVel       : | 5 . . . . . ' . . . . . . ' 5 . . . . . ' 4 . . . . . |
keysRH[cluster] : | . . . . . . ' . . . . . . ' b3+5+b7 ~ ~ ~ . . ' b3+5+b7+9 ~ ~ ~ ~ ~ |
keysRHVel       : | . . . . . . ' . . . . . . ' 4 . . . . . ' 5 . . . . . |
```
Same bar: the shell holds through beat 2, then the last two beats comp with a cluster and a rootless push.

## 4. ballad-brushes

```pattern
style: ballad-brushes
card: Jazz/Keys/ballad-brushes
genre: Jazz
subgenre: ballad-brushes
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 50-80
register: MIDI 40..84
keysLH[open5]   : | R+5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
keysLHVel       : | 4 . . . . . ' . . . . . . ' . . . . . . ' . . . . . . |
keysRH[cluster] : | b3+5+b7+9+11 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' 5+b7+9+11+b3 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
keysRHVel       : | 5 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . |
```
Ballad anchor: a sustained left-hand open fifth and a wide rootless cluster held for half a bar, then a second cluster for the second half.

```pattern
style: ballad-brushes
card: Jazz/Keys/ballad-brushes
genre: Jazz
subgenre: ballad-brushes
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 50-80
register: MIDI 40..84
keysLH[open5]   : | R+5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
keysLHVel       : | 4 . . . . . ' . . . . . . ' . . . . . . ' . . . . . . |
keysRH[cluster] : | b3+5+b7+9+11 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' b3+5+b7+9+11 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
keysRHVel       : | 5 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . |
```
Varies the anchor in 1 step: beat 3: RH 5+b7+9+11+b3 to b3+5+b7+9+11.

```pattern
style: ballad-brushes
card: Jazz/Keys/ballad-brushes
genre: Jazz
subgenre: ballad-brushes
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 50-80
register: MIDI 40..84
keysLH[open5]   : | R+5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
keysLHVel       : | 4 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . |
keysRH[cluster] : | . . . . . . ' . . . . . . ' 9+5+b7+11 ~ ~ ~ b3+5+9 ~ ' b3+5+b7+9 ~ ~ ~ ~ ~ |
keysRHVel       : | . . . . . . ' . . . . . . ' 4 . . . 4 . ' 5 . . . . . |
```
Same bar: the fifth holds through beat 2, then the last two beats move through a spread voicing into a soft cluster.

## 5. jazz-waltz

```pattern
style: jazz-waltz
card: Jazz/Keys/jazz-waltz
genre: Jazz
subgenre: jazz-waltz
part: verseCell1
meter: 3/4
grouping: 6+6+6
grid: 16th-triplet
tempo: 120-200
register: MIDI 40..84
keysLH[shell]   : | R+b7 ~ ~ ~ ~ ~ ' b3+b7 ~ ~ ~ ~ ~ ' . . . . . . |
keysLHVel       : | 6 . . . . . ' 5 . . . . . ' . . . . . . |
keysRH[cluster] : | . . . . . . ' b3+5+b7+9 ~ ~ ~ ~ ~ ' 5+b7+9+b3 ~ ~ ~ ~ ~ |
keysRHVel       : | . . . . . . ' 5 . . . . . ' 5 . . . . . |
```
3/4 waltz anchor: left-hand shells on beats 1 and 2, right-hand clusters on beat 2 and beat 3, with beat 1 left open for the bass.

```pattern
style: jazz-waltz
card: Jazz/Keys/jazz-waltz
genre: Jazz
subgenre: jazz-waltz
part: verseCell2
meter: 3/4
grouping: 6+6+6
grid: 16th-triplet
tempo: 120-200
register: MIDI 40..84
keysLH[shell]   : | R+b7 ~ ~ ~ ~ ~ ' b3+b7 ~ ~ ~ ~ ~ ' . . . . . . |
keysLHVel       : | 6 . . . . . ' 5 . . . . . ' . . . . . . |
keysRH[cluster] : | . . . . . . ' b3+5+b7+9 ~ ~ ~ ~ ~ ' b3+5+b7+9 ~ ~ ~ ~ ~ |
keysRHVel       : | . . . . . . ' 5 . . . . . ' 5 . . . . . |
```
Varies the anchor in 1 step: beat 3: RH 5+b7+9+b3 to b3+5+b7+9.

```pattern
style: jazz-waltz
card: Jazz/Keys/jazz-waltz
genre: Jazz
subgenre: jazz-waltz
part: turnaround
meter: 3/4
grouping: 6+6+6
grid: 16th-triplet
tempo: 120-200
register: MIDI 40..84
keysLH[shell]   : | R+b7 ~ ~ ~ ~ ~ ' b3+b7 ~ ~ ~ ~ ~ ' . . . . . . |
keysLHVel       : | 6 . . . . . ' 5 . . . . . ' . . . . . . |
keysRH[cluster] : | . . . . . . ' . . . . . . ' 9+b3+b7 ~ ~ 5+b7+9 ~ ~ |
keysRHVel       : | . . . . . . ' . . . . . . ' 5 . . 5 . . |
```
Same bar: beat 1 holds, then beats 2 and 3 turn around with a ninth cluster and a spread fifth.

## 6. hard-bop

```pattern
style: hard-bop
card: Jazz/Keys/hard-bop
genre: Jazz
subgenre: hard-bop
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-260
register: MIDI 40..84
keysLH[shell]   : | R+b7 . . . . . ' b3+b7 . . . . . ' . . . . . . ' . . . . . . |
keysLHVel       : | 6 . . . . . ' 5 . . . . . ' . . . . . . ' . . . . . . |
keysRH[cluster] : | b3+5+b7+9 . . . . . ' b3+5+b7+9 . . . . . ' b3+5+b7+9 . . . . . ' . . . . . . |
keysRHVel       : | 7 . . . . . ' 6 . . . . . ' 6 . . . . . ' . . . . . . |
```
Hard-bop block-chord anchor: left-hand shells under punchy right-hand clusters on beats 1, 2 and 3, with the backbeat weight of the style.

```pattern
style: hard-bop
card: Jazz/Keys/hard-bop
genre: Jazz
subgenre: hard-bop
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-260
register: MIDI 40..84
keysLH[shell]   : | R+b7 . . . . . ' b3+b7 . . . . . ' . . . . . . ' . . . . . . |
keysLHVel       : | 6 . . . . . ' 5 . . . . . ' . . . . . . ' . . . . . . |
keysRH[cluster] : | b3+5+b7+9 . . . . . ' b3+5+b7+9 . . . . . ' b3+5+b7+9 . . . . . ' b3+5+b7 . . . . . |
keysRHVel       : | 7 . . . . . ' 6 . . . . . ' 6 . . . . . ' 5 . . . . . |
```
Varies the anchor in 1 step: beat 4: adds RH.

```pattern
style: hard-bop
card: Jazz/Keys/hard-bop
genre: Jazz
subgenre: hard-bop
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-260
register: MIDI 40..84
keysLH[shell]   : | R+b7 . . . . . ' b3+b7 . . . . . ' . . . . . . ' . . . . . . |
keysLHVel       : | 6 . . . . . ' 5 . . . . . ' . . . . . . ' . . . . . . |
keysRH[cluster] : | . . . . . . ' . . . . . . ' b3+5+b7+9 . . . b3+5+b7 . ' 9+b7+b3 . . . b3+5+9 . |
keysRHVel       : | . . . . . . ' . . . . . . ' 6 . . . 5 . ' 5 . . . 6 . |
```
Same bar: the block chords hold beats 1 and 2, then the last two beats comp with three short clusters.

## 7. modal

```pattern
style: modal
card: Jazz/Keys/modal
genre: Jazz
subgenre: modal
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-200
register: MIDI 40..84
keysLH[open5]   : | R+5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
keysLHVel       : | 5 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . |
keysRH[cluster] : | 4+b7+b3 ~ ~ ~ ~ ~ ' . . . . . . ' 4+b7+b3+5 ~ ~ ~ ~ ~ ' . . . . . . |
keysRHVel       : | 6 . . . . . ' . . . . . . ' 5 . . . . . ' . . . . . . |
```
Modal anchor: an open-fifth pedal in the left hand and quartal right-hand clusters built from the fourth, flat seventh and minor third, avoiding functional thirds.

```pattern
style: modal
card: Jazz/Keys/modal
genre: Jazz
subgenre: modal
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-200
register: MIDI 40..84
keysLH[open5]   : | R+5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
keysLHVel       : | 5 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . |
keysRH[cluster] : | 4+b7+b3+5 ~ ~ ~ ~ ~ ' . . . . . . ' 4+b7+b3+5 ~ ~ ~ ~ ~ ' . . . . . . |
keysRHVel       : | 6 . . . . . ' . . . . . . ' 5 . . . . . ' . . . . . . |
```
Varies the anchor in 1 step: beat 1: RH 4+b7+b3 to 4+b7+b3+5.

```pattern
style: modal
card: Jazz/Keys/modal
genre: Jazz
subgenre: modal
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-200
register: MIDI 40..84
keysLH[open5]   : | R+5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
keysLHVel       : | 5 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . |
keysRH[cluster] : | . . . . . . ' . . . . . . ' 4+b7+b3 ~ ~ ~ . . ' 5+R+4 ~ ~ ~ b7+b3+5 ~ |
keysRHVel       : | . . . . . . ' . . . . . . ' 5 . . . . . ' 5 . . . 4 . |
```
Same bar: the pedal holds, then the last two beats move through two quartal stacks and a closing cluster.

## 8. straight-eighth

```pattern
style: straight-eighth
card: Jazz/Keys/straight-eighth
genre: Jazz
subgenre: straight-eighth
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-220
register: MIDI 40..84
keysLH[shell]   : | R+b7 ~ ~ ~ ' ~ ~ ~ ~ ' b3+b7 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[cluster] : | 4+b7+b3+5 ~ ~ ~ ' . . . . ' 4+b7+b3+9 ~ ~ ~ ' . . . . |
keysRHVel       : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
Straight-eighth anchor: a left-hand shell held for two beats at a time and two quartal right-hand clusters in even eighth-note placement.

```pattern
style: straight-eighth
card: Jazz/Keys/straight-eighth
genre: Jazz
subgenre: straight-eighth
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-220
register: MIDI 40..84
keysLH[shell]   : | R+b7 ~ ~ ~ ' ~ ~ ~ ~ ' b3+b7 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[cluster] : | 4+b7+b3+5 ~ ~ ~ ' . . . . ' 5+b7+9+4 ~ ~ ~ ' . . . . |
keysRHVel       : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
Varies the anchor in 1 step: beat 3: RH 4+b7+b3+9 to 5+b7+9+4.

```pattern
style: straight-eighth
card: Jazz/Keys/straight-eighth
genre: Jazz
subgenre: straight-eighth
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-220
register: MIDI 40..84
keysLH[shell]   : | R+b7 ~ ~ ~ ' ~ ~ ~ ~ ' b3+b7 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[cluster] : | . . . . ' . . . . ' 4+b7+b3+9 ~ . . ' 4+b7+b3 ~ 5+b7+9 ~ |
keysRHVel       : | . . . . ' . . . . ' 5 . . . ' 5 . 4 . |
```
Same bar: the shell holds beats 1 and 2, then the last two beats answer with two clipped quartal clusters.

## 9. new-orleans-second-line

```pattern
style: new-orleans-second-line
card: Jazz/Keys/new-orleans-second-line
genre: Jazz
subgenre: new-orleans-second-line
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-140
register: MIDI 40..84
keysLH[open5]   : | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
keysLHVel       : | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . . |
keysRH[triad]   : | . . . . ' R+3+5 ~ . . ' . . . . ' R+3+5 ~ . . |
keysRHVel       : | . . . . ' 6 . . . ' . . . . ' 6 . . . |
```
Second-line piano anchor: a stride-flavoured left-hand open fifth on every beat and short right-hand triads answering on the backbeat and beat 3.

```pattern
style: new-orleans-second-line
card: Jazz/Keys/new-orleans-second-line
genre: Jazz
subgenre: new-orleans-second-line
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-140
register: MIDI 40..84
keysLH[open5]   : | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
keysLHVel       : | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . . |
keysRH[triad]   : | . . . . ' R+3+5 ~ . . ' . . . . ' R+3+5 ~ R+3+5 ~ |
keysRHVel       : | . . . . ' 6 . . . ' . . . . ' 6 . 5 . |
```
Varies the anchor in 2 steps: the 'and' of 4: adds RH; the 'a' of 4: adds RH.

```pattern
style: new-orleans-second-line
card: Jazz/Keys/new-orleans-second-line
genre: Jazz
subgenre: new-orleans-second-line
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-140
register: MIDI 40..84
keysLH[open5]   : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad]   : | . . . . ' . . . . ' R+3+5 ~ R+3+5 ~ ' R+3+5 ~ R+3+5 ~ |
keysRHVel       : | . . . . ' . . . . ' 6 . 5 . ' 6 . 6 . |
```
Same bar: the fifth holds through beat 2, then the last two beats answer with four short triads.

## 10. gypsy-jazz

```pattern
style: gypsy-jazz
card: Jazz/Keys/gypsy-jazz
genre: Jazz
subgenre: gypsy-jazz
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 140-280
register: MIDI 40..84
keysLH[shell]   : | . . . . . . ' R+b7 . . . . . ' . . . . . . ' R+b7 . . . . . |
keysLHVel       : | . . . . . . ' 5 . . . . . ' . . . . . . ' 5 . . . . . |
keysRH[triad]   : | R+3+5 . . . . . ' R+3+5 . . . . . ' R+3+5 . . . . . ' R+3+5 . . . . . |
keysRHVel       : | 6 . . . . . ' 7 . . . . . ' 6 . . . . . ' 7 . . . . . |
```
Gypsy-jazz la pompe anchor: a short right-hand triad on every beat with the accent on 2 and 4, and a left-hand shell answering on those same accents.

```pattern
style: gypsy-jazz
card: Jazz/Keys/gypsy-jazz
genre: Jazz
subgenre: gypsy-jazz
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 140-280
register: MIDI 40..84
keysLH[shell]   : | . . . . . . ' R+b7 . . . . . ' . . . . . . ' R+b7 . . . . . |
keysLHVel       : | . . . . . . ' 5 . . . . . ' . . . . . . ' 5 . . . . . |
keysRH[triad]   : | R+3+5 . . . . . ' R+3+5 . . . . . ' 3+5+R . . . . . ' R+3+5 . . . . . |
keysRHVel       : | 6 . . . . . ' 7 . . . . . ' 6 . . . . . ' 7 . . . . . |
```
Varies the anchor in 1 step: beat 3: RH R+3+5 to 3+5+R.

```pattern
style: gypsy-jazz
card: Jazz/Keys/gypsy-jazz
genre: Jazz
subgenre: gypsy-jazz
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 140-280
register: MIDI 40..84
keysLH[shell]   : | . . . . . . ' R+b7 . . . . . ' . . . . . . ' R+b7 . . . . . |
keysLHVel       : | . . . . . . ' 5 . . . . . ' . . . . . . ' 5 . . . . . |
keysRH[triad]   : | . . . . . . ' . . . . . . ' R+3+5 . R+3+5 . R+3+5 . ' R+3+5 . . . . . |
keysRHVel       : | . . . . . . ' . . . . . . ' 6 . 6 . 6 . ' 7 . . . . . |
```
Same bar: beats 1 and 2 pump, then the last two beats push with four short triads into the next chord.

## 11. big-band

```pattern
style: big-band
card: Jazz/Keys/big-band
genre: Jazz
subgenre: big-band
part: verseCell1
same_as: Jazz/Keys/swing
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-260
register: MIDI 40..84
keysLH[shell]   : | R+b7 . . . . . ' . . . . . . ' b3+b7 . . . . . ' . . . . . . |
keysLHVel       : | 5 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . |
keysRH[cluster] : | . . . . . . ' . . . . b3+5+b7+9 . ' . . . . b3+5+b7+9 . ' . . . . . . |
keysRHVel       : | . . . . . . ' . . . . 5 . ' . . . . 4 . ' . . . . . . |```
Big-band comping anchor: a sparse left-hand shell on beats 1 and 3 and two short right-hand clusters on the swung 'and' of 2 and the swung 'and' of 3, staying out of the horn sections. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: big-band
card: Jazz/Keys/big-band
genre: Jazz
subgenre: big-band
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-260
register: MIDI 40..84
keysLH[shell]   : | R+b7 . . . . . ' . . . . . . ' b3+b7 . . . . . ' . . . . . . |
keysLHVel       : | 5 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . |
keysRH[cluster] : | . . . . . . ' . . . . b3+5+b7+9 . ' . . . . b3+5+b7+9 . ' . . . b3+5+b7 . . |
keysRHVel       : | . . . . . . ' . . . . 5 . ' . . . . 4 . ' . . . 4 . . |
```
Varies the anchor in 1 step: beat 4, straight 'and': adds RH.

```pattern
style: big-band
card: Jazz/Keys/big-band
genre: Jazz
subgenre: big-band
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-260
register: MIDI 40..84
keysLH[shell]   : | R+b7 . . . . . ' . . . . . . ' b3+b7 . . . . . ' . . . . . . |
keysLHVel       : | 5 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . |
keysRH[cluster] : | . . . . . . ' . . . . . . ' b3+5+b7+9 . . . b3+5+b7 . ' . . b3+5+b7+9 . . . |
keysRHVel       : | . . . . . . ' . . . . . . ' 4 . . . 4 . ' . . 5 . . . |
```
Same bar: the shells hold beats 1 and 2, then the last two beats comp with a cluster and a short push.

## 12. jazz-fusion-4-4

```pattern
style: jazz-fusion-4-4
card: Jazz/Keys/jazz-fusion-4-4
genre: Jazz
subgenre: jazz-fusion-4-4
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 40..84
keysLH[shell]   : | R+b7 . . . ' . . b3+b7 . ' . . . . ' . . . . |
keysLHVel       : | 7 . . . ' . . 6 . ' . . . . ' . . . . |
keysRH[cluster] : | . . . b3+5+b7+9 ' . . . . ' . . b3+5+b7+9 . ' . . . . |
keysRHVel       : | . . . 6 ' . . . . ' . . 6 . ' . . . . |
```
Fusion 4/4 Rhodes anchor: a left-hand shell on beats 1 and 2 and two syncopated right-hand clusters on the 'a' of 1 and the 'and' of 3.

```pattern
style: jazz-fusion-4-4
card: Jazz/Keys/jazz-fusion-4-4
genre: Jazz
subgenre: jazz-fusion-4-4
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 40..84
keysLH[shell]   : | R+b7 . . . ' . . b3+b7 . ' . . . . ' . . . . |
keysLHVel       : | 7 . . . ' . . 6 . ' . . . . ' . . . . |
keysRH[cluster] : | . . . b3+5+b7+9 ' . . . . ' . . b3+5+b7+9+11 . ' . . . . |
keysRHVel       : | . . . 6 ' . . . . ' . . 6 . ' . . . . |
```
Varies the anchor in 1 step: the 'and' of 3: RH b3+5+b7+9 to b3+5+b7+9+11.

```pattern
style: jazz-fusion-4-4
card: Jazz/Keys/jazz-fusion-4-4
genre: Jazz
subgenre: jazz-fusion-4-4
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 40..84
keysLH[shell]   : | R+b7 . . . ' . . b3+b7 . ' . . . . ' . . . . |
keysLHVel       : | 7 . . . ' . . 6 . ' . . . . ' . . . . |
keysRH[cluster] : | . . . . ' . . . . ' . . b3+5+b7+9 . ' b3+5+b7 . b3+5+b7+9 . |
keysRHVel       : | . . . . ' . . . . ' . . 6 . ' 5 . 6 . |
```
Same bar: the shells hold beats 1 and 2, then the last two beats answer with a cluster and a short push.

## 13. jazz-fusion-7-4

```pattern
style: jazz-fusion-7-4
card: Jazz/Keys/jazz-fusion-7-4
genre: Jazz
subgenre: jazz-fusion-7-4
part: verseCell1
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 80-150
register: MIDI 40..84
keysLH[shell]   : | R+b7 . . . . . . . . . . . . . . . ' b3+b7 . . . . . . . . . . . |
keysLHVel       : | 7 . . . . . . . . . . . . . . . ' 6 . . . . . . . . . . . |
keysRH[cluster] : | . . . . . . . . . . . . b3+5+b7+9 . . . ' . . . . . . . . b3+5+b7+9 . . . |
keysRHVel       : | . . . . . . . . . . . . 6 . . . ' . . . . . . . . 6 . . . |
```
7/4 Rhodes anchor grouped 4+3: shells on beat 1 and beat 5, clusters on beat 4 and beat 7, leaving the group boundary clear.

```pattern
style: jazz-fusion-7-4
card: Jazz/Keys/jazz-fusion-7-4
genre: Jazz
subgenre: jazz-fusion-7-4
part: verseCell2
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 80-150
register: MIDI 40..84
keysLH[shell]   : | R+b7 . . . . . . . . . . . . . . . ' b3+b7 . . . . . . . . . . . |
keysLHVel       : | 7 . . . . . . . . . . . . . . . ' 6 . . . . . . . . . . . |
keysRH[cluster] : | . . . . . . . . . . . . b3+5+b7+9 . . . ' . . . . b3+5+b7 . . . b3+5+b7+9 . . . |
keysRHVel       : | . . . . . . . . . . . . 6 . . . ' . . . . 5 . . . 6 . . . |
```
Varies the anchor in 1 step: beat 6: adds RH.

```pattern
style: jazz-fusion-7-4
card: Jazz/Keys/jazz-fusion-7-4
genre: Jazz
subgenre: jazz-fusion-7-4
part: turnaround
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 80-150
register: MIDI 40..84
keysLH[shell]   : | R+b7 . . . . . . . . . . . . . . . ' b3+b7 . . . . . . . . . . . |
keysLHVel       : | 7 . . . . . . . . . . . . . . . ' 6 . . . . . . . . . . . |
keysRH[cluster] : | . . . . . . . . . . . . . . . . ' . . . . b3+5+b7 . . . b3+5+b7+9 . b3+b7+9 . |
keysRHVel       : | . . . . . . . . . . . . . . . . ' . . . . 5 . . . 6 . 5 . |
```
Same bar: the shells hold the 4+3, then the last two beats answer with a cluster and a push into the next 4-group.

## 14. jazz-fusion-11-4

```pattern
style: jazz-fusion-11-4
card: Jazz/Keys/jazz-fusion-11-4
genre: Jazz
subgenre: jazz-fusion-11-4
part: verseCell1
meter: 11/4
grouping: 12+12+12+8
grid: 16th
tempo: 70-140
register: MIDI 40..84
keysLH[shell]   : | R+b7 . . . . . . . . . . . ' . . . . . . . . . . . . ' b3+b7 . . . . . . . . . . . ' . . . . . . . . |
keysLHVel       : | 7 . . . . . . . . . . . ' . . . . . . . . . . . . ' 6 . . . . . . . . . . . ' . . . . . . . . |
keysRH[cluster] : | . . . . . . . . . . . . ' b3+5+b7+9 . . . . . . . . . . . ' . . . . . . . . . . . . ' b3+5+b7+9 . . . . . . . |
keysRHVel       : | . . . . . . . . . . . . ' 6 . . . . . . . . . . . ' . . . . . . . . . . . . ' 6 . . . . . . . |
```
11/4 Rhodes anchor grouped 3+3+3+2: shells on beat 1 and beat 7, clusters on beat 4 and beat 10, marking the three long groups and the tag.

```pattern
style: jazz-fusion-11-4
card: Jazz/Keys/jazz-fusion-11-4
genre: Jazz
subgenre: jazz-fusion-11-4
part: verseCell2
meter: 11/4
grouping: 12+12+12+8
grid: 16th
tempo: 70-140
register: MIDI 40..84
keysLH[shell]   : | R+b7 . . . . . . . . . . . ' . . . . . . . . . . . . ' b3+b7 . . . . . . . . . . . ' . . . . . . . . |
keysLHVel       : | 7 . . . . . . . . . . . ' . . . . . . . . . . . . ' 6 . . . . . . . . . . . ' . . . . . . . . |
keysRH[cluster] : | . . . . . . . . . . . . ' b3+5+b7+9 . . . . . . . . . . . ' . . . . . . b3+5+b7 . . . . . ' b3+5+b7+9 . . . . . . . |
keysRHVel       : | . . . . . . . . . . . . ' 6 . . . . . . . . . . . ' . . . . . . 5 . . . . . ' 6 . . . . . . . |
```
Varies the anchor in 1 step: the 'and' of 8: adds RH.

```pattern
style: jazz-fusion-11-4
card: Jazz/Keys/jazz-fusion-11-4
genre: Jazz
subgenre: jazz-fusion-11-4
part: turnaround
meter: 11/4
grouping: 12+12+12+8
grid: 16th
tempo: 70-140
register: MIDI 40..84
keysLH[shell]   : | R+b7 . . . . . . . . . . . ' . . . . . . . . . . . . ' b3+b7 . . . . . . . . . . . ' . . . . . . . . |
keysLHVel       : | 7 . . . . . . . . . . . ' . . . . . . . . . . . . ' 6 . . . . . . . . . . . ' . . . . . . . . |
keysRH[cluster] : | . . . . . . . . . . . . ' . . . . . . . . . . . . ' . . . . . . . . . . . . ' b3+5+b7+9 . . . b3+5+b7 . b3+b7+9 . |
keysRHVel       : | . . . . . . . . . . . . ' . . . . . . . . . . . . ' . . . . . . . . . . . . ' 6 . . . 5 . 5 . |
```
Same bar: the shells hold the 3+3+3+2, then the tag fills with two clipped clusters and a push.

