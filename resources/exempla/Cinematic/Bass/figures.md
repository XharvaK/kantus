# Cinematic / Bass: Pattern Figures

Structure-only idiomatic low-end figures for all eight Cinematic styles. These are scaffold patterns for sub synth, low strings and low piano, not orchestral mockups. Real timing and velocity behaviour comes from recorded cues (see `sources.md`).

The voice changes by style: trailer-hybrid and suspense-pulse use a sub synth doubled by low strings, epic-ostinato and fantasy-orchestral use low strings, emotional-piano uses the piano's left hand or a solo cello, action-percussion uses sub plus staccato low strings, ambient-score uses a drone, and western-score uses upright pizzicato.

## 1. trailer-hybrid

```pattern
style: trailer-hybrid
card: Cinematic/Bass/trailer-hybrid
genre: Cinematic
subgenre: trailer-hybrid
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-128
register: MIDI 28..45
bass    : | R ~ ~ ~ ' . . . R ' ~ ~ ~ . ' . . . . |
bassVel : | 8 . . . ' . . . 7 ' . . . . ' . . . . |
```

Main trailer low-end cell: root on beat 1 held through beat 2, a second articulation on the 'and' of 2 that locks to the kick, then silence across the last beat. Setup: sub synth doubled by low strings.

```pattern
style: trailer-hybrid
card: Cinematic/Bass/trailer-hybrid
genre: Cinematic
subgenre: trailer-hybrid
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-128
register: MIDI 28..45
bass    : | R ~ ~ ~ ' . . . R ' ~ ~ ~ . ' 8 ~ . . |
bassVel : | 8 . . . ' . . . 7 ' . . . . ' 7 . . . |
```

Varies verseCell1 in 2 steps: the held root ends on the 'e' of 3 and an octave lands on the 'and' of 3, which is the lift a cue uses when the strings enter.

```pattern
style: trailer-hybrid
card: Cinematic/Bass/trailer-hybrid
genre: Cinematic
subgenre: trailer-hybrid
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-128
register: MIDI 28..45
bass    : | R ~ ~ ~ ' . . . R ' 5 ~ . . ' b7 ~ A ~ |
bassVel : | 8 . . . ' . . . 7 ' 7 . . . ' 6 . 7 . |
```

Holds the root through beat 2, then uses the last two beats to move to the fifth, b7 and a chromatic approach into the next section root. The last note is left to ring rather than cut, so the braam can take over.

```pattern
style: trailer-hybrid
card: Cinematic/Bass/trailer-hybrid
genre: Cinematic
subgenre: trailer-hybrid
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-116
progression: | Dm | Bb | F | C | Dm | Bb | Gm | A |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..45
bass    : | R ~ ~ ~ ' . . . R ' ~ ~ ~ . ' . . . . | R ~ ~ ~ ' . . . R ' ~ ~ ~ . ' . . . . | R ~ ~ ~ ' . . . R ' ~ ~ ~ . ' 5 ~ . . | R ~ ~ ~ ' . . . R ' ~ ~ ~ . ' 5 . A . | R ~ ~ ~ ' . . . R ' ~ ~ ~ . ' . . . . | R ~ ~ ~ ' . . . R ' ~ ~ ~ . ' . . . . | R ~ ~ ~ ' . . . R ' ~ . 8 . ' . . . . | R ~ ~ ~ ' . . R . ' 5 . 6 . ' b7 ~ A ~ |
bassVel : | 8 . . . ' . . . 7 ' . . . . ' . . . . | 8 . . . ' . . . 7 ' . . . . ' . . . . | 8 . . . ' . . . 7 ' . . . . ' 7 . . . | 8 . . . ' . . . 7 ' . . . . ' 6 . 5 . | 8 . . . ' . . . 7 ' . . . . ' . . . . | 8 . . . ' . . . 7 ' . . . . ' . . . . | 8 . . . ' . . . 7 ' . . 6 . ' . . . . | 8 . . . ' . . 6 . ' 6 . 6 . ' 7 . 8 . |```

Bars 1, 2, 5 and 6 hold the long trailer root; bar 3 adds a fifth on beat 4 with its hold (2 steps); bar 4 replaces the fifth with a chromatic A in its last beat; bar 7 cuts the hold early and adds an octave on the 'and' of 3 (2 steps); bar 8 climbs 5-6-b7-A into the braam.

```pattern
style: trailer-hybrid
card: Cinematic/Bass/trailer-hybrid
genre: Cinematic
subgenre: trailer-hybrid
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-116
progression: | F | C | Dm | Bb | F | C | Bb | C |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..45
bass    : | R ~ 8 . ' . . 8 . ' R ~ 8 . ' . . 5 . | R ~ 8 . ' . . 8 . ' R ~ 8 . ' . . 5 . | R ~ 8 . ' . . 8 . ' R ~ 8 . ' . . b7 . | R ~ 8 . ' . . 8 . ' R ~ 8 . ' 5 . 6 . | R ~ 8 . ' . . 8 . ' R ~ 8 . ' . . 5 . | R ~ 8 . ' . . 8 . ' R ~ 8 . ' . . 5 . | R ~ 5 . ' . 8 8 . ' R ~ 8 . ' . . 5 . | R ~ 8 . ' . . 8 . ' 5 . 6 . ' b7 ~ A ~ |
bassVel : | 9 . 7 . ' . . 6 . ' 8 . 7 . ' . . 7 . | 9 . 7 . ' . . 6 . ' 8 . 7 . ' . . 7 . | 9 . 7 . ' . . 6 . ' 8 . 7 . ' . . 6 . | 9 . 7 . ' . . 6 . ' 8 . 7 . ' 7 . 7 . | 9 . 7 . ' . . 6 . ' 8 . 7 . ' . . 7 . | 9 . 7 . ' . . 6 . ' 8 . 7 . ' . . 7 . | 9 . 7 . ' . 7 6 . ' 8 . 7 . ' . . 7 . | 9 . 7 . ' . . 6 . ' 7 . 7 . ' 8 . 9 . |```

Chorus8 lifts over verse8 with twice the notes, an octave on the 'and' of 1, a fifth on the 'and' of 4 and higher velocity throughout. Bar 3 swaps the final fifth for b7 (1 step), bar 4 turns the last beat into a 5-6 rise, bar 7 moves the octave to the 'e' of 2 and adds a root on the 'and' of 2 (2 steps), and bar 8 climbs 5-6-b7-A into the next section.

## 2. epic-ostinato

```pattern
style: epic-ostinato
card: Cinematic/Bass/epic-ostinato
genre: Cinematic
subgenre: epic-ostinato
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-132
register: MIDI 28..48
bass    : | R . R . ' R . 8 . ' R . R . ' R . 8 . |
bassVel : | 8 . 7 . ' 7 . 8 . ' 8 . 7 . ' 7 . 8 . |
```

The ostinato cell itself: root 8ths with an octave jump on the last 8th of each half bar, accents on beats 1 and 3. Setup: cellos and basses in octaves, detached.

```pattern
style: epic-ostinato
card: Cinematic/Bass/epic-ostinato
genre: Cinematic
subgenre: epic-ostinato
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-132
register: MIDI 28..48
bass    : | R . R . ' R . 8 . ' R . 5 . ' R . 5 . |
bassVel : | 8 . 7 . ' 7 . 8 . ' 8 . 7 . ' 7 . 8 . |
```

Varies verseCell1 in 2 steps: the octave jumps become fifths on the 'and' of 3 and the last 8th. This is the version used when the harmony moves to the sixth, so the cell stays diatonic.

```pattern
style: epic-ostinato
card: Cinematic/Bass/epic-ostinato
genre: Cinematic
subgenre: epic-ostinato
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-132
register: MIDI 28..48
bass    : | R . R . ' R . 8 . ' 5 . 6 . ' b7 . A . |
bassVel : | 8 . 7 . ' 7 . 8 . ' 7 . 7 . ' 7 . 8 . |
```

Keeps the cell through beat 2, then climbs 5-6-b7-A across the second half bar into the next section. The ostinato is only broken for this one bar, at a layer boundary.

## 3. emotional-piano

```pattern
style: emotional-piano
card: Cinematic/Bass/emotional-piano
genre: Cinematic
subgenre: emotional-piano
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 36..55
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ |
bassVel : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```

Piano-cue low frame: root held for two beats, fifth on beat 3 held to the bar end. Setup: low piano left hand or a solo cello at low dynamic.

```pattern
style: emotional-piano
card: Cinematic/Bass/emotional-piano
genre: Cinematic
subgenre: emotional-piano
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 36..55
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' . 3 ~ ~ |
bassVel : | 6 . . . ' . . . . ' 5 . . . ' . 4 . . |
```

Varies verseCell1 in 2 steps: the fifth releases on beat 4 and a third enters on the 'and' of 3, a gentle move toward the next chord without a full walk.

```pattern
style: emotional-piano
card: Cinematic/Bass/emotional-piano
genre: Cinematic
subgenre: emotional-piano
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 36..55
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ . . ' b7 ~ A ~ |
bassVel : | 6 . . . ' . . . . ' 5 . . . ' 5 . 5 . |
```

Holds the root and fifth through beat 3, then makes a two-beat approach with b7 and a chromatic A. It is the only place in the cue where the low end moves on its own; the piano cadence still lands on top.

## 4. suspense-pulse

```pattern
style: suspense-pulse
card: Cinematic/Bass/suspense-pulse
genre: Cinematic
subgenre: suspense-pulse
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-110
register: MIDI 28..43
bass    : | R . R . ' R . R . ' R . R . ' R . R . |
bassVel : | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . |
```

Suspense pulse: static root on every 8th with a slight downbeat accent, no other movement. Setup: synth sub with a short envelope, or a muted low piano note.

```pattern
style: suspense-pulse
card: Cinematic/Bass/suspense-pulse
genre: Cinematic
subgenre: suspense-pulse
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-110
register: MIDI 28..43
bass    : | R . R . ' R . R . ' R . b2 . ' R . b2 . |
bassVel : | 7 . 6 . ' 7 . 6 . ' 7 . 5 . ' 7 . 5 . |
```

Varies verseCell1 in 2 steps: the last 8th of the second and fourth beats moves to the minor second above the root. That interval is the tension marker; the pulse itself never changes.

```pattern
style: suspense-pulse
card: Cinematic/Bass/suspense-pulse
genre: Cinematic
subgenre: suspense-pulse
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-110
register: MIDI 28..43
bass    : | R . R . ' R . R . ' b2 . R . ' b2 . A . |
bassVel : | 7 . 6 . ' 7 . 6 . ' 5 . 7 . ' 5 . 7 . |
```

Keeps the pulse through beat 2, then creeps to b2 and leaves a chromatic approach on the last 16th. Even here the rhythm is unchanged: the pitch does the work.

## 5. action-percussion

```pattern
style: action-percussion
card: Cinematic/Bass/action-percussion
genre: Cinematic
subgenre: action-percussion
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-156
register: MIDI 28..50
bass    : | R . . R ' . . R . ' R . . R ' . . 5 . |
bassVel : | 9 . . 7 ' . . 6 . ' 8 . . 7 ' . . 7 . |
```

Action accent cell: short roots on beat 1, the 'a' of 1, the 'and' of 2 and beat 3, with a fifth on the 'and' of 4. Every note is short and matches a drum hit. Setup: sub plus staccato low strings.

```pattern
style: action-percussion
card: Cinematic/Bass/action-percussion
genre: Cinematic
subgenre: action-percussion
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-156
register: MIDI 28..50
bass    : | R . . R ' . . R . ' R . . R ' . 8 b7 . |
bassVel : | 9 . . 7 ' . . 6 . ' 8 . . 7 ' . 7 7 . |
```

Varies verseCell1 in 2 steps: the last beat becomes an octave and a b7, which is the accent a cut point usually gets. The rests between notes stay, so the drums still read.

```pattern
style: action-percussion
card: Cinematic/Bass/action-percussion
genre: Cinematic
subgenre: action-percussion
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-156
register: MIDI 28..50
bass    : | R . . R ' . . R . ' 5 . . 5 ' . b7 A . |
bassVel : | 9 . . 7 ' . . 6 . ' 7 . . 7 ' . 7 8 . |
```

Holds the accent cell through beat 2, then moves to the fifth on beat 3 and b7-A on the last two 16ths, pointing at the next sequence. The final A is cut, not held.

## 6. fantasy-orchestral

```pattern
style: fantasy-orchestral
card: Cinematic/Bass/fantasy-orchestral
genre: Cinematic
subgenre: fantasy-orchestral
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-132
register: MIDI 28..55
bass    : | R ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ ~ ~ |
bassVel : | 7 . . . ' 5 . . . ' 5 . . . |
```

Waltz frame: root on beat 1, fifth on beats 2 and 3, light and detached. Setup: pizzicato basses and cellos.

```pattern
style: fantasy-orchestral
card: Cinematic/Bass/fantasy-orchestral
genre: Cinematic
subgenre: fantasy-orchestral
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-132
register: MIDI 28..55
bass    : | R ~ ~ ~ ' 5 ~ ~ ~ ' 3 ~ ~ ~ |
bassVel : | 7 . . . ' 5 . . . ' 5 . . . |
```

Varies verseCell1 in 1 step: the third replaces the fifth on beat 3 at the B section, which colours the frame without changing its shape.

```pattern
style: fantasy-orchestral
card: Cinematic/Bass/fantasy-orchestral
genre: Cinematic
subgenre: fantasy-orchestral
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-132
register: MIDI 28..55
bass    : | R ~ ~ ~ ' 5 . . . ' b7 . A . |
bassVel : | 7 . . . ' 5 . . . ' 6 . 6 . |
```

Keeps the root and fifth on beats 1 and 2, then walks b7-A through beat 3 into the return of the theme. The walk is light enough that the waltz frame is still felt.

## 7. ambient-score

```pattern
style: ambient-score
card: Cinematic/Bass/ambient-score
genre: Cinematic
subgenre: ambient-score
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 56-72
register: MIDI 28..45
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
bassVel : | 6 . . . ' . . . . ' . . . . ' . . . . |
```

Ambient floor: one root held for the whole bar, no re-articulation. Setup: sustained sub, bowed bass or a low pad with the attack removed.

```pattern
style: ambient-score
card: Cinematic/Bass/ambient-score
genre: Cinematic
subgenre: ambient-score
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 56-72
register: MIDI 28..45
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ |
bassVel : | 6 . . . ' . . . . ' . . . . ' 4 . . . |
```

Varies verseCell1 in 1 step: the fifth replaces the root on beat 4 as the pad moves. It is the only pitch change in the bar, and it is softer than the root.

```pattern
style: ambient-score
card: Cinematic/Bass/ambient-score
genre: Cinematic
subgenre: ambient-score
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 56-72
register: MIDI 28..45
bass    : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ A ~ |
bassVel : | 6 . . . ' . . . . ' . . . . ' 4 . 3 . |
```

No fill: the drone holds, the fifth enters on beat 4 and a chromatic A slides toward the next texture. The drone continues under the change rather than restarting.

## 8. western-score

```pattern
style: western-score
card: Cinematic/Bass/western-score
genre: Cinematic
subgenre: western-score
part: verseCell1
same_as: Celtic/Bass/jig
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 84-104
register: MIDI 33..55
bass    : | R ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ |
bassVel : | 7 . . . . . ' 5 . . . . . |```

Western lope: root on the heavy first dotted quarter, fifth on the light second. Setup: upright bass pizzicato, dry and acoustic. Both styles share the same root-and-fifth scaffold; tempo, note length and the surrounding fills carry the style difference.

```pattern
style: western-score
card: Cinematic/Bass/western-score
genre: Cinematic
subgenre: western-score
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 84-104
register: MIDI 33..55
bass    : | R ~ ~ ~ ~ 5 ' 5 ~ ~ ~ ~ 8 |
bassVel : | 7 . . . . 6 ' 5 . . . . 6 |
```

Varies verseCell1 in 2 steps: a pickup fifth on the last 16th of the heavy beat and an octave on the last 16th of the bar. That is the two-note lean that pushes the lope into the next bar.

```pattern
style: western-score
card: Cinematic/Bass/western-score
genre: Cinematic
subgenre: western-score
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 84-104
register: MIDI 33..55
bass    : | R ~ ~ ~ ~ ~ ' 5 . 6 . b7 . |
bassVel : | 7 . . . . . ' 5 . 5 . 6 . |
```

Heavy beat holds the root, then the light beat walks 5-6-b7 into the final hit. The walk stays on chord tones and the b7, so it sounds like the period rather than like a jazz line.
